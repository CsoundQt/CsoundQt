/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General Public
	License as published by the Free Software Foundation; either
	version 2.1 of the License, or (at your option) any later version.

	CsoundQt is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU Lesser General Public License for more details.

	You should have received a copy of the GNU Lesser General Public
	License along with Csound; if not, write to the Free Software
	Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
	02111-1307 USA
*/

#include "pythonruntime.h"
#include "risset.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSslSocket>
#include <QTemporaryFile>
#include <QTimer>
#include <QUrl>
#include <QVersionNumber>

using namespace Qt::StringLiterals;

namespace {

QString withoutAnsiEscapes(QString text)
{
	static const QRegularExpression ansi(u"\x1b\\[[0-9;]*[A-Za-z]"_s);
	text.remove(ansi);
	return text;
}

bool runProcess(const QString &program, const QStringList &arguments,
                const QProcessEnvironment &environment, int timeoutMs,
                QByteArray *output = nullptr, QString *error = nullptr)
{
	QProcess process;
	process.setProcessChannelMode(QProcess::MergedChannels);
	process.setProcessEnvironment(environment);
	process.start(program, arguments);
	if (!process.waitForStarted(5000)) {
		if (error != nullptr) {
			*error = QCoreApplication::translate(
			            "PythonRuntime", "Could not start %1: %2")
			        .arg(program, process.errorString());
		}
		return false;
	}
	if (!process.waitForFinished(timeoutMs)) {
		process.kill();
		process.waitForFinished(1000);
		if (error != nullptr) {
			*error = QCoreApplication::translate(
			            "PythonRuntime", "Timed out running %1.").arg(program);
		}
		return false;
	}
	const QByteArray result = process.readAllStandardOutput();
	if (output != nullptr)
		*output = result;
	if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
		if (error != nullptr) {
			const QString text = QString::fromLocal8Bit(result).trimmed();
			*error = text.isEmpty()
			        ? QCoreApplication::translate(
			                "PythonRuntime", "%1 exited with code %2.")
			            .arg(program).arg(process.exitCode())
			        : text;
		}
		return false;
	}
	return true;
}

bool downloadWithExternalTools(const QString &url, const QString &path,
                               QString *error)
{
	struct Downloader {
		QString program;
		QStringList arguments;
	};
	QList<Downloader> downloaders;
	const QString curl = QStandardPaths::findExecutable(u"curl"_s);
	if (!curl.isEmpty()) {
		downloaders.append({curl,
		                    {u"-fL"_s, u"--retry"_s, u"3"_s,
		                     u"--connect-timeout"_s, u"30"_s,
		                     u"-o"_s, path, url}});
	}
	const QString wget = QStandardPaths::findExecutable(u"wget"_s);
	if (!wget.isEmpty()) {
		downloaders.append({wget,
		                    {u"-O"_s, path, u"--tries=3"_s,
		                     u"--timeout=30"_s, url}});
	}
	QString lastError;
	for (const Downloader &downloader : downloaders) {
		QFile::remove(path);
		QString toolError;
		if (runProcess(downloader.program, downloader.arguments,
		               QProcessEnvironment::systemEnvironment(),
		               180000, nullptr, &toolError)
		        && QFileInfo(path).size() > 0) {
			return true;
		}
		lastError = toolError;
	}
	if (error != nullptr) {
		*error = lastError.isEmpty()
		        ? QCoreApplication::translate(
		                "PythonRuntime",
		                "No curl or wget was found to download the uv installer.")
		        : lastError;
	}
	return false;
}

bool downloadUrl(const QString &url, const QString &path, QString *error)
{
	QString qtError;
	if (QSslSocket::supportsSsl()) {
		QNetworkAccessManager manager;
		QNetworkRequest request{QUrl(url)};
		request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
		                     QNetworkRequest::NoLessSafeRedirectPolicy);
		QNetworkReply *reply = manager.get(request);
		QEventLoop loop;
		QTimer timer;
		timer.setSingleShot(true);
		bool timedOut = false;
		QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
		QObject::connect(&timer, &QTimer::timeout, &loop, [&]() {
			timedOut = true;
			reply->abort();
			loop.quit();
		});
		timer.start(60000);
		loop.exec();
		if (reply->error() == QNetworkReply::NoError && !timedOut) {
			QFile file(path);
			if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
				const QByteArray data = reply->readAll();
				if (file.write(data) == data.size() && !data.isEmpty()) {
					file.close();
					reply->deleteLater();
					return true;
				}
				qtError = file.errorString();
			} else {
				qtError = file.errorString();
			}
		} else if (timedOut) {
			qtError = QCoreApplication::translate(
			            "PythonRuntime", "The download timed out.");
		} else {
			qtError = reply->errorString();
		}
		reply->deleteLater();
	} else {
		qtError = QCoreApplication::translate(
		            "PythonRuntime", "Qt TLS is unavailable.");
	}
	QString toolsError;
	if (downloadWithExternalTools(url, path, &toolsError))
		return true;
	if (error != nullptr) {
		*error = qtError.isEmpty() ? toolsError
		                           : qtError + u"\n"_s + toolsError;
	}
	return false;
}

bool pythonVersionSupported(const QString &version)
{
	const QVersionNumber parsed = QVersionNumber::fromString(version);
	return !parsed.isNull()
	        && QVersionNumber::compare(parsed, QVersionNumber(3, 10)) >= 0;
}

QString systemPythonFallback(QString *error)
{
	const QStringList candidates = {
#ifdef Q_OS_WIN
		u"python"_s,
#endif
		u"python3"_s,
		u"python"_s
	};
	QStringList failures;
	for (const QString &name : candidates) {
		const QString path = QStandardPaths::findExecutable(name);
		if (path.isEmpty())
			continue;
		const PythonRuntime::ProbeResult probe =
		        PythonRuntime::probePython(path);
		if (probe.ok && pythonVersionSupported(probe.version))
			return path;
		failures << (probe.output.isEmpty() ? path : probe.output);
	}
	if (error != nullptr && error->isEmpty()) {
		*error = failures.isEmpty()
		        ? QCoreApplication::translate(
		                "PythonRuntime",
		                "No suitable Python 3.10+ interpreter was found.")
		        : failures.join(u"\n"_s);
	}
	return {};
}

} // namespace

QString PythonRuntime::uvInstallerUrl()
{
#ifdef Q_OS_WIN
	return u"https://astral.sh/uv/install.ps1"_s;
#else
	return u"https://astral.sh/uv/install.sh"_s;
#endif
}

QString PythonRuntime::uvInstallerSuffix()
{
#ifdef Q_OS_WIN
	return u".ps1"_s;
#else
	return u".sh"_s;
#endif
}

QProcessEnvironment PythonRuntime::environment()
{
	QProcessEnvironment environment = Risset::processEnvironment();
	environment.insert(u"UV_UNMANAGED_INSTALL"_s,
	                   Risset::pluginBinDir().absolutePath());
	environment.insert(u"UV_TOOL_BIN_DIR"_s,
	                   Risset::pluginBinDir().absolutePath());
	environment.insert(u"UV_TOOL_DIR"_s,
	                   Risset::pluginToolDir().absolutePath());
	environment.insert(u"UV_PYTHON_INSTALL_DIR"_s,
	                   Risset::pluginPythonDir().absolutePath());
	environment.insert(u"UV_NO_MODIFY_PATH"_s, u"1"_s);
	environment.insert(u"UV_DISABLE_UPDATE"_s, u"1"_s);
	environment.insert(u"UV_NO_PROGRESS"_s, u"1"_s);
	environment.insert(u"UV_COLOR"_s, u"never"_s);
	environment.insert(u"UV_LINK_MODE"_s, u"copy"_s);
	// A user-wide Python environment must not leak into the interpreter uv
	// manages. The interpreter is selected explicitly.
	environment.remove(u"UV_PYTHON_PREFERENCE"_s);
	return environment;
}

QString PythonRuntime::findUv()
{
	const QString suffix = Risset::executableSuffix();
	const QStringList candidates = {
		Risset::pluginBinDir().filePath(u"uv"_s + suffix),
		QDir::home().filePath(u".local/bin/uv"_s + suffix),
		QDir::home().filePath(u".cargo/bin/uv"_s + suffix)
	};
	for (const QString &candidate : candidates) {
		if (QFileInfo::exists(candidate))
			return candidate;
	}
	return QStandardPaths::findExecutable(u"uv"_s);
}

PythonRuntime::ProbeResult PythonRuntime::probePython(const QString &path)
{
	ProbeResult result;
	if (path.isEmpty() || !QFileInfo::exists(path)) {
		result.output = QCoreApplication::translate(
		            "PythonRuntime", "Interpreter not found: %1").arg(path);
		return result;
	}

	QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
	environment.remove(u"PYTHONHOME"_s);
	environment.remove(u"PYTHONPATH"_s);

	const QString code = uR"PY(
import sys
print("VERSION:" + sys.version.split()[0])
try:
    import ctypes
    ctypes.CFUNCTYPE(None)(lambda: None)
    print("CTYPES:ok")
except BaseException as exc:
    print("CTYPES:failed:" + repr(exc))
)PY"_s;

	QProcess process;
	process.setProcessChannelMode(QProcess::MergedChannels);
	process.setProcessEnvironment(environment);
	process.start(path, {u"-c"_s, code});
	if (!process.waitForStarted(3000)) {
		result.output = QCoreApplication::translate(
		            "PythonRuntime", "Could not start %1: %2")
		        .arg(path, process.errorString());
		return result;
	}
	if (!process.waitForFinished(15000)) {
		process.kill();
		process.waitForFinished(1000);
		result.output = QCoreApplication::translate(
		            "PythonRuntime", "Timed out while probing %1.").arg(path);
		return result;
	}
	result.output = withoutAnsiEscapes(
	            QString::fromLocal8Bit(process.readAllStandardOutput())).trimmed();
	const QStringList lines = result.output.split('\n'_L1, Qt::SkipEmptyParts);
	for (const QString &line : lines) {
		const QString trimmed = line.trimmed();
		if (trimmed.startsWith(u"VERSION:"_s))
			result.version = trimmed.mid(8).trimmed();
		else if (trimmed == u"CTYPES:ok"_s)
			result.ctypesOk = true;
		else if (trimmed.startsWith(u"CTYPES:failed:"_s))
			result.ctypesError = trimmed.mid(14).trimmed();
	}
	result.ok = process.exitStatus() == QProcess::NormalExit
	        && process.exitCode() == 0;
	if (!result.ok && result.output.isEmpty()) {
		result.output = QCoreApplication::translate(
		            "PythonRuntime", "Process exited with code %1.")
		        .arg(process.exitCode());
	}
	return result;
}

QString PythonRuntime::pythonPathFromUvOutput(const QString &output)
{
	const QStringList lines = output.split('\n'_L1, Qt::SkipEmptyParts);
	for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
		QString line = it->trimmed();
		if (line.startsWith('"'_L1) && line.endsWith('"'_L1)
		        && line.size() >= 2) {
			line = line.mid(1, line.size() - 2);
		}
		if (line.isEmpty()
		        || line.startsWith(u"warning"_s, Qt::CaseInsensitive)
		        || line.startsWith(u"error"_s, Qt::CaseInsensitive)) {
			continue;
		}
		const QFileInfo info(line);
		if (info.isAbsolute() && info.exists() && info.isFile())
			return info.absoluteFilePath();
	}
	return {};
}

QString PythonRuntime::ensurePython(QString *error)
{
	static QString cached;
	if (!cached.isEmpty() && QFileInfo::exists(cached))
		return cached;

	if (error != nullptr)
		error->clear();
	const auto fail = [error](const QString &message) {
		if (error != nullptr)
			*error = message;
		return QString();
	};

	for (const QDir &dir : {Risset::pluginBinDir(), Risset::pluginToolDir(),
	                        Risset::pluginPythonDir()}) {
		if (!QDir().mkpath(dir.absolutePath())) {
			return fail(QCoreApplication::translate(
			            "PythonRuntime", "Could not create %1")
			            .arg(dir.absolutePath()));
		}
	}

	QString managedError;
	QString uv = findUv();
	if (uv.isEmpty()) {
		QTemporaryFile installer(
		            QDir(QStandardPaths::writableLocation(
		                     QStandardPaths::TempLocation))
		            .filePath(u"csoundqt-uv-install-%1%2"_s
		                      .arg(QCoreApplication::applicationPid())
		                      .arg(uvInstallerSuffix())));
		if (!installer.open()) {
			managedError = QCoreApplication::translate(
			            "PythonRuntime", "Could not write the uv installer to %1")
			            .arg(installer.fileName());
		} else {
			const QString installerPath = installer.fileName();
			installer.close();
			QString downloadError;
			if (!downloadUrl(uvInstallerUrl(), installerPath, &downloadError)) {
				managedError = QCoreApplication::translate(
				            "PythonRuntime",
				            "Could not download the uv installer:\n%1")
				            .arg(downloadError);
			} else {
				QString program;
				QStringList arguments;
#ifdef Q_OS_WIN
				program = u"powershell.exe"_s;
				arguments = {u"-NoProfile"_s, u"-ExecutionPolicy"_s,
				             u"Bypass"_s, u"-File"_s, installerPath};
#else
				program = u"/bin/sh"_s;
				arguments = {installerPath};
#endif
				QString installError;
				if (!runProcess(program, arguments, environment(),
				                180000, nullptr, &installError)) {
					managedError = QCoreApplication::translate(
					            "PythonRuntime",
					            "Could not install uv:\n%1")
					            .arg(installError);
				} else {
					uv = findUv();
					if (uv.isEmpty()) {
						managedError = QCoreApplication::translate(
						            "PythonRuntime",
						            "The uv installer finished, but uv was "
						            "not found.");
					}
				}
			}
			QFile::remove(installerPath);
		}
	}

	if (!uv.isEmpty() && managedError.isEmpty()) {
		const QProcessEnvironment env = environment();
		QString pythonPath;
		QByteArray output;
		QString commandError;
		if (runProcess(uv, {u"python"_s, u"find"_s, u"--managed-python"_s},
		               env, 30000, &output, &commandError)) {
			pythonPath = pythonPathFromUvOutput(
			            QString::fromLocal8Bit(output));
		}
		const ProbeResult existingProbe = probePython(pythonPath);
		if (pythonPath.isEmpty() || !existingProbe.ok
		        || !pythonVersionSupported(existingProbe.version)) {
			output.clear();
			commandError.clear();
			if (!runProcess(uv,
			                {u"python"_s, u"install"_s,
			                 u"--managed-python"_s},
			                env, 300000, &output, &commandError)) {
				managedError = QCoreApplication::translate(
				            "PythonRuntime",
				            "Could not prepare a uv-managed Python:\n%1")
				            .arg(commandError);
			} else {
				output.clear();
				commandError.clear();
				if (runProcess(uv,
				               {u"python"_s, u"find"_s,
				                u"--managed-python"_s},
				               env, 30000, &output, &commandError)) {
					pythonPath = pythonPathFromUvOutput(
					            QString::fromLocal8Bit(output));
				} else {
					managedError = commandError;
				}
			}
		}
		if (pythonPath.isEmpty()) {
			if (managedError.isEmpty()) {
				managedError = QCoreApplication::translate(
				            "PythonRuntime",
				            "uv did not report a managed Python path.");
			}
		} else {
			const ProbeResult probe = probePython(pythonPath);
			if (probe.ok && pythonVersionSupported(probe.version)) {
				cached = pythonPath;
				return cached;
			}
			managedError = probe.output.isEmpty()
			        ? QCoreApplication::translate(
			                "PythonRuntime",
			                "The uv-managed Python is not usable "
			                "(Python 3.10+ required).")
			        : probe.output;
		}
	}

	QString fallbackError = managedError;
	const QString system = systemPythonFallback(&fallbackError);
	if (!system.isEmpty()) {
		qWarning() << "PythonRuntime: using system Python fallback;"
		           << "managed Python was unavailable:" << managedError;
		cached = system;
		return cached;
	}
	return fail(managedError.isEmpty()
	            ? fallbackError
	            : managedError + u"\n"_s + fallbackError);
}

bool PythonRuntime::migrateGraphCsd(const QString &text, QString *migrated,
                                    QString *error)
{
	if (error != nullptr)
		error->clear();
	const QString python = ensurePython(error);
	if (python.isEmpty()) {
		if (error != nullptr && error->isEmpty()) {
			*error = QCoreApplication::translate(
			            "PythonRuntime", "No Python interpreter is available.");
		}
		return false;
	}

	QFile scriptResource(u":/scripts/migrate-graph-widgets.py"_s);
	if (!scriptResource.open(QIODevice::ReadOnly)) {
		if (error != nullptr) {
			*error = QCoreApplication::translate(
			            "PythonRuntime",
			            "The embedded Graph migration script is missing.");
		}
		return false;
	}
	const QByteArray scriptData = scriptResource.readAll();

	QTemporaryFile scriptFile(
	            QDir(QDir::tempPath())
	            .filePath(u"csoundqt-graph-migrate-XXXXXX.py"_s));
	scriptFile.setAutoRemove(true);
	if (!scriptFile.open()) {
		if (error != nullptr) {
			*error = QCoreApplication::translate(
			            "PythonRuntime", "Could not create a temporary script: %1")
			            .arg(scriptFile.errorString());
		}
		return false;
	}
	if (scriptFile.write(scriptData) != scriptData.size()) {
		if (error != nullptr)
			*error = scriptFile.errorString();
		return false;
	}
	scriptFile.close();

	QTemporaryFile csdFile(
	            QDir(QDir::tempPath())
	            .filePath(u"csoundqt-graph-migrate-XXXXXX.csd"_s));
	csdFile.setAutoRemove(true);
	if (!csdFile.open()) {
		if (error != nullptr) {
			*error = QCoreApplication::translate(
			            "PythonRuntime", "Could not create a temporary CSD: %1")
			            .arg(csdFile.errorString());
		}
		return false;
	}
	const QByteArray inputData = text.toUtf8();
	if (csdFile.write(inputData) != inputData.size()) {
		if (error != nullptr)
			*error = csdFile.errorString();
		return false;
	}
	csdFile.close();

	QProcessEnvironment env = environment();
	env.insert(u"PYTHONIOENCODING"_s, u"utf-8"_s);
	QByteArray output;
	QString processError;
	if (!runProcess(python,
	                {scriptFile.fileName(), u"--write"_s, csdFile.fileName()},
	                env, 60000, &output, &processError)) {
		if (error != nullptr) {
			*error = processError.isEmpty()
			        ? QString::fromLocal8Bit(output).trimmed()
			        : processError;
		}
		return false;
	}

	QFile resultFile(csdFile.fileName());
	if (!resultFile.open(QIODevice::ReadOnly)) {
		if (error != nullptr)
			*error = resultFile.errorString();
		return false;
	}
	if (migrated != nullptr)
		*migrated = QString::fromUtf8(resultFile.readAll());
	return true;
}
