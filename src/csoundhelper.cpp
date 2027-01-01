/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General
	Public License as published by the Free Software Foundation; either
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

#include "csoundhelper.h"

#include <csound.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryFile>

#include <cstdio>
#include <vector>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

// Limits so a pathological CSD cannot make the helper write an unbounded
// result file (the GUI has to read it in one go).
const int kMaxMessages = 2000;
const int kMaxMessageChars = 4 * 1024 * 1024;

void helperError(const char *message)
{
	fprintf(stderr, "csoundqt helper: %s\n", message);
	fflush(stderr);
}

// Convert the Csound arguments to a temporary argv. `storage` must outlive the
// returned pointers.
std::vector<const char *> toArgv(const QStringList &args,
                                 std::vector<QByteArray> &storage)
{
	storage.clear();
	storage.reserve(size_t(args.size() + 1));
	storage.push_back(QByteArrayLiteral("csound")); // argv[0], as generateCmdLine() uses
	for (const QString &arg : args)
		storage.push_back(arg.toLocal8Bit());
	std::vector<const char *> argv;
	argv.reserve(storage.size() + 1);
	for (const QByteArray &arg : storage)
		argv.push_back(arg.constData());
	argv.push_back(nullptr);
	return argv;
}

bool writeHelperResult(const QString &path, const QJsonObject &root)
{
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		helperError("could not write result file");
		return false;
	}
	const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Compact);
	if (file.write(data) != data.size()) {
		helperError("could not write result file");
		return false;
	}
	file.close();
	return true;
}

int runCompileHelper(const QString &resultPath, const QStringList &csoundArgs)
{
	std::vector<QByteArray> storage;
	std::vector<const char *> argv = toArgv(csoundArgs, storage);

	CSOUND *csound = csoundCreate(nullptr, nullptr);
	if (csound == nullptr) {
		helperError("could not create a Csound instance");
		return 1;
	}
	csoundCreateMessageBuffer(csound, 0);
	const int compileResult = csoundCompile(
				csound, int(argv.size()) - 1, argv.data());

	QStringList messages;
	int totalChars = 0;
	bool truncated = false;
	const int count = csoundGetMessageCnt(csound);
	for (int i = 0; i < count; ++i) {
		const char *message = csoundGetFirstMessage(csound);
		// Copy before popping: csoundPopFirstMessage() frees the string.
		const QString text = QString::fromUtf8(message != nullptr ? message : "");
		csoundPopFirstMessage(csound);
		if (messages.size() >= kMaxMessages || totalChars >= kMaxMessageChars) {
			truncated = true;
			continue;
		}
		messages.append(text);
		totalChars += int(text.size());
	}
	if (truncated)
		messages.append(QStringLiteral("CsoundQt: further messages from the syntax check were omitted.\n"));

	csoundDestroyMessageBuffer(csound);
	csoundDestroy(csound);

	const bool success = compileResult == CSOUND_SUCCESS
			|| compileResult == CSOUND_EXITJMP_SUCCESS;
	QJsonObject root;
	root.insert(QStringLiteral("schema"), 1);
	root.insert(QStringLiteral("mode"), QStringLiteral("compile"));
	root.insert(QStringLiteral("compileResult"), compileResult);
	root.insert(QStringLiteral("success"), success);
	QJsonArray messageArray;
	for (const QString &message : messages)
		messageArray.append(message);
	root.insert(QStringLiteral("messages"), messageArray);
	return writeHelperResult(resultPath, root) ? 0 : 1;
}

int runModulesHelper(const QString &resultPath)
{
	CSOUND *csound = csoundCreate(nullptr, nullptr);
	if (csound == nullptr) {
		helperError("could not create a Csound instance");
		return 1;
	}
	QJsonArray modules;
	int32_t number = 0;
	char *name = nullptr;
	char *type = nullptr;
	while (csoundGetModule(csound, number++, &name, &type) == CSOUND_SUCCESS) {
		QJsonObject entry;
		entry.insert(QStringLiteral("name"),
		             QString::fromUtf8(name != nullptr ? name : ""));
		entry.insert(QStringLiteral("type"),
		             QString::fromUtf8(type != nullptr ? type : ""));
		modules.append(entry);
	}
	csoundDestroy(csound);

	QJsonObject root;
	root.insert(QStringLiteral("schema"), 1);
	root.insert(QStringLiteral("mode"), QStringLiteral("modules"));
	root.insert(QStringLiteral("modules"), modules);
	return writeHelperResult(resultPath, root) ? 0 : 1;
}

QString diagnosticsSuffix(QProcess &process)
{
	QString diagnostics = QString::fromLocal8Bit(
				process.readAllStandardError()).trimmed();
	if (diagnostics.isEmpty()) {
		diagnostics = QString::fromLocal8Bit(
					process.readAllStandardOutput()).trimmed();
	}
	if (diagnostics.isEmpty())
		return QString();
	// Keep the tail: the useful part of a crash/diagnostic is at the end.
	if (diagnostics.size() > 1500)
		diagnostics = diagnostics.right(1500);
	return QStringLiteral("\n") + diagnostics;
}

struct HelperRunResult {
	bool ok = false;
	QString error;
	QJsonObject root;
};

// Launches this executable in helper mode and returns the parsed JSON result.
HelperRunResult runHelperProcess(const QString &mode, const QStringList &modeArgs,
                                 const QProcessEnvironment &environment,
                                 int timeoutMs)
{
	HelperRunResult result;
	QTemporaryFile resultFile(
				QDir::tempPath() + QStringLiteral("/csqt-helper-XXXXXX.json"));
	resultFile.setAutoRemove(false);
	if (!resultFile.open()) {
		result.error = QCoreApplication::translate(
					"CsoundHelper", "Could not create a temporary result file: %1")
				.arg(resultFile.errorString());
		return result;
	}
	const QString resultPath = resultFile.fileName();
	resultFile.close();

	QProcess process;
	process.setProgram(QCoreApplication::applicationFilePath());
	QStringList processArgs;
	processArgs << QStringLiteral("--csound-helper") << mode
	            << QStringLiteral("--result") << resultPath
	            << QStringLiteral("--");
	processArgs.append(modeArgs);
	process.setArguments(processArgs);
	process.setProcessEnvironment(environment);
#ifdef Q_OS_WIN
	process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
		args->flags |= CREATE_NO_WINDOW;
		args->startupInfo->dwFlags &= ~STARTF_USESTDHANDLES;
	});
#endif

	process.start();
	if (!process.waitForStarted(5000)) {
		const QString error = process.errorString();
		QFile::remove(resultPath);
		result.error = QCoreApplication::translate(
					"CsoundHelper", "Could not start the Csound helper: %1")
				.arg(error);
		return result;
	}
	if (!process.waitForFinished(timeoutMs)) {
		process.kill();
		process.waitForFinished(2000);
		const QString diagnostics = diagnosticsSuffix(process);
		QFile::remove(resultPath);
		result.error = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper timed out after %1 ms.")
				.arg(timeoutMs) + diagnostics;
		return result;
	}

	if (process.exitStatus() == QProcess::CrashExit) {
		const QString diagnostics = diagnosticsSuffix(process);
		QFile::remove(resultPath);
		result.error = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper crashed.") + diagnostics;
		return result;
	}
	if (process.exitCode() != 0) {
		const QString diagnostics = diagnosticsSuffix(process);
		QFile::remove(resultPath);
		result.error = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper failed (exit code %1).")
				.arg(process.exitCode()) + diagnostics;
		return result;
	}

	QFile file(resultPath);
	if (!file.open(QIODevice::ReadOnly)) {
		QFile::remove(resultPath);
		result.error = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper did not produce a result.");
		return result;
	}
	const QByteArray data = file.readAll();
	file.close();
	QFile::remove(resultPath);

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
		result.error = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper returned an unreadable result.");
		return result;
	}
	result.root = document.object();
	result.ok = true;
	return result;
}

} // namespace

bool runCsoundHelperIfRequested(int argc, char *argv[], int *exitCode)
{
	QStringList args;
	for (int i = 1; i < argc; ++i)
		args.append(QString::fromLocal8Bit(argv[i]));
	const int helperIndex = args.indexOf(QStringLiteral("--csound-helper"));
	if (helperIndex < 0)
		return false;

	if (exitCode != nullptr)
		*exitCode = 2;
	int index = helperIndex + 1;
	if (index >= args.size()) {
		helperError("missing helper mode");
		return true;
	}
	const QString mode = args.at(index++);
	if (mode != QStringLiteral("compile") && mode != QStringLiteral("modules")) {
		helperError("unknown helper mode");
		return true;
	}
	QString resultPath;
	if (index + 1 < args.size()
	        && args.at(index) == QStringLiteral("--result")) {
		resultPath = args.at(index + 1);
		index += 2;
	}
	if (resultPath.isEmpty()) {
		helperError("missing --result file");
		return true;
	}
	if (index < args.size() && args.at(index) == QStringLiteral("--"))
		++index;
	const QStringList modeArgs = args.mid(index);

	int code = 1;
	if (mode == QStringLiteral("compile")) {
		if (modeArgs.isEmpty()) {
			helperError("missing Csound arguments");
			code = 2;
		} else {
			code = runCompileHelper(resultPath, modeArgs);
		}
	} else {
		code = runModulesHelper(resultPath);
	}
	if (exitCode != nullptr)
		*exitCode = code;
	return true;
}

QProcessEnvironment buildCsoundHelperEnvironment()
{
	QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
	// CsoundQt configures these with csoundSetGlobalEnv(), which only updates
	// Csound's internal global table (instances read it when created). A fresh
	// child process must see the same values in its environment.
	static const char *const names[] = {
		"SADIR", "SSDIR", "INCDIR", "OPCODE7DIR64"
	};
	for (const char *name : names) {
		const char *value = csoundGetEnv(nullptr, name);
		const QString key = QString::fromLatin1(name);
		if (value == nullptr)
			environment.remove(key);
		else
			environment.insert(key, QString::fromLocal8Bit(value));
	}
	return environment;
}

CsoundCompileCheckResult runCsoundCompileCheck(
        const QStringList &csoundArgs,
        const QProcessEnvironment &environment,
        int timeoutMs)
{
	CsoundCompileCheckResult result;
	if (csoundArgs.isEmpty()) {
		result.helperError = QCoreApplication::translate(
					"CsoundHelper", "No Csound arguments were given.");
		return result;
	}

	const HelperRunResult run = runHelperProcess(
				QStringLiteral("compile"), csoundArgs, environment, timeoutMs);
	if (!run.ok) {
		result.helperError = run.error;
		return result;
	}
	const QJsonObject root = run.root;
	if (root.value(QStringLiteral("mode")).toString() != QStringLiteral("compile")
	        || !root.value(QStringLiteral("compileResult")).isDouble()
	        || !root.value(QStringLiteral("success")).isBool()
	        || !root.value(QStringLiteral("messages")).isArray()) {
		result.helperError = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper returned an incomplete result.");
		return result;
	}

	result.helperOk = true;
	result.compileResult = root.value(QStringLiteral("compileResult")).toInt();
	result.compileOk = root.value(QStringLiteral("success")).toBool();
	const QJsonArray messages = root.value(QStringLiteral("messages")).toArray();
	for (const QJsonValue &value : messages)
		result.messages.append(value.toString());
	return result;
}

CsoundModulesResult runCsoundModulesQuery(
        const QProcessEnvironment &environment,
        int timeoutMs)
{
	CsoundModulesResult result;
	const HelperRunResult run = runHelperProcess(
				QStringLiteral("modules"), QStringList(), environment, timeoutMs);
	if (!run.ok) {
		result.helperError = run.error;
		return result;
	}
	const QJsonObject root = run.root;
	if (root.value(QStringLiteral("mode")).toString() != QStringLiteral("modules")
	        || !root.value(QStringLiteral("modules")).isArray()) {
		result.helperError = QCoreApplication::translate(
					"CsoundHelper", "The Csound helper returned an incomplete result.");
		return result;
	}
	const QJsonArray modules = root.value(QStringLiteral("modules")).toArray();
	for (const QJsonValue &value : modules) {
		if (!value.isObject())
			continue;
		const QJsonObject entry = value.toObject();
		CsoundModuleEntry module;
		module.name = entry.value(QStringLiteral("name")).toString();
		module.type = entry.value(QStringLiteral("type")).toString();
		if (!module.name.isEmpty())
			result.modules.append(module);
	}
	result.helperOk = true;
	return result;
}
