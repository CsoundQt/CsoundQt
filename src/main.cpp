/*
    Copyright (C) 2008, 2009 Andres Cabrera
    mantaraya36@gmail.com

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

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QWheelEvent>
#ifndef CSQT_NO_SPLASH
#include <QSplashScreen>
#endif
#include "csoundqt.h"
#include "csoundengine.h"
#include "documentpage.h"
#include "qutewidget.h"
#include "widgetlayout.h"
#include "framewidget.h"
#include "widgetwindow.h"
#include "pluginsdialog.h"
#include "risset.h"
#include "bundledfonts.h"
#include "widgetstyle.h"
#include "debuglog.h"
#include <QLocalSocket>

#include <cstdio>
#include <cstdlib>
#include <utility>

#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
#include <csignal>
#include <execinfo.h>
#include <unistd.h>
#endif

using namespace Qt::StringLiterals;

namespace {

#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
// Print a symbolic backtrace before a fatal signal terminates the process.
// Addresses can also be resolved with addr2line if the binary is stripped.
volatile sig_atomic_t g_inCrashBacktrace = 0;

void crashBacktraceHandler(int signalNumber)
{
    if (g_inCrashBacktrace != 0) {
        signal(signalNumber, SIG_DFL);
        raise(signalNumber);
        return;
    }
    g_inCrashBacktrace = 1;

    char header[96];
    const int length = std::snprintf(header, sizeof(header),
                                     "\nCsoundQt crash: signal %d\nBacktrace:\n",
                                     signalNumber);
    if (length > 0)
        write(STDERR_FILENO, header, size_t(length));

    void *frames[96];
    const int frameCount = backtrace(frames, 96);
    backtrace_symbols_fd(frames, frameCount, STDERR_FILENO);

    signal(signalNumber, SIG_DFL);
    raise(signalNumber);
}

void installCrashBacktraceHandler()
{
    for (int signalNumber : {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE})
        signal(signalNumber, crashBacktraceHandler);
}
#endif

} // namespace


#ifdef Q_OS_WIN
#include <QtQuickControls2/QQuickStyle>
#include <QtCore/qbytearray.h>
#endif

#ifdef WIN32
#include <tchar.h>
#include <windows.h>

namespace {

typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
LPFN_ISWOW64PROCESS fnIsWow64Process;

}  // namespace

// Detect whether the operating system is a 64-bit.
// http://msdn.microsoft.com/en-us/library/windows/desktop/ms684139%28v=vs.85%29.aspx
BOOL IsWow64() {
    BOOL bIsWow64 = FALSE;
    fnIsWow64Process = (LPFN_ISWOW64PROCESS) GetProcAddress(
                GetModuleHandle(TEXT("kernel32")),
                "IsWow64Process");
    if (NULL != fnIsWow64Process) {
        if (!fnIsWow64Process(GetCurrentProcess(), &bIsWow64)) {
            // handle error
        }
    }
    return bIsWow64;
}
#endif

// Some desktop styles (e.g. Breeze) put themed icons on dialog buttons
// (Yes/No/Cancel/...). Those icons follow the desktop icon theme rather
// than the application palette, so they can end up dark-on-dark when
// CsoundQt uses a dark palette. Use text-only dialog buttons everywhere
// instead, matching the Fusion style behaviour.
// DialogButtonStyle and the widget-style helpers live in widgetstyle.h so the
// style can be re-applied when it is changed in the settings dialog.

#if defined(Q_OS_LINUX) && !defined(FLATPAK_BUILD)
// The Qt CsoundQt is built against may not ship the desktop widget styles
// (Breeze, Adwaita, Oxygen, ...). Those are provided by the distribution's Qt
// plugin packages, so also look in the usual system plugin directories. Only
// directories that actually contain style plugins are added, and only when
// CsoundQt is not running from a self-contained bundle (AppImage) whose Qt
// plugins may not match the host's.
static void addSystemStylePluginPaths()
{
    QStringList candidates;
    candidates << u"/usr/lib/qt6/plugins"_s
               << u"/usr/lib64/qt6/plugins"_s
               << u"/usr/local/lib/qt6/plugins"_s;

    // Debian/Ubuntu style multiarch directories, e.g.
    // /usr/lib/x86_64-linux-gnu/qt6/plugins
    const QDir libDir(u"/usr/lib"_s);
    const QStringList arches = libDir.entryList(
                QStringList() << u"*-linux-gnu"_s,
                QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &arch : arches)
        candidates << u"/usr/lib/"_s + arch + u"/qt6/plugins"_s;

    const QStringList libraryPaths = QCoreApplication::libraryPaths();
    for (const QString &path : candidates) {
        if (libraryPaths.contains(path))
            continue; // already searched
        if (QDir(path + u"/styles"_s).exists())
            QCoreApplication::addLibraryPath(path);
    }
}
#endif

// If another CsoundQt is running, give it the files to open - or, when there is
// nothing to open, ask whether a second window is really wanted - and tell the
// caller whether it should quit. --force-new skips this altogether, so a new
// instance is started even when one is already running; the files then belong
// to the new instance.
static bool handOverToRunningInstance(const QStringList &fileNames,
                                      bool readOnly, bool widgetOnly)
{
    QLocalSocket socket;
    socket.connectToServer("csoundqt");
    if (!socket.waitForConnected(200)) {
        // wait for the given ms, returns true if the server in other instance is listening
        return false;
    }
    if (!fileNames.isEmpty()) {
        qDebug() << "Opening file(s) in already running instance";
        QString header = "open";
        if (readOnly)
            header += " --readonly";
        if (widgetOnly)
            header += " --widgetonly";
        // Send absolute paths: the running instance resolves them against its
        // own working directory, which play() changes to the last performed
        // document. A relative command-line argument would then be looked up in
        // the wrong folder and often not found.
        QStringList resolvedFiles;
        resolvedFiles.reserve(fileNames.size());
        for (const QString &fileName : fileNames) {
            resolvedFiles.append(fileName.startsWith(':'_L1)
                                 ? fileName
                                 : QFileInfo(fileName).absoluteFilePath());
        }
        QString message = header + " ***" + resolvedFiles.join("***"); // use a separator that is probably not in the file name
        socket.write(message.toLocal8Bit());
        socket.waitForBytesWritten(1000);
        socket.close();
        return true; // let the other instance open the file
    }
    socket.close();
    //qDebug() << "Another instance already running.";
    int answer = QMessageBox::warning(nullptr, QObject::tr("CsoundQt"),
                                      QObject::tr("Another instance is already running. "
                                                  "Are you sure you want to open a new"
                                                  " window?"),
                                      QMessageBox::Open|QMessageBox::Cancel,
                                      QMessageBox::Cancel);
    return answer == QMessageBox::Cancel;
}

namespace {

// Headless end-to-end test of the risset installation: it drives the real
// Plugins window code, waits for CsoundQt's own detection to pick up the
// result and writes a JSON report. Started by --self-test-risset-install, as
// used by the opt-in networked CI job.
class RissetSelfTest : public QObject
{
    Q_OBJECT
public:
    RissetSelfTest(CsoundQt *application, QString reportPath,
                   QObject *parent = nullptr)
        : QObject(parent), m_application(application),
          m_reportPath(std::move(reportPath))
    {
        if (m_reportPath.isEmpty()) {
            m_reportPath = QDir(QStandardPaths::writableLocation(
                                    QStandardPaths::TempLocation))
                    .filePath(u"csoundqt-risset-self-test.json"_s);
        }
    }

    void start();

signals:
    void finished(bool success);

private:
    void onDetectionFinished();
    void startInstallation();
    void verifyDetection();
    void finish(bool success, const QString &error = QString());
    QJsonObject buildReport(bool success, const QString &error) const;

    CsoundQt *m_application = nullptr;
    QString m_reportPath;
    PluginsDialog *m_dialog = nullptr;
    QTimer *m_timeout = nullptr;
    bool m_installStarted = false;
    bool m_done = false;
};

void RissetSelfTest::start()
{
    // Defer to the event loop, so QApplication::exit() below is never called
    // before exec() has started.
    QTimer::singleShot(0, this, [this]() {
        qInfo().noquote() << "Risset self test: waiting for the initial detection";

        m_timeout = new QTimer(this);
        m_timeout->setSingleShot(true);
        connect(m_timeout, &QTimer::timeout, this, [this]() {
            finish(false, QStringLiteral(
                       "Timed out while installing or detecting risset."));
        });
        m_timeout->start(20 * 60 * 1000);

        connect(m_application, &CsoundQt::rissetDetectionFinished,
                this, &RissetSelfTest::onDetectionFinished);

        if (m_application->rissetDetectionReady())
            QTimer::singleShot(0, this, &RissetSelfTest::onDetectionFinished);
        else
            m_application->initRisset();
    });
}

void RissetSelfTest::onDetectionFinished()
{
    if (m_done)
        return;

    if (!m_installStarted) {
        if (m_application->rissetIsInstalled()) {
            finish(false, QStringLiteral(
                       "risset was already installed before the test: %1")
                   .arg(m_application->rissetVersion()));
            return;
        }
        qInfo().noquote() << "Risset self test: risset is not installed; "
                             "starting the Plugins window installer";
        startInstallation();
        return;
    }

    verifyDetection();
}

void RissetSelfTest::startInstallation()
{
    m_installStarted = true;
    m_dialog = new PluginsDialog(m_application, m_application);
    connect(m_dialog, &PluginsDialog::message, this, [](const QString &text) {
        qInfo().noquote() << "risset:" << text;
    });
    connect(m_dialog, &PluginsDialog::installationFinished, this,
            [this](bool success, const QString &error) {
        if (!success) {
            finish(false, error);
            return;
        }
        qInfo().noquote() << "Risset self test: installation finished; "
                             "waiting for CsoundQt to detect it";
    });
    m_dialog->startInstallation();
}

void RissetSelfTest::verifyDetection()
{
    if (!m_application->rissetIsInstalled()) {
        finish(false, QStringLiteral(
                   "CsoundQt did not detect risset after the installation."));
        return;
    }

    const QString version = m_application->rissetVersion();
    if (version.isEmpty()) {
        finish(false, QStringLiteral(
                   "CsoundQt detected risset but reported no version."));
        return;
    }

    // Detection must prefer the executable that the Plugins window installed,
    // not an unrelated risset that happens to be on PATH.
    const QString detected = m_application->risset->executablePath();
    const QString managed = Risset::localRissetExecutable();
    if (QFileInfo(detected) != QFileInfo(managed)) {
        finish(false, QStringLiteral(
                   "CsoundQt detected %1 instead of the managed %2.")
               .arg(detected, managed));
        return;
    }

    const QString opcodesXml = m_application->risset->rissetOpcodesXml;
    if (!opcodesXml.isEmpty() && !QFile::exists(opcodesXml)) {
        finish(false, QStringLiteral(
                   "CsoundQt did not find risset's opcodes.xml at %1.")
               .arg(opcodesXml));
        return;
    }

    qInfo().noquote() << "Risset self test: CsoundQt detected risset" << version;
    finish(true);
}

void RissetSelfTest::finish(bool success, const QString &error)
{
    if (m_done)
        return;
    m_done = true;
    if (m_timeout != nullptr)
        m_timeout->stop();

    const QJsonObject report = buildReport(success, error);
    const QByteArray json = QJsonDocument(report).toJson(QJsonDocument::Indented);

    QFile file(m_reportPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(json);
        file.close();
        qInfo().noquote() << "Risset self test report:" << m_reportPath;
    } else {
        qWarning().noquote() << "Risset self test: could not write the report to"
                             << m_reportPath;
    }

    QTextStream out(stdout);
    out << QString::fromUtf8(json) << Qt::endl;

    qInfo().noquote() << (success ? "RISSET SELF TEST PASSED"
                                  : "RISSET SELF TEST FAILED")
                      << (error.isEmpty() ? QString() : error);

    if (m_dialog != nullptr) {
        m_dialog->close();
        m_dialog->deleteLater();
        m_dialog = nullptr;
    }

    emit finished(success);
    deleteLater();
}

QJsonObject RissetSelfTest::buildReport(bool success, const QString &error) const
{
    QJsonObject report;
    report.insert(u"success"_s, success);
    report.insert(u"dataRoot"_s,
                  Risset::userDataRoot().absolutePath());
    report.insert(u"pluginRoot"_s,
                  Risset::pluginRootDir().absolutePath());
    report.insert(u"managedExecutable"_s,
                  Risset::localRissetExecutable());

    if (m_application->risset != nullptr) {
        const Risset *risset = m_application->risset;
        report.insert(u"installed"_s, risset->isInstalled);
        report.insert(u"version"_s, risset->rissetVersion);
        report.insert(u"executable"_s, risset->executablePath());
        report.insert(u"opcodesXml"_s, risset->rissetOpcodesXml);
        const QJsonDocument info =
                QJsonDocument::fromJson(risset->infoText().toUtf8());
        if (info.isObject())
            report.insert(u"info"_s, info.object());
        else
            report.insert(u"infoRaw"_s, risset->infoText());
    } else {
        report.insert(u"installed"_s, false);
    }

    report.insert(u"networkDiagnostics"_s, Risset::networkDiagnostics());
    if (m_dialog != nullptr)
        report.insert(u"pluginManagerDiagnostics"_s,
                      m_dialog->diagnosticsText());

    if (!error.isEmpty())
        report.insert(u"error"_s, error);
    return report;
}

// End-to-end test of the plugin dependency workflow. It starts with risset
// uninstalled, opens a CSD that uses plugin opcodes without declaring them in
// <CsMeta>, follows the banner to install risset and the detected plugins
// through the real windows, and finally runs the CSD. Used by the opt-in
// networked CI job.
class RissetDependencySelfTest : public QObject
{
    Q_OBJECT
public:
    RissetDependencySelfTest(CsoundQt *application, QString csdPath,
                             QString reportPath, QObject *parent = nullptr)
        : QObject(parent), m_application(application),
          m_sourceCsd(std::move(csdPath)), m_reportPath(std::move(reportPath))
    {
        if (m_reportPath.isEmpty()) {
            m_reportPath = QDir(QStandardPaths::writableLocation(
                                    QStandardPaths::TempLocation))
                    .filePath(u"csoundqt-risset-dependency-self-test.json"_s);
        }
    }

    void start();

signals:
    void finished(bool success);

private:
    enum class Stage {
        InitialDetection,
        RissetInstallation,
        RissetDetection,
        PluginInstallation,
        PluginDetection,
        Performance,
        Done
    };

    void checkInitialBanner();
    void startRissetInstallation();
    void checkPluginBanner();
    void openFilteredPluginDialog();
    void pollForPluginTable();
    void checkFilteredPluginDialog();
    void checkInstalledPlugin();
    void startPerformance();
    void onDetectionFinished();
    void onPerformanceStopped();
    void evaluatePerformance();
    void appendMessage(const QString &message);
    void appendErrorLines(const QList<QPair<int, QString>> &lines);
    void finish(bool success, const QString &error = QString());
    bool pluginInstalled(const QString &name) const;
    QString bannerText() const;
    QString installButtonText() const;
    QPushButton *installButton() const;
    PluginsDialog *pluginsDialog() const;
    QJsonObject buildReport(bool success, const QString &error) const;

    CsoundQt *m_application = nullptr;
    QString m_sourceCsd;
    QString m_reportPath;
    QTemporaryDir m_tempDir;
    QPointer<PluginsDialog> m_pluginsDialog;
    DocumentPage *m_page = nullptr;
    CsoundEngine *m_engine = nullptr;
    QTimer *m_timeout = nullptr;
    QTimer *m_pollTimer = nullptr;
    Stage m_stage = Stage::InitialDetection;
    QString m_tempCsd;
    QStringList m_bannerTexts;
    QString m_initialAction;
    QString m_installAction;
    QStringList m_installList;
    QStringList m_messages;
    QStringList m_errorLines;
    bool m_runEvaluated = false;
    bool m_done = false;
    int m_pollTries = 0;
};

void RissetDependencySelfTest::start()
{
    // Defer to the event loop so this runs after CsoundQt is shown and
    // QApplication::exec() has started.
    QTimer::singleShot(0, this, [this]() {
        qInfo().noquote() << "Risset dependency self test: loading"
                          << m_sourceCsd;
        if (!QFileInfo::exists(m_sourceCsd)) {
            finish(false, u"CSD not found: "_s + m_sourceCsd);
            return;
        }
        if (!m_tempDir.isValid()) {
            finish(false, u"Could not create a temporary directory."_s);
            return;
        }
        // Work on a copy: playing a document may save it, and the CI checkout
        // should stay untouched.
        m_tempCsd = m_tempDir.filePath(u"dict_get.csd"_s);
        if (!QFile::copy(m_sourceCsd, m_tempCsd)) {
            finish(false, u"Could not copy the CSD to "_s + m_tempCsd);
            return;
        }

        m_timeout = new QTimer(this);
        m_timeout->setSingleShot(true);
        connect(m_timeout, &QTimer::timeout, this, [this]() {
            finish(false, u"Timed out while installing risset, installing "
                          "plugins or running the CSD."_s);
        });
        m_timeout->start(45 * 60 * 1000);

        connect(m_application, &CsoundQt::rissetDetectionFinished,
                this, &RissetDependencySelfTest::onDetectionFinished);

        if (m_application->loadFile(m_tempCsd, false, true) < 0) {
            finish(false, u"Could not load "_s + m_tempCsd);
            return;
        }
        m_page = m_application->currentDocumentPage();
        if (m_page == nullptr) {
            finish(false, u"The test CSD has no document page."_s);
            return;
        }

        if (m_application->rissetDetectionReady())
            QTimer::singleShot(0, this,
                               &RissetDependencySelfTest::checkInitialBanner);
        else
            m_application->initRisset();
    });
}

void RissetDependencySelfTest::onDetectionFinished()
{
    switch (m_stage) {
    case Stage::InitialDetection:
        checkInitialBanner();
        break;
    case Stage::RissetDetection:
        checkPluginBanner();
        break;
    case Stage::PluginDetection:
        checkInstalledPlugin();
        break;
    default:
        break;
    }
}

QString RissetDependencySelfTest::bannerText() const
{
    auto *label = m_application->findChild<QLabel*>(
                u"pluginDependencyLabel"_s);
    return label != nullptr ? label->text() : QString();
}

QString RissetDependencySelfTest::installButtonText() const
{
    QPushButton *button = installButton();
    return button != nullptr ? button->text() : QString();
}

QPushButton *RissetDependencySelfTest::installButton() const
{
    return m_application->findChild<QPushButton*>(
                u"pluginDependencyInstallButton"_s);
}

PluginsDialog *RissetDependencySelfTest::pluginsDialog() const
{
    return m_application->findChild<PluginsDialog*>();
}

bool RissetDependencySelfTest::pluginInstalled(const QString &name) const
{
    if (m_application->risset == nullptr)
        return false;
    const auto &installed = m_application->risset->pluginInstalled;
    for (auto it = installed.cbegin(); it != installed.cend(); ++it) {
        if (it.key().compare(name, Qt::CaseInsensitive) == 0)
            return it.value();
    }
    return false;
}

void RissetDependencySelfTest::checkInitialBanner()
{
    if (m_stage != Stage::InitialDetection
            || !m_application->rissetDetectionReady()) {
        return;
    }
    if (m_application->rissetIsInstalled()) {
        finish(false, u"risset was already installed before the test: "_s
               + m_application->rissetVersion());
        return;
    }

    auto *banner = m_application->findChild<QFrame*>(
                u"pluginDependencyBanner"_s);
    QPushButton *button = installButton();
    if (banner == nullptr || button == nullptr) {
        finish(false, u"The plugin dependency banner was not created."_s);
        return;
    }
    if (!banner->isVisible()) {
        finish(false, u"The plugin dependency banner is not visible."_s);
        return;
    }
    const QString text = bannerText();
    if (!text.contains(u"klib"_s, Qt::CaseInsensitive)
            || !text.contains(u"line "_s, Qt::CaseInsensitive)) {
        finish(false, u"The banner does not report the detected klib "
                      "opcodes: "_s + text);
        return;
    }
    if (button->text().compare(u"Manage Plugins"_s,
                               Qt::CaseInsensitive) != 0) {
        finish(false, u"Expected the banner to offer Manage Plugins, got: "_s
               + button->text());
        return;
    }
    m_bannerTexts.append(text);
    m_initialAction = button->text();

    // Follow the same path as the user: click the banner button, then check
    // that the Plugins window shows the risset installation page.
    button->click();
    m_pluginsDialog = pluginsDialog();
    if (m_pluginsDialog == nullptr) {
        finish(false, u"The Plugins window did not open."_s);
        return;
    }
    m_pluginsDialog->setSilent(true);

    auto *install = m_pluginsDialog->findChild<QPushButton*>(
                u"installRissetButton"_s);
    if (install == nullptr || !install->isVisible()) {
        finish(false, u"The risset installation prompt is not visible."_s);
        return;
    }

    m_stage = Stage::RissetInstallation;
    startRissetInstallation();
}

void RissetDependencySelfTest::startRissetInstallation()
{
    connect(m_pluginsDialog, &PluginsDialog::installationFinished,
            this, [this](bool success, const QString &error) {
        if (!success) {
            finish(false, u"Installing risset failed: "_s + error);
            return;
        }
        m_stage = Stage::RissetDetection;
        qInfo().noquote() << "Risset dependency self test: risset installed; "
                             "waiting for detection";
    });
    m_pluginsDialog->startInstallation();
}

void RissetDependencySelfTest::checkPluginBanner()
{
    if (m_stage != Stage::RissetDetection
            || !m_application->rissetDetectionReady()) {
        return;
    }
    if (!m_application->rissetIsInstalled()) {
        finish(false, u"CsoundQt did not detect risset after installation."_s);
        return;
    }

    auto *banner = m_application->findChild<QFrame*>(
                u"pluginDependencyBanner"_s);
    QPushButton *button = installButton();
    if (banner == nullptr || button == nullptr || !banner->isVisible()) {
        finish(false, u"The plugin dependency banner did not return after "
                      "installing risset."_s);
        return;
    }
    const QString text = bannerText();
    if (!text.contains(u"klib"_s, Qt::CaseInsensitive)) {
        finish(false, u"The banner does not mention klib after risset was "
                      "installed: "_s + text);
        return;
    }
    if (button->text().compare(u"Install Plugins"_s,
                               Qt::CaseInsensitive) != 0) {
        finish(false, u"Expected the banner to offer Install Plugins, got: "_s
               + button->text());
        return;
    }
    m_bannerTexts.append(text);
    m_installAction = button->text();

    // Open the filtered Plugins window from the banner.
    button->click();
    m_pluginsDialog = pluginsDialog();
    if (m_pluginsDialog == nullptr) {
        finish(false, u"The filtered Plugins window did not open."_s);
        return;
    }
    m_pluginsDialog->setSilent(true);

    m_stage = Stage::PluginInstallation;
    m_pollTries = 0;
    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout,
            this, &RissetDependencySelfTest::pollForPluginTable);
    m_pollTimer->start(200);
    QTimer::singleShot(0, this,
                       &RissetDependencySelfTest::pollForPluginTable);
}

void RissetDependencySelfTest::pollForPluginTable()
{
    if (m_stage != Stage::PluginInstallation)
        return;
    if (m_pluginsDialog == nullptr) {
        finish(false, u"The filtered Plugins window was closed unexpectedly."_s);
        return;
    }
    auto *table = m_pluginsDialog->findChild<QTableWidget*>(
                u"pluginsTable"_s);
    if (table != nullptr && table->isVisible() && table->rowCount() > 0) {
        if (m_pollTimer != nullptr)
            m_pollTimer->stop();
        checkFilteredPluginDialog();
        return;
    }
    if (++m_pollTries > 900) { // about three minutes
        finish(false, u"Timed out waiting for the filtered plugin list."_s);
    }
}

void RissetDependencySelfTest::checkFilteredPluginDialog()
{
    auto *table = m_pluginsDialog->findChild<QTableWidget*>(
                u"pluginsTable"_s);
    int klibRow = -1;
    for (int row = 0; row < table->rowCount(); ++row) {
        const QTableWidgetItem *item = table->item(row, 0);
        if (item != nullptr
                && item->text().compare(u"klib"_s,
                                        Qt::CaseInsensitive) == 0) {
            klibRow = row;
            break;
        }
    }
    if (klibRow < 0) {
        finish(false, u"The filtered Plugins window does not list klib."_s);
        return;
    }

    auto *checkContainer = table->cellWidget(klibRow, 1);
    auto *check = checkContainer != nullptr
            ? checkContainer->findChild<QCheckBox*>() : nullptr;
    if (check == nullptr || !check->isChecked()) {
        finish(false, u"klib is not preselected for installation."_s);
        return;
    }

    auto *buttons = m_pluginsDialog->findChild<QDialogButtonBox*>(
                u"pluginsButtonBox"_s);
    if (buttons == nullptr) {
        finish(false, u"The filtered Plugins window has no button box."_s);
        return;
    }
    if (buttons->button(QDialogButtonBox::Apply) != nullptr) {
        finish(false, u"The dependency Plugins window shows an Apply "
                      "button."_s);
        return;
    }
    auto *ok = buttons->button(QDialogButtonBox::Ok);
    if (ok == nullptr || buttons->button(QDialogButtonBox::Cancel) == nullptr) {
        finish(false, u"The dependency Plugins window does not offer only "
                      "OK and Cancel."_s);
        return;
    }

    m_installList.append(u"klib"_s);
    connect(m_pluginsDialog, &PluginsDialog::pluginApplyFinished,
            this, [this](bool success, const QString &error) {
        if (!success) {
            finish(false, u"Installing klib failed: "_s + error);
            return;
        }
        m_stage = Stage::PluginDetection;
        qInfo().noquote() << "Risset dependency self test: plugins installed; "
                             "waiting for detection";
    });
    ok->click();
}

void RissetDependencySelfTest::checkInstalledPlugin()
{
    if (m_stage != Stage::PluginDetection
            || !m_application->rissetDetectionReady()) {
        return;
    }
    if (!pluginInstalled(u"klib"_s)) {
        finish(false, u"CsoundQt did not detect the installed klib plugin."_s);
        return;
    }
    auto *banner = m_application->findChild<QFrame*>(
                u"pluginDependencyBanner"_s);
    if (banner != nullptr && banner->isVisible()) {
        finish(false, u"The dependency banner is still visible after klib was "
                      "installed: "_s + bannerText());
        return;
    }
    startPerformance();
}

void RissetDependencySelfTest::startPerformance()
{
    m_page = m_application->currentDocumentPage();
    if (m_page == nullptr) {
        finish(false, u"The test document disappeared."_s);
        return;
    }
    m_engine = m_page->getEngine();
    if (m_engine == nullptr) {
        finish(false, u"The test document has no Csound engine."_s);
        return;
    }
    connect(m_page, &DocumentPage::stopSignal,
            this, &RissetDependencySelfTest::onPerformanceStopped);
    connect(m_engine, &CsoundEngine::passMessages,
            this, &RissetDependencySelfTest::appendMessage);
    connect(m_engine, &CsoundEngine::errorLines,
            this, &RissetDependencySelfTest::appendErrorLines);

    m_stage = Stage::Performance;
    qInfo().noquote() << "Risset dependency self test: running the CSD with "
                         "the installed klib plugin";
    m_application->play(false);
}

void RissetDependencySelfTest::onPerformanceStopped()
{
    if (m_stage != Stage::Performance)
        return;
    // Let play() return before compiling again for the final check.
    QTimer::singleShot(0, this,
                       &RissetDependencySelfTest::evaluatePerformance);
}

void RissetDependencySelfTest::appendMessage(const QString &message)
{
    m_messages.append(message);
    if (m_messages.size() > 200)
        m_messages.removeFirst();
}

void RissetDependencySelfTest::appendErrorLines(
        const QList<QPair<int, QString>> &lines)
{
    for (const auto &line : lines) {
        const QString text = line.second.trimmed();
        if (!text.isEmpty())
            m_errorLines.append(text);
    }
}

void RissetDependencySelfTest::evaluatePerformance()
{
    if (m_done || m_runEvaluated || m_engine == nullptr)
        return;
    m_runEvaluated = true;

    // The run itself is the check. A compilation failure reports error lines
    // and the message buffer contains the Csound diagnostics; do not compile
    // a second time here because CsoundQt may already have removed its session
    // copy of the CSD.
    QStringList problems = m_errorLines;
    for (const QString &message : std::as_const(m_messages)) {
        if (message.contains(u"error"_s, Qt::CaseInsensitive)
                || message.contains(u"unknown opcode"_s, Qt::CaseInsensitive)
                || message.contains(u"not found"_s, Qt::CaseInsensitive)) {
            problems.append(message.trimmed());
        }
    }
    if (!problems.isEmpty()) {
        finish(false, u"The CSD did not run cleanly:\n"_s
               + problems.join(u"\n"_s));
        return;
    }
    finish(true);
}

void RissetDependencySelfTest::finish(bool success, const QString &error)
{
    if (m_done)
        return;
    m_done = true;
    m_stage = Stage::Done;
    if (m_timeout != nullptr)
        m_timeout->stop();
    if (m_pollTimer != nullptr)
        m_pollTimer->stop();

    const QJsonObject report = buildReport(success, error);
    const QByteArray json = QJsonDocument(report).toJson(QJsonDocument::Indented);

    QFile file(m_reportPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(json);
        file.close();
        qInfo().noquote() << "Risset dependency self test report:"
                          << m_reportPath;
    } else {
        qWarning().noquote() << "Risset dependency self test: could not write "
                                "the report to" << m_reportPath;
    }

    QTextStream out(stdout);
    out << QString::fromUtf8(json) << Qt::endl;

    qInfo().noquote() << (success ? "RISSET DEPENDENCY SELF TEST PASSED"
                                  : "RISSET DEPENDENCY SELF TEST FAILED")
                      << (error.isEmpty() ? QString() : error);

    if (m_pluginsDialog != nullptr) {
        m_pluginsDialog->close();
        m_pluginsDialog->deleteLater();
        m_pluginsDialog = nullptr;
    }

    emit finished(success);
    deleteLater();
}

QJsonObject RissetDependencySelfTest::buildReport(
        bool success, const QString &error) const
{
    QJsonObject report;
    report.insert(u"success"_s, success);
    report.insert(u"csd"_s, m_sourceCsd);
    report.insert(u"temporaryCsd"_s, m_tempCsd);
    report.insert(u"dataRoot"_s, Risset::userDataRoot().absolutePath());
    report.insert(u"pluginRoot"_s, Risset::pluginRootDir().absolutePath());
    report.insert(u"rissetInstalled"_s, m_application->rissetIsInstalled());
    report.insert(u"rissetVersion"_s, m_application->rissetVersion());
    report.insert(u"klibInstalled"_s, pluginInstalled(u"klib"_s));

    QJsonArray bannerTexts;
    for (const QString &text : m_bannerTexts)
        bannerTexts.append(text);
    report.insert(u"banners"_s, bannerTexts);
    report.insert(u"initialAction"_s, m_initialAction);
    report.insert(u"installAction"_s, m_installAction);
    report.insert(u"installList"_s, QJsonArray::fromStringList(m_installList));

    QJsonArray messages;
    for (const QString &message : m_messages)
        messages.append(message);
    report.insert(u"messages"_s, messages);
    report.insert(u"errorLines"_s, QJsonArray::fromStringList(m_errorLines));

    report.insert(u"networkDiagnostics"_s, Risset::networkDiagnostics());
    if (m_pluginsDialog != nullptr)
        report.insert(u"pluginManagerDiagnostics"_s,
                      m_pluginsDialog->diagnosticsText());

    if (!error.isEmpty())
        report.insert(u"error"_s, error);
    return report;
}

// Parse a comma-separated list of modifier names used by the debug UI script's
// "key" step, e.g. "control|alt" or "Control+Alt".
static Qt::KeyboardModifiers qtModifierFromString(const QString &text)
{
    Qt::KeyboardModifiers modifiers;
    const QStringList names = text.split(QRegularExpression(u"[|+,]"_s),
                                         Qt::SkipEmptyParts);
    for (const QString &name : names) {
        const QString lowered = name.trimmed().toLower();
        if (lowered == u"control"_s || lowered == u"ctrl"_s)
            modifiers |= Qt::ControlModifier;
        else if (lowered == u"alt"_s || lowered == u"option"_s)
            modifiers |= Qt::AltModifier;
        else if (lowered == u"shift"_s)
            modifiers |= Qt::ShiftModifier;
        else if (lowered == u"meta"_s || lowered == u"command"_s)
            modifiers |= Qt::MetaModifier;
    }
    return modifiers;
}

// Small JSON-driven UI harness for development screenshots. Steps are executed
// one after another; steps that open a modal dialog schedule the next step in
// the dialog's nested event loop, so screenshots can be taken while it is open.
class UiScriptRunner : public QObject
{
public:
    UiScriptRunner(CsoundQt *application, QString scriptPath,
                   QString outputDir, QObject *parent = nullptr)
        : QObject(parent), m_application(application),
          m_outputDir(std::move(outputDir))
    {
        QFile file(scriptPath);
        if (!file.open(QIODevice::ReadOnly)) {
            qWarning().noquote() << "UI script: cannot read" << scriptPath;
            return;
        }
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isArray())
            m_steps = document.array();
        else if (document.isObject())
            m_steps = document.object().value(u"steps"_s).toArray();
        if (m_outputDir.isEmpty())
            m_outputDir = QFileInfo(scriptPath).absolutePath();
    }

    void start()
    {
        // Let the application and any widget-only window settle first.
        QTimer::singleShot(300, this, &UiScriptRunner::runNext);
    }

private:
    DocumentPage *targetPage() const
    {
        if (WidgetWindow *window = m_application->activeWidgetWindow())
            return window->page();
        // The active window may not report focus in a scripted/headless run;
        // fall back to the first detached widget document (skipping internal
        // test resources).
        for (WidgetWindow *window : m_application->widgetWindows()) {
            if (window->page() != nullptr
                    && !window->fileName().startsWith(':'_L1)) {
                return window->page();
            }
        }
        return m_application->currentDocumentPage();
    }

    QuteWidget *findWidget(const QString &id) const
    {
        if (id.isEmpty())
            return nullptr;
        DocumentPage *page = targetPage();
        if (page == nullptr)
            return nullptr;
        WidgetLayout *layout = page->getWidgetLayout();
        if (layout != nullptr) {
            for (QuteWidget *widget : layout->getWidgets()) {
                if (widget->getUuid() == id || widget->getChannelName() == id
                        || widget->getWidgetName() == id) {
                    return widget;
                }
            }
        }
        // Fallback across every detached widget document.
        for (WidgetWindow *window : m_application->widgetWindows()) {
            DocumentPage *windowPage = window->page();
            WidgetLayout *windowLayout = windowPage != nullptr
                    ? windowPage->getWidgetLayout() : nullptr;
            if (windowLayout == nullptr)
                continue;
            for (QuteWidget *widget : windowLayout->getWidgets()) {
                if (widget->getUuid() == id || widget->getChannelName() == id
                        || widget->getWidgetName() == id) {
                    return widget;
                }
            }
        }
        return nullptr;
    }

    // Find a QObject by objectName under the step's target (modal dialog by
    // default). Used by the generic setTab/setProperty steps below.
    QObject *findNamedObject(const QJsonObject &step) const
    {
        QWidget *root = (step.contains(u"target"_s)
                         && step.value(u"target"_s).toString() != u"object"_s)
                ? resolveTarget(step) : QApplication::activeModalWidget();
        if (root == nullptr)
            root = m_application;
        const QString name = step.value(u"objectName"_s).toString();
        if (name.isEmpty() || root->objectName() == name)
            return root;
        if (QObject *found = root->findChild<QObject *>(name))
            return found;
        // Top-level windows (e.g. the non-modal Render History dialog) are
        // not children of the application object.
        for (QWidget *window : QApplication::topLevelWidgets()) {
            if (window->objectName() == name)
                return window;
            if (QObject *found = window->findChild<QObject *>(name))
                return found;
        }
        return nullptr;
    }

    QWidget *resolveTarget(const QJsonObject &step) const
    {
        const QString target = step.value(u"target"_s).toString(u"activeDialog"_s);
        if (target == u"activeDialog"_s)
            return QApplication::activeModalWidget();
        if (target == u"activePopup"_s)
            return QApplication::activePopupWidget();
        if (target == u"window"_s)
            return QApplication::activeWindow();
        if (target == u"object"_s)
            return qobject_cast<QWidget *>(findNamedObject(step));
        if (target == u"panel"_s) {
            DocumentPage *page = targetPage();
            if (page != nullptr && page->getWidgetLayout() != nullptr)
                return page->getWidgetLayout();
            for (WidgetWindow *window : m_application->widgetWindows()) {
                DocumentPage *windowPage = window->page();
                WidgetLayout *layout = windowPage != nullptr
                        ? windowPage->getWidgetLayout() : nullptr;
                if (layout != nullptr && !layout->getWidgets().isEmpty())
                    return layout;
            }
            return nullptr;
        }
        if (target == u"viewport"_s) {
            // The scroll-area viewport shows what the user really sees while a
            // zoom preview is active; grabbing the layout alone does not.
            DocumentPage *page = targetPage();
            WidgetLayout *layout = page != nullptr
                    ? page->getWidgetLayout() : nullptr;
            if (layout == nullptr) {
                for (WidgetWindow *window : m_application->widgetWindows()) {
                    DocumentPage *windowPage = window->page();
                    layout = windowPage != nullptr
                            ? windowPage->getWidgetLayout() : nullptr;
                    if (layout != nullptr)
                        break;
                }
            }
            return layout != nullptr ? layout->parentWidget() : nullptr;
        }
        if (target == u"widget"_s)
            return findWidget(step.value(u"widget"_s).toString());
        return QApplication::activeModalWidget();
    }

    void savePixmap(const QPixmap &pixmap, const QString &file)
    {
        QString name = file;
        if (name.isEmpty())
            name = u"screenshot.png"_s;
        QDir().mkpath(m_outputDir);
        const QString path = QDir(m_outputDir).filePath(name);
        if (pixmap.isNull() || !pixmap.save(path, "PNG")) {
            qWarning().noquote() << "UI script: could not write" << path;
            return;
        }
        qInfo().noquote() << "UI script: screenshot" << path;
    }

    void screenshotStep(const QJsonObject &step, int attempts = 30)
    {
        const QString target = step.value(u"target"_s).toString(u"activeDialog"_s);
        const QString file = step.value(u"file"_s).toString();
        if (target == u"screen"_s) {
            QScreen *screen = QGuiApplication::primaryScreen();
            if (screen != nullptr)
                savePixmap(screen->grabWindow(0), file);
        } else {
            QWidget *widget = resolveTarget(step);
            if (widget == nullptr && attempts > 0) {
                QTimer::singleShot(100, this, [this, step, attempts]() {
                    screenshotStep(step, attempts - 1);
                });
                return;
            }
            if (widget == nullptr) {
                qWarning().noquote() << "UI script: screenshot target not found:"
                                     << target;
            } else {
                QCoreApplication::processEvents();
                savePixmap(widget->grab(), file);
            }
        }
        if (step.value(u"close"_s).toBool()) {
            if (QWidget *dialog = QApplication::activeModalWidget())
                dialog->close();
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        runNext();
    }

    void clickStep(const QJsonObject &step)
    {
        // An explicit target lets scripts click buttons inside the widget panel
        // (a separate top-level widget in widget-only mode), not just the main
        // window or a modal dialog.
        QWidget *root = step.contains(u"target"_s)
                ? resolveTarget(step) : QApplication::activeModalWidget();
        if (root == nullptr)
            root = m_application;
        QWidget *target = nullptr;
        const QString objectName = step.value(u"objectName"_s).toString();
        if (!objectName.isEmpty())
            target = root->findChild<QWidget *>(objectName);
        if (target == nullptr && step.contains(u"widget"_s))
            target = qobject_cast<QWidget *>(root); // the widget itself, not a child
        if (target == nullptr) {
            const QString text = step.value(u"text"_s).toString();
            if (!text.isEmpty()) {
                for (QAbstractButton *button : root->findChildren<QAbstractButton *>()) {
                    if (button->text() == text) {
                        target = button;
                        break;
                    }
                }
            }
        }
        if (auto *button = qobject_cast<QAbstractButton *>(target))
            button->click();
        else if (auto *widget = qobject_cast<QuteWidget *>(target))
            widget->setWidgetFocus(); // give the control, not the container, key focus
        else if (target != nullptr)
            target->setFocus();
        else
            qWarning().noquote() << "UI script: click target not found:"
                                 << objectName << step.value(u"text"_s).toString();
    }

    void runNext()
    {
        if (m_finished)
            return;
        if (m_index >= m_steps.size()) {
            finish(0);
            return;
        }
        const QJsonObject step = m_steps.at(m_index++).toObject();
        const QString action = step.value(u"action"_s).toString();

        if (action == u"wait"_s) {
            QTimer::singleShot(qMax(0, step.value(u"ms"_s).toInt(200)),
                               this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"screenshot"_s) {
            screenshotStep(step);
            return;
        }
        if (action == u"openWidgetProperties"_s) {
            QuteWidget *widget = findWidget(step.value(u"widget"_s).toString());
            if (widget == nullptr) {
                qWarning() << "UI script: widget not found:"
                           << step.value(u"widget"_s).toString();
                runNext();
                return;
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            widget->openProperties(); // blocks until the dialog is closed
            return;
        }
        if (action == u"openDialog"_s) {
            const QString name = step.value(u"name"_s).toString();
            QString method;
            if (name == u"settings"_s || name == u"configuration"_s)
                method = u"configure"_s;
            else if (name == u"about"_s)
                method = u"about"_s;
            else if (name == u"plugins"_s)
                method = u"showPlugins"_s;
            else if (name == u"info"_s)
                method = u"info"_s;
            else if (name == u"render"_s)
                method = u"render"_s;
            else if (name == u"renderHistory"_s)
                method = u"showRenderHistory"_s;
            if (method.isEmpty()) {
                qWarning() << "UI script: unknown dialog:" << name;
                runNext();
                return;
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            QMetaObject::invokeMethod(m_application, method.toLatin1().constData(),
                                      Qt::DirectConnection);
            return;
        }
        if (action == u"closeActiveDialog"_s) {
            if (QWidget *dialog = QApplication::activeModalWidget())
                dialog->close();
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"click"_s) {
            clickStep(step);
            runNext();
            return;
        }
        if (action == u"setTab"_s) {
            QObject *object = findNamedObject(step);
            // With no explicit objectName, look for the dialog's tab widget.
            if (step.value(u"objectName"_s).toString().isEmpty()) {
                QWidget *root = qobject_cast<QWidget *>(object);
                if (root != nullptr) {
                    if (auto *tabs = qobject_cast<QTabWidget *>(root)) {
                        // already a tab widget
                    } else if (QTabWidget *child = root->findChild<QTabWidget *>()) {
                        object = child;
                    }
                }
            }
            if (auto *tabs = qobject_cast<QTabWidget *>(object)) {
                const QString text = step.value(u"text"_s).toString();
                int index = step.value(u"index"_s).toInt(-1);
                if (!text.isEmpty()) {
                    index = -1;
                    for (int i = 0; i < tabs->count(); ++i) {
                        if (tabs->tabText(i).compare(text, Qt::CaseInsensitive) == 0) {
                            index = i;
                            break;
                        }
                    }
                }
                if (index >= 0 && index < tabs->count())
                    tabs->setCurrentIndex(index);
                else
                    qWarning() << "UI script: tab not found:" << text << index;
            } else {
                qWarning() << "UI script: setTab target is not a QTabWidget:"
                           << step.value(u"objectName"_s).toString();
            }
            runNext();
            return;
        }
        if (action == u"setProperty"_s) {
            QObject *object = findNamedObject(step);
            const QString name = step.value(u"property"_s).toString();
            if (object != nullptr && !name.isEmpty()) {
                const QJsonValue value = step.value(u"value"_s);
                if (value.isBool())
                    object->setProperty(name.toLatin1().constData(), value.toBool());
                else if (value.isDouble())
                    object->setProperty(name.toLatin1().constData(), value.toDouble());
                else if (value.isString())
                    object->setProperty(name.toLatin1().constData(), value.toString());
                else if (value.isNull())
                    object->setProperty(name.toLatin1().constData(), QVariant());
                else
                    qWarning() << "UI script: unsupported setProperty value";
            } else {
                qWarning() << "UI script: setProperty object/property not found:"
                           << step.value(u"objectName"_s).toString() << name;
            }
            runNext();
            return;
        }
        if (action == u"openFile"_s) {
            // Open a document into the normal editor, so debug scripts can
            // exercise editor-based flows (the CSD argument to --debug-ui-script
            // opens a widget-only window instead).
            const QString path = step.value(u"file"_s).toString();
            m_application->loadFile(path, false, true, -1, false, false);
            runNext();
            return;
        }
        if (action == u"triggerAction"_s) {
            // Trigger a QAction by its text (or objectName) without having to
            // navigate menus, e.g. "Show Widget Name Overlay".
            const QString text = step.value(u"text"_s).toString();
            const QString name = step.value(u"objectName"_s).toString();
            QObject *root = step.contains(u"target"_s)
                    ? resolveTarget(step) : m_application;
            QAction *found = nullptr;
            if (root != nullptr) {
                const QList<QAction *> actions = root->findChildren<QAction *>();
                for (QAction *candidate : actions) {
                    if ((!text.isEmpty() && candidate->text() == text)
                            || (!name.isEmpty() && candidate->objectName() == name)) {
                        found = candidate;
                        break;
                    }
                }
            }
            if (found != nullptr) {
                // Debug scripts may need actions that are disabled because the
                // corresponding panel does not have focus.
                const bool wasEnabled = found->isEnabled();
                if (!wasEnabled)
                    found->setEnabled(true);
                found->trigger();
                if (!wasEnabled)
                    found->setEnabled(false);
            } else {
                qWarning() << "UI script: action not found:" << text << name;
            }
            runNext();
            return;
        }
        if (action == u"wheel"_s) {
            // Send a real wheel event to a target so scripts can exercise the
            // Ctrl+wheel zoom path with realistic angle/pixel deltas.
            auto *target = step.contains(u"target"_s)
                    ? resolveTarget(step) : QApplication::activeWindow();
            if (target != nullptr) {
                const int angle = step.value(u"angleDelta"_s).toInt(120);
                const int pixel = step.value(u"pixelDelta"_s).toInt(0);
                const auto modifiers = qtModifierFromString(
                            step.value(u"modifiers"_s).toString(u"control"_s));
                const QPointF pos = target->rect().center();
                const QString phaseName = step.value(u"phase"_s).toString();
                const Qt::ScrollPhase phase = phaseName == u"begin"_s
                        ? Qt::ScrollBegin
                        : phaseName == u"update"_s ? Qt::ScrollUpdate
                        : phaseName == u"end"_s ? Qt::ScrollEnd
                        : Qt::NoScrollPhase;
                QWheelEvent event(pos, target->mapToGlobal(pos.toPoint()),
                                  QPoint(0, pixel), QPoint(0, angle),
                                  Qt::NoButton, modifiers, phase, false);
                QCoreApplication::sendEvent(target, &event);
                qInfo().noquote() << "UI script: wheel" << angle << pixel
                                  << phaseName;
            } else {
                qWarning() << "UI script: wheel target not found";
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"key"_s) {
            // Development helper: send a key press/release to the application
            // so tests can exercise key-driven UI states (e.g. Ctrl+Alt).
            const int key = step.value(u"key"_s).toInt(Qt::Key_unknown);
            if (key != Qt::Key_unknown) {
                const auto modifiers = qtModifierFromString(
                            step.value(u"modifiers"_s).toString());
                QObject *target = nullptr;
                // "viaWindow" delivers through the window, so Qt's shortcut
                // map is exercised (a QAction shortcut is not matched for a
                // key event posted directly to a widget).
                if (step.value(u"viaWindow"_s).toBool())
                    target = QGuiApplication::focusWindow();
                if (target == nullptr && step.contains(u"target"_s))
                    target = resolveTarget(step);
                if (target == nullptr)
                    target = QApplication::focusWidget();
                if (target == nullptr)
                    target = QApplication::activeWindow();
                if (target != nullptr) {
                    auto *event = new QKeyEvent(
                                step.value(u"release"_s).toBool()
                                        ? QEvent::KeyRelease : QEvent::KeyPress,
                                key, modifiers);
                    QCoreApplication::postEvent(target, event);
                }
            }
            QTimer::singleShot(20, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"saveWindow"_s) {
            for (WidgetWindow *window : m_application->widgetWindows()) {
                const QList<QAction *> actions = window->findChildren<QAction *>();
                for (QAction *action : actions) {
                    if (action->text() == u"Save"_s) {
                        action->trigger();
                        qInfo().noquote() << "UI script: triggered Save";
                        break;
                    }
                }
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"logWindow"_s) {
            for (WidgetWindow *window : m_application->widgetWindows()) {
                qInfo().noquote() << "UI script: widgetwindow"
                                  << window->width() << window->height();
            }
            for (QWidget *window : QApplication::topLevelWidgets()) {
                if (auto *layout = qobject_cast<WidgetLayout *>(window))
                    qInfo().noquote() << "UI script: detached-layout"
                                      << layout->width() << layout->height()
                                      << layout->isVisible();
                if (auto *area = qobject_cast<QScrollArea *>(window))
                    qInfo().noquote() << "UI script: scroll-window"
                                      << area->width() << area->height()
                                      << area->isVisible();
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"attach"_s) {
            m_application->attachWidgetsForPage(targetPage());
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"closeDetached"_s) {
            for (QWidget *window : QApplication::topLevelWidgets()) {
                if (qobject_cast<QScrollArea *>(window) != nullptr) {
                    window->close();
                    qInfo().noquote() << "UI script: closed detached window";
                }
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"logDock"_s) {
            int wrappers = 0;
            for (QWidget *window : QApplication::topLevelWidgets()) {
                if (qobject_cast<QScrollArea *>(window) != nullptr)
                    ++wrappers;
            }
            DocumentPage *page = targetPage();
            WidgetLayout *layout = page != nullptr
                    ? page->getWidgetLayout() : nullptr;
            auto *panel = m_application->findChild<QDockWidget *>("widgetPanel");
            if (panel == nullptr) {
                const QList<QDockWidget *> docks =
                        m_application->findChildren<QDockWidget *>();
                for (QDockWidget *dock : docks) {
                    if (dock->windowTitle().contains(u"Widget"_s)) {
                        panel = dock;
                        break;
                    }
                }
            }
            qInfo().noquote() << "UI script: scroll windows" << wrappers
                              << "layout-window"
                              << (layout != nullptr
                                  && (layout->windowFlags() & Qt::Window))
                              << "dock-visible"
                              << (panel != nullptr && panel->isVisible())
                              << "dock-layout"
                              << (panel != nullptr
                                  && panel->findChild<WidgetLayout *>() != nullptr);
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"logLayout"_s) {
            DocumentPage *page = targetPage();
            WidgetLayout *layout = page != nullptr
                    ? page->getWidgetLayout() : nullptr;
            if (layout != nullptr)
                qInfo().noquote() << "UI script: layout"
                                  << layout->width() << layout->height()
                                  << layout->isVisible()
                                  << (layout->parentWidget() != nullptr)
                                  << "modified" << layout->isModified()
                                  << "pageModified"
                                  << (page != nullptr && page->isModified());
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"selectWidget"_s) {
            QuteWidget *widget = findWidget(step.value(u"widget"_s).toString());
            DocumentPage *page = targetPage();
            WidgetLayout *layout = page != nullptr
                    ? page->getWidgetLayout() : nullptr;
            if (widget != nullptr && layout != nullptr) {
                layout->selectWidget(widget);
            } else {
                qWarning() << "UI script: selectWidget target not found";
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"logSelection"_s) {
            DocumentPage *page = targetPage();
            WidgetLayout *layout = page != nullptr
                    ? page->getWidgetLayout() : nullptr;
            QStringList selected;
            if (layout != nullptr) {
                for (QuteWidget *widget : layout->getSelectedWidgets())
                    selected << widget->getChannelName();
            }
            qInfo().noquote() << "UI script: selection"
                              << (selected.isEmpty() ? u"<none>"_s
                                                     : selected.join(u","_s));
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"logWidget"_s) {
            QuteWidget *widget = findWidget(step.value(u"widget"_s).toString());
            if (widget != nullptr) {
                const QRect body = widget->bodyGeometry();
                qInfo().noquote() << "UI script: widget"
                                  << widget->getChannelName()
                                  << "live" << widget->geometry()
                                  << "body" << body
                                  << "margins" << widget->bodyMargins(body.size());
            } else {
                qWarning() << "UI script: logWidget widget not found";
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"detach"_s) {
            m_application->detachWidgetsForPage(targetPage());
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"popup"_s || action == u"logPopup"_s) {
            if (action == u"popup"_s) {
                auto *menu = new QMenu(QApplication::activeWindow());
                menu->addAction(u"One"_s);
                menu->addAction(u"Two"_s);
                menu->popup(QCursor::pos());
            }
            qInfo().noquote() << "UI script: popup active"
                              << (QApplication::activePopupWidget() != nullptr);
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"type"_s || action == u"readText"_s) {
            QuteWidget *widget = findWidget(step.value(u"widget"_s).toString());
            auto *edit = widget != nullptr
                    ? widget->findChild<QLineEdit *>() : nullptr;
            if (edit != nullptr) {
                if (action == u"type"_s) {
                    edit->setFocus();
                    edit->setText(step.value(u"text"_s).toString());
                }
                qInfo().noquote() << "UI script: lineedit" << edit->text();
            } else {
                qWarning() << "UI script: lineedit target not found";
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"scroll"_s) {
            // Inspect or set the inner scroll area of a widget (e.g. the
            // Text Browser) so zoom scripts can check scroll preservation.
            QuteWidget *widget = findWidget(step.value(u"widget"_s).toString());
            auto *area = widget != nullptr
                    ? widget->findChild<QAbstractScrollArea *>() : nullptr;
            if (area != nullptr) {
                if (step.contains(u"vertical"_s))
                    area->verticalScrollBar()->setValue(
                                step.value(u"vertical"_s).toInt());
                if (step.contains(u"horizontal"_s))
                    area->horizontalScrollBar()->setValue(
                                step.value(u"horizontal"_s).toInt());
                qInfo().noquote() << "UI script: scroll"
                                  << area->verticalScrollBar()->value()
                                  << area->horizontalScrollBar()->value();
            } else {
                qWarning() << "UI script: scroll target not found";
            }
            QTimer::singleShot(0, this, &UiScriptRunner::runNext);
            return;
        }
        if (action == u"setChannel"_s) {
            if (DocumentPage *page = targetPage()) {
                page->setChannelValue(step.value(u"channel"_s).toString(),
                                      step.value(u"value"_s).toDouble());
            }
            runNext();
            return;
        }
        if (action == u"setWidgetProperty"_s) {
            // Exercise the same API Csound uses for outvalue "channel/property".
            if (DocumentPage *page = targetPage()) {
                page->setWidgetProperty(step.value(u"widget"_s).toString(),
                                        step.value(u"property"_s).toString(),
                                        step.value(u"value"_s).toVariant());
            }
            runNext();
            return;
        }
        if (action == u"setStringChannel"_s) {
            // Mirror outvalue "<channel>", "<string>" for reserved action
            // channels such as _Locate.
            if (DocumentPage *page = targetPage()) {
                if (WidgetLayout *layout = page->getWidgetLayout()) {
                    layout->newValue(QPair<QString, QString>(
                                step.value(u"channel"_s).toString(),
                                step.value(u"value"_s).toString()));
                }
            }
            runNext();
            return;
        }
        if (action == u"sendEvent"_s) {
            m_application->sendEvent(step.value(u"event"_s).toString(),
                                     step.value(u"delay"_s).toDouble());
            runNext();
            return;
        }
        if (action == u"play"_s) {
            if (m_application->activeWidgetWindow() != nullptr)
                m_application->playWidgetWindows();
            else
                m_application->play();
            runNext();
            return;
        }
        if (action == u"quit"_s) {
            finish(0);
            return;
        }

        qWarning() << "UI script: unknown action:" << action;
        runNext();
    }

    void finish(int code)
    {
        if (m_finished)
            return;
        m_finished = true;
        qInfo().noquote() << "UI script finished with" << code;
        QCoreApplication::exit(code);
    }

    CsoundQt *m_application = nullptr;
    QString m_outputDir;
    QJsonArray m_steps;
    int m_index = 0;
    bool m_finished = false;
};

} // namespace

int main(int argc, char *argv[])
{
    StartupTiming::start();
    int result = 0;

#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
    installCrashBacktraceHandler();
#endif

    // Set a global template for ALL qDebug messages. qcs.pro defines
    // QT_MESSAGELOGCONTEXT, so file/line/function are present in release
    // builds too; otherwise Qt compiles the context out and the prefix shows
    // "unknown:0 unknown".
	qSetMessagePattern("[%{if-debug}D%{endif}%{if-info}I%{endif}%{if-warning}W%{endif}%{if-critical}C%{endif}%{if-fatal}F%{endif}][%{file}:%{line} %{function}] %{message}");

    // Route CsoundQt's own debug output through our handler so it can also be
    // written to a log file (Settings > Environment > "Log debug info").
    DebugLog::install();

    // in Qt6 not needed, High-DPI always enabled
    //QApplication::setAttribute(Qt::AA_EnableHighDpiScaling); // TO test if this solved hight DPI problems
    //QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QStringList fileNames;
    QApplication qapp(argc, argv);
    QGuiApplication::setDesktopFileName(u"io.github.CsoundQt.CsoundQt"_s);
    StartupTiming::mark("main: QApplication constructed");

#if defined(Q_OS_LINUX)
    // Qt Quick's GPU backend can throttle raster QWidget painting (notably on
    // Wayland) and can deadlock the application on some Qt/driver combinations
    // when a QQuickWidget is shown. The QML panels here are simple, so use the
    // software scene graph on Wayland, and with Qt 6.9 where the GPU path
    // freeze has been observed, unless the user explicitly selected a backend.
    const bool wayland =
            QGuiApplication::platformName().startsWith(u"wayland"_s);
    if ((wayland || QT_VERSION < QT_VERSION_CHECK(6, 10, 0))
            && !qEnvironmentVariableIsSet("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", "software");
    }
#endif

    // Start logging as early as possible (before the main window is built) so
    // that startup problems are captured too. The setting is re-applied in
    // CsoundQt::applySettings() when it is changed at runtime.
    {
        QSettings settings("csoundqt", "csoundqt");
        DebugLog::setEnabled(settings.value("Environment/logDebug", false).toBool());
    }

    // Make the bundled widget fonts available (used only by the widget panel).
    BundledFonts::registerFonts();

#ifdef Q_OS_OSX
       if (csoundGetVersion()<6090) { // this build does not work with older Csound on OSX
           qDebug()<<"Csound version too old: "<< VERSION;
           QMessageBox::warning(NULL, QObject::tr("Csound version mismatch"), QObject::tr("This version of CsoundQt requires Csound 6.09 or newer. Please download it from <br>") +"<a href=http://csound.github.io/download>http://csound.github.io/download</a>" );
           return(0);
       }
#endif

#ifdef Q_OS_WIN
    // To force qml elemtns follow colour theme
    QQuickStyle::setStyle(u"Fusion"_s);
    qDebug() << "QQC2 style requested:" << QQuickStyle::name();
#endif

#if defined(Q_OS_LINUX) && !defined(FLATPAK_BUILD)
    // Make the distribution's widget styles (Breeze, Adwaita, ...) available.
    if (!qEnvironmentVariableIsSet("APPIMAGE") && !qEnvironmentVariableIsSet("APPDIR"))
        addSystemStylePluginPaths();
#endif

    // Qt widget style. The default is Fusion on Linux (so CsoundQt looks the
    // same everywhere) and Qt's native style on macOS and Windows; the user can
    // pick another available style in Settings > General > Theme. The style is
    // wrapped in DialogButtonStyle (see widgetstyle.h) so dialog buttons stay
    // text-only; this also applies to the message boxes shown below and to
    // every dialog in the application.
    QString widgetStyle;
    {
        QSettings styleSettings("csoundqt", "csoundqt");
        widgetStyle = styleSettings.value("GUI/widgetStyle",
                                          defaultWidgetStyleName()).toString();
        DialogButtonStyle::setToolTipWakeUpDelay(
                    styleSettings.value("GUI/tooltipWakeUpDelay", 500).toInt());
    }
    const QString resolvedStyle = resolveWidgetStyleName(widgetStyle);
    if (QStyle *widgetStyleBase = createWidgetStyle(resolvedStyle)) {
        installWidgetStyle(widgetStyleBase, resolvedStyle);
    } else {
        // No explicit style (macOS/Windows default): keep Qt's style, just
        // strip themed dialog button icons.
        installWidgetStyle(qApp->style(), resolvedStyle);
    }
    // Keep the Fusion-only flat scrollbars in sync for every scroll bar in
    // the application, including those created later in dialogs and panels.
    installFlatScrollBarFilter();
    StartupTiming::mark("main: style and fonts ready");

    bool autoplay = false;
    bool autorender = false;
    bool noRecentFiles = false;
    bool forceNew = false;
    bool readOnly = false;
    bool widgetOnly = false;
    bool kiosk = false;
    bool rissetSelfTest = false;
    bool rissetDependencySelfTest = false;
    bool debugRenderWidgets = false;
    bool debugUiScript = false;
    QString rissetDependencyCsd;
    QString rissetSelfTestReport;
    QString debugRenderCsd;
    QString debugUiScriptPath;
    QString debugUiOutputDir;
    QStringList args = qapp.arguments();
    args.removeAt(0); // Remove program name
    QSet<int> consumedArgs;
    for(int i=0; i < args.size(); i++) {
        auto arg = args[i];
        if(arg == "--help") {
            QTextStream out(stdout);
            out << "\n\n";
            out << "Options:" << Qt::endl;
            out << "   --play        Autoplay the last file passed via command line" << Qt::endl;
            out << "   --render      Render the last file passed via command line" << Qt::endl;
            out << "   --norecent    Do not reopen files from the last session" << Qt::endl;
            out << "   --readonly    Open command-line files in read-only mode" << Qt::endl;
            out << "   --widgetonly  Open command-line files in Widget-Only mode (no editor)" << Qt::endl;
            out << "   --kiosk       Run one .csd as a widget-only application window (implies\n"
                   "                 --widgetonly and --norecent; cannot open other files)" << Qt::endl;
            out << "   --force-new   Start a new instance even if one is already running" << Qt::endl;
            out << "   --debug-render-widgets-as-png FILE  Render FILE's widget panel to\n"
                   "                 FILE-without-extension.png and exit (implies --force-new)" << Qt::endl;
            out << "   --debug-ui-script FILE  Run the JSON UI script FILE and exit\n"
                   "                 (implies --force-new; optional CSD argument)" << Qt::endl;
            out << "   --debug-ui-output DIR  Directory for script screenshots" << Qt::endl;
            out << "   --self-test-risset-install  Install risset through the Plugins window and verify detection (network test)" << Qt::endl;
            out << "   --self-test-risset-dependencies FILE  Install risset and detected plugins through CsoundQt, then run FILE (network test)" << Qt::endl;
            out << "   --self-test-risset-report FILE  Write the self-test JSON report to FILE" << Qt::endl;
            out << "   --help        This message" << Qt::endl;
            out << Qt::endl;
            exit(0);
        }
        if(arg == "--play") {
            autoplay = true;
        }
        if(arg == "--render") {
            autorender = true;
        }
        if(arg == "--norecent" || arg == "--no-recent-files") {
            // --norecent is the documented flag; the longer spelling is a
            // hidden compatibility alias.
            noRecentFiles = true;
        }
        if(arg == "--force-new") {
            forceNew = true;
        }
        if(arg == "--readonly") {
            readOnly = true;
        }
        if(arg == "--widgetonly" || arg == "--noeditor" || arg == "--no-editor") {
            // --widgetonly is the documented flag; the others are hidden
            // compatibility aliases for older scripts.
            widgetOnly = true;
        }
        if(arg == "--kiosk") {
            kiosk = true;
        }
        if(arg == "--debug-render-widgets-as-png" && i + 1 < args.size()) {
            debugRenderWidgets = true;
            debugRenderCsd = args[++i];
            consumedArgs.insert(i);
        }
        else if(arg.startsWith("--debug-render-widgets-as-png=")) {
            debugRenderWidgets = true;
            debugRenderCsd = arg.section('=', 1);
        }
        if(arg == "--debug-ui-script" && i + 1 < args.size()) {
            debugUiScript = true;
            debugUiScriptPath = args[++i];
            consumedArgs.insert(i);
        }
        else if(arg.startsWith("--debug-ui-script=")) {
            debugUiScript = true;
            debugUiScriptPath = arg.section('=', 1);
        }
        if(arg == "--debug-ui-output" && i + 1 < args.size()) {
            debugUiOutputDir = args[++i];
            consumedArgs.insert(i);
        }
        else if(arg.startsWith("--debug-ui-output=")) {
            debugUiOutputDir = arg.section('=', 1);
        }
        if(arg == "--self-test-risset-install") {
            rissetSelfTest = true;
        }
        if(arg == "--self-test-risset-dependencies" && i + 1 < args.size()) {
            rissetDependencySelfTest = true;
            rissetDependencyCsd = args[++i];
            consumedArgs.insert(i);
        }
        else if(arg.startsWith("--self-test-risset-dependencies=")) {
            rissetDependencySelfTest = true;
            rissetDependencyCsd = arg.section('=', 1);
        }
        if(arg == "--self-test-risset-report" && i + 1 < args.size()) {
            rissetSelfTestReport = args[++i];
            consumedArgs.insert(i);
        }
        else if(arg.startsWith("--self-test-risset-report=")) {
            rissetSelfTestReport = arg.section('=', 1);
        }
    }

    if (rissetDependencySelfTest && rissetDependencyCsd.isEmpty()) {
        qWarning() << "--self-test-risset-dependencies needs a CSD path";
        return 1;
    }
    const bool anyRissetSelfTest = rissetSelfTest || rissetDependencySelfTest;

    if (anyRissetSelfTest)
        forceNew = true; // a running instance must not swallow the test

    if (!anyRissetSelfTest) {
        for (int i = 0; i < args.size(); ++i) {
            if (consumedArgs.contains(i))
                continue;
            const QString &arg = args[i];
            if (!arg.startsWith("-")) // avoid OS X arguments
                fileNames.append(arg);
        }
    }

    if (debugRenderWidgets) {
        // A debug render is a self-contained widget-only run: one file, no
        // session restore and no hand-over to a running instance.
        kiosk = false;
        forceNew = true;
        widgetOnly = true;
        noRecentFiles = true;
        if (debugRenderCsd.isEmpty()) {
            qWarning() << "--debug-render-widgets-as-png needs a CSD path";
            return 1;
        }
        if (!QFile::exists(debugRenderCsd)) {
            qWarning() << "--debug-render-widgets-as-png: file not found:"
                       << debugRenderCsd;
            return 1;
        }
        fileNames = QStringList{debugRenderCsd};
    }

    if (debugUiScript) {
        // Scripted development run: optional single CSD, no session restore and
        // no hand-over to a running instance.
        kiosk = false;
        forceNew = true;
        noRecentFiles = true;
        if (debugUiScriptPath.isEmpty()) {
            qWarning() << "--debug-ui-script needs a JSON file";
            return 1;
        }
        if (!QFile::exists(debugUiScriptPath)) {
            qWarning() << "--debug-ui-script: file not found:" << debugUiScriptPath;
            return 1;
        }
        if (fileNames.size() > 1) {
            qWarning() << "--debug-ui-script accepts at most one CSD; using"
                       << fileNames.first();
            fileNames = QStringList{fileNames.first()};
        }
        if (!fileNames.isEmpty()) {
            if (!QFile::exists(fileNames.first())) {
                qWarning() << "--debug-ui-script: CSD not found:" << fileNames.first();
                return 1;
            }
            widgetOnly = true;
        } else {
            widgetOnly = false;
        }
    }

    if (kiosk) {
        // Full kiosk mode is a widget-only application for exactly one CSD. It
        // must not depend on - or interfere with - a normal running instance.
        widgetOnly = true;
        noRecentFiles = true;
        if (fileNames.size() != 1) {
            qWarning() << "--kiosk requires exactly one .csd file";
            return 1;
        }
        if (!fileNames.first().endsWith(".csd", Qt::CaseInsensitive)) {
            qWarning() << "--kiosk requires a .csd file:"
                       << fileNames.first();
            return 1;
        }
        if (!QFile::exists(fileNames.first())) {
            qWarning() << "--kiosk: file not found:" << fileNames.first();
            return 1;
        }
    }

    // If another instance is already running, hand it the files (or ask before
    // opening a second window) and quit. --force-new skips all that and always
    // starts a new instance. A full-kiosk instance is self-contained: it never
    // hands its file over and never takes over the running instance's socket.
    if (!kiosk && !forceNew
            && handOverToRunningInstance(fileNames, readOnly, widgetOnly)) {
        return 0;
    }
    // forming filenames was here before. now before localSocket
    FileOpenEater filterObj;
    qapp.installEventFilter(&filterObj);

#ifndef CSQT_NO_SPLASH
    QSplashScreen *splash = nullptr;
    if (!anyRissetSelfTest && !kiosk && !debugRenderWidgets && !debugUiScript) {
        QPixmap pixmap(":/images/splashscreen.png");

        splash = new QSplashScreen(pixmap);
        splash->showMessage(QString("Version %1").arg(CSQT_VERSION),
                            Qt::AlignCenter | Qt::AlignBottom, Qt::white);
        splash->show();
        splash->raise();
        qapp.processEvents();
    }
#endif
    QSettings qsettings("csoundqt", "csoundqt");
    qsettings.beginGroup("GUI");
    QString language = qsettings.value("language", QLocale::system().name()).toString();
    qsettings.endGroup();
    QTranslator translator;
    bool loaded = translator.load(QString(":/translations/csoundqt_") + language);
    if (loaded) {
        qapp.installTranslator(&translator);
    } else {
        QDEBUG << "Could load translator";
    }

    StartupTiming::mark("main: before CsoundQt constructor");
    CsoundQt *csoundQt = new CsoundQt(fileNames, noRecentFiles, readOnly,
                                      widgetOnly, kiosk);
    StartupTiming::mark("main: after CsoundQt constructor");
#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS)
    // Csound installs its own fatal-signal handler while its engines are
    // created, replacing the one from the start of main(). Put ours back so a
    // crash report contains symbols for CsoundQt frames too.
    installCrashBacktraceHandler();
#endif
    // A full-kiosk instance accepts no other files, so it neither needs nor
    // should steal the local server socket from a normal instance.
    if (!kiosk && !csoundQt->startServer())
        qDebug()<<"Could not start local server.";
#ifndef CSQT_NO_SPLASH
    // splash->finish(csoundQt);
    if (splash != nullptr) {
        splash->hide();
        delete splash;
        splash = nullptr;
    }
#endif

    // In full kiosk mode only the widget window may be visible. The hidden main
    // window still owns the settings, actions and application shutdown. A
    // debug render also only needs the widget window.
    if (!kiosk && !debugRenderWidgets)
        csoundQt->show();
    StartupTiming::mark("main: main window show() returned");
    if (StartupTiming::isEnabled()) {
        QTimer::singleShot(0, &qapp, [] {
            StartupTiming::mark("main: first event-loop turn");
        });
        QTimer::singleShot(100, &qapp, [] {
            StartupTiming::mark("main: 100 ms after show");
        });
    }

    if (rissetSelfTest) {
        auto *selfTest = new RissetSelfTest(csoundQt, rissetSelfTestReport);
        QObject::connect(selfTest, &RissetSelfTest::finished, &qapp,
                         [&qapp](bool success) {
            qInfo() << "Risset self test: asking the application to exit with"
                    << (success ? 0 : 1);
            qapp.exit(success ? 0 : 1);
        });
        selfTest->start();
    } else if (rissetDependencySelfTest) {
        auto *selfTest = new RissetDependencySelfTest(
                    csoundQt, rissetDependencyCsd, rissetSelfTestReport);
        QObject::connect(selfTest, &RissetDependencySelfTest::finished, &qapp,
                         [&qapp](bool success) {
            qInfo() << "Risset dependency self test: asking the application "
                       "to exit with" << (success ? 0 : 1);
            qapp.exit(success ? 0 : 1);
        });
        selfTest->start();
    }

    if (debugUiScript) {
        auto *runner = new UiScriptRunner(csoundQt, debugUiScriptPath,
                                          debugUiOutputDir, &qapp);
        runner->start();
    }

    if(autoplay && !fileNames.isEmpty()) {
        if (widgetOnly)
            csoundQt->playWidgetWindows();
        else
            csoundQt->play();
    }
    if(autorender && !fileNames.isEmpty())
        csoundQt->renderWithoutDialog();

    if (debugRenderWidgets) {
        const QFileInfo info(debugRenderCsd);
        const QString pngPath = info.absolutePath() + u"/"_s
                + info.completeBaseName() + u".png"_s;
        // Give the widget window a moment to appear and let QML-backed widgets
        // paint before grabbing the panel.
        QTimer::singleShot(300, &qapp,
                           [&qapp, csoundQt, debugRenderCsd, pngPath]() {
            const bool ok = csoundQt->renderWidgetsToPng(debugRenderCsd,
                                                         pngPath);
            // The CSD's engine and the widget windows are still alive here;
            // skip their teardown so a failing Csound cleanup cannot keep a
            // debug render from terminating.
            std::fflush(nullptr);
            std::_Exit(ok ? 0 : 1);
        });
    }

    filterObj.setMainWindow(csoundQt);
    // QDEBUG << "Starting qapp exec";
    
    result = qapp.exec();
    if (anyRissetSelfTest) {
        qInfo() << "Risset self test: event loop returned" << result;
        // The self test must not hang in Csound/Qt teardown on CI. Everything
        // that matters has been written to the report at this point.
        std::fflush(nullptr);
        std::_Exit(result);
    }
    if (debugUiScript) {
        std::fflush(nullptr);
        std::_Exit(result);
    }
    return result;
}

#include "main.moc"
