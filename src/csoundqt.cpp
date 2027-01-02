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

#include <QStyleHints>
#include <QQmlContext>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QStandardPaths>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QSysInfo>
#include <QProcess>
#include <QSaveFile>
#include <QShortcut>
#include <QTabBar>
#include <QToolTip>
#include <QHelpEvent>
#include <QWhatsThis>
#include <QFontMetrics>
#include <QFontDatabase>
#include <QScreen>
#include <QResizeEvent>
#include <QDateTime>
#include <QLockFile>
#include <QRegularExpression>
#include <QClipboard>
#include <QCursor>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QtConcurrent/QtConcurrentRun>

#include <cmath>
#include <limits>
#include <memory>

#include "configdialog.h"
#include "console.h"
#include "dockhelp.h"
#include "dockpanelutils.h"
#include "codescan.h"
#include "markdown.h"
#include "scanservice.h"
#include "includecache.h"
#include "documentpage.h"
#include "embeddedfilesdialog.h"
#include "pluginsdialog.h"
#include "opcodesignaturesdialog.h"
#include "externallauncher.h"
#include "inspector.h"
#include "opentryparser.h"
#include "options.h"
#include "csoundqt.h"
#include "widgetstyle.h"
#include "tooltiphelper.h"
#include "debuglog.h"
#include "editorthemes.h"
#include "widgetpanel.h"
#include "widgetwindow.h"
#include "qutescope.h"
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include "utilitiesdialog.h"
#include "about.h"
#include "scoreduration.h"
#include "midihandler.h"
#include "midilearndialog.h"
#include "livecodeeditor.h"

#include "risset.h"
#include "pythonruntime.h"

#ifdef CSQT_QTHTML
#include "csoundhtmlview.h"
#endif

#ifdef Q_OS_WIN32
#include <thread>
#endif

#include <csound_compiler.h> // csound7: needed for TREE structure


#ifdef Q_OS_WIN
#include <ole2.h> // for OleInitialize() FLTK bug workaround
#endif

#ifdef CSQT_DEBUGGER
#include "debugpanel.h"
#endif

// One day remove these from here for nicer abstraction....
#include "csoundengine.h"
#include "documentview.h"
#include "widgetlayout.h"
#include "framewidget.h"
#include "notification.h"
#include "themedicons.h"

#ifdef CSQT_RTMIDI
#include "RtMidi.h"
#endif

using namespace Qt::StringLiterals;

static QString migrateGraphWidgetsOnLoad(const QString &fileName,
                                         const QString &text,
                                         bool *changed, QString *error);

// Minimal standalone Csound player for render-history auditioning. It uses the
// current realtime audio options and diskin2 to play one finished sound file.
class RenderFilePlayer
{
public:
    RenderFilePlayer() = default;
    ~RenderFilePlayer() { stop(); }

    bool play(const QString &soundFile, double requestedDuration,
              int sampleRate, const CsoundOptions &baseOptions,
              QString *errorMessage = nullptr)
    {
        stop();
        if (soundFile.isEmpty() || !QFileInfo(soundFile).isFile()) {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                            "RenderFilePlayer", "The sound file no longer exists.");
            return false;
        }
        auto *tempFile = new QTemporaryFile(
                    QDir::tempPath() + u"/csoundqt-history-playback-XXXXXX.csd"_s);
        if (!tempFile->open()) {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                            "RenderFilePlayer",
                            "Could not create a temporary playback file.");
            delete tempFile;
            return false;
        }
        QString escapedPath = QDir::fromNativeSeparators(
                    QFileInfo(soundFile).absoluteFilePath());
        escapedPath.replace('\\'_L1, u"\\\\"_s);
        escapedPath.replace('"'_L1, u"\\\""_s);
        const int sr = sampleRate > 0 ? sampleRate : 44100;
        const double duration = requestedDuration > 0.0
                ? requestedDuration + 0.05 : 3600.0;
        const QString csd = QStringLiteral(
                    "<CsoundSynthesizer>\n<CsOptions>\n</CsOptions>\n"
                    "<CsInstruments>\n"
                    "sr = %1\nksmps = 64\nnchnls = 2\n0dbfs = 1\n"
                    "instr 1\n"
                    "  aL, aR diskin2 \"%2\", 1\n"
                    "  outs aL, aR\n"
                    "endin\n"
                    "</CsInstruments>\n<CsScore>\n"
                    "i 1 0 %3\n"
                    "</CsScore>\n</CsoundSynthesizer>\n")
                .arg(sr).arg(escapedPath).arg(duration, 0, 'f', 6);
        tempFile->write(csd.toUtf8());
        tempFile->flush();
        tempFile->close();

        CsoundOptions options(baseOptions);
        options.rt = true;
        options.fileName1 = tempFile->fileName();
        options.fileName2.clear();
        options.docName = QFileInfo(soundFile).fileName();
        options.documentDir = QFileInfo(soundFile).absolutePath();
        options.csdSetsDbfs32768 = false;
        options.checkSyntaxOnly = false;
        options.useCsoundMidi = false;
        const QStringList flags = options.generateCmdLineFlagsList();
        char **argv = static_cast<char **>(
                    calloc(size_t(flags.size() + 8), sizeof(char *)));
        CSOUND *csound = csoundCreate(nullptr, nullptr);
        int argc = 0;
        int result = CSOUND_ERROR;
        if (argv != nullptr && csound != nullptr) {
            argc = options.generateCmdLine(argv);
            result = csoundCompile(csound, argc,
                                   const_cast<const char **>(argv));
            for (int i = 0; i < argc; ++i)
                free(argv[i]);
            free(argv);
            argv = nullptr;
        }
        if (result != CSOUND_SUCCESS) {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                            "RenderFilePlayer",
                            "Csound could not start playback with the current audio settings.");
            if (csound != nullptr)
                csoundDestroy(csound);
            delete tempFile;
            return false;
        }
        if (csoundStart(csound) != CSOUND_SUCCESS) {
            if (errorMessage != nullptr)
                *errorMessage = QCoreApplication::translate(
                            "RenderFilePlayer",
                            "Csound could not start playback with the current audio settings.");
            csoundDestroy(csound);
            delete tempFile;
            return false;
        }
        m_csound = csound;
        m_tempFile = tempFile;
        m_thread = new CsoundPerformanceThread(m_csound);
        m_thread->Play();
        return true;
    }

    void stop()
    {
        if (m_thread != nullptr) {
            m_thread->Stop();
            m_thread->Join();
            delete m_thread;
            m_thread = nullptr;
        }
        if (m_csound != nullptr) {
            csoundDestroy(m_csound);
            m_csound = nullptr;
        }
        delete m_tempFile;
        m_tempFile = nullptr;
    }

    bool isPlaying() const
    {
        return m_thread != nullptr && m_thread->GetStatus() == 0;
    }

private:
    CSOUND *m_csound = nullptr;
    CsoundPerformanceThread *m_thread = nullptr;
    QTemporaryFile *m_tempFile = nullptr;
};

namespace {

// Window hosting a detached widget panel. Closing it returns the panel to
// the dock instead of leaving it stranded inside a hidden window.
class DetachedPanelWindow : public PanelScrollArea
{
public:
    DetachedPanelWindow(DocumentPage *page, CsoundQt *app)
        : PanelScrollArea(), m_page(page), m_app(app)
    {
    }

protected:
    void closeEvent(QCloseEvent *event) override
    {
        QScrollArea::closeEvent(event);
        if (event->isAccepted() && m_page != nullptr && m_app != nullptr)
            m_app->attachWidgetsForPage(m_page);
    }

private:
    QPointer<DocumentPage> m_page;
    QPointer<CsoundQt> m_app;
};

// Stable key for a configurable shortcut. A "shortcutKey" property preserves
// the stored binding when a menu item is renamed.
QString actionShortcutKey(QAction *action)
{
    const QVariant key = action->property("shortcutKey");
    return key.isValid() ? key.toString() : action->text().remove("&");
}

bool isUdoFile(const QString &fileName)
{
    return fileName.endsWith(".udo"_L1, Qt::CaseInsensitive);
}

bool isOrcFile(const QString &fileName)
{
    return fileName.endsWith(".orc"_L1, Qt::CaseInsensitive);
}

// Directory of the .csd that is about to be performed. It is published to the
// orchestra as CSQT_CSD_DIR (see CsoundOptions::generateCmdLineFlagsList()) so
// opcodes can resolve paths relative to the document instead of relying on the
// process working directory. Documents without a file of their own (unsaved
// buffers, ":/..." resources) yield an empty string so that a temporary path is
// never exposed.
QString performedDocumentDirectory(const QString &fileName)
{
    if (fileName.isEmpty() || fileName.startsWith(':'_L1))
        return QString();
    return QFileInfo(fileName).absolutePath();
}

// Return the value of the last -o option in a Csound options string.
// Handles "-ofile", "-o file", and quoted paths. Comment-only lines are
// ignored, matching how Csound reads <CsOptions>.
QString lastOutputOption(const QString &optionsText)
{
    static const QRegularExpression re(
            uR"re((?:^|[\s;])-o[ \t]*(?:"([^"]*)"|'([^']*)'|([^\s;]+)))re"_s,
            QRegularExpression::MultilineOption);
    QString value;
    auto it = re.globalMatch(optionsText);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        QString candidate = match.captured(1);
        if (candidate.isEmpty())
            candidate = match.captured(2);
        if (candidate.isEmpty())
            candidate = match.captured(3);
        if (!candidate.isEmpty())
            value = candidate;
    }
    return value;
}

QString stripOptionComments(const QString &optionsText)
{
    QStringList lines;
    for (const QString &line : optionsText.split('\n'_L1)) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(';'_L1) || trimmed.startsWith(u"//"_s))
            continue;
        lines << line;
    }
    return lines.join('\n'_L1);
}

// True when the options text contains a standalone --nosound or -n flag.
bool hasNoSoundOption(const QString &optionsText)
{
    static const QRegularExpression re(
            uR"((?:^|[\s;])(?:--nosound|-n)(?=\s|;|$))"_s,
            QRegularExpression::MultilineOption);
    return re.match(stripOptionComments(optionsText)).hasMatch();
}

// Csound treats these -o values as realtime/stream outputs, not file paths.
bool isSpecialOutputName(const QString &name)
{
    auto deviceName = [](const QString &value, const QString &prefix) {
        if (!value.startsWith(prefix))
            return false;
        const QString rest = value.mid(prefix.size());
        if (rest.isEmpty() || rest.startsWith(':'_L1))
            return true;
        for (const QChar c : rest) {
            if (!c.isDigit())
                return false;
        }
        return true;
    };
    return deviceName(name, u"dac"_s)
            || deviceName(name, u"devaudio"_s)
            || name == u"stdout"_s
            || name.startsWith('|'_L1);
}

QString resolveRenderFolder(const QString &folder, const QString &csdDir)
{
    if (folder.isEmpty())
        return {};
    QString path = folder;
    if (path == u"~"_s || path.startsWith(u"~/"_s))
        path = QDir::homePath() + path.mid(1);
    const QFileInfo info(path);
    if (info.isAbsolute())
        return QDir::cleanPath(info.absoluteFilePath());
    const QString base = csdDir.isEmpty() ? QDir::currentPath() : csdDir;
    return QDir::cleanPath(QDir(base).filePath(path));
}

// Match platformdirs.user_music_dir(): XDG_MUSIC_DIR / XDG user-dirs on Unix,
// ~/Music on macOS, and the Known Folder on Windows.
QString userMusicDirectory()
{
#ifdef Q_OS_WIN
    const QString music = QStandardPaths::writableLocation(
                QStandardPaths::MusicLocation);
    if (!music.isEmpty())
        return QDir::cleanPath(music);
    return QDir::cleanPath(QDir(QDir::homePath()).filePath(u"Music"_s));
#else
    const auto expandTilde = [](QString path) {
        if (path == u"~"_s || path.startsWith(u"~/"_s))
            path = QDir::homePath() + path.mid(1);
        return path;
    };
    const QString xdgMusic = qEnvironmentVariable("XDG_MUSIC_DIR").trimmed();
    if (!xdgMusic.isEmpty())
        return QDir::cleanPath(expandTilde(xdgMusic));
#ifdef Q_OS_MACOS
    return QDir::cleanPath(expandTilde(u"~/Music"_s));
#else
    const QString configHome = qEnvironmentVariable("XDG_CONFIG_HOME").trimmed();
    const QString configDir = configHome.isEmpty()
            ? QDir(QDir::homePath()).filePath(u".config"_s) : configHome;
    QFile userDirs(QDir(configDir).filePath(u"user-dirs.dirs"_s));
    if (userDirs.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QStringList lines = QString::fromUtf8(userDirs.readAll())
                .split(QLatin1Char('\n'));
        for (QString line : lines) {
            line = line.trimmed();
            if (line.startsWith('#') || !line.startsWith(u"XDG_MUSIC_DIR"_s))
                continue;
            const int equal = line.indexOf('=');
            if (equal < 0
                    || line.left(equal).trimmed() != u"XDG_MUSIC_DIR"_s) {
                continue;
            }
            QString path = line.mid(equal + 1).trimmed();
            if (path.size() >= 2 && path.startsWith('"') && path.endsWith('"'))
                path = path.mid(1, path.size() - 2);
            path.replace(u"$HOME"_s, QDir::homePath());
            if (!path.isEmpty())
                return QDir::cleanPath(expandTilde(path));
        }
    }
    return QDir::cleanPath(expandTilde(u"~/Music"_s));
#endif
#endif
}

QPixmap recordingDotPixmap(int diameter)
{
    const int size = qMax(8, diameter);
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(u"#e53935"_s));
    painter.drawEllipse(QRectF(1.0, 1.0, size - 2.0, size - 2.0));
    return pixmap;
}

QString resolveRenderOutput(const QString &name, const QString &documentName,
                            const QString &csdDir)
{
    if (name.isEmpty() || isSpecialOutputName(name))
        return name;
    QString path = name;
    if (path == u"~"_s || path.startsWith(u"~/"_s))
        path = QDir::homePath() + path.mid(1);
    const QFileInfo info(path);
    if (info.isAbsolute())
        return QDir::cleanPath(info.absoluteFilePath());
    const QString base = (documentName.isEmpty()
                          || documentName.startsWith(':'_L1))
            ? QDir::currentPath()
            : csdDir;
    return QDir::cleanPath(QDir(base).filePath(path));
}

// The first extension of a file-dialog filter list, with its leading dot.
QString firstFileTypeExtension(const QString &patterns)
{
    return ConfigLists::firstExtensionForPatterns(patterns);
}

// Read a text file as UTF-8 with normalized newlines. Used by the .orc -> .csd
// conversion so a Windows-style companion score does not end up in the wrapper.
QString readUtf8TextFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return QString();
    QString text = QString::fromUtf8(file.readAll());
    text.replace("\r\n"_L1, "\n"_L1);
    text.replace('\r'_L1, '\n'_L1);
    return text;
}

bool openUrlWithDiagnostics(const QString &feature, const QUrl &url)
{
    return ExternalLauncher::openWithDefaultApplication(url, nullptr, feature);
}

// Best-effort duration of a Csound score, used only to turn the render
// progress bar into a percentage. Returns 0 when the score is indefinite or
// uses constructs that cannot be estimated without a tempo-aware parser.
// The score length used for the render progress. 0 shows a busy indicator
// instead of a percentage, which is what an unknown length gets.
double estimateScoreDuration(const QString &scoreText)
{
    const ScoreDuration::Result score = ScoreDuration::parse(scoreText);
    return score.defined ? score.seconds : 0.0;
}

// True when the editor text is identical to what Csound reads from the file
// on disk. The widget panel and presets follow </CsoundSynthesizer> and are
// not part of the editor text, so they are not compared. Embedded files
// (<CsFileB>) live outside the editor text as well; such documents always get
// a session copy.
bool documentMatchesFile(DocumentPage *page)
{
    const QString path = page->getFileName();
    if (path.isEmpty() || path.startsWith(":/"_L1))
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    QString disk = QString::fromUtf8(file.readAll());
    disk.replace("\r\n"_L1, "\n"_L1);
    disk.replace('\r'_L1, '\n'_L1);
    const qsizetype diskEnd = disk.indexOf(u"</CsoundSynthesizer>"_s);
    if (diskEnd >= 0)
        disk.truncate(diskEnd + qstrlen("</CsoundSynthesizer>"));
    if (disk.contains(u"<CsFileB"_s))
        return false;

    QString editor = page->getBasicText();
    editor.replace("\r\n"_L1, "\n"_L1);
    editor.replace('\r'_L1, '\n'_L1);
    const qsizetype editorEnd = editor.indexOf(u"</CsoundSynthesizer>"_s);
    if (editorEnd >= 0)
        editor.truncate(editorEnd + qstrlen("</CsoundSynthesizer>"));
    return editor.trimmed() == disk.trimmed();
}

QString formatByteSize(qint64 bytes)
{
    const double kb = 1024.0;
    if (bytes < qint64(kb))
        return QString::number(bytes) + u" B"_s;
    if (bytes < qint64(kb * kb))
        return QString::number(double(bytes) / kb, 'f', 1) + u" KB"_s;
    if (bytes < qint64(kb * kb * kb))
        return QString::number(double(bytes) / (kb * kb), 'f', 1) + u" MB"_s;
    return QString::number(double(bytes) / (kb * kb * kb), 'f', 2) + u" GB"_s;
}

QString formatPeakDb(double peakDb, bool computed)
{
    if (!computed || std::isnan(peakDb))
        return u"-"_s;
    if (std::isinf(peakDb))
        return peakDb < 0.0 ? u"-∞"_s : u"+∞"_s;
    return QString::number(peakDb, 'f', 1) + u" dB"_s;
}

QString formatRenderDuration(double seconds)
{
    if (seconds <= 0.0)
        return u"-"_s;
    const int totalSeconds = int(seconds);
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    const double rest = seconds - hours * 3600.0 - minutes * 60.0;
    if (hours > 0) {
        return u"%1:%2:%3"_s.arg(hours)
                .arg(minutes, 2, 10, '0'_L1)
                .arg(rest, 5, 'f', 2, '0'_L1);
    }
    if (minutes > 0) {
        return u"%1:%2"_s.arg(minutes)
                .arg(rest, 5, 'f', 2, '0'_L1);
    }
    return u"%1 s"_s.arg(seconds, 0, 'f', 2);
}

// A table whose soundfile cells can be dragged to file managers and other
// applications. Only the soundfile column produces a URL; the other columns
// must not start a drag.
class RenderHistoryTable : public QTableWidget
{
public:
    explicit RenderHistoryTable(int rows, int columns, QWidget *parent = nullptr)
        : QTableWidget(rows, columns, parent) {}

protected:
    QMimeData *mimeData(const QList<QTableWidgetItem *> &items) const override
    {
        QList<QUrl> urls;
        for (const QTableWidgetItem *item : items) {
            if (item->column() != 1)
                continue;
            const QString path = item->data(Qt::UserRole).toString();
            if (!path.isEmpty())
                urls.append(QUrl::fromLocalFile(path));
        }
        if (urls.isEmpty())
            return nullptr;
        auto *mime = new QMimeData;
        mime->setUrls(urls);
        return mime;
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        const QModelIndex index = indexAt(event->position().toPoint());
        m_dragColumn = index.isValid() ? index.column() : -1;
        QTableWidget::mousePressEvent(event);
    }

    void startDrag(Qt::DropActions supportedActions) override
    {
        if (m_dragColumn != 1)
            return;
        QTableWidget::startDrag(supportedActions);
    }

private:
    int m_dragColumn = -1;
};

void locateSoundFile(QWidget *parent, const QString &soundFile)
{
    QString error;
    if (!ExternalLauncher::revealFile(soundFile, &error,
                                      u"render-history-locate"_s)) {
        QMessageBox::warning(parent, CsoundQt::tr("Locate"),
                             error.isEmpty()
                             ? CsoundQt::tr("Could not open the folder:\n%1")
                               .arg(QFileInfo(soundFile).absolutePath())
                             : error);
    }
}

bool trashSoundFile(QWidget *parent, const QString &soundFile)
{
    if (QFile::moveToTrash(soundFile))
        return true;
    QMessageBox::warning(parent, CsoundQt::tr("Delete"),
                         CsoundQt::tr("Could not move the file to the trash:\n%1")
                             .arg(soundFile));
    return false;
}

void openSoundFileInExternalApplication(QWidget *parent, const QString &soundFile)
{
    QString error;
    if (!ExternalLauncher::openWithDefaultApplication(
                QUrl::fromLocalFile(soundFile), &error,
                u"render-history-open"_s)) {
        QMessageBox::warning(parent,
                             CsoundQt::tr("Open in external application"),
                             error.isEmpty()
                             ? CsoundQt::tr("Could not open the sound file:\n%1").arg(soundFile)
                             : error);
    }
}

// The body of an ad-hoc help page for a scanned definition (a UDO or an
// instrument). The page title is added by whoever shows the page: the help
// panel as an h1, the quick-reference card as its title label. A UDO's call
// reads best as a code block; an instrument's fields are a single line, so
// inline code keeps them compact.
QString definitionHelpHtml(const QString &signature, const QString &docstring,
                           bool signatureAsBlock)
{
    QString html;
    if (!signature.isEmpty()) {
        html += signatureAsBlock
                ? u"<pre><code>%1</code></pre>\n"_s.arg(signature.toHtmlEscaped())
                : u"<p><code>%1</code></p>\n"_s.arg(signature.toHtmlEscaped());
    }
    html += Markdown::toHtml(docstring, 1);
    return html;
}

// The opcode data behind a quick reference. Long options are kept in the
// opcode list under their name without the leading dashes.
Opcode quickReferenceOpcode(OpEntryParser *parser, const QString &word)
{
    if (parser->isKnownOpcode(word))
        return parser->findOpcode(word);

    QString name = word;
    while (name.startsWith('-'_L1))
        name.remove(0, 1);
    while (name.endsWith(':'_L1) || name.endsWith('='_L1))
        name.chop(1);
    for (const Opcode &opcode : parser->opcodeList) {
        if (opcode.isFlag && opcode.opcodeName == name)
            return opcode;
    }
    // Opcode names are not case sensitive: an old mixed-case spelling such as
    // "OSClisten" must find the data stored under the new "osclisten" name.
    for (const Opcode &opcode : parser->opcodeList) {
        if (!opcode.isFlag
                && opcode.opcodeName.compare(name, Qt::CaseInsensitive) == 0)
            return opcode;
    }
    return Opcode();
}

}

#ifdef Q_OS_WIN32
static const QString SCRIPT_NAME = "csoundqt_run_script-XXXXXX.bat";
#else
static const QString SCRIPT_NAME = "csoundqt_run_script-XXXXXX.sh";
#endif

static QString documentPathKey(const QString &fileName);
static bool isDockWidgetActive(QMainWindow *window, const QDockWidget *dock);

#define MAX_THREAD_COUNT 32 // to enable up to MAX_THREAD_COUNT documents/consoles have messageDispatchers

// Colours for the transient performance summary in the status bar. Kept as
// named constants so they are easy to find and adjust.
static const char *PERFORMANCE_INFO_COLOR_LIGHT = "#0b6e99";
static const char *PERFORMANCE_INFO_COLOR_DARK = "#7fd8ff";



CsoundQt::CsoundQt(QStringList fileNames, bool noRecentFiles,
                   bool readOnly, bool widgetOnly, bool fullKiosk,
                   bool noRecovery)
{
    StartupTiming::mark("CsoundQt ctor: begin");
    m_closing = false;
    m_fullKiosk = fullKiosk;
    m_noRecovery = noRecovery;
    if (m_fullKiosk) {
        // --kiosk implies both; command-line parsing also sets them, but keep
        // this robust for programmatic use.
        widgetOnly = true;
        noRecentFiles = true;
    }
    m_resetPrefs = false;
    utilitiesDialog = NULL;
    curCsdPage = -1;
    configureTab = 0;
    //	initialDir = QDir::current().path();
    initialDir = QCoreApplication::applicationDirPath();
    setWindowTitle("CsoundQt[*]");
    // Allow a tabified panel to be dragged out by its tab and floated.
    setDockOptions(dockOptions() | QMainWindow::GroupedDragging);
    m_fullScreenComponent = QString();

    setWindowIcon(QIcon(":/images/csoundqt.png"));
    //Does this take care of the decimal separator for different locales?
    QLocale::setDefault(QLocale::system());
    curPage = -1;
    m_options = new Options(&m_configlists);
    m_scanService = new ScanService(this);

    auto palette = qApp->palette();
    // the palette is dark (dark "theme") if the background is darker than the text
    isDarkPalette = palette.text().color().lightness() > palette.window().color().lightness();

    // test detecting theme change: NB! requires Qt 6.5 or newer
    connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged,
            this, [this](Qt::ColorScheme scheme){
        QDEBUG << (scheme == Qt::ColorScheme::Dark ? "Dark scheme detected" : "Light scheme detected");
        applyThemeFromSystem(scheme);
    });

#ifdef Q_OS_MAC
    // this->setUnifiedTitleAndToolBarOnMac(true);
    // The unified toolbar has rendering problems if opengl is used, which happens
    // when any QtQuick widget is in use - that is the case with the MIDI keyboard widgetu
#endif


    // Create GUI panels
    helpPanel = new DockHelp(this);
    helpPanel->setAllowedAreas(Qt::RightDockWidgetArea |
                               Qt::BottomDockWidgetArea |
                               Qt::LeftDockWidgetArea);
    helpPanel->setObjectName("helpPanel");

    // QLabel *helpTitle = new QLabel("Help", helpPanel);
    // helpTitle->setStyleSheet("qproperty-alignment: AlignCenter; padding: 3px; font-size: 9pt; ");
    // helpPanel->setTitleBarWidget(helpTitle);

    helpPanel->show();

    addDockWidget(Qt::RightDockWidgetArea, helpPanel);
    StartupTiming::mark("CsoundQt ctor: help panel created");

#ifdef Q_OS_WIN
    // Call OleInitialize  to enable clipboard together with FLTK libraries
    HRESULT result = OleInitialize(NULL);
    if (result) {
        qDebug()<<"Problem with OleInitialization" << result;
    }
#endif

    widgetPanel = new WidgetPanel(this);
    widgetPanel->setFocusPolicy(Qt::NoFocus);
    widgetPanel->setAllowedAreas(Qt::RightDockWidgetArea |
                                Qt::BottomDockWidgetArea |
                                Qt::LeftDockWidgetArea);
    widgetPanel->setObjectName("widgetPanel");
    // Hide until CsoundQt has finished loading
    widgetPanel->hide();
    // widgetPanel->show();

    addDockWidget(Qt::RightDockWidgetArea, widgetPanel);
    tabifyDockWidget(helpPanel, widgetPanel);
    StartupTiming::mark("CsoundQt ctor: widget panel created");

    // "Go Back" (Alt+Left) belongs to the editor: while the widget panel has
    // focus, Alt+Left nudges the widget selection instead (see onFocusChanged).
    connect(qApp, &QApplication::focusChanged, this, &CsoundQt::onFocusChanged);
    // Needed to keep the disabled shortcuts of a .udo from turning into an
    // ambiguous shortcut or a silent no-op: eventFilter() explains them.
    qApp->installEventFilter(this);

    m_console = new DockConsole(this);
    m_console->setObjectName("m_console");
    m_console->setFeatures(QDockWidget::DockWidgetMovable |
                           QDockWidget::DockWidgetClosable |
                           QDockWidget::DockWidgetFloatable);

    //   m_console->setAllowedAreas(Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
    // addDockWidget(Qt::BottomDockWidgetArea, m_console);
    // Added last to the right area, so it stacks below the (tabbed) Widgets/Help
    // panels: the right-hand column is Widgets|Help on top, Console underneath.
    addDockWidget(Qt::RightDockWidgetArea, m_console);
    StartupTiming::mark("CsoundQt ctor: console panel created");

    // Watch the right-column docks so a divider drag updates the editor/dock
    // ratio that window resizes preserve (see resizeEvent/eventFilter).
    helpPanel->installEventFilter(this);
    widgetPanel->installEventFilter(this);
    m_console->installEventFilter(this);

    m_inspector = new Inspector(this);
    m_inspector->setObjectName("Inspector");
    m_inspector->clearScan();
    addDockWidget(Qt::LeftDockWidgetArea, m_inspector);
    DockPanelUtils::installPanelContextMenu(m_inspector);
    new DockPanelUtils::TitleBarController(m_inspector);
    m_inspector->hide();
    StartupTiming::mark("CsoundQt ctor: inspector created");

    // The scan of the document being edited feeds the panels: the inspector
    // tree and the list of user-defined opcodes for completion. The document
    // applies the result to itself (highlighting, completion, Go to Source).
    connect(m_scanService, &ScanService::scanned, this,
            [this](CodeScan::Source *source, const CodeScan::ResultPtr &scan) {
        if (curPage < 0 || curPage >= documentPages.size())
            return;
        if (source != documentPages.at(curPage))
            return; // a background document: its turn comes when it is shown
        m_inspector->setScan(scan);
        m_udosMap.clear();
        for (const CodeScan::Definition &udo : scan->udos) {
            Opcode opcode(udo.name, udo.outArgs, udo.inArgs);
            opcode.newStyle = udo.newStyle;
            // The status bar shows "syntax [description]", as it does for the
            // built-in opcodes; the first docstring sentence is the abstract.
            opcode.desc = CodeScan::docstringAbstract(udo.docstring);
            m_udosMap.insert(udo.name, opcode);
        }
    });

#ifdef CSQT_DEBUGGER
    m_debugPanel = new DebugPanel(this);
    m_debugPanel->setObjectName("Debug Panel");
    m_debugPanel->hide();
    connect(m_debugPanel, SIGNAL(runSignal()), this, SLOT(runDebugger()));
    connect(m_debugPanel, SIGNAL(pauseSignal()), this, SLOT(pauseDebugger()));
    connect(m_debugPanel, SIGNAL(continueSignal()), this, SLOT(continueDebugger()));
    connect(m_debugPanel, SIGNAL(addInstrumentBreakpoint(double, int)),
            this, SLOT(addInstrumentBreakpoint(double, int)));
    connect(m_debugPanel, SIGNAL(removeInstrumentBreakpoint(double)),
            this, SLOT(removeInstrumentBreakpoint(double)));
    connect(m_debugPanel, SIGNAL(addBreakpoint(int, int, int)),
            this, SLOT(addBreakpoint(int, int, int)));
    connect(m_debugPanel, SIGNAL(removeBreakpoint(int, int)),
            this, SLOT(removeBreakpoint(int, int)));
    addDockWidget(Qt::RightDockWidgetArea, m_debugPanel);
    DockPanelUtils::installPanelContextMenu(m_debugPanel);
    new DockPanelUtils::TitleBarController(m_debugPanel);
    m_debugEngine = NULL;
#endif

    m_scratchPad = new QDockWidget(this);
    addDockWidget(Qt::LeftDockWidgetArea, m_scratchPad);
    DockPanelUtils::installPanelContextMenu(m_scratchPad);
    new DockPanelUtils::TitleBarController(m_scratchPad);
    // Keep the internal object name stable so existing saved dock layouts
    // still find the panel; only the visible title changes.
    m_scratchPad->setObjectName("Interactive Code Pad");
    QDEBUG << "setWindowTItle codepad";
    m_scratchPad->setWindowTitle(tr("Codepad"));
    m_scratchPad->hide();
    connect(helpPanel, SIGNAL(openManualExample(QString)), this, SLOT(openManualExample(QString)));
    StartupTiming::mark("CsoundQt ctor: scratch pad created");

    QSettings settings("csoundqt", "csoundqt");
    settings.beginGroup("GUI");

    if(settings.contains("windowState")) {
        restoreState(settings.value("windowState").toByteArray());
    }
    StartupTiming::mark("CsoundQt ctor: dock state restored");
    settings.endGroup();

    settings.beginGroup("Options");
    settings.beginGroup("Editor");
    // necessary to get it before htmlview is created
    m_options->debugPort = settings.value("debugPort", 34711).toInt();

    // NB! -  think habout setting classical highlighting theme!
    // m_options->highlightingTheme = settings.value("higlightingTheme", "light").toString();
    settings.endGroup();

    m_server = new QLocalServer();
    connect(m_server, SIGNAL(newConnection()), this, SLOT(onNewConnection()));

    m_fileWatcher = new QFileSystemWatcher(this);
    connect(m_fileWatcher, &QFileSystemWatcher::fileChanged,
            this, &CsoundQt::onExternalFileChanged);

#if defined(CSQT_QTHTML)
    //TODO: change it when user changes
    if (m_options->debugPort) {
        qDebug()<<"Set port "<< m_options->debugPort << " for remote html debugging";
        qputenv("QTWEBENGINE_REMOTE_DEBUGGING",
                QString::number(m_options->debugPort).toLocal8Bit().data() );
    }

    csoundHtmlView = new CsoundHtmlView(this);
    csoundHtmlView->setFocusPolicy(Qt::NoFocus);
    csoundHtmlView->setAllowedAreas(Qt::RightDockWidgetArea |
                                    Qt::BottomDockWidgetArea |
                                    Qt::LeftDockWidgetArea);
    csoundHtmlView->setObjectName("csoundHtmlView");
    csoundHtmlView->setWindowTitle(tr("HTML View"));
    csoundHtmlView->setOptions(m_options);
    addDockWidget(Qt::LeftDockWidgetArea, csoundHtmlView);
    DockPanelUtils::installPanelContextMenu(csoundHtmlView);
    new DockPanelUtils::TitleBarController(csoundHtmlView);
    csoundHtmlView->hide();

#endif

    StartupTiming::mark("CsoundQt ctor: panels created");
    focusMapper = new QSignalMapper(this);
    createActions(); // Must be before readSettings: this sets default shortcuts
    StartupTiming::mark("CsoundQt ctor: actions created");
    createStatusBar();
    createToolBars();
    // User editor themes must be known before the settings are read, so a
    // missing theme can fall back to "auto".
    EditorThemes::initialize();
    StartupTiming::mark("CsoundQt ctor: toolbars/themes created");
    readSettings();
    StartupTiming::mark("CsoundQt ctor: settings read");
    // Set this after readSettings(): restoring a saved window/dock state also
    // restores the corner ownership, which would otherwise make a bottom dock
    // span the full window width again.
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    // The widget mode is known now: remember it, so that the applySettings()
    // call below does not mistake it for a mode change.
    m_appliedWidgetsIndependent = m_options->widgetsIndependent;
    createMenus(); // creating menu must be after readSettings. probably create Status- and toolbars, too?
    this->setToolbarIconSize(m_options->toolbarIconSize);
    StartupTiming::mark("CsoundQt ctor: menus created");

    // this section was above before, check that it does not create problems...
    // Later: find a way to recreate Midi Handler, if API jack/alsa or similar is changed
    midiHandler = new MidiHandler(m_options->rtMidiApi,  this);
    m_midiLearn = new MidiLearnDialog(this);
    m_midiLearn->setModal(false);
    midiHandler->setMidiLearner(m_midiLearn);

    // Must be after readSettings() to save last state // was: isVisible()
    // in some reason reported always false
    // On a first run (no saved layout) the Widgets panel is shown by default,
    // tabbed next to the Help panel.
    bool widgetsVisible = m_hasSavedDockState ? !widgetPanel->isHidden() : true;
    // To avoid showing and reshowing panels during initial load
    showWidgetsAct->setChecked(false);
    // Must be after readSettings() to save last state
    bool scratchPadVisible = !m_scratchPad->isHidden();
    if (scratchPadVisible)
        m_scratchPad->hide();  // Hide until CsoundQt has finished loading
    documentTabs = new QTabWidget (this);
    if(m_options->tabShowCloseButton) {
        documentTabs->setTabsClosable(true);
    }
    documentTabs->setMovable(true);
    connect(documentTabs, SIGNAL(currentChanged(int)), this, SLOT(changePage(int)));
    // To force changing to clicked tab before closing
    connect(documentTabs, SIGNAL(tabCloseRequested(int)),
            documentTabs, SLOT(setCurrentIndex(int)));
    connect(documentTabs, SIGNAL(tabCloseRequested(int)), closeTabAct, SLOT(trigger()));
    connect(documentTabs->tabBar(), SIGNAL(tabMoved(int,int)), this, SLOT(tabMoved(int,int)));
    documentTabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(documentTabs->tabBar(), &QTabBar::customContextMenuRequested,
            this, &CsoundQt::showTabContextMenu);

    m_documentCentralWidget = new QWidget(this);
    auto *documentCentralLayout = new QVBoxLayout(m_documentCentralWidget);
    documentCentralLayout->setContentsMargins(0, 0, 0, 0);
    documentCentralLayout->setSpacing(0);

    m_pluginDependencyBanner = new QFrame(m_documentCentralWidget);
    m_pluginDependencyBanner->setObjectName(u"pluginDependencyBanner"_s);
    m_pluginDependencyBanner->setFrameShape(QFrame::StyledPanel);
    auto *dependencyBannerRow = new QHBoxLayout(m_pluginDependencyBanner);
    dependencyBannerRow->setContentsMargins(8, 6, 4, 6);
    dependencyBannerRow->setSpacing(4);
    auto *dependencyBannerLayout = new QVBoxLayout;
    dependencyBannerLayout->setContentsMargins(0, 0, 0, 0);
    dependencyBannerLayout->setSpacing(4);
    m_pluginDependencyLabel = new QLabel(m_pluginDependencyBanner);
    m_pluginDependencyLabel->setObjectName(u"pluginDependencyLabel"_s);
    m_pluginDependencyLabel->setWordWrap(true);
    dependencyBannerLayout->addWidget(m_pluginDependencyLabel);
    m_pluginDependencyUnavailableLabel = new QLabel(m_pluginDependencyBanner);
    m_pluginDependencyUnavailableLabel->setObjectName(
                u"pluginDependencyUnavailableLabel"_s);
    m_pluginDependencyUnavailableLabel->setWordWrap(true);
    m_pluginDependencyUnavailableLabel->hide();
    dependencyBannerLayout->addWidget(m_pluginDependencyUnavailableLabel);
    m_installPluginsButton = new QPushButton(tr("Install Plugins"),
                                             m_pluginDependencyBanner);
    m_installPluginsButton->setObjectName(u"pluginDependencyInstallButton"_s);
    dependencyBannerLayout->addWidget(m_installPluginsButton, 0, Qt::AlignLeft);
    dependencyBannerRow->addLayout(dependencyBannerLayout, 1);

    m_pluginDependencyCloseButton = new QToolButton(m_pluginDependencyBanner);
    m_pluginDependencyCloseButton->setObjectName(
                u"pluginDependencyCloseButton"_s);
    m_pluginDependencyCloseButton->setText(u"\u00d7"_s);
    m_pluginDependencyCloseButton->setAutoRaise(true);
    m_pluginDependencyCloseButton->setFocusPolicy(Qt::NoFocus);
    m_pluginDependencyCloseButton->setCursor(Qt::PointingHandCursor);
    m_pluginDependencyCloseButton->setToolTip(tr("Dismiss"));
    connect(m_pluginDependencyCloseButton, &QToolButton::clicked, this, [this]() {
        m_pluginDependencyBanner->hide();
        m_dismissedPluginDependencyKey = m_pluginDependencyKey;
    });
    dependencyBannerRow->addWidget(m_pluginDependencyCloseButton, 0, Qt::AlignTop);

    m_pluginDependencyBanner->hide();
    documentCentralLayout->addWidget(m_pluginDependencyBanner);
    documentCentralLayout->addWidget(documentTabs, 1);
    setCentralWidget(m_documentCentralWidget);
    connect(m_installPluginsButton, &QPushButton::clicked, this, [this]() {
        if (m_pluginDependenciesUnavailable)
            showPlugins();
        else
            showPluginsForDependencies(m_pluginDependencyInstallList);
    });
    connect(this, &CsoundQt::rissetDetectionFinished,
            this, &CsoundQt::updatePluginDependencyBanner);
    documentTabs->setDocumentMode(true);
    documentTabs->setMinimumSize(QSize(500, 500));

    // Tab shortcuts are always enabled. Use Alt+<number> (Cmd+<number> on
    // macOS); Ctrl+<number> is reserved for focusing panels.
    QSignalMapper *mapper = new QSignalMapper(this);
    for (int i=0; i<10; i++) {
        int key = (i==9) ? 0 : i+1;
#ifdef Q_OS_MACOS
        QShortcut *shortcut = new  QShortcut(QKeySequence(Qt::META | (Qt::Key_0 + key)), this);
#else
        QShortcut *shortcut = new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_0 + key)), this);
#endif
        connect(shortcut, SIGNAL(activated()), mapper, SLOT(map()));
        mapper->setMapping(shortcut, i); // tab 0 -> Alt+1, tab 1 -> Alt + 2 etc tab 9 -> Alt + 0
    }
    // Wire the signal mapper to the tab widget index change slot
    connect(mapper, SIGNAL(mappedInt(int)), documentTabs, SLOT(setCurrentIndex(int)));

    fillFileMenu();     // Must be placed after readSettings to include recent Files
    /*
#if defined(Q_OS_LINUX)
    m_rissetDataPath.setPath(QDir::home().filePath(".local/share/risset"));
#elif defined(Q_OS_MACOS)
    m_rissetDataPath.setPath(QDir::home().filePath("Library/Application Support/risset"));
#elif defined(Q_OS_WIN)
    m_rissetDataPath.setPath(QDir(QProcessEnvironment::systemEnvironment().value("LOCALAPPDATA")).filePath("risset"));
#endif
    */
    StartupTiming::mark("CsoundQt ctor: UI infrastructure created");
    m_opcodeTree = new OpEntryParser(":/opcodes.xml");
    m_opcodeTree->setUdos(&m_udosMap);
    StartupTiming::mark("CsoundQt ctor: opcode tree parsed");

    // Detecting risset spawns external processes (and may generate/fetch data),
    // which can take seconds. It is started from showEvent() so it never delays
    // the window from appearing.

    LiveCodeEditor *liveeditor = new LiveCodeEditor(m_scratchPad, m_opcodeTree);
    liveeditor->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    connect(liveeditor, SIGNAL(evaluate(QString)), this, SLOT(evaluate(QString)));
    m_scratchPad->setWidget(liveeditor);
    m_scratchPad->setFocusProxy(liveeditor->getDocumentView());

    // Open files passed in the command line. Here to make sure they are the active tab.
    foreach (QString fileName, fileNames) {
        if (QFile::exists(fileName)) {
            loadFile(fileName, false, true, -1, readOnly, widgetOnly);
        }
        else {
            qDebug() << "CsoundQt::CsoundQt could not open file:" << fileName;
        }
    }

    StartupTiming::mark("CsoundQt ctor: initial document loaded");
    if (documentPages.size() == 0 ) { // No files yet open. Open default
        QDEBUG << "No open files, opening default";
        newFile();
        StartupTiming::mark("CsoundQt ctor: default document created");
    }

    // Locate the Csound manual and set up the help panel. The manual itself is
    // loaded lazily, the first time the help panel is actually shown, so parsing
    // a large manual does not delay startup.
    applyManualDirectory(false);
    connect(helpPanel, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (visible && m_startupShown)
            loadHelpOnce();
    });
    // The risset search root is added by initRisset() once risset is detected.

    applySettings();
    StartupTiming::mark("CsoundQt ctor: settings applied");
    // createQuickRefPdf();

#ifdef Q_OS_MACOS // workaround to set resotre window size for Mac. Does not work within readSettings()
    QSettings settings2("csoundqt", "csoundqt");
    QSize size = settings2.value("GUI/size", QSize(1280, 800)).toSize();
    resize(size);
#endif

    // FIXME is there still need for no atexit?
    int init = csoundInitialize(0);
    if (init < 0) {
        qDebug("CsoundEngine::CsoundEngine() Error initializing Csound!\n"
               "CsoundQt will probably crash if you try to run Csound.");
    }
    StartupTiming::mark("CsoundQt ctor: csoundInitialize done");
    // To finish settling dock widgets and other stuff before messing with
    // them (does it actually work?)
    qApp->processEvents();
    StartupTiming::mark("CsoundQt ctor: processEvents done");

    m_closing = false;
    // Show the document that is open at startup, if any.
    if (curPage >= 0 && curPage < documentPages.size()
            && documentPages.at(curPage) != nullptr) {
        m_scanService->setActiveSource(documentPages.at(curPage));
        m_scanService->scanNow(documentPages.at(curPage));
    }
    StartupTiming::mark("CsoundQt ctor: initial scan done");

    if (m_options->widgetsIndependent) {
        // In independent mode every document shows its widgets in its own
        // top-level window. The docked panel has no layout then, so it must
        // not stay visible as an empty surface (a saved layout may well have
        // restored it as visible).
        widgetPanel->hide();
        showWidgetsAct->setChecked(false);
    } else {
        // FIXME: for some reason this produces a move event for widgetlayout with pos (0,0)
        showWidgetsAct->setChecked(widgetsVisible);
        widgetPanel->setVisible(widgetsVisible);
    }

    if (scratchPadVisible) { // Reshow scratch panel if necessary
        m_scratchPad->show();
    }
    // Initialize buttons to current state of panels
    showConsoleAct->setChecked(!m_console->isHidden());
    showHelpAct->setChecked(!helpPanel->isHidden());
    showInspectorAct->setChecked(!m_inspector->isHidden());
    showScratchPadAct->setChecked(!m_scratchPad->isHidden());

    QThreadPool::globalInstance()->setMaxThreadCount(MAX_THREAD_COUNT);

    // Open files saved from last session. To keep startup responsive, load
    // only the file that was current first, then restore the remaining files
    // one at a time after the window has had a chance to appear.
    bool restoredSession = false;
    if (widgetOnly && !fileNames.isEmpty()) {
        // A command-line Widget-Only file belongs to its widget window only; do
        // not restore the same file as a normal editor tab from the session.
        for (int i = lastFiles.size() - 1; i >= 0; --i) {
            const QString sessionPath = QFileInfo(lastFiles.at(i)).canonicalFilePath();
            for (const QString &detached : fileNames) {
                if (!sessionPath.isEmpty()
                        && sessionPath == QFileInfo(detached).canonicalFilePath()) {
                    lastFiles.removeAt(i);
                    break;
                }
            }
        }
    }
    if (m_options->rememberFile && !lastFiles.isEmpty() && !noRecentFiles) {
        struct SessionFile {
            int originalIndex;
            QString path;
        };
        QList<SessionFile> sessionFiles;
        QStringList seenPaths;
        for (int i = 0; i < lastFiles.size(); ++i) {
            const QString path = lastFiles.at(i);
            if (path.isEmpty() || path.startsWith("untitled")
                    || path.endsWith(".pdf", Qt::CaseInsensitive)
                    || !QFile::exists(path)) {
                continue;
            }
            const QFileInfo info(path);
            const QString canonical = info.canonicalFilePath();
            const QString key = canonical.isEmpty()
                    ? info.absoluteFilePath() : canonical;
            if (seenPaths.contains(key))
                continue;
            seenPaths << key;
            sessionFiles.append({i, path});
        }

        if (!sessionFiles.isEmpty()) {
            // The first page is empty unless a file was passed on the command
            // line. Drop it before restoring the session.
            if (documentPages.size() > 0
                    && documentPages[0]->getFileName().isEmpty()) {
                deleteTab(0);
                StartupTiming::mark("CsoundQt ctor: default page removed");
            }

            int currentSessionIndex = -1;
            for (int i = 0; i < sessionFiles.size(); ++i) {
                if (sessionFiles.at(i).originalIndex == lastTabIndex) {
                    currentSessionIndex = i;
                    break;
                }
            }
            if (currentSessionIndex < 0)
                currentSessionIndex = 0;

            // Load the current session file synchronously. If it cannot be
            // read, try the others until one loads.
            int loadedSessionIndex = -1;
            int anchorIndex = -1;
            for (int attempt = 0; attempt < sessionFiles.size(); ++attempt) {
                const int candidate =
                        (currentSessionIndex + attempt) % sessionFiles.size();
                const int pagesBefore = documentPages.size();
                const int insertHint = qBound(0, curPage + 1, pagesBefore);
                anchorIndex = loadFile(sessionFiles.at(candidate).path);
                if (anchorIndex >= 0) {
                    loadedSessionIndex = candidate;
                    StartupTiming::mark("CsoundQt ctor: session file loaded");
                    // With a companion score/orchestra the active tab may be
                    // the companion; keep the session file itself as anchor.
                    if (documentPages.size() > pagesBefore)
                        anchorIndex = insertHint;
                    break;
                }
            }

            if (loadedSessionIndex >= 0) {
                currentSessionIndex = loadedSessionIndex;
                const int currentOriginalIndex =
                        sessionFiles.at(currentSessionIndex).originalIndex;
                m_sessionAnchorPage = documentPages.value(anchorIndex);
                restoredSession = m_sessionAnchorPage != nullptr;

                if (restoredSession) {
                    // Switch back to the main session file if loading it also
                    // activated a companion page.
                    if (curPage != anchorIndex)
                        documentTabs->setCurrentIndex(anchorIndex);
                    for (int i = 0; i < sessionFiles.size(); ++i) {
                        if (i == currentSessionIndex)
                            continue;
                        PendingSessionFile pending;
                        pending.path = sessionFiles.at(i).path;
                        pending.beforeAnchor =
                                sessionFiles.at(i).originalIndex < currentOriginalIndex;
                        m_pendingSessionFiles.append(pending);
                    }
                    if (!m_pendingSessionFiles.isEmpty())
                        QTimer::singleShot(0, this,
                                           &CsoundQt::loadPendingSessionFile);
                }
            }
        }
    }

    StartupTiming::mark("CsoundQt ctor: session restore done");
    // Initialize the current page if no session file was restored.
    if (!restoredSession && documentTabs->currentIndex() >= 0) {
        changePage(documentTabs->currentIndex());
    }

    // Make sure that we do have an open file
    if (documentPages.size() < 1)
        newFile();
    StartupTiming::mark("CsoundQt ctor: end");

    // is it necessary here? -  probably called from applySettings already
    // setColors(m_options->themeMode.isEmpty() ? "auto" : m_options->themeMode);

    // Audio/MIDI module and device discovery starts Csound and can block for a
    // noticeable time on some systems. It is deferred until after the window is
    // shown (see showEvent) and also run synchronously before the first realtime
    // performance or settings dialog (see play() and configure()).


    if (m_fullKiosk) {
        m_fullKioskReady = true;
        applyFullKioskRestrictions();
        // The main window is never shown. Let the event loop start before the
        // widget window is raised, so the window manager can activate it.
        QTimer::singleShot(0, this, [this]() {
            if (!m_widgetWindows.isEmpty())
                m_widgetWindows.first()->showWidgets();
        });
    }
}


CsoundQt::~CsoundQt()
{
    // This function is not called... see closeEvent()
}

void CsoundQt::showEvent(QShowEvent *event)
{
    StartupTiming::mark("CsoundQt::showEvent: begin");
    QMainWindow::showEvent(event);
    m_startupShown = true;
    // Breeze (and similar Linux styles) re-polish the tool/menu bars during
    // show(), giving them a light palette; re-assert the forced one afterwards
    // so the chrome honours the Colour theme. No-op for palette-driven styles.
    applyPaletteToChrome();
    // Re-apply the requested window size now that the window is actually shown.
    // A resize requested before the window is mapped is not always honoured by
    // the window manager/compositor, so this guarantees the requested size.
    if (m_pendingWindowSize.isValid()) {
        QSize target = m_pendingWindowSize;
        if (QScreen *scr = screen())
            target = target.boundedTo(scr->availableGeometry().size());
        m_pendingWindowSize = QSize();
        if (target.isValid() && target != size())
            resize(target);
    }
    // Arrange the panels once, on a first run without a saved layout. Done
    // after the window is shown so the dock sizes use the final geometry.
    if (m_applyDefaultDockLayout) {
        m_applyDefaultDockLayout = false;
        QTimer::singleShot(0, this, [this]{ applyDefaultDockLayout(); });
    }
    // Enforce the Widgets-before-Help tab order once, after the window (and any
    // restored dock layout) is in place, and remember the editor/dock ratio.
    if (!m_panelTabsOrdered) {
        m_panelTabsOrdered = true;
        QTimer::singleShot(0, this, [this]{
            ensurePanelTabOrder();
            recordRightDockRatio();
        });
    }
    // Start risset detection only once the window is actually shown, so its
    // external processes never delay startup. initRisset() is idempotent.
    if (!m_rissetInitialized)
        QTimer::singleShot(2000, this, [this]{ initRisset(); });
    // Audio/MIDI discovery also starts Csound and can block for a noticeable
    // time. Defer it until after the window is on screen; play() and configure()
    // call ensureAudioMidiDiscovery() if they need it earlier.
    if (!m_audioMidiDiscovered)
        QTimer::singleShot(1000, this, [this]{ ensureAudioMidiDiscovery(); });
    // If the help panel is already the active dock tab, visibilityChanged never
    // fires, so load the manual here. isVisible() is true for every member of a
    // tabified group, so check the active tab instead. loadHelpOnce() is
    // idempotent.
    if (!m_helpLoaded && isDockWidgetActive(this, helpPanel))
        QTimer::singleShot(0, this, [this]{ loadHelpOnce(); });
    // Offer files that a previous, abnormally terminated session left behind.
    // Deferred until the window is actually on screen so the dialog can be
    // centred on it.
    if (!m_recoveryChecked && !m_noRecovery)
        QTimer::singleShot(0, this, [this]{ checkForRecoveredFiles(); });
    StartupTiming::mark("CsoundQt::showEvent: end");
}

void CsoundQt::loadHelpOnce()
{
    if (m_helpLoaded || m_helpStartPage.isEmpty())
        return;
    m_helpLoaded = true;
    StartupTiming::mark("help: loadHelpOnce async begin");
    helpPanel->loadFileAsync(m_helpStartPage);
    StartupTiming::mark("help: loadHelpOnce async scheduled");
}

// Expands a leading "~" and normalises separators. QFile does not expand "~",
// so a path typed as "~/manual/site" would otherwise never be found.
static QString normalizedUserPath(QString path)
{
    path = path.trimmed();
    if (path.startsWith('~'_L1))
        path = QDir::homePath() + path.mid(1);
    return QDir::cleanPath(QDir::fromNativeSeparators(path));
}

// Where downloadManual() installs the manual. Kept in one place so that
// findManualDirectory() can still find an earlier download when no directory
// is configured (e.g. after the preferences were reset).
static QString downloadedManualDirectory()
{
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (dataPath.isEmpty())
        dataPath = QDir::home().filePath(".local/share");
    return QDir(dataPath).filePath("csoundqt/csound-manual");
}

// A directory is usable as a manual when it contains a landing page or the
// opcodes/ section (which is what opcode help needs). Some installs only have
// the latter at a location the user points at.
static bool isManualDirectory(const QString &dir)
{
    if (dir.isEmpty() || !QFileInfo(dir).isDir())
        return false;
    return QFile::exists(dir + "/index.html")
            || QFileInfo(dir + "/opcodes").isDir();
}

QString CsoundQt::findManualDirectory() const
{
    // An explicitly configured directory wins when it is a usable manual.
    const QString configured = normalizedUserPath(m_options->csdocdir);
    if (!configured.isEmpty()) {
        if (isManualDirectory(configured))
            return configured;
        qWarning() << "Not a Csound manual directory:" << configured;
    }

    // A manual downloaded by CsoundQt itself is preferred over system-wide
    // installs: it is the one the user asked for, and it stays usable when the
    // configured path is gone (e.g. after resetting the preferences).
    const QString downloadedDir = downloadedManualDirectory();
    if (isManualDirectory(downloadedDir)) {
        qDebug() << "Found downloaded manual in: " << downloadedDir;
        return downloadedDir;
    }

    QStringList possibleDirectories;
#if defined(Q_OS_WIN)
    // The Windows installer bundles the offline manual in <app>/doc/manual.
    possibleDirectories << initialDir + "/doc/manual";
#elif defined(FLATPAK_BUILD)
    // Csound manual is bundled with the flatpak in /app/share/manual
    possibleDirectories << "/app/share/manual";
#elif defined(Q_OS_MACOS)
    possibleDirectories << initialDir + QString("/../Frameworks/CsoundLib64.framework/Resources/Manual")
                        << initialDir + QString("/../Resources/Manual")
                        << "/Library/Frameworks/CsoundLib64.framework/Resources/Manual";
#else
    possibleDirectories << "/usr/share/doc/csound-manual/html"
                        << "/usr/share/doc/csound-doc/html"
                        << "/usr/local/share/doc/csound/html"
                        << QCoreApplication::applicationDirPath() + "/../share/doc/csound-manual/html"   // for transportable apps like AppImage and perhaps others
                        << QCoreApplication::applicationDirPath() + "/../share/doc/csound-doc/html";
#endif
    for (const QString &dir : possibleDirectories) {
        qDebug() << "Looking manual in: " << dir;
        if (isManualDirectory(dir)) {
            qDebug() << "Found manual in: " << dir;
            return dir;
        }
    }
    return QString();
}

void CsoundQt::applyManualDirectory(bool reload)
{
    const QString oldDir = helpPanel->docDir;
    const QString configured = normalizedUserPath(m_options->csdocdir);
    const QString docDir = findManualDirectory();
    helpPanel->docDir = docDir;

    // When the configured directory was used, store its expanded form so that
    // the rest of the application (e.g. opcode help) resolves it directly.
    if (!docDir.isEmpty() && docDir == configured)
        m_options->csdocdir = docDir;
    m_appliedCsdocdir = m_options->csdocdir;

    // Warn (non-modal banner) when the user set a directory that is not a
    // usable Csound manual instead of silently showing nothing.
    if (reload && !configured.isEmpty() && !isManualDirectory(configured)) {
        // Anchor to the active window so the banner is visible over the (modal)
        // settings dialog when Apply is used.
        QWidget *context = QApplication::activeWindow();
        Notification::showTransient(context ? context : this,
            tr("No Csound manual found in %1").arg(configured),
            tr("Csound Manual Path"), 8000);
    }

    if (QFile::exists(docDir + "/indexall.html"))
        m_helpStartPage = docDir + "/indexall.html";
    else if (QFile::exists(docDir + "/reference/opcodesReference.html"))
        m_helpStartPage = docDir + "/reference/opcodesReference.html";
    else if (QFile::exists(docDir + "/index.html"))
        m_helpStartPage = docDir + "/index.html";
    else
        m_helpStartPage.clear();

    // Keep whole-manual search in sync with the manual being displayed. The
    // roots are registered lazily and parsed on the first search.
    if (oldDir != docDir) {
        if (!oldDir.isEmpty())
            helpPanel->removeSearchRoot(oldDir);
        if (QFile::exists(docDir + "/search/search_index.json"))
            helpPanel->addSearchRoot(docDir, QString());
    }

    if (!reload)
        return;

    if (docDir.isEmpty() || m_helpStartPage.isEmpty()) {
        // The directory was cleared, is not a manual, or has no landing page:
        // empty the view instead of leaving the previous manual on screen.
        helpPanel->clear();
        m_helpLoaded = false;
        return;
    }

    // Load the manual now and bring the Help panel to the front, so setting the
    // directory gives immediate visible feedback even when Help was hidden.
    m_helpLoaded = true;
    helpPanel->loadFile(m_helpStartPage);
    helpPanel->setVisibleAndRaise(true);
}

void CsoundQt::initRisset()
{
    if (m_rissetInitialized || m_rissetDetecting)
        return;
    m_rissetInitialized = true;
    m_rissetDetecting = true;

    const bool regenerateOpcodes = m_rissetRegenerateOpcodes;
    m_rissetRegenerateOpcodes = false;

    // Risset detection spawns external processes (and may generate/fetch data),
    // so run it in the background and apply the results on the GUI thread once
    // it finishes. This keeps both startup and the UI responsive. The worker
    // only allocates a Risset and does not touch this CsoundQt instance, so
    // quitting while it runs cannot use freed memory.
    auto *watcher = new QFutureWatcher<Risset *>(this);
    connect(watcher, &QFutureWatcher<Risset *>::finished, this, [this, watcher]() {
        Risset *result = watcher->result();
        m_rissetDetecting = false;
        watcher->deleteLater();
        // The detector may finish while the main window is closing, after
        // closeEvent() has already destroyed the opcode tree.
        if (m_closing || m_opcodeTree == nullptr) {
            delete result;
            return;
        }
        risset = result;
        applyRisset();
    });
    watcher->setFuture(QtConcurrent::run([regenerateOpcodes]() -> Risset * {
        auto *r = new Risset();
        if (!r->isInstalled)
            return r;

        if (regenerateOpcodes && QFile::exists(r->rissetOpcodesXml)) {
            // Drop the old file so a failed regeneration cannot leave stale
            // opcodes from plugins that were removed.
            QFile::remove(r->rissetOpcodesXml);
        }
        if (regenerateOpcodes || !QFile::exists(r->rissetOpcodesXml)) {
            QDEBUG << "Regenerating opcodes.xml, path: " << r->rissetOpcodesXml;
            if (r->generateOpcodesXml() != RissetError::Ok)
                QDEBUG << "Could not generate opcodes.xml";
        }
        return r;
    }));
}

void CsoundQt::recheckRisset(bool regenerateOpcodes)
{
    if (m_rissetDetecting)
        return;
    // The plugin manager calls this after installing/removing plugins; the
    // runtime opcode signature list may have changed.
    OpcodeSignaturesDialog::invalidateCache();
    m_rissetRegenerateOpcodes = regenerateOpcodes;
    delete risset;
    risset = nullptr;
    m_rissetInitialized = false;
    m_rissetReady = false;
    initRisset();
}

bool CsoundQt::rissetIsInstalled() const
{
    return m_rissetReady && risset != nullptr && risset->isInstalled;
}

QString CsoundQt::rissetVersion() const
{
    return risset != nullptr ? risset->rissetVersion : QString();
}

void CsoundQt::applyRisset()
{
    if (m_closing || m_opcodeTree == nullptr)
        return;
    m_rissetReady = true;

    // Always start from the built-in opcodes. Detection is re-run after
    // plugins were installed or removed; without resetting, opcodes from
    // removed plugins would stay in the tree, and repeated refreshes would
    // append duplicate entries.
    m_opcodeTree->reload();
    m_opcodeTree->clearOpcodeNameCache();

    const bool installed = risset != nullptr && risset->isInstalled;
    if (installed) {
        const QString rissetOpcodesXml = risset->rissetOpcodesXml;
        if (!rissetOpcodesXml.isEmpty() && QFile::exists(rissetOpcodesXml)) {
            QDEBUG << "Parsing risset's opcodes.xml:" << rissetOpcodesXml;
            m_opcodeTree->parseOpcodesXml(rissetOpcodesXml);
            m_opcodeTree->sortOpcodes();
            risset->markOpcodeTree(m_opcodeTree);
        } else {
            QDEBUG << "Risset's opcodes.xml not found: " << rissetOpcodesXml;
        }
    }

    // Editors built their opcode set before risset was detected. Refresh the
    // cached names and rehighlight every open editor so external plugin
    // opcodes are coloured like the built-ins, and removed ones disappear.
    for (DocumentPage *page : documentPages) {
        if (page != nullptr)
            page->refreshOpcodeNames();
    }
    for (WidgetWindow *window : m_widgetWindows) {
        if (window != nullptr && window->page() != nullptr)
            window->page()->refreshOpcodeNames();
    }
    if (m_scratchPad != nullptr) {
        if (auto *editor = qobject_cast<LiveCodeEditor *>(m_scratchPad->widget()))
            editor->getDocumentView()->refreshOpcodeNames();
    }

    if (installed) {
        // Register risset's manual as a search root (parsed lazily on first search)
        const QString rissetSite = risset->rissetHtmlDocs.path();
        if (QFile::exists(rissetSite + "/search/search_index.json"))
            helpPanel->addSearchRoot(rissetSite, tr("Risset"));
    }

    emit rissetDetectionFinished();
}

void CsoundQt::applyThemeFromSystem(Qt::ColorScheme scheme)
{
    isDarkPalette = (scheme == Qt::ColorScheme::Dark);
    QDEBUG << "Dark: " << isDarkPalette << scheme;
    if (m_options->themeMode == "auto") {
        setColors( isDarkPalette ? "dark" : "light" );
    }
}

void CsoundQt::utilitiesMessageCallback(CSOUND *csound,
                                        int /*attr*/,
                                        const char *fmt,
                                        va_list args)
{
    DockConsole *console = (DockConsole *) csoundGetHostData(csound);
    QString msg;
    msg = msg.vasprintf(fmt, args);
    console->appendMessage(msg);
}

void CsoundQt::changePage(int index)
{
    // Previous page has already been destroyed here (if it was closed).
    // Remember this is called when opening, closing or switching tabs (including loading).
    // First thing to do is blank the HTML page to prevent misfired API calls.
    if (index < 0) { // No tabs left
        // qDebug() << "CsoundQt::changePage index < 0";
        updateReadOnlyIndicator();
        updatePluginDependencyBanner();
        updateRenderStatusForCurrentPage();
        return;
    }
    if (documentPages.size() > curPage
            && documentPages.size() > 0
            && documentPages[curPage]) {
#ifdef CSQT_DEBUGGER
        if (documentPages[curPage]->getEngine()->m_debugging) {
            stop(); // TODO How to better handle this rather than forcing stop?
        }
#endif
        disconnect(documentPages[curPage], SIGNAL(stopSignal()),0,0);
        auto page = documentPages[curPage];
        page->hideWidgets();
        if (!m_options->widgetsIndependent) {
            if (!m_detachedWidgetPages.contains(page)) {
                QRect panelGeometry = widgetPanel->geometry();
                if (!widgetPanel->isFloating()) {
                    panelGeometry.setX(-1);
                    panelGeometry.setY(-1);
                }
                widgetPanel->takeWidgetLayout(panelGeometry);
            }
        } else {
            page->setWidgetLayoutOuterGeometry(QRect());
        }
    }
    curPage = index;
    updateRenderStatusForCurrentPage();
    updatePerformanceInfo(nullptr);
    if (curPage >= 0 && curPage < documentPages.size() && documentPages[curPage] != NULL) {
        auto page = documentPages[curPage];
        setCurrentFile(page->getFileName());
        connectActions();
        //    documentPages[curPage]->passWidgetClipboard(m_widgetClipboard);
        if (!m_options->widgetsIndependent) {
            WidgetLayout *w = page->getWidgetLayout();
            if (m_detachedWidgetPages.contains(page)) {
                widgetPanel->hide();
            } else {
                widgetPanel->addWidgetLayout(w);
                setWidgetPanelGeometry();
            }
        } else {
            WidgetLayout *w = page->getWidgetLayout();
            w->adjustWidgetSize();
        }
        if (!page->getFileName().endsWith(".csd") && !page->getFileName().isEmpty()) {
            widgetPanel->hide();
        }
        else if (m_detachedWidgetPages.contains(page)) {
            widgetPanel->hide();
            page->showWidgets(showWidgetsAct->isChecked());
        }
        else {
            if (!m_options->widgetsIndependent) {
                page->showWidgets();
                widgetPanel->setVisible(showWidgetsAct->isChecked());
            }
            else {
                page->showWidgets(showWidgetsAct->isChecked());
            }
        }
        m_console->setWidget(page->getConsole());
        runAct->setChecked(page->isRunning());
        recAct->setChecked(page->isRecording());
        updateEvaluateAction();
        if (page->getFileName().endsWith(".csd")) {
            curCsdPage = curPage;
        }
        // From now on this is the document whose text changes are scanned on
        // the typing debounce; the others wait until they are shown again.
        m_scanService->setActiveSource(page);
        m_scanService->scanNow(page);
        m_inspector->setEmbeddedFiles(page->embeddedFileNames());
    }
#if defined(CSQT_QTHTML)
    if (!documentPages.isEmpty()) {
        updateHtmlView();
    }
#endif
    // set acceptsMidiCC for pages -  either all true, or only currrentPage true
    for (int i=0; i<documentPages.size(); i++ ) {
        if ( m_options->midiCcToCurrentPageOnly ) {
            if (i==curPage) {
                documentPages[i]->acceptsMidiCC = true;
            } else {
                documentPages[i]->acceptsMidiCC = false;
            }
        } else {
            documentPages[i]->acceptsMidiCC = true;
        }
    }
    updateReadOnlyIndicator();
    syncWidgetEditAction();
    updatePluginDependencyBanner();
}

void CsoundQt::pageLeft()
{
    if (curPage >= 1) {
        //changePage(curPage-1);
        documentTabs->setCurrentIndex(curPage-1);

    }
}

void CsoundQt::pageRight()
{
    if (curPage < documentPages.count()-1) {
        //changePage(curPage+1);
        documentTabs->setCurrentIndex(curPage+1);

    }
}

void CsoundQt::setWidgetTooltipsVisible(bool visible)
{
    documentPages[curPage]->showWidgetTooltips(visible ? WidgetTooltipMode::Full
                                                       : WidgetTooltipMode::Disabled);
}

void CsoundQt::closeExtraPanels()
{
    if (m_console->isVisible()) {
        m_console->hide();
        showConsoleAct->setChecked(false);
    } else if (helpPanel->isVisible()) {
        helpPanel->hide();
        showHelpAct->setChecked(false);
    }
}

void CsoundQt::openExample()
{
    QObject *sender = QObject::sender();
    if (sender == 0)
        return;
    QAction *action = static_cast<QAction *>(sender);
    loadFile(action->data().toString());
    //   saveAs();
}

void CsoundQt::statusBarMessage(QString message)
{
    statusBar()->showMessage(message.replace("<br />", " "));
}

void CsoundQt::showOpcodeSyntax(const QString &html)
{
    if (m_statusMessageLabel == nullptr)
        return;
    // A transient message (menu help, syntax check result, ...) hides the
    // normal widgets. Clear it so the signature becomes visible again.
    statusBar()->clearMessage();
    // The signature and the description share one status bar line.
    QString text = html;
    text.replace("<br />", " ");
    m_statusMessageLabel->setText(text);
    m_statusMessageLabel->show();
}

void CsoundQt::updateInspectorScope(int scopeLine)
{
    if (curPage < 0 || curPage >= documentPages.size())
        return;
    DocumentPage *page = documentPages[curPage];
    if (page == nullptr || sender() != page->getView())
        return; // a late debounce from a page the user has already left
    m_inspector->setCurrentScopeLine(scopeLine);
}

void CsoundQt::closeEvent(QCloseEvent *event)
{
    m_closing = true;
    if (m_renderPlaybackTimer != nullptr)
        m_renderPlaybackTimer->stop();
    if (m_renderPlayer != nullptr) {
        m_renderPlayer->stop();
        delete m_renderPlayer;
        m_renderPlayer = nullptr;
    }
    m_playingRenderFile.clear();
    // this->showNormal();  // Don't store full screen size in preferences
    qApp->processEvents();
    storeSettings();

    // Preset managers are top-level windows owned by widget layouts. Close
    // them before the documents/panels are torn down; otherwise they can
    // outlive their layout during the shutdown sequence.
    for (DocumentPage *page : std::as_const(documentPages)) {
        if (page != nullptr) {
            if (WidgetLayout *layout = page->getWidgetLayout())
                layout->closePresetsDialog();
        }
    }
    for (WidgetWindow *window : std::as_const(m_widgetWindows)) {
        if (window != nullptr && window->page() != nullptr) {
            if (WidgetLayout *layout = window->page()->getWidgetLayout())
                layout->closePresetsDialog();
        }
    }
    if (!m_virtualKeyboardPointer.isNull() && m_virtualKeyboard->isVisible()) {
        showVirtualKeyboard(false);
    }
    if (!m_tableEditorPointer.isNull() && m_tableEditor->isVisible()) {
        showTableEditor(false);
    }

    // These two give faster shutdown times as the panels don't have to be
    // called up as the tabs close
    showWidgetsAct->setChecked(false);
    // Using this block this causes HTML5 performance to leave a zombie,
    // not using it causes a crash on exit.
    while (!documentPages.isEmpty()) {
        if (!closeTab(true)) { // Don't ask for closing app
            event->ignore();
            return;
        }
    }
    foreach (QString tempFile, tempScriptFiles) {
        QDir().remove(tempFile);
    }
    // Detached widget-only documents own their engines and widget windows.
    m_closing = true;
    while (!m_widgetWindows.isEmpty()) {
        WidgetWindow *window = m_widgetWindows.takeFirst();
        removePlaybackTempFile(window->page());
        if (window->page()->isRunning())
            window->page()->stop();
        delete window;
    }
    // A normal quit leaves no playback copies behind.
    cleanupPlaybackTempFiles();
    showUtilities(false);  // Close utilities dialog if open
    delete helpPanel;
    // The render history and plugin manager are independent windows; close
    // them so that closing the main window still ends the application.
    if (m_renderHistoryDialog != nullptr)
        m_renderHistoryDialog->close();
    if (!m_pluginsDialog.isNull())
        m_pluginsDialog->close();
    //  delete closeTabButton;
    delete m_options;
    m_closing = true;
    widgetPanel->close();
    m_inspector->close();
    m_console->close();
    documentTabs->close();
    m_console->close();
    delete m_opcodeTree;
    m_opcodeTree = nullptr;
    // QWidget closes the window when closeEvent() returns; calling close() here
    // would re-enter this cleanup.
    event->accept();
}

void CsoundQt::newFile()
{
    if (m_fullKiosk && m_fullKioskReady)
        return;
    if (loadFile(":/default.csd") < 0) {
        return;
    }
    documentPages[curPage]->loadTextString(m_options->csdTemplate);
    documentPages[curPage]->setFileName("");
    setWindowModified(false);
    documentTabs->setTabIcon(curPage, QIcon());
    documentTabs->setTabText(curPage, "default.csd");
    connectActions();
}

void CsoundQt::open()
{
    if (m_fullKiosk)
        return;
    QStringList fileNames;
    bool widgetsVisible = widgetPanel->isVisible();
    if (widgetsVisible && widgetPanel->isFloating())
        widgetPanel->hide(); // Necessary for Mac, as widget Panel covers open dialog
    bool helpVisible = helpPanel->isVisible();
    if (helpVisible && helpPanel->isFloating())
        helpPanel->hide(); // Necessary for Mac, as widget Panel covers open dialog
    bool inspectorVisible = m_inspector->isVisible();
    if (inspectorVisible && m_inspector->isFloating())
        m_inspector->hide(); // Necessary for Mac, as widget Panel covers open dialog
    fileNames = QFileDialog::getOpenFileNames(this, tr("Open File"), lastUsedDir ,
                                              tr("Known Files (*.csd *.orc *.sco *.inc *.udo *.html);;Csound Files (*.csd *.orc *.sco *.inc *.udo);;HTML files (*.html);;All Files (*)",
                                                 "Be careful to respect spacing parenthesis and usage of punctuation"));
    //	if (widgetsVisible) {
    //		if (!m_options->widgetsIndependent) {
    //			//      widgetPanel->show();
    //		}
    //	}
    if (helpVisible)
        helpPanel->show();
    if (inspectorVisible)
        m_inspector->show();
    foreach (QString fileName, fileNames) {
        if (!fileName.isEmpty()) {
            loadFile(fileName);
        }
    }
}

void CsoundQt::reload()
{
    if (curPage < 0 || curPage >= documentPages.size())
        return;
    const QString fileName = documentPages[curPage]->getFileName();
    if (fileName.isEmpty()) {
        // There is no file on disk to reload. Keep the unsaved content.
        Notification::showTransient(this, tr("Save the document before reloading it"), 3000);
        return;
    }
    // Reload unconditionally: the user explicitly asked for the on-disk
    // version. Included files are rescanned as part of the same action.
    deleteTab();
    loadFile(fileName);
    m_scanService->reloadDependencies();
}

void CsoundQt::onExternalFileChanged(const QString &path)
{
    // Debounce: some editors (e.g. vim) fire multiple rapid signals for one save.
    if (m_pendingFileChanges.contains(path))
        return;
    m_pendingFileChanges.insert(path);

    QTimer::singleShot(300, this, [this, path]() {
        m_pendingFileChanges.remove(path);

        // If CsoundQt itself wrote this file, ignore the spurious inotify event.
        if (m_selfSavedPaths.remove(path))
            return;

        // Atomic-write editors (vim, emacs) delete-then-rename, which removes the
        // path from the watcher. Re-add it if the file is still there.
        if (QFile::exists(path))
            m_fileWatcher->addPath(path);

        // Find the document page that owns this file
        int pageIndex = -1;
        for (int i = 0; i < documentPages.size(); ++i) {
            if (documentPages[i]->getFileName() == path) {
                pageIndex = i;
                break;
            }
        }
        if (pageIndex == -1)
            return; // tab was already closed

        if (!QFile::exists(path)) {
            QMessageBox::information(this, tr("File Deleted"),
                tr("The file \"%1\" has been deleted or moved outside CsoundQt.")
                .arg(QFileInfo(path).fileName()));
            return;
        }

        // Read new content from disk
        QFile file(path);
        if (!file.open(QFile::ReadOnly))
            return;
        QStringDecoder decoder(QStringDecoder::Utf8);
        QString text = decoder(file.readAll());

        DocumentPage *doc = documentPages[pageIndex];
        if (doc->isModified()) {
            int ret = QMessageBox::question(
                this, tr("File Changed on Disk"),
                tr("The file \"%1\" has been modified on disk.\n"
                   "Do you want to reload it? Your unsaved changes will be lost.")
                .arg(QFileInfo(path).fileName()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (ret != QMessageBox::Yes)
                return;
        }

        doc->loadTextString(text);
        doc->setModified(false);

        if (!doc->isModified()) {
            statusBar()->showMessage(
                tr("File \"%1\" reloaded from disk.").arg(QFileInfo(path).fileName()), 3000);
        }
    });
}

void CsoundQt::showTabContextMenu(const QPoint &pos)
{
    int tabIndex = documentTabs->tabBar()->tabAt(pos);
    if (tabIndex < 0 || tabIndex >= documentPages.size())
        return;

    const QString filePath = documentPages[tabIndex]->getFileName();
    const bool hasRealFile = !filePath.isEmpty() && !filePath.startsWith(":/");

    QMenu menu;
    QAction *closeAct = menu.addAction(closeTabAct->icon(), tr("Close Tab"));
    closeAct->setShortcut(closeTabAct->shortcut());
    closeAct->setShortcutVisibleInContextMenu(true);
    menu.addSeparator();
    QAction *openFolderAct = menu.addAction(tr("Open Containing Folder"));
    openFolderAct->setEnabled(hasRealFile);

    QAction *chosen = menu.exec(documentTabs->tabBar()->mapToGlobal(pos));
    if (chosen == closeAct) {
        // Match the tab close button path: activate the clicked tab before
        // closing so curPage and the visible document stay in sync.
        documentTabs->setCurrentIndex(tabIndex);
        closeTab();
        return;
    }
    if (chosen != openFolderAct)
        return;

#if defined(Q_OS_MACOS)
    // Reveal and select the file in Finder
    qDebug().noquote() << "External open attempt: feature=open-folder mechanism=direct-exec"
                       << "program=open args=" << QStringList({"-R", QFileInfo(filePath).fileName()});
    const bool started = QProcess::startDetached("open", {"-R", filePath});
    qDebug() << "External open result: feature=open-folder mechanism=direct-exec result=" << started;
#elif defined(Q_OS_WIN)
    // Select the file in Explorer
    qDebug().noquote() << "External open attempt: feature=open-folder mechanism=direct-exec"
                       << "program=explorer.exe args=/select," << QFileInfo(filePath).fileName();
    const bool started = QProcess::startDetached("explorer.exe",
        {"/select,", QDir::toNativeSeparators(filePath)});
    qDebug() << "External open result: feature=open-folder mechanism=direct-exec result=" << started;
#else
    const QString dir = QFileInfo(filePath).absolutePath();
    // QDEBUG << "opening " << dir;
    if (!openUrlWithDiagnostics(u"open-folder"_s, QUrl::fromLocalFile(dir))) {
        qDebug() << "Failed to open directory:" << dir;
    }
#endif
}

void CsoundQt::openFromAction()
{
    QString fileName = static_cast<QAction *>(sender())->data().toString();
    openFromAction(fileName);
}

void CsoundQt::openFromAction(QString fileName)
{
    if (!fileName.isEmpty())
        loadFile(fileName);
}

bool CsoundQt::save()
{
    // A widget-only window has no editor to save. Ctrl+S there stores the
    // current widget values as a preset in its own .csd instead of writing the
    // unrelated editor tab.
    if (WidgetWindow *window = activeWidgetWindow()) {
        window->saveStateAsPreset();
        return true;
    }
    QString fileName = documentPages[curPage]->getFileName();
    if (fileName.isEmpty() || fileName.startsWith(":/examples/", Qt::CaseInsensitive)) {
        return saveAs();
    }
    else if (documentPages[curPage]->readOnly){
        if (saveAs()) {
            documentPages[curPage]->setReadOnly(false);
            updateReadOnlyIndicator();
            return true;
        }
        else {
            return false;
        }
    }
    else {
        return saveFile(fileName);
    }
}

void CsoundQt::copy()
{
    if (helpPanel->hasFocus()) {
        helpPanel->copy();
    }
    else if (m_console->widgetHasFocus()) {
        m_console->copy();
    }
    else {
        documentPages[curPage]->copy();
    }
}

void CsoundQt::cut()
{
    documentPages[curPage]->cut();
}

void CsoundQt::paste()
{
    documentPages[curPage]->paste();
}

void CsoundQt::undo()
{
    //  qDebug() << "CsoundQt::undo()";
    documentPages[curPage]->undo();
}

void CsoundQt::redo()
{
    documentPages[curPage]->redo();
}

DocumentView *CsoundQt::activeEditorView() const
{
    if (m_scratchPad != nullptr && m_scratchPad->widget() != nullptr
            && m_scratchPad->isAncestorOf(QApplication::focusWidget())) {
        if (auto *editor = qobject_cast<LiveCodeEditor *>(m_scratchPad->widget()))
            return editor->getDocumentView();
    }
    if (curPage >= 0 && curPage < documentPages.size())
        return documentPages[curPage]->getView();
    return nullptr;
}

void CsoundQt::comment()
{
    if (DocumentView *view = activeEditorView())
        view->comment();
}

void CsoundQt::tabsToSpaces()
{
    if (DocumentView *view = activeEditorView())
        view->tabsToSpaces();
}

void CsoundQt::killLine()
{
    if (DocumentView *view = activeEditorView())
        view->killLine();
}

void CsoundQt::killToEnd()
{
    if (DocumentView *view = activeEditorView())
        view->killToEnd();
}

void CsoundQt::duplicateLine()
{
    if (DocumentView *view = activeEditorView())
        view->duplicateLine();
}

void CsoundQt::moveLineUp()
{
    if (DocumentView *view = activeEditorView())
        view->moveLineUp();
}

void CsoundQt::moveLineDown()
{
    if (DocumentView *view = activeEditorView())
        view->moveLineDown();
}

void CsoundQt::toggleFold()
{
    if (DocumentView *view = activeEditorView())
        view->toggleFold();
}

void CsoundQt::foldAll()
{
    if (DocumentView *view = activeEditorView())
        view->foldAll();
}

void CsoundQt::unfoldAll()
{
    if (DocumentView *view = activeEditorView())
        view->unfoldAll();
}

void CsoundQt::scrollDown()
{
    if (DocumentView *view = activeEditorView())
        view->scrollLines(1);
}

void CsoundQt::scrollUp()
{
    if (DocumentView *view = activeEditorView())
        view->scrollLines(-1);
}

void CsoundQt::showWordOccurrences()
{
    if (DocumentView *view = activeEditorView())
        view->showWordOccurrences();
}

void CsoundQt::goBack()
{
    if (DocumentView *view = activeEditorView())
        view->goBackToPreviousPosition();
}

void CsoundQt::selectCurrentSection()
{
    if (static_cast<LiveCodeEditor *>(m_scratchPad->widget())->getDocumentView()->childHasFocus()) {
        static_cast<LiveCodeEditor *>(m_scratchPad->widget())
                ->getDocumentView()->getActiveSection();
        return;
    }
    if (curPage >= 0 && curPage < documentPages.size())
        documentPages[curPage]->getActiveSection();
}

void CsoundQt::evaluate(QString code)
{
    QString evalCode;
    if (code.isEmpty()) { //evaluate current selection in current document
        if (static_cast<LiveCodeEditor *>(m_scratchPad->widget())->getDocumentView()->childHasFocus()) {
            evalCode = static_cast<LiveCodeEditor *>(m_scratchPad->widget())->getDocumentView()->getActiveText();
        }
        else {
            evalCode = documentPages[curPage]->getActiveText();
            if (evalCode.count("\n") <= 1) {
                documentPages[curPage]->gotoNextRow();
            }
        }
    }
    else {
        evalCode = code;
    }
    if (evalCode.size() > 1) { // evalCode can be \n and that crashes csound...
        evaluateString(evalCode);
    }
}


void CsoundQt::evaluateCsound(QString code)
{
    documentPages[curPage]->sendCodeToEngine(code);
}

void CsoundQt::breakpointReached()
{
#ifdef CSQT_DEBUGGER
    Q_ASSERT(m_debugEngine);
    m_debugPanel->setVariableList(m_debugEngine->getVaribleList());
    m_debugPanel->setInstrumentList(m_debugEngine->getInstrumentList());
    documentPages[curPage]->getView()->m_mainEditor->setCurrentDebugLine(m_debugEngine->getCurrentLine());
#endif
}


void CsoundQt::evaluateString(QString evalCode)
{
    TREE *testTree = NULL;
    // An instrument event is a score statement when it starts with "i"
    // followed by whitespace and a number, a quoted instrument name, or a plain
    // instrument name. "i1 ..." is not accepted. This applies to both the
    // codepad and the main editor.
    static const QRegularExpression scoreEventRx(
                uR"(^\s*i\s+(?:-?\d+|[A-Za-z_]\w*|"[^"]*")(?:\s|$))"_s);
    const QStringList lines = evalCode.split('\n'_L1);
    bool anyLine = false;
    bool allEvents = true;
    for (const QString &line : lines) {
        if (line.trimmed().isEmpty())
            continue;
        anyLine = true;
        if (!scoreEventRx.match(line).hasMatch()) {
            allEvents = false;
            break;
        }
    }
    if (anyLine && allEvents) {
        sendEvent(curPage, evalCode);
        return;
    }
    // Keep the historical f-table/score-line detection for the main editor.
    if (QRegularExpression(uR"([if]\s*-*[0-9]+\s+[0-9]+\s+[0-9]+.*\n)"_s).match(evalCode).hasMatch()) {
        sendEvent(curPage, evalCode);
        return;
    }
    CSOUND *csound = getEngine(curPage)->getCsound();
    if (csound!=NULL) {
        testTree = csoundParseOrc(csound,evalCode.toLocal8Bit()); // return not NULL, if the code is valid
        if (testTree == NULL) {
            qDebug() << "Not Csound code or cannot compile";
        }
    }
    if (testTree) { // when the code is csound code, but with errors, send the event
        evaluateCsound(evalCode);
    }
}

void CsoundQt::setWidgetEditMode(bool active)
{
    // A Widget-Only window is a performance surface with editing interactions
    // intentionally removed. Ignore Ctrl+E there instead of applying it to the
    // main window's docked panel behind the widget window.
    if (activeWidgetWindow() != nullptr) {
        if (editAct != nullptr)
            editAct->setChecked(false);
        syncWidgetEditAction();
        return;
    }
    if (active && currentPageIsReadOnly()) {
        if (editAct != nullptr)
            editAct->setChecked(false);
        return;
    }
    if (active && !m_options->editModeWhilePlaying
            && curPage >= 0 && curPage < documentPages.size()
            && documentPages.at(curPage) != nullptr
            && documentPages.at(curPage)->isRunning()) {
        if (editAct != nullptr)
            editAct->setChecked(false);
        QWidget *context = widgetPanel;
        if (WidgetLayout *layout = documentPages.at(curPage)->getWidgetLayout())
            context = layout;
        Notification::showTransient(context, tr("Edit mode disabled while playing"), 2000);
        return;
    }
    for (QAction *action : {alignLeftAct, alignRightAct, alignTopAct, alignBottomAct,
                             sendToBackAct, sendBackwardAct, bringForwardAct,
                             sendToFrontAct}) {
        if (action != nullptr)
            action->setEnabled(active);
    }
    for (int i = 0; i < documentPages.size(); i++) {
        documentPages[i]->setWidgetEditMode(active);
    }
    if (active) {
        statusBar()->showMessage(
                    tr("To add a widget: press N or double-click on the widget panel"),
                    8000);
    }
    syncWidgetEditAction();
    onFocusChanged(nullptr, QApplication::focusWidget());
}

void CsoundQt::onFocusChanged(QWidget *old, QWidget *now)
{
    Q_UNUSED(old);
    // Alt+Left nudges the widget selection while the widget panel has focus, so
    // the editor's "Go Back" shortcut is only active elsewhere. This applies to
    // both the docked panel and a Widget-Only window's panel.
    WidgetLayout *activeLayout = activeWidgetLayout();
    syncWidgetKeyboardShortcutsOverlayAction();
    bool focusInWidgetPanel = false;
    if (now != nullptr) {
        if (widgetPanel != nullptr
                && (now == widgetPanel || widgetPanel->isAncestorOf(now))) {
            focusInWidgetPanel = true;
        }
        if (!focusInWidgetPanel && activeLayout != nullptr) {
            focusInWidgetPanel = now == activeLayout || activeLayout->isAncestorOf(now);
            if (!focusInWidgetPanel) {
                for (QWidget *ancestor = activeLayout->parentWidget();
                     ancestor != nullptr; ancestor = ancestor->parentWidget()) {
                    if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
                        focusInWidgetPanel = now == scrollArea
                                || scrollArea->isAncestorOf(now);
                        break;
                    }
                }
            }
        }
    }
    if (goBackAct)
        goBackAct->setEnabled(!focusInWidgetPanel);
    if (newWidgetAct != nullptr && qobject_cast<QMenu *>(now) == nullptr) {
        const bool editModeActive = activeLayout != nullptr
                && activeLayout->isEditMode();
        newWidgetAct->setEnabled(focusInWidgetPanel && editModeActive);
    }
    // The Edit Mode action is shared by the editor window and Widget-Only
    // windows; reflect the panel that actually owns the focus.
    if (now != nullptr || activeLayout != nullptr)
        syncWidgetEditAction();
}

void CsoundQt::duplicate()
{
    qDebug() << "CsoundQt::duplicate()";
    if (WidgetLayout *layout = activeWidgetLayout())
        layout->duplicate();
}

void CsoundQt::toggleLockedWidgets()
{
    if (WidgetLayout *layout = activeWidgetLayout())
        layout->toggleSelectedWidgetsLocked();
}

void CsoundQt::testAudioSetup()
{
    qDebug() << "CsoundQt::testAudioSetup";
    // The audio test runs in its own widget-only window and does not change
    // the main window's documents or layout.
    openWidgetWindow(":/AudioMidiTest.csd", false, true);
}

WidgetWindow *CsoundQt::openWidgetWindow(const QString &fileName, bool readOnly,
                                         bool autoPlay)
{
    // Full kiosk mode owns exactly one user file. Internal resources (the
    // audio/MIDI test) may still use a widget window.
    if (m_fullKiosk && m_fullKioskReady && !fileName.startsWith(':'_L1))
        return nullptr;
    // Reuse an already open widget-only document.
    const QString key = documentPathKey(fileName);
    for (WidgetWindow *existing : m_widgetWindows) {
        if (existing->fileName() == fileName
                || documentPathKey(existing->fileName()) == key) {
            existing->showWidgets();
            if (autoPlay)
                playDetached(existing->page());
            return existing;
        }
    }

    QFile file(fileName);
    if (!file.open(QFile::ReadOnly)) {
        QMessageBox::warning(this, tr("CsoundQt"),
                             tr("Cannot read file %1:\n%2.")
                             .arg(fileName, file.errorString()));
        return nullptr;
    }
    QStringDecoder decoder(QStringDecoder::Utf8);
    QString text = decoder(file.readAll());
    text.replace("\r\n", "\n");
    text.replace('\r'_L1, '\n'_L1);
    bool graphMigrated = false;
    QString graphMigrationError;
    text = migrateGraphWidgetsOnLoad(fileName, text,
                                     &graphMigrated, &graphMigrationError);
    WidgetWindow *window = openWidgetWindowFromText(
                fileName, text, readOnly, autoPlay, false, readOnly);
    if (window != nullptr) {
        if (graphMigrated) {
            Notification::showTransient(
                        window,
                        tr("Deprecated Graph widgets were migrated to "
                           "TablePlot, Spectrograph or Scope widgets. "
                           "Save the document to keep the changes."), 7000);
        } else if (!graphMigrationError.isEmpty()) {
            Notification::showTransient(
                        window,
                        tr("Could not migrate deprecated Graph widgets: %1")
                            .arg(graphMigrationError.left(300)), 10000);
        }
    }
    return window;
}

WidgetWindow *CsoundQt::openWidgetWindowFromText(const QString &fileName,
                                                 const QString &text,
                                                 bool readOnly, bool autoPlay,
                                                 bool canReturnToNormalMode,
                                                 bool editorReadOnly)
{
    auto *window = new WidgetWindow(this, fileName, text, readOnly,
                                    canReturnToNormalMode, editorReadOnly);
    m_widgetWindows.append(window);
    connect(window, &WidgetWindow::closed, this, &CsoundQt::removeWidgetWindow);
    window->showWidgets();
    syncWidgetEditAction();
    if (autoPlay)
        playDetached(window->page());
    return window;
}

void CsoundQt::switchWidgetWindowToEditor(WidgetWindow *window)
{
    if (m_fullKiosk)
        return;
    if (window == nullptr || !window->canReturnToNormalMode())
        return;
    DocumentPage *page = window->page();
    if (page == nullptr)
        return;

    const QString fileName = window->fileName();
    const QString text = page->getFullText();
    const bool readOnly = page->isEditorReadOnly();
    const bool saveReadOnly = page->readOnly;
    const bool modified = page->isModified();

    if (page->isRunning())
        page->stop();
    removePlaybackTempFile(page);

    // makeNewPage() bypasses the normal-open guard, so the editor can be
    // created before the Widget-Only window is removed. If creating the tab fails,
    // the widget window stays alive.
    const int index = makeNewPage(fileName, text, true, -1, readOnly);
    if (index < 0) {
        window->show();
        return;
    }
    // Preserve the save-protection flag (e.g. an example file) without making
    // the restored editor read-only.
    documentPages[index]->readOnly = saveReadOnly;
    if (modified)
        documentPages[index]->setModified(true);

    window->hide();
    m_widgetWindows.removeAll(window);
    window->deleteLater();

    // The widget-only window owned the active/focused state. Bring the editor
    // window back to the foreground and explicitly focus the restored editor
    // view: activating the window alone leaves focus on a toolbar button (or
    // no widget at all), so there is no text cursor and key events do not
    // reach the editor.
    bringMainWindowToFront();
    if (index >= 0 && index < documentPages.size()) {
        DocumentPage *editorPage = documentPages.at(index);
        editorPage->setEditorFocus();
        // Window activation can be asynchronous on Wayland: re-assert the
        // editor focus once the old window is gone so the text caret and key
        // input are back in the editor.
        QPointer<DocumentPage> pageGuard(editorPage);
        QTimer::singleShot(0, this, [pageGuard]() {
            if (pageGuard == nullptr || pageGuard->getView() == nullptr)
                return;
            if (pageGuard->getView()->window() == QApplication::activeWindow())
                pageGuard->setEditorFocus();
        });
    }
    syncWidgetEditAction();
}

void CsoundQt::bringMainWindowToFront()
{
    if (isMinimized())
        showNormal();
    show();
    raise();
    activateWindow();
}

void CsoundQt::syncWidgetEditAction()
{
    if (editAct == nullptr)
        return;
    if (activeWidgetWindow() != nullptr) {
        editAct->setEnabled(false);
        editAct->setChecked(false);
        for (QAction *action : {alignLeftAct, alignRightAct, alignTopAct, alignBottomAct,
                                 sendToBackAct, sendBackwardAct, bringForwardAct,
                                 sendToFrontAct}) {
            if (action != nullptr)
                action->setEnabled(false);
        }
        return;
    }
    DocumentPage *page = getCurrentDocumentPage();
    WidgetLayout *layout = page != nullptr ? page->getWidgetLayout() : nullptr;
    const bool canEdit = page != nullptr && !page->isEditorReadOnly();
    editAct->setEnabled(canEdit);
    if (!canEdit) {
        editAct->setChecked(false);
    } else if (layout != nullptr) {
        editAct->setChecked(layout->isEditMode());
    }
    const bool editActive = layout != nullptr && layout->isEditMode() && canEdit;
    for (QAction *action : {alignLeftAct, alignRightAct, alignTopAct, alignBottomAct,
                             sendToBackAct, sendBackwardAct, bringForwardAct,
                             sendToFrontAct}) {
        if (action != nullptr)
            action->setEnabled(editActive);
    }
}

void CsoundQt::toggleWidgetsDockMode()
{
    if (m_fullKiosk || activeWidgetWindow() != nullptr)
        return;
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;
    if (m_detachedWidgetPages.contains(page))
        attachWidgetsForPage(page);
    else
        detachWidgetsForPage(page);
}

void CsoundQt::toggleWidgetOnlyMode()
{
    // Full kiosk mode is deliberately one-way: the .csd is the application.
    if (m_fullKiosk)
        return;

    // A widget window has focus: go back to the editor if this window was
    // created by the user and therefore may be left.
    if (WidgetWindow *window = activeWidgetWindow()) {
        if (window->canReturnToNormalMode())
            switchWidgetWindowToEditor(window);
        return;
    }

    // Otherwise the editor is active: create a Widget-Only window from it.
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;
    const QString fileName = page->getFileName();
    if (!fileName.isEmpty()
            && !fileName.endsWith(".csd"_L1, Qt::CaseInsensitive)) {
        // Only complete CSD documents can be opened in Widget-Only mode.
        return;
    }
    openCurrentInWidgetOnlyMode();
}

void CsoundQt::openCurrentInWidgetOnlyMode()
{
    if (m_fullKiosk)
        return;
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;

    const QString fileName = page->getFileName();
    if (!fileName.isEmpty() && !fileName.startsWith(":/"_L1)) {
        const QString key = documentPathKey(fileName);
        for (WidgetWindow *window : m_widgetWindows) {
            if (window != nullptr
                    && documentPathKey(window->fileName()) == key) {
                window->showWidgets();
                QMessageBox::information(
                            this, tr("CsoundQt"),
                            tr("\"%1\" is already open in Widget-Only mode.")
                            .arg(QFileInfo(fileName).fileName()));
                return;
            }
        }
    }

    // Build the widget-only document from the live editor buffer first. Only
    // close the editor after the new window was created successfully.
    const QString fullText = page->getFullText();
    const bool readOnly = page->readOnly;
    const bool editorReadOnly = page->isEditorReadOnly();
    if (page->isRunning())
        page->stop();
    removePlaybackTempFile(page);

    WidgetWindow *window = openWidgetWindowFromText(fileName, fullText, readOnly,
                                                    false, true, editorReadOnly);
    if (window == nullptr)
        return;

    const int index = documentPages.indexOf(page);
    if (index < 0)
        return;
    m_detachedWidgetPages.remove(page);
    deleteTab(index);
    if (documentPages.isEmpty()) {
        newFile();
    } else {
        changePage(curPage);
    }
}

WidgetWindow *CsoundQt::activeWidgetWindow() const
{
    QWidget *active = QApplication::activeWindow();
    const bool usingFocusFallback = active == nullptr;
    if (active == nullptr)
        active = QApplication::focusWidget();
    if (active == nullptr)
        return nullptr;
    for (WidgetWindow *window : m_widgetWindows) {
        if (window == nullptr || window->page() == nullptr)
            continue;
        if (usingFocusFallback && !window->isVisible())
            continue;
        WidgetLayout *layout = window->page()->getWidgetLayout();
        if (window == active
                || (layout != nullptr
                    && (layout == active || layout->isAncestorOf(active)))) {
            return window;
        }
    }
    return nullptr;
}

WidgetLayout *CsoundQt::activeWidgetLayout()
{
    if (WidgetWindow *window = activeWidgetWindow()) {
        if (DocumentPage *page = window->page()) {
            if (WidgetLayout *layout = page->getWidgetLayout())
                return layout;
        }
    }
    if (DocumentPage *page = getCurrentDocumentPage())
        return page->getWidgetLayout();
    return nullptr;
}

DocumentPage *CsoundQt::activeDocumentPage()
{
    if (WidgetWindow *window = activeWidgetWindow()) {
        if (DocumentPage *page = window->page())
            return page;
    }
    return getCurrentDocumentPage();
}

void CsoundQt::syncWidgetKeyboardShortcutsOverlayAction()
{
    if (toggleWidgetKeyboardShortcutsOverlayAct == nullptr)
        return;
    WidgetLayout *layout = activeWidgetLayout();
    const bool checked = layout != nullptr
            && layout->widgetKeyboardShortcutsOverlayVisible();
    if (toggleWidgetKeyboardShortcutsOverlayAct->isChecked() == checked)
        return;
    QSignalBlocker blocker(toggleWidgetKeyboardShortcutsOverlayAct);
    toggleWidgetKeyboardShortcutsOverlayAct->setChecked(checked);
}

void CsoundQt::removeWidgetWindow(WidgetWindow *window)
{
    if (window == nullptr || !m_widgetWindows.contains(window))
        return;
    m_widgetWindows.removeAll(window);
    removePlaybackTempFile(window->page());
    window->deleteLater();
}

bool CsoundQt::playDetached(DocumentPage *page)
{
    if (page == nullptr)
        return false;

    ensureAudioMidiDiscovery();
    if (!m_realtimeAudioValidated) {
        const QString problem = validateRealtimeAudioSettings();
        if (!problem.isEmpty()) {
            showInvalidAudioSettings(problem);
            return false;
        }
        m_realtimeAudioValidated = true;
    }

    const QString fileName = page->getFileName();
    if (!fileName.isEmpty() && !fileName.startsWith(':'_L1)
            && fileName.contains('/'_L1)) {
        QDir::setCurrent(QFileInfo(fileName).absolutePath());
    }

    // Stop the previous performance *before* writing the new session copy:
    // stopAll() also removes the playback temp files, and doing it afterwards
    // would delete the file we are about to play.
    if (!m_options->simultaneousRun)
        stopAll();

    // A detached page is never saved to its source file by the main window, so
    // play a session copy of its current text (including widget changes).
    const QString tempPath = writePlaybackTempFile(page, fileName);
    if (tempPath.isEmpty()) {
        QMessageBox::critical(this, tr("CsoundQt"),
                              tr("Error creating temporary file."),
                              QMessageBox::Ok);
        return false;
    }
    const QString previousTemp = m_playbackTempFiles.value(page);
    if (!previousTemp.isEmpty() && previousTemp != tempPath)
        QFile::remove(previousTemp);
    m_playbackTempFiles.insert(page, tempPath);

    m_options->docName = fileName.isEmpty() ? tempPath : fileName;
    m_options->documentDir = performedDocumentDirectory(fileName);
    m_options->fileName1 = tempPath;
    m_options->fileName2 = page->getCompanionFileName();
    m_options->rt = true;
    m_options->csdSetsDbfs32768 = CsoundOptions::textSetsDbfs32768(
                page->getBasicText(), page->getOptionsText());

    const int ret = page->play(m_options);
    if (ret == 0)
        m_virtualMidiTargetPage = page;
    if (ret != 0)
        removePlaybackTempFile(page);
    // The main window's Run action reflects its own document; the detached
    // window has its own Run button.
    for (WidgetWindow *window : m_widgetWindows) {
        if (window->page() == page)
            window->setPlaying(ret == 0);
    }
    return ret == 0;
}

void CsoundQt::stopDetached(DocumentPage *page)
{
    if (page == nullptr)
        return;
    if (page->isRunning())
        page->stop();
    removePlaybackTempFile(page);
    for (WidgetWindow *window : m_widgetWindows) {
        if (window->page() == page)
            window->setPlaying(false);
    }
}

void CsoundQt::playWidgetWindows()
{
    for (WidgetWindow *window : m_widgetWindows)
        playDetached(window->page());
}

bool CsoundQt::renderWidgetsToPng(const QString &csdPath, const QString &pngPath)
{
    const QString key = documentPathKey(csdPath);
    WidgetWindow *window = nullptr;
    for (WidgetWindow *candidate : std::as_const(m_widgetWindows)) {
        if (candidate != nullptr
                && documentPathKey(candidate->fileName()) == key) {
            window = candidate;
            break;
        }
    }
    if (window == nullptr)
        window = openWidgetWindow(csdPath, true);
    if (window == nullptr || window->page() == nullptr)
        return false;
    WidgetLayout *layout = window->page()->getWidgetLayout();
    if (layout == nullptr)
        return false;

    // The panel must be shown for QML-backed widgets to paint. Only the widget
    // window is needed; the main editor window stays hidden for this debug run.
    window->showWidgets();
    layout->show();
    QCoreApplication::processEvents();

    // Render the panel at the size stored in the <bsbPanel> block, not the
    // smaller area that adjustLayoutSize() derives from the visible widgets.
    const QRect outer = layout->getOuterGeometry();
    if (outer.width() > 0 && outer.height() > 0)
        layout->resize(outer.size());
    layout->update();
    QCoreApplication::processEvents();

    const QPixmap pixmap = layout->grab();
    if (pixmap.isNull()) {
        qWarning() << "Could not render widget panel of" << csdPath;
        return false;
    }
    if (!pixmap.save(pngPath, "PNG")) {
        qWarning() << "Could not write widget panel image" << pngPath;
        return false;
    }
    qInfo().noquote() << "Rendered widget panel to" << pngPath;
    return true;
}

void CsoundQt::checkSyntaxMenuAction()
{
    bool prev = m_options->checkSyntaxOnly;
    m_options->checkSyntaxOnly = true;
    play();
    m_options->checkSyntaxOnly = prev;
}

void CsoundQt::tabMoved(int to, int from)  // arguments should be from, but probably the other (counter-)moving tab is reported here, not the one that is dragged
{
    qDebug() << "Tab moved from " << from << " to: " << to;
    if (to<0 || to>=documentPages.count() || from<0 || from>=documentPages.count() ) {
        qDebug() << "Tab index out of range";
        return;
    }
    std::swap( documentPages[to], documentPages[from] );
    curPage = to;
    changePage(to);
}

void CsoundQt::openExamplesFolder()
{
    QUrl examplePath = QUrl::fromLocalFile(QFileInfo(getExamplePath("")).absoluteFilePath());
    openUrlWithDiagnostics(u"examples-folder"_s, examplePath);
}

bool CsoundQt::currentPageIsReadOnly() const
{
    return curPage >= 0 && curPage < documentPages.size()
            && documentPages.at(curPage) != nullptr
            && documentPages.at(curPage)->isEditorReadOnly();
}

void CsoundQt::updateReadOnlyIndicator()
{
    if (readonlyLabel == nullptr)
        return;
    const bool readOnly = currentPageIsReadOnly();
    readonlyLabel->setVisible(readOnly);
    if (editAct != nullptr) {
        if (readOnly) {
            if (editAct->isChecked()) {
                editAct->setChecked(false);
                setWidgetEditMode(false);
            }
            editAct->setEnabled(false);
        } else {
            editAct->setEnabled(true);
        }
    }
}

void CsoundQt::setLineAndColumn(int line, int column)
{
    QString labelText = QString::number(line) + ":";
    if (column > 80) {
        // Keep the warning colour for lines longer than 80 columns.
        labelText += QString("<span style='color:red;'><b>%1</b></span>")
                .arg(column);
    } else {
        labelText += QString::number(column);
    }
    lineAndColumnLabel->setText(labelText);
}

void CsoundQt::updatePerformanceInfo(DocumentPage *page)
{
    if (performanceInfoLabel == nullptr)
        return;
    const auto hideInfo = [this]() {
        performanceInfoLabel->hide();
        if (m_recordingStatusWidget != nullptr)
            m_recordingStatusWidget->hide();
    };
    if (page == nullptr) {
        if (curPage < 0 || curPage >= documentPages.size()) {
            hideInfo();
            return;
        }
        page = documentPages[curPage];
    }
    if (page == nullptr || !page->isRunning()) {
        hideInfo();
        return;
    }
    CsoundEngine *engine = page->getEngine();
    if (engine == nullptr) {
        hideInfo();
        return;
    }
    const int sampleRate = engine->currentSampleRate();
    const int inputChannels = engine->currentChannels(true);
    const int outputChannels = engine->currentChannels(false);
    const int ksmps = engine->currentKsmps();
    if (sampleRate <= 0 || ksmps <= 0) {
        hideInfo();
        return;
    }

    QString family = m_options->font;
    if (family.isEmpty())
        family = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    family.replace('&'_L1, u"&amp;"_s);
    family.replace('<'_L1, u"&lt;"_s);
    family.replace('>'_L1, u"&gt;"_s);
    family.replace('\''_L1, u"&#39;"_s);
    const char *color = isDarkPalette
            ? PERFORMANCE_INFO_COLOR_DARK : PERFORMANCE_INFO_COLOR_LIGHT;
    const QString valueStyle = u"font-family:'%1'; color:%2;"_s
            .arg(family, QLatin1String(color));
    performanceInfoLabel->setText(
                QStringLiteral("&nbsp;|&nbsp;sr: <span style=\"%1\">%2</span>"
                               "&nbsp;|&nbsp;channels: <span style=\"%1\">%3</span>"
                               "/<span style=\"%1\">%4</span>"
                               "&nbsp;|&nbsp;ksmps: <span style=\"%1\">%5</span>")
                .arg(valueStyle).arg(sampleRate).arg(inputChannels)
                .arg(outputChannels).arg(ksmps));
    performanceInfoLabel->show();
    const QString elapsed = recordingElapsedTime(page);
    if (m_recordingStatusWidget != nullptr && m_recordingTimeLabel != nullptr) {
        if (!elapsed.isEmpty()) {
            m_recordingTimeLabel->setText(elapsed);
            m_recordingStatusWidget->show();
        } else {
            m_recordingStatusWidget->hide();
        }
    }
}

QString CsoundQt::getSaveFileName()
{
    bool widgetsVisible = widgetPanel->isVisible();
    if (widgetsVisible && widgetPanel->isFloating())
        widgetPanel->hide(); // Necessary for Mac, as widget Panel covers open dialog
    bool helpVisible = helpPanel->isVisible();
    if (helpVisible && helpPanel->isFloating())
        helpPanel->hide(); // Necessary for Mac, as widget Panel covers open dialog
    bool inspectorVisible = m_inspector->isVisible();
    if (inspectorVisible && m_inspector->isFloating())
        m_inspector->hide(); // Necessary for Mac, as widget Panel covers open dialog
    QString name = documentPages[curPage]->getFileName();
    // A resource path (":/...") is not a writable location, and a recovered
    // document only has a bare temporary name. Both fall back to the last used
    // directory below.
    const bool hasRealPath = !name.isEmpty() && !name.startsWith(":/"_L1);
    // A recovered document has no file on disk, but its old temporary name is
    // a useful default for Save As.
    if (name.isEmpty())
        name = documentPages[curPage]->getTemporaryName();
    // Start next to the file being saved, not in whatever directory was used
    // last. Otherwise switching back to an older tab would propose the wrong
    // directory.
    QString dir = hasRealPath ? QFileInfo(name).absolutePath() + '/'_L1
                              : lastUsedDir;
    dir += name.mid(name.lastIndexOf("/") + 1);
    QString fileName = QFileDialog::getSaveFileName(
                this, tr("Save File As"), dir,
                tr("Known Files (*.csd *.orc *.sco *.udo *.html);;"
                   "Csound Files (*.csd *.orc *.sco *.udo *.inc);;"
                   "Html files (*.html);;All Files (*)",
                   "Be careful to respect spacing parenthesis and usage of punctuation"));
    if (widgetsVisible) {
        if (!m_options->widgetsIndependent) {
            widgetPanel->show(); // Necessary for Mac, as widget Panel covers open dialog
        }
    }
    if (helpVisible)
        helpPanel->show(); // Necessary for Mac, as widget Panel covers open dialog
    if (inspectorVisible)
        m_inspector->show(); // Necessary for Mac, as widget Panel covers open dialog
    if (fileName.isEmpty())
        return QString("");
    if (isOpen(fileName) != -1 && isOpen(fileName) != curPage) {
        QMessageBox::critical(this, tr("CsoundQt"),
                              tr("The file is already open in another tab.\nFile not saved!"),
                              QMessageBox::Ok | QMessageBox::Default);
        return QString("");
    }
    if (fileName.isEmpty()) {
        fileName = name;
    }
    if (!fileName.contains(".")) {
        fileName += ".csd";
    }
    return fileName;
}


void CsoundQt::deleteTab(int index)
{
    if (index == -1) {
        index = curPage;
    }
    DocumentPage *d = documentPages[index];
    if (d->isRunning())
        d->stop();
    discardRenderStatus(d);
    removePlaybackTempFile(d);
    midiHandler->removeListener(d);
    if (!m_options->widgetsIndependent) {
        if (!m_detachedWidgetPages.contains(d)) {
            QRect panelGeometry = widgetPanel->geometry();
            if (!widgetPanel->isFloating()) {
                panelGeometry.setX(-1);
                panelGeometry.setY(-1);
            }
            widgetPanel->takeWidgetLayout(panelGeometry);
        }
        m_detachedWidgetPages.remove(d);
    }
    documentTabs->widget(index)->clearFocus();
    // Stop watching the file before the document is destroyed
    const QString watchedPath = d->getFileName();
    if (!watchedPath.isEmpty() && !watchedPath.startsWith(":/"))
        m_fileWatcher->removePath(watchedPath);
    documentPages.remove(index);
    documentTabs->removeTab(index);
    delete d;
    if (curPage >= documentPages.size()) {
        curPage = documentPages.size() - 1;
    }
    if (curPage < 0)
        curPage = 0; // deleting the document page decreases curPage, so must check
}

QStringList CsoundQt::configuredIncludePaths() const
{
    if (!m_options->incdirActive)
        return QStringList();
    return IncludeCache::splitPathList(m_options->incdir);
}

void CsoundQt::ensureAudioMidiDiscovery()
{
    if (m_audioMidiDiscovered)
        return;
    m_audioMidiDiscovered = true;

    // Csound's module list cannot change while the process is running, so it
    // is queried once for the session.
    if (m_configlists.rtAudioNames.isEmpty()) {
        m_configlists.refreshModules();
        if (!m_configlists.refreshModulesError.isEmpty()) {
            Notification::showTransient(
                        this,
                        tr("Could not query Csound audio/MIDI modules: %1")
                            .arg(m_configlists.refreshModulesError.left(300)),
                        8000);
        }
    }

    // Use the platform's preferred realtime audio module when there is no
    // saved choice or the saved module is not available in this Csound build.
    if (m_options->rtAudioModule.isEmpty()
            || !m_configlists.rtAudioNames.contains(m_options->rtAudioModule)) {
        m_options->rtAudioModule = m_configlists.defaultAudioModule();
    }

    // Needed for the default "Device" channels setup method even when the
    // settings dialog is never opened. Also move away from generic "dac"/"adc"
    // defaults to the first concrete device of the selected backend.
    const QPair<QList<AudioDeviceInfo>, QList<AudioDeviceInfo>> audioGroups =
            m_configlists.audioDeviceGroups(m_options->rtAudioModule);
    auto resolveDevice = [&](QString &device, bool isOutput,
                             const QList<AudioDeviceInfo> &devices) {
        if (device.isEmpty())
            return; // explicit No Input / No Output
        if (device.contains('*'_L1)
                || device.endsWith(":null"_L1)
                || device == "dac:system:playback_"_L1
                || device == "adc:system:capture_"_L1) {
            return;
        }
        for (const AudioDeviceInfo &candidate : devices) {
            if (candidate.id == device || candidate.name == device)
                return;
        }
        device = ConfigLists::defaultAudioDeviceId(m_options->rtAudioModule,
                                                   isOutput, devices);
    };
    resolveDevice(m_options->rtOutputDevice, true, audioGroups.second);
    resolveDevice(m_options->rtInputDevice, false, audioGroups.first);
    const int outputChannels = m_configlists.audioDeviceChannels(
                m_options->rtAudioModule, m_options->rtOutputDevice, true, &audioGroups.second);
    const int inputChannels = m_configlists.audioDeviceChannels(
                m_options->rtAudioModule, m_options->rtInputDevice, false, &audioGroups.first);
    m_options->deviceNumChannels = outputChannels >= 0 ? outputChannels : 2;
    m_options->deviceNumInputChannels = inputChannels >= 0 ? inputChannels : 2;

    // Fixed-rate backends need their current server rate when a performance
    // starts. Query it with the rest of discovery so that Ctrl+R does not have
    // to probe it on the first run.
    if (m_configlists.isFixedSamplerateBackend(m_options->rtAudioModule)) {
        if (ConfigLists::isPerDeviceSamplerateBackend(m_options->rtAudioModule)) {
            if (!m_options->rtOutputDevice.isEmpty()) {
                m_configlists.deviceSamplerate(m_options->rtAudioModule,
                                               m_options->rtOutputDevice, true);
            }
        } else {
            m_configlists.backendSamplerate(m_options->rtAudioModule);
        }
    }

    updatePlayRenderStatusTips();
}

void CsoundQt::setupEnvironment()
{
    if (m_options->sadirActive){
        int ret = csoundSetGlobalEnv("SADIR", m_options->sadir.toLocal8Bit().constData());
        if (ret != 0) {
            qDebug() << "CsoundEngine::runCsound() Error setting SADIR";
        }
    }
    else {
        csoundSetGlobalEnv("SADIR", "");
    }
    if (m_options->ssdirActive){
        int ret = csoundSetGlobalEnv("SSDIR", m_options->ssdir.toLocal8Bit().constData());
        if (ret != 0) {
            qDebug() << "CsoundEngine::runCsound() Error setting SSDIR";
        }
    }
    else {
        csoundSetGlobalEnv("SSDIR", "");
    }
    if (m_options->incdirActive){
        int ret = csoundSetGlobalEnv("INCDIR", m_options->incdir.toLocal8Bit().constData());
        if (ret != 0) {
            qDebug() << "CsoundEngine::runCsound() Error setting INCDIR";
        }
    }
    else {
        csoundSetGlobalEnv("INCDIR", "");
    }

    QString opcodedir = QString();

    if (m_options->opcode7dir64Active) {
        opcodedir = m_options->opcode7dir64;
    } else if (!qEnvironmentVariableIsSet("OPCODE7DIR64") || !QDir(qEnvironmentVariable("OPCODE7DIR64")).exists()) {
        QStringList possiblePaths;
#if defined(Q_OS_WIN32)
        // if opcodes are in the same directory or in ./plugins64, then set OPCODE7DIR64 to the bundled plugins
        possiblePaths << initialDir
                      << initialDir + "/plugins64"
                      << "C:/Program Files/Csound7/plugins64"
                      << "C:/Program Files/Csound/plugins64";
#elif defined(Q_OS_MACOS)
        // Use bundled opcodes if available
        possiblePaths << initialDir + "/../Frameworks/CsoundLib64.framework/Resources/Opcodes64"
                      << "/Applications/Csound/CsoundLib64.framework/Versions/7.0/Resources/Opcodes64";
#else
        possiblePaths << "/usr/lib/csound/plugins64-7.0"
                      << "/usr/local/lib/csound/plugins64-7.0";
#endif
        foreach (QString path, possiblePaths) {
            if (QDir(path).exists()) {
                opcodedir = path;
                break;
            }
        }
    }

    if (!opcodedir.isEmpty()) {
        QDEBUG << "Setting  OPCODE7DIR64 to: " << opcodedir;
        csoundSetGlobalEnv("OPCODE7DIR64", opcodedir.toLatin1().data());
    } else {
        QDEBUG << "No OPCODE7DIR64 found";
    }
}

void CsoundQt::onNewConnection()
{
    qDebug()<<"NEW connection";
    QLocalSocket *client = m_server->nextPendingConnection();
    connect(client, SIGNAL(disconnected()), client, SLOT(deleteLater()));
    connect(client, SIGNAL(readyRead()), this, SLOT(onReadyRead()) );
}

void CsoundQt::onReadyRead()
{
    if (m_fullKiosk)
        return;
    QLocalSocket *socket = qobject_cast<QLocalSocket *>(sender());
    if (!socket || !socket->bytesAvailable())
        return;
    QByteArray ba = socket->readAll();
    if (ba.isEmpty())
        return;
    else {
        QStringList messageParts = QString(ba).split("***");
        if (messageParts[0].contains("open")) {
            const QStringList header = messageParts.takeFirst().split(' ');
            const bool readOnly = header.contains("--readonly");
            const bool widgetOnly = header.contains("--widgetonly")
                    || header.contains("--noeditor") || header.contains("--no-editor");
            foreach (QString fileName, messageParts) {
                qDebug() << "Call from other instance. Opening "<<fileName;
                loadFile(fileName, false, true, -1, readOnly, widgetOnly);
                //to bring window to front:
                this->raise();
                this->activateWindow();
                this->showNormal();
            }
        }
    }
}

void CsoundQt::disableInternalRtMidi()
{
#ifdef CSQT_RTMIDI
    midiHandler->closeMidiInPort();
    midiHandler->closeMidiOutPort();
#endif
}

static bool isDescendantOf(QWidget *w, QWidget *ancestor)
{
    for (; w != nullptr; w = w->parentWidget()) {
        if (w == ancestor)
            return true;
    }
    return false;
}

void CsoundQt::focusToTab(int tab) {
    QDockWidget *panel = nullptr;
    QAction * action = nullptr;
    qDebug()<<tab;
    switch (tab) {
    case 3:
        qDebug()<<"Raise console";
        panel = m_console;
        action = showConsoleAct;
        break;
    case 4:
        qDebug()<<"Raise html panel";
    #ifdef CSQT_QTHTML
        panel = csoundHtmlView;
        action = showHtml5Act;
    #endif
        break;
    // 6 is  Live events that is independent window

    case 8:
        qDebug()<<"Raise Codepad";
        panel = m_scratchPad;
        action = showScratchPadAct;
        break;
    default:
        qDebug() << "focusToTab: unknoun tab" << tab;
        return;
    }

    if(!panel)
        return;

    if (panel->isFloating() && panel->isVisible()) {
        // if as separate window, close it shortcut activated again
        QDEBUG << "panel is floating, hiding";
        panel->setVisible(false);
        action->setChecked(false);
        return;
    }
    if (!panel->isVisible()) {
        panel->show();
        action->setChecked(true);
    }
    panel->raise();
}

void CsoundQt::focusEditor()
{
    DocumentPage *doc = getCurrentDocumentPage();
    if (doc == nullptr)
        return;
    activateWindow();
    raise();
    doc->setEditorFocus();
}

void CsoundQt::focusWidgets()
{
    DocumentPage *doc = getCurrentDocumentPage();
    if (doc == nullptr)
        return;
    const bool detached = m_detachedWidgetPages.contains(doc);
    if (m_options->widgetsIndependent || detached) {
        WidgetLayout *wl = doc->getWidgetLayout();
        if (wl == nullptr)
            return;
        doc->showWidgets(true);
        showWidgetsAct->setChecked(true);
        QWidget *window = detachedWidgetWindow(doc);
        if (window != nullptr) {
            window->raise();
            window->activateWindow();
            window->setFocus(Qt::ActiveWindowFocusReason);
        }
    } else {
        widgetPanel->showAndRaise(true);
        showWidgetsAct->setChecked(true);
        activateWindow();
        raise();
        WidgetLayout *wl = doc->getWidgetLayout();
        if (wl != nullptr)
            wl->setFocus(Qt::ActiveWindowFocusReason);
    }
}

void CsoundQt::focusHelp()
{
    if (m_fullKiosk)
        return;
    helpPanel->setVisibleAndRaise(true);
    showHelpAct->setChecked(true);
    helpPanel->activateWindow();
    helpPanel->raise();
    helpPanel->focusText();
}

void CsoundQt::focusInspector()
{
    if (!m_inspector->isVisible()) {
        m_inspector->show();
        showInspectorAct->setChecked(true);
    }
    m_inspector->raise();
    // The inspector may live in a floating dock (its own window), in which
    // case setFocus() alone would not pull focus out of it.
    m_inspector->activateWindow();
    m_inspector->focusTree();
}

// QDockWidget::isVisible() is true for every member of a tabified group, so it
// cannot tell the active tab from one sitting behind another. Qt stores the
// dock widget pointer in the tab bar item data; use that to find the tab and
// check whether it is the current one.
static bool isDockWidgetActive(QMainWindow *window, const QDockWidget *dock)
{
    if (dock == nullptr || !dock->isVisible())
        return false;
    if (dock->isFloating())
        return true;
    const auto tabBars = window->findChildren<QTabBar *>();
    for (const QTabBar *tabBar : tabBars) {
        for (int i = 0; i < tabBar->count(); i++) {
            if (qvariant_cast<quintptr>(tabBar->tabData(i)) == reinterpret_cast<quintptr>(dock))
                return tabBar->currentIndex() == i;
        }
    }
    return true; // Visible and not part of a tab group
}

// The tab bar order of a dock area follows the order the docks were added to
// it. Widgets is added after Help, so it would sit second; move it in front of
// Help so the tab order matches the Focus shortcuts (Ctrl+1 Widgets, Ctrl+2
// Help). A saved layout may already have them in another arrangement, in which
// case this only fixes the order, not the arrangement.
static void ensureTabOrder(QMainWindow *window, QDockWidget *first, QDockWidget *second)
{
    const auto tabBars = window->findChildren<QTabBar *>();
    for (QTabBar *tabBar : tabBars) {
        int firstIndex = -1;
        int secondIndex = -1;
        for (int i = 0; i < tabBar->count(); i++) {
            const quintptr data = qvariant_cast<quintptr>(tabBar->tabData(i));
            if (data == reinterpret_cast<quintptr>(first))
                firstIndex = i;
            else if (data == reinterpret_cast<quintptr>(second))
                secondIndex = i;
        }
        if (firstIndex >= 0 && secondIndex >= 0 && firstIndex > secondIndex) {
            tabBar->moveTab(firstIndex, secondIndex);
            return;
        }
    }
}

void CsoundQt::ensurePanelTabOrder()
{
    ensureTabOrder(this, widgetPanel, helpPanel);
}

int CsoundQt::rightDockColumnWidth() const
{
    QDockWidget *const docks[] = {m_console, widgetPanel, helpPanel};
    for (QDockWidget *dock : docks) {
        if (dock != nullptr && dock->isVisible() && !dock->isFloating() && dock->width() > 0)
            return dock->width();
    }
    return 0;
}

void CsoundQt::recordRightDockRatio()
{
    // With the editor hidden the docks take the whole width, which says nothing
    // about the split the user chose.
    if (documentTabs != nullptr && !documentTabs->isVisible())
        return;
    const int column = rightDockColumnWidth();
    if (column > 0 && width() > 0)
        m_rightDockRatio = qreal(column) / width();
}

void CsoundQt::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    // CsoundQt is effectively a two-column layout (editor | Widgets/Help/
    // Console). Qt gives a window resize entirely to the central widget and
    // keeps the docks at a fixed pixel width, so maximizing would leave the
    // docks small. Instead keep the editor/dock ratio: if the right column took
    // m_rightDockRatio of the width, it takes the same fraction of the new
    // width. The ratio is updated on divider drags (see eventFilter).
    m_lastWindowWidth = width();
    if (m_rightDockRatio > 0.0
            && event->oldSize().width() > 0
            && event->size().width() != event->oldSize().width()) {
        // QMainWindow is still laying out during resizeEvent; applying the dock
        // size here is overridden. Do it once the event loop settles.
        QTimer::singleShot(0, this, [this] {
            QDockWidget *dock = nullptr;
            QDockWidget *const docks[] = {m_console, widgetPanel, helpPanel};
            for (QDockWidget *d : docks) {
                if (d != nullptr && d->isVisible() && !d->isFloating()) {
                    dock = d;
                    break;
                }
            }
            if (dock != nullptr) {
                const int maximum = qMax(150, width() - documentTabs->minimumWidth());
                const int target = qBound(150, qRound(m_rightDockRatio * width()), maximum);
                resizeDocks({dock}, {target}, Qt::Horizontal);
            }
        });
    }
}

namespace {
// Do not steal keys from text entry, spin boxes or dialogs (including the
// properties dialog where shortcuts are being defined).
bool widgetShortcutFocusIsTextEntry(QObject *obj)
{
    QWidget *widget = qobject_cast<QWidget *>(obj);
    if (widget == nullptr)
        widget = QApplication::focusWidget();
    while (widget != nullptr) {
        if (qobject_cast<QLineEdit *>(widget) != nullptr
                || qobject_cast<QTextEdit *>(widget) != nullptr
                || qobject_cast<QPlainTextEdit *>(widget) != nullptr
                || qobject_cast<QAbstractSpinBox *>(widget) != nullptr
                || qobject_cast<QDialog *>(widget) != nullptr) {
            return true;
        }
        widget = widget->parentWidget();
    }
    return false;
}
} // namespace

QuteWidget *CsoundQt::widgetForKeyPress(QKeyEvent *event)
{
    DocumentPage *page = activeDocumentPage();
    if (page == nullptr || !page->isRunning()
            || QApplication::activeModalWidget() != nullptr
            || widgetShortcutFocusIsTextEntry(nullptr)) {
        return nullptr;
    }
    WidgetLayout *layout = page->getWidgetLayout();
    if (layout == nullptr || layout->isEditMode() || event == nullptr)
        return nullptr;
    const QString shortcut = QuteWidget::normalizeWidgetShortcut(
                QKeySequence(event->keyCombination()).toString(QKeySequence::PortableText));
    if (shortcut.isEmpty())
        return nullptr;
    for (QuteWidget *widget : layout->getWidgets()) {
        if (widget != nullptr && widget->isWidgetEnabled()
                && QuteWidget::normalizeWidgetShortcut(
                       widget->property("CSQT_keyboardShortcut").toString()) == shortcut) {
            return widget;
        }
    }
    return nullptr;
}

int CsoundQt::presetIdForKeyPress(QKeyEvent *event)
{
    DocumentPage *page = activeDocumentPage();
    if (page == nullptr || !page->isRunning()
            || QApplication::activeModalWidget() != nullptr
            || widgetShortcutFocusIsTextEntry(nullptr)) {
        return -1;
    }
    WidgetLayout *layout = page->getWidgetLayout();
    if (layout == nullptr || layout->isEditMode() || event == nullptr)
        return -1;
    const QString shortcut = QuteWidget::normalizeWidgetShortcut(
                QKeySequence(event->keyCombination()).toString(QKeySequence::PortableText));
    if (shortcut.isEmpty())
        return -1;
    return layout->presetIdForShortcut(shortcut);
}

bool CsoundQt::eventFilter(QObject *obj, QEvent *event)
{
    // Alt+Enter accepts the dialog which owns the keyboard focus, regardless
    // of which control inside it is focused. Plain Enter already activates the
    // default button, but multi-line fields (e.g. a widget description) consume
    // it, so a shortcut which works from every focus widget is useful when
    // editing properties. Outside a dialog the key is left alone.
    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->isAutoRepeat()) {
            return false;
        }
        const int key = keyEvent->key();
        const Qt::KeyboardModifiers mods = keyEvent->modifiers();
        const Qt::KeyboardModifiers extras = mods
                & ~(Qt::AltModifier | Qt::KeypadModifier);
        const bool acceptChord =
                (key == Qt::Key_Return || key == Qt::Key_Enter)
                && (mods & Qt::AltModifier)
                && extras == Qt::NoModifier;
        if (acceptChord) {
            QWidget *target = nullptr;
            for (QWidget *widget = QApplication::focusWidget();
                 widget != nullptr; widget = widget->parentWidget()) {
                if (qobject_cast<QDialog *>(widget) != nullptr) {
                    target = widget;
                    break;
                }
            }
            if (auto *dialog = qobject_cast<QDialog *>(target)) {
                // Click the default button: dialogs whose Ok/Cancel buttons
                // perform the work (widget properties, message boxes, ...)
                // then behave exactly as if it had been clicked.
                QPushButton *defaultButton = nullptr;
                for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
                    if (button->isDefault() && button->isEnabled()
                            && button->isVisible()) {
                        defaultButton = button;
                        break;
                    }
                }
                if (defaultButton != nullptr)
                    defaultButton->click();
                else
                    dialog->accept();
                return true;
            }
        }
    }

    // Render history: Delete/Backspace removes the selected row (after a
    // confirmation), Escape cancels an inline rename.
    if (m_renderHistoryDialog != nullptr) {
        if (obj == m_renderHistoryTable && event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            const int key = keyEvent->key();
            if (key == Qt::Key_Delete || key == Qt::Key_Backspace) {
                const int row = m_renderHistoryTable->currentRow();
                if (row >= 0) {
                    confirmAndDeleteRenderRow(row);
                    return true;
                }
            }
        }
        if (obj == m_renderRenameEdit && event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Escape) {
                cancelRenderRename();
                return true;
            }
        }
    }

    // Widget keyboard shortcuts belong to CsoundQt, not to the widget: they
    // work during performance only, and never while editing the panel.
    if (event->type() == QEvent::ShortcutOverride
            || event->type() == QEvent::KeyPress
            || event->type() == QEvent::KeyRelease) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (QuteWidget *target = widgetForKeyPress(keyEvent)) {
            if (event->type() == QEvent::ShortcutOverride) {
                // Stop menu actions from claiming the same key, but let
                // the KeyPress reach us so the widget can be triggered.
                event->accept();
                return false;
            }
            if (event->type() == QEvent::KeyRelease
                    || keyEvent->isAutoRepeat()) {
                // Consume the release and auto-repeats too. A focused button
                // would otherwise treat its own Space release as a second
                // click, toggling twice for one press.
                event->accept();
                return true;
            }
            target->activateShortcut();
            event->accept();
            return true;
        }
        if (!keyEvent->isAutoRepeat()
                && event->type() != QEvent::KeyRelease) {
            const int presetId = presetIdForKeyPress(keyEvent);
            if (presetId >= 0) {
                if (event->type() == QEvent::ShortcutOverride) {
                    event->accept();
                    return false;
                }
                if (DocumentPage *page = activeDocumentPage()) {
                    if (WidgetLayout *layout = page->getWidgetLayout())
                        layout->loadPreset(presetId);
                }
                event->accept();
                return true;
            }
        }
    }

    // Record is disabled outside a performance, but its shortcut still
    // explains why nothing happened.
    if ((event->type() == QEvent::ShortcutOverride
         || event->type() == QEvent::KeyPress)
            && !m_recordShortcutSequences.isEmpty()) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const QKeySequence pressed(keyEvent->keyCombination());
        for (const QKeySequence &sequence : m_recordShortcutSequences) {
            if (sequence.matches(pressed) != QKeySequence::ExactMatch)
                continue;
            if (event->type() == QEvent::ShortcutOverride) {
                event->accept();
                return false;
            }
            showRecordingRequiresPerformance();
            event->accept();
            return true;
        }
    }

    // While a .udo is current its run actions are disabled. Catch their
    // (single-chord) shortcuts before the shortcut map resolves them: accepting
    // the ShortcutOverride makes Qt skip shortcut handling, and the following
    // KeyPress is then replaced by the explanation banner. Doing this here also
    // covers a sequence that another enabled action happens to share.
    if ((event->type() == QEvent::ShortcutOverride
         || event->type() == QEvent::KeyPress)
            && !m_udoShortcutSequences.isEmpty()) {
        DocumentPage *page = getCurrentDocumentPage();
        if (page != nullptr && isUdoFile(page->getFileName())) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            const QKeySequence pressed(keyEvent->keyCombination());
            for (const QKeySequence &sequence : m_udoShortcutSequences) {
                if (sequence.matches(pressed) != QKeySequence::ExactMatch)
                    continue;
                if (event->type() == QEvent::ShortcutOverride) {
                    event->accept();
                    return false;
                }
                showUdoNotRunnable();
                return true;
            }
        }
    }

    // Right-clicking the Widgets dock tab should offer the same menu as
    // right-clicking the panel background. Qt stores the dock pointer in the
    // tab bar item data (see isDockWidgetActive()).
    if (event->type() == QEvent::ContextMenu && widgetPanel != nullptr) {
        if (auto *tabBar = qobject_cast<QTabBar *>(obj)) {
            auto *contextEvent = static_cast<QContextMenuEvent *>(event);
            const int tab = tabBar->tabAt(contextEvent->pos());
            if (tab >= 0
                    && qvariant_cast<quintptr>(tabBar->tabData(tab))
                        == reinterpret_cast<quintptr>(widgetPanel)) {
                // Right-clicking an inactive tab should bring its panel
                // forward before the menu actions act on it.
                widgetPanel->showAndRaise(true);
                widgetPanel->showBackgroundContextMenu(contextEvent->globalPos());
                return true;
            }
        }
    }

    // A resize of a right-column dock is a divider drag only if the window
    // width did not change; otherwise it is just the window being resized and
    // the ratio must not be overwritten with the old pixel width.
    if (event->type() == QEvent::Resize
            && (obj == m_console || obj == widgetPanel || obj == helpPanel)) {
        if (width() == m_lastWindowWidth)
            recordRightDockRatio();
    }
    return QMainWindow::eventFilter(obj, event);
}

void CsoundQt::toggleWidgetsPanel()
{
    DocumentPage *doc = getCurrentDocumentPage();
    if (doc == nullptr)
        return;
    const bool detached = m_detachedWidgetPages.contains(doc);
    bool visible;
    if (m_options->widgetsIndependent || detached) {
        WidgetLayout *wl = doc->getWidgetLayout();
        visible = wl != nullptr && wl->isVisible();
    } else {
        visible = isDockWidgetActive(this, widgetPanel);
    }
    if (visible) {
        if (detached) {
            if (QWidget *window = detachedWidgetWindow(doc))
                window->hide();
        } else if (m_options->widgetsIndependent) {
            doc->showWidgets(false);
        } else {
            widgetPanel->hide();
        }
        showWidgetsAct->setChecked(false);
        return;
    }
    if (m_options->focusToggledPanel) {
        focusWidgets();
        return;
    }
    if (m_options->widgetsIndependent || detached)
        doc->showWidgets(true);
    else
        widgetPanel->showAndRaise(true);
    showWidgetsAct->setChecked(true);
}

void CsoundQt::toggleHelpPanel()
{
    if (m_fullKiosk)
        return;
    if (isDockWidgetActive(this, helpPanel)) {
        helpPanel->hide();
        showHelpAct->setChecked(false);
        return;
    }
    if (m_options->focusToggledPanel) {
        focusHelp();
        return;
    }
    helpPanel->setVisibleAndRaise(true);
    showHelpAct->setChecked(true);
}

void CsoundQt::toggleInspectorPanel()
{
    if (isDockWidgetActive(this, m_inspector)) {
        m_inspector->hide();
        showInspectorAct->setChecked(false);
        return;
    }
    if (m_options->focusToggledPanel) {
        focusInspector();
        return;
    }
    m_inspector->show();
    m_inspector->raise();
    showInspectorAct->setChecked(true);
}

void CsoundQt::toggleConsolePanel()
{
    if (isDockWidgetActive(this, m_console)) {
        m_console->hide();
        showConsoleAct->setChecked(false);
        return;
    }
    m_console->show();
    m_console->raise();
    showConsoleAct->setChecked(true);
    if (m_options->focusToggledPanel) {
        m_console->activateWindow();
        m_console->focusText();
    }
}

void CsoundQt::ambiguosShortcut()
{
    QMessageBox::warning(this, tr("Shortcuts changed"),
        tr("Ambiguous shortcut. In version 0.9.5 some shortcuts changed, please configure "
           "the shourtcuts or set to defaults "
           "(Configuration/Shortcuts/Restore Defaults) "));

}

bool CsoundQt::saveAs()
{
    QString fileName = getSaveFileName();
    if (!fileName.isEmpty() && saveFile(fileName)) {
        return true;
    }
    return false;
}

bool CsoundQt::saveNoWidgets()
{
    QString fileName = getSaveFileName();
    if (fileName != "")
        return saveFile(fileName, false);
    else
        return false;
}

void CsoundQt::info()
{
    QString text = tr("Full Path:") + " " + documentPages[curPage]->getFileName() + "\n\n";
    text += tr("Number of lines (Csound Text):") + " " +
            QString::number(documentPages[curPage]->lineCount(true)) + "\n";
    text += tr("Number of characters (Csound Text):") + " " +
            QString::number(documentPages[curPage]->characterCount(true)) + "\n";
    text += tr("Number of lines (total):") + " " +
            QString::number(documentPages[curPage]->lineCount()) + "\n";
    text += tr("Number of characters (total):") + " " +
            QString::number(documentPages[curPage]->characterCount()) + "\n";
    text += tr("Number of instruments:") + " " +
            QString::number(documentPages[curPage]->instrumentCount()) + "\n";
    text += tr("Number of UDOs:") + " " +
            QString::number(documentPages[curPage]->udoCount()) + "\n";
    text += tr("Number of Widgets:") + " " +
            QString::number(documentPages[curPage]->widgetCount()) + "\n";
    text += tr("Embedded Files:") + " " +
            documentPages[curPage]->embeddedFiles() + "\n";
    QMessageBox::information(this, tr("File Information"),
                             text,
                             QMessageBox::Ok,
                             QMessageBox::Ok);
}

void CsoundQt::showEmbeddedFiles()
{
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;

    const QString fileName = page->getFileName();
    if (!fileName.isEmpty()
            && !fileName.endsWith(".csd"_L1, Qt::CaseInsensitive)) {
        return;
    }

    EmbeddedFilesDialog dialog(page->getView(), fileName,
                               page->workingDirectory(), this);
    dialog.exec();
}

void CsoundQt::updatePluginDependencyBanner()
{
    if (m_pluginDependencyBanner == nullptr || curPage < 0
            || curPage >= documentPages.size() || !rissetDetectionReady()) {
        if (m_pluginDependencyBanner != nullptr)
            m_pluginDependencyBanner->hide();
        return;
    }

    DocumentPage *page = documentPages.at(curPage);
    QStringList dependencies = page->requiredPlugins();
    QVector<Risset::PluginUsage> detectedUsages;
    if (dependencies.isEmpty() && risset != nullptr
            && page->scanMode() != CodeScan::Mode::None) {
        // No <CsMeta> plugins: derive them from the plugin opcodes the
        // orchestra actually uses. The opcode map is available even when
        // risset is not installed, so the user can be pointed to it.
        detectedUsages = risset->pluginUsagesInText(page->getFullText());
        for (const Risset::PluginUsage &usage : detectedUsages)
            dependencies.append(usage.plugin);
    }
    if (dependencies.isEmpty()) {
        m_pluginDependencyBanner->hide();
        return;
    }

    QStringList missing;
    QStringList unavailable;
    for (const QString &dependency : dependencies) {
        bool installed = false;
        bool available = false;
        if (rissetIsInstalled() && risset != nullptr) {
            for (auto it = risset->pluginInstalled.cbegin();
                 it != risset->pluginInstalled.cend(); ++it) {
                if (it.key().compare(dependency, Qt::CaseInsensitive) == 0) {
                    installed = it.value();
                    available = risset->pluginAvailable.value(it.key(), installed);
                    break;
                }
            }
        }
        if (!installed)
            missing.append(dependency);
        if (rissetIsInstalled() && !available)
            unavailable.append(dependency);
    }

    if (missing.isEmpty()) {
        m_pluginDependencyBanner->hide();
        return;
    }

    m_pluginDependencyInstallList.clear();
    if (rissetIsInstalled()) {
        for (const QString &dependency : missing) {
            if (!unavailable.contains(dependency, Qt::CaseInsensitive))
                m_pluginDependencyInstallList.append(dependency);
        }
    }
    m_pluginDependenciesUnavailable = !rissetIsInstalled()
            || !unavailable.isEmpty();

    // Dismissal is per document and per set of missing plugins, so the banner
    // comes back if the problem changes but stays closed after the user closes
    // it, also when switching to another document and back.
    m_pluginDependencyKey = QString::number(
                reinterpret_cast<quintptr>(documentPages.at(curPage)))
            + '|'_L1 + missing.join(','_L1)
            + '|'_L1 + unavailable.join(','_L1);
    if (!m_dismissedPluginDependencyKey.isEmpty()
            && m_dismissedPluginDependencyKey == m_pluginDependencyKey) {
        m_pluginDependencyBanner->hide();
        return;
    }

    if (detectedUsages.isEmpty()) {
        m_pluginDependencyLabel->setText(
                    tr("Plugin dependencies are not installed: %1")
                    .arg(missing.join(u", "_s)));
    } else {
        // Show which opcodes triggered each missing plugin. The line numbers
        // make false positives easy to spot. Three opcodes per plugin are
        // enough for that without turning the banner into a long list.
        QStringList lines;
        for (const QString &plugin : missing) {
            QStringList locations;
            for (const Risset::PluginUsage &usage : detectedUsages) {
                if (usage.plugin.compare(plugin, Qt::CaseInsensitive) != 0)
                    continue;
                for (const Risset::OpcodeLocation &location : usage.opcodes) {
                    if (locations.size() >= 3)
                        break;
                    locations.append(tr("%1 (line %2)")
                                     .arg(location.opcode)
                                     .arg(location.line));
                }
                break;
            }
            if (locations.isEmpty()) {
                lines.append(tr("Detected missing plugin %1").arg(plugin));
            } else {
                lines.append(tr("Detected missing plugin %1, opcodes: %2")
                             .arg(plugin, locations.join(u", "_s)));
            }
        }
        m_pluginDependencyLabel->setText(lines.join('\n'_L1));
    }
    if (!unavailable.isEmpty()) {
        m_pluginDependencyUnavailableLabel->setText(
                    tr("Some plugins are not available for this platform/Csound "
                       "version: %1")
                    .arg(unavailable.join(u", "_s)));
        m_pluginDependencyUnavailableLabel->show();
    } else {
        m_pluginDependencyUnavailableLabel->clear();
        m_pluginDependencyUnavailableLabel->hide();
    }
    m_installPluginsButton->setText(m_pluginDependenciesUnavailable
                                    ? tr("Manage Plugins")
                                    : tr("Install Plugins"));
    m_pluginDependencyBanner->show();
}

void CsoundQt::showPlugins()
{
    auto *dialog = qobject_cast<PluginsDialog *>(m_pluginsDialog.data());
    if (dialog == nullptr) {
        dialog = new PluginsDialog(this, this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        m_pluginsDialog = dialog;
    }
    dialog->setDependencyFilter({});
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void CsoundQt::showPluginsForDependencies(const QStringList &plugins)
{
    auto *dialog = qobject_cast<PluginsDialog *>(m_pluginsDialog.data());
    if (dialog == nullptr) {
        dialog = new PluginsDialog(this, this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        m_pluginsDialog = dialog;
    }
    dialog->setDependencyFilter(plugins);
    m_pluginsDialog->show();
    m_pluginsDialog->raise();
    m_pluginsDialog->activateWindow();
}

void CsoundQt::showOpcodeSignatures()
{
    DocumentView *view = activeEditorView();
    OpcodeSignaturesDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted && view != nullptr)
        view->insertOpcodeAtCursor(dialog.chosenOpcode());
}

bool CsoundQt::closeTab(bool forceCloseApp, int index)
{
    if (index == -1) {
        index = curPage;
    }
    //   qDebug("CsoundQt::closeTab() curPage = %i documentPages.size()=%i", curPage, documentPages.size());
    // A recovered document has no file on disk, so its content is always at
    // risk even if an undo happens to clear the modified flag. Keep asking.
    const bool recovered = documentPages.size() > 0
            && !documentPages[index]->getTemporaryName().isEmpty();
    if (documentPages.size() > 0
            && (documentPages[index]->isModified() || recovered)) {
        QString documentName = documentPages[index]->getFileName();
        if (documentName.isEmpty())
            documentName = documentPages[index]->getTemporaryName();
        if (documentName.isEmpty())
            documentName = "untitled.csd";
        QString message = tr("The document ") + documentName
                + tr("\nhas been modified.\nDo you want to save the changes before closing?");
        int ret = QMessageBox::warning(this, tr("CsoundQt"),
                                       message,
                                       QMessageBox::Yes | QMessageBox::Default,
                                       QMessageBox::No,
                                       QMessageBox::Cancel | QMessageBox::Escape);
        if (ret == QMessageBox::Cancel)
            return false;
        else if (ret == QMessageBox::Yes) {
            if (!save())
                return false;
        }
    }
    if (!forceCloseApp && documentPages.size() <= 1) {
        if (m_options->quitOnLastTabClosed) {
            // Close the tab first: closeEvent() would otherwise offer to save
            // the same modified document a second time.
            deleteTab(index);
            close();
            return false;
        }
        // Keep the application open. Open a fresh document before removing the
        // last one, so the tab bar is never empty.
        newFile();
        curPage = 0;
    }
    deleteTab(index);
    changePage(curPage);
    // storeSettings(); // do not store here, since all tabs are closed on exit
    return true;
}

void CsoundQt::exportPdf()
{
    if (documentPages.isEmpty())
        return;

    const QString documentPath = documentPages[curPage]->getFileName();
    QString suggested;
    if (!documentPath.isEmpty() && !documentPath.startsWith(":/"_L1)) {
        const QFileInfo info(documentPath);
        suggested = info.absolutePath() + '/'_L1
                + info.completeBaseName() + ".pdf"_L1;
    } else {
        suggested = lastUsedDir + "CsoundQt.pdf"_L1;
    }

    QString fileName = QFileDialog::getSaveFileName(
                this, tr("Export to PDF"), suggested, tr("PDF files (*.pdf)"));
    if (fileName.isEmpty())
        return;
    if (!fileName.endsWith(".pdf"_L1, Qt::CaseInsensitive))
        fileName += ".pdf"_L1;

    QPdfWriter writer(fileName);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    writer.setTitle(QFileInfo(fileName).completeBaseName());
    writer.setCreator(u"CsoundQt"_s);

    documentPages[curPage]->print(&writer);

    lastUsedDir = QFileInfo(fileName).absolutePath() + '/'_L1;
}

void CsoundQt::findReplace()
{
    if(this->helpPanel->hasFocus()) {
        // TODO : call the help panel find
        this->helpPanel->toggleFindBarVisible(true);
        return;
    }
    documentPages[curPage]->findReplace();
}

void CsoundQt::findString()
{
    if(this->helpPanel->hasFocus()) {
        this->helpPanel->findNext();
        return;
    }
    documentPages[curPage]->findString();
}

void CsoundQt::findPrevious()
{
    if(this->helpPanel->hasFocus()) {
        this->helpPanel->findPrevious();
        return;
    }
    documentPages[curPage]->findPrevious();
}

void CsoundQt::showUtilities(bool show)
{
    if (!show) {
        if (utilitiesDialog != nullptr && utilitiesDialog->close()) {
            utilitiesDialog = nullptr;
        }
    }
    else {
        utilitiesDialog = new UtilitiesDialog(this, m_options/*, _configlists*/);
        connect(utilitiesDialog, SIGNAL(Close(bool)), showUtilitiesAct, SLOT(setChecked(bool)));
        connect(utilitiesDialog, SIGNAL(runUtility(QString)), this, SLOT(runUtility(QString)));
        utilitiesDialog->setModal(false);
        utilitiesDialog->show();
    }
}

void CsoundQt::inToGet()
{
    if (DocumentView *view = activeEditorView())
        view->inToGet();
}

void CsoundQt::insertMidiControlInstrument()
{

    QString instrument = documentPages[curPage]->getMidiControllerInstrument();
    qDebug() << instrument;
    int ret = QMessageBox::information(nullptr, tr("Insert"),
        tr("This function generates a Csound instrument from the MIDI bindings of your widgets (if thre is any) and inserts to the text editor at the current cursor position\n"
        "It can be useful if you want to run the csd outside of CsoundQt with your MIDI controller.\n"				"Rembember to add -Ma or similar MIDI options to the CsOptions."),   QMessageBox::Cancel |QMessageBox::Ok);
    if (ret==QMessageBox::Ok) {
        insertText("\n" + instrument + "\n");
    }

}

void CsoundQt::getToIn()
{
    if (DocumentView *view = activeEditorView())
        view->getToIn();
}

void CsoundQt::saveWidgetsToQml()
{
    QString qml = documentPages[curPage]->getQml();

    //QString dir = lastUsedDir;
    QString name = documentPages[curPage]->getFileName();
    name.replace(".csd", ".qml");
    //dir += name.mid(name.lastIndexOf("/") + 1);
    //TODO: get dir from name -  extract path
    QString fileName = QFileDialog::getSaveFileName(
                this, tr("Save Qml File"), name,
                tr("QML Files (*.qml *.QML);;All Files (*)",
                "Export Widgets to QML"));
    if ( !fileName.isEmpty()) { // save to file
        QFile file(fileName);

        if(file.open(QFile::WriteOnly | QFile::Text)) {
            QTextStream stream(&file);
            stream << qml;
            file.close();
        }
    }
}

void CsoundQt::setCurrentAudioFile(const QString fileName)
{
    currentAudioFile = fileName;
}

QString CsoundQt::validateRealtimeAudioSettings()
{
    const QString module = m_options->rtAudioModule;
    const QString outputDevice = m_options->rtOutputDevice;
    if (module == "null")
        return QString();
    if (module.isEmpty())
        return tr("No realtime audio module is selected.");

    if (!m_configlists.rtAudioNames.contains(module))
        return tr("The audio module \"%1\" is not available in this Csound build.")
                .arg(module);

    // Reuse the per-module snapshot from discovery or Settings. This
    // potentially blocking enumeration is needed once per audio-settings
    // snapshot, not before every performance.
    const auto deviceGroups = m_configlists.audioDeviceGroups(module);
    const QList<AudioDeviceInfo> &outputs = deviceGroups.second;
    if (outputs.isEmpty())
        return tr("No audio output devices are available for module \"%1\".")
                .arg(module);

    bool outputFound = outputDevice.isEmpty()
            || outputDevice == "dac"_L1
            || outputDevice == "dac:null"_L1
            || outputDevice == "dac:system:playback_"_L1
            || outputDevice.contains('*'_L1);
    for (const AudioDeviceInfo &device : outputs) {
        if (device.id == outputDevice || device.name == outputDevice) {
            outputFound = true;
            break;
        }
    }
    if (!outputFound) {
        return tr("The selected audio output device \"%1\" is not available "
                  "for module \"%2\".").arg(outputDevice, module);
    }

    const QString inputDevice = m_options->rtInputDevice;
    if (!inputDevice.isEmpty()
            && inputDevice != "adc"_L1
            && inputDevice != "adc:null"_L1
            && inputDevice != "adc:system:capture_"_L1
            && !inputDevice.contains('*'_L1)) {
        const QList<AudioDeviceInfo> &inputs = deviceGroups.first;
        bool inputFound = false;
        for (const AudioDeviceInfo &device : inputs) {
            if (device.id == inputDevice || device.name == inputDevice) {
                inputFound = true;
                break;
            }
        }
        if (!inputFound) {
            return tr("The selected audio input device \"%1\" is not available "
                      "for module \"%2\".").arg(inputDevice, module);
        }
    }
    return QString();
}

void CsoundQt::showInvalidAudioSettings(const QString &message)
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(tr("Audio settings need attention"));
    box.setText(message);
    box.setInformativeText(tr("The performance was not started."));
    QPushButton *openButton = box.addButton(tr("Open Audio Settings"),
                                            QMessageBox::AcceptRole);
    box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(openButton);
    box.exec();
    if (box.clickedButton() == openButton) {
        configureTab = 0; // Audio tab
        configure();
    }
}

void CsoundQt::play(bool realtime, int index)
{
    qDebug()  << "CsoundQt::play...";
    // Run/Stop actions and toolbar buttons are application-wide. When a
    // detached widget-only window is the active performance target, they act
    // on that document instead of the main window's current tab.
    if (index == -1) {
        if (WidgetWindow *window = activeWidgetWindow()) {
            playDetached(window->page());
            return;
        }
    }
    // TODO make csound pause if it is already running
    int oldPage = curPage;
    if (index == -1) {
        index = curPage;
    }
    if (index < 0 && index >= documentPages.size()) {
        qDebug() << "CsoundQt::play index out of range " << index;
        return;
    }
    curPage = index;
    auto page = documentPages[curPage];

    // Starting a performance replaces the finished-render message of this tab.
    if (m_renderFinished.contains(page)) {
        m_renderFinished.remove(page);
        if (page == getCurrentDocumentPage())
            updateRenderStatusForCurrentPage();
    }

    // A .udo contains only opcode definitions: it has no instruments or score
    // to perform. Check Syntax still goes through here and is allowed.
    if (isUdoFile(page->getFileName()) && !m_options->checkSyntaxOnly) {
        showUdoNotRunnable();
        if (curPage == oldPage)
            runAct->setChecked(false);
        curPage = oldPage;
        return;
    }

    if (realtime && !m_options->checkSyntaxOnly) {
        ensureAudioMidiDiscovery();
        // Device discovery/validation can be slow on some backends. Check the
        // selected module/device once against the startup snapshot, then trust
        // that snapshot until Settings is opened.
        if (!m_realtimeAudioValidated) {
            const QString problem = validateRealtimeAudioSettings();
            if (!problem.isEmpty()) {
                showInvalidAudioSettings(problem);
                if (curPage == oldPage)
                    runAct->setChecked(false);
                curPage = oldPage;
                return;
            }
            m_realtimeAudioValidated = true;
        }
    }

    QFileInfo fileInfo(QFileInfo(page->getFileName()).path());

    // Save a real, writable document before playing it when that is requested.
    // Documents that are not written to disk here (unnamed, examples and other
    // read-only sources, unwritable locations, or "save before playing" turned
    // off) must be played from a session copy of the editor text, otherwise
    // Csound would read the old contents of the file on disk.
    const bool saveBeforePlay = !page->getFileName().isEmpty()
            && m_options->saveChanges && fileInfo.isWritable()
            && !page->readOnly
            && !page->getFileName().startsWith(":/", Qt::CaseInsensitive);
    bool savedToFile = false;
    if (saveBeforePlay) { // is modified returns sometimes wrongly false. save anyway when asked TODO: degub DocumentPage::isModified()
        if (!save()) {
            if (curPage == oldPage) {
                runAct->setChecked(false);
            }
            curPage = oldPage;
            return;
        }
        savedToFile = true;
    }
    QString fileName = page->getFileName();
    QString fileName2;
    m_options->csdPath = "";
    if (fileName.contains('/')) {
        QDir::setCurrent(fileName.left(fileName.lastIndexOf('/')));
    }

    if (fileName.endsWith(".html",Qt::CaseInsensitive)) {
        QMessageBox::warning(this,
                             tr("CsoundQt"),
                             tr("Csound in html files should be started from html code."),
                             QMessageBox::Ok);
        runAct->setChecked(false);
        curPage = documentTabs->currentIndex();
        return;
    }
    if (!fileName.isEmpty()
            && !fileName.endsWith(".csd",Qt::CaseInsensitive))  {
        if (page->askForFile)
            getCompanionFileName();
        // FIXME run orc file when sco companion is currently active
        if (fileName.endsWith(".sco",Qt::CaseInsensitive)) {
            //Must switch filename order when open file is a sco file
            fileName2 = fileName;
            fileName = page->getCompanionFileName();
        } else if (fileName.endsWith(".orc",Qt::CaseInsensitive) &&
                   page->getCompanionFileName().isEmpty()) {
            //TODO: create empty score file
        }
        else
            fileName2 = page->getCompanionFileName();
    }
    QString runFileName1 = fileName;
    QString runFileName2;
    const bool isCsd = fileName.isEmpty()
            || fileName.endsWith(".csd", Qt::CaseInsensitive);
    // Whenever the editor text did not reach the file we are about to play,
    // write it to a session copy first. This covers unnamed documents,
    // examples read from the resource or their read-only source directory,
    // and any case where the pre-play save above was skipped. A file that
    // already holds exactly the editor's code is played directly, so that
    // relative paths keep resolving from its own folder.
    const bool documentCurrent = isCsd && !savedToFile
            && documentMatchesFile(page);
    const bool needsTempFile = !savedToFile && !documentCurrent;
    const QString renderCopy = m_renderStates.contains(page)
            ? m_renderStates.value(page).scoreFile : QString();
    if (!renderCopy.isEmpty()) {
        // This render uses its own copy of the document: the render dialog
        // rewrote the score's end marker. renderDocument() wrote the file.
        runFileName1 = renderCopy;
    } else if (needsTempFile && isCsd) {
        QDEBUG << "***** Using temporary file for filename" << fileName;
        const QString tempPath = writePlaybackTempFile(page, fileName);
        if (tempPath.isEmpty()) {
            QMessageBox::critical(this, tr("CsoundQt"),
                                  tr("Error creating temporary file."),
                                  QMessageBox::Ok);
            if (curPage == oldPage) {
                runAct->setChecked(false);
            }
            curPage = oldPage;
            return;
        }
        // A previous play of this page may still be registered. Replace its
        // file only after the new one has been written successfully.
        const QString previousTemp = m_playbackTempFiles.value(page);
        if (!previousTemp.isEmpty() && previousTemp != tempPath) {
            QFile::remove(previousTemp);
        }
        m_playbackTempFiles.insert(page, tempPath);
        runFileName1 = tempPath;
    }
    runFileName2 = page->getCompanionFileName();
    // Keep a meaningful name for auto-named JACK clients when the document
    // itself has no file name.
    m_options->docName = fileName.isEmpty() ? runFileName1 : fileName;
    m_options->documentDir = performedDocumentDirectory(fileName);
    m_options->fileName1 = runFileName1;
    m_options->fileName2 = runFileName2;
    m_options->rt = realtime;
    // Fallback 0dBFS: only pass --0dbfs=1 when the csd does not set 0dbfs
    // itself (orchestra header assignment or --0dbfs in <CsOptions>).
    m_options->csdSetsDbfs32768 = CsoundOptions::textSetsDbfs32768(
                page->getBasicText(), page->getOptionsText());
    if (!m_options->simultaneousRun) {
        stopAllOthers();
#if defined(CSQT_QTHTML)
        csoundHtmlView->stop();
#endif
    }
    // A syntax check is not a performance: leave the Run/Play indicator in its
    // current state and skip all performance-state UI updates below.
    const bool checkingSyntax = m_options->checkSyntaxOnly;
    if (curPage == oldPage && !checkingSyntax) {
        runAct->setChecked(true);  // In case the call comes from a button
    }
    int ret = page->play(m_options);
    if (ret == 0 && realtime)
        m_virtualMidiTargetPage = page;
    if (ret != 0) {
        // No engine is using the session copy. Its source document is still in
        // memory, so keeping the copy would only create false recovery data.
        removePlaybackTempFile(page);
    }
    if (checkingSyntax) {
        removePlaybackTempFile(page);
        const QString message = ret == 0 ? tr("Syntax check passed")
                                         : tr("Syntax check failed");
        Notification::showTransient(this, message, 4000);
        statusBarMessage(message);
        curPage = oldPage;
        updateEvaluateAction();
        return;
    }
    if (ret == -1) {
        QMessageBox::critical(this, "CsoundQt", tr("Internal error running Csound."),
                              QMessageBox::Ok);
    } else if (ret == -2) {
        // Error creating temporary file
        runAct->setChecked(false);
        qDebug() << "CsoundQt::play - Error creating temporary file";
    } else if (ret == -3) {
        // Csound compilation failed
        runAct->setChecked(false);
    } else if (ret == 0) {
        // No problem:
        // set playing icon on tab
        updateTabIcon(index);

        // enable widgets
        if (realtime)
            updatePerformanceInfo(page);
        if (m_options->showWidgetsOnRun && isCsd) {
            if (m_detachedWidgetPages.contains(page)) {
                page->widgetsVisible(true);
                if (QWidget *window = detachedWidgetWindow(page)) {
                    window->show();
                    window->raise();
                    window->activateWindow();
                }
                showWidgetsAct->setChecked(true);
            } else if (!m_options->widgetsIndependent) {
                // Show and raise the panel even when docked: if it was hidden
                // or its tab sits behind another dock (e.g. Help), it must be
                // brought forward, otherwise the widgets stay hidden until the
                // user interacts with the panel.
                widgetPanel->show();
                widgetPanel->raise();
                showWidgetsAct->setChecked(true);
            }
            else {
                page->widgetsVisible(true);
                showWidgetsAct->setChecked(true);
            }
            if (!m_detachedWidgetPages.contains(page))
                widgetPanel->setFocus(Qt::OtherFocusReason);
            page->focusWidgets();
        }
    } else {
        qDebug() << "play: Return value not understood!";
        return;
    }
#if defined(CSQT_QTHTML)
    if (!documentPages.isEmpty() && !documentPages[curPage]->getHtmlText().isEmpty()) {
        if ( !m_options->saveChanges ) { // otherwise the htmlview gets updated on save
            updateHtmlView();
            qDebug()<<"update html on run";
        }
        DocumentPage *documentPage = documentPages[curPage];
        if (!documentPage->getHtmlText().isEmpty()) {
            CsoundEngine *engine = documentPage->getEngine();
            csoundHtmlView->setCsoundEngine(engine);
        }
    }
#endif
    curPage = oldPage;
    updateEvaluateAction();
}

QString CsoundQt::sessionTempDir()
{
    if (!m_sessionTempDir.isEmpty() && QDir(m_sessionTempDir).exists())
        return m_sessionTempDir;

    if (m_sessionLock) {
        m_sessionLock->unlock();
        delete m_sessionLock;
        m_sessionLock = nullptr;
    }
    const QString path = QDir::tempPath() + QDir::separator()
            + QString("CsoundQt-session-%1-%2")
              .arg(QDateTime::currentMSecsSinceEpoch())
              .arg(QCoreApplication::applicationPid());
    if (!QDir().mkpath(path)) {
        qWarning() << "Could not create temporary session directory" << path;
        return QString();
    }
#ifndef Q_OS_WIN
    // Temporary sources can contain user code; keep them private to the owner.
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                | QFileDevice::ExeOwner);
#endif
    m_sessionTempDir = path;

    // The lock tells a second CsoundQt instance that this session is still
    // alive, so it must not offer or delete its files.
    m_sessionLock = new QLockFile(path + QDir::separator() + ".lock");
    m_sessionLock->setStaleLockTime(0);
    if (!m_sessionLock->tryLock(0))
        qWarning() << "Could not lock temporary session directory" << path;
    return m_sessionTempDir;
}

QString CsoundQt::writePlaybackTempFile(DocumentPage *page,
                                        const QString &sourceFileName,
                                        double renderLimit)
{
    QString baseName;
    if (!sourceFileName.isEmpty()) {
        baseName = QFileInfo(sourceFileName).fileName();
    } else {
        const int index = documentPages.indexOf(page);
        if (index >= 0)
            baseName = documentTabs->tabText(index);
    }
    baseName = baseName.trimmed();
    // The tab label carries the modified marker; it is not part of the name.
    if (baseName.endsWith('*'_L1))
        baseName.chop(1);
    if (baseName.isEmpty())
        baseName = "untitled.csd";
    // Keep the recovered names usable on every platform.
    baseName.replace(QRegularExpression(uR"([\\/:*?"<>|])"_s), "_");
    if (QFileInfo(baseName).suffix().isEmpty())
        baseName += ".csd";

    QByteArray data;
    if (sourceFileName.startsWith(":/examples/", Qt::CaseInsensitive)) {
        // Examples can contain a <CsFileB> section with embedded data. The
        // editor text cannot reproduce that, so copy the original file then.
        // Use the page text, not only the editor text: a modified widget
        // layout lives in <bsbPanel> and must survive recovery as well.
        const QString fullText = page->getFullText();
        if (!fullText.contains("<CsFileB")) {
            data = fullText.toUtf8();
        } else {
            QFile original(sourceFileName);
            if (!original.open(QIODevice::ReadOnly)) {
                qWarning() << "Could not open example file" << sourceFileName;
                return QString();
            }
            data = original.readAll();
        }
    } else {
        // The recovery copy must contain the complete document, including
        // widgets and presets; getBasicText() would drop a modified GUI.
        data = page->getFullText().toUtf8();
    }

    if (renderLimit > 0.0) {
        // Limit this copy only: the render dialog comments out the document's
        // end marker, adds an instrument that stops the performance at the
        // requested time and appends the new marker. The file on disk is never
        // changed.
        const QString text = ScoreDuration::withRenderLimit(
                    QString::fromUtf8(data), renderLimit);
        if (text.isEmpty()) {
            qWarning() << "Cannot add the render length to" << sourceFileName;
            return QString();
        }
        data = text.toUtf8();
    }

    // Prefer the document's own folder: the copy then lives where the
    // original does, so relative paths in the score keep resolving. Folders
    // that are not writable (installed examples, resources) and documents
    // without a file fall back to the session directory.
    const QFileInfo sourceInfo(sourceFileName);
    QString preferredDir;
    QString preferredName;
    bool besideSource = false;
    if (!sourceFileName.isEmpty()
            && !sourceFileName.startsWith(":/"_L1)
            && !sourceInfo.absolutePath().isEmpty()
            && QFileInfo(sourceInfo.absolutePath()).isWritable()) {
        preferredDir = sourceInfo.absolutePath();
        const QString stem = sourceInfo.completeBaseName().isEmpty()
                ? u"untitled"_s : sourceInfo.completeBaseName();
        preferredName = u".csqt-play-"_s + stem + u".csd"_s;
        besideSource = true;
    }
    else {
        preferredDir = sessionTempDir();
        preferredName = baseName;
    }
    if (preferredDir.isEmpty())
        return QString();

    const auto writeTo = [&data](const QString &dirPath,
                                 const QString &name) -> QString {
        QDir dir(dirPath);
        QString path = dir.absoluteFilePath(name);
        if (QFile::exists(path)) {
            const QString stem = QFileInfo(name).completeBaseName();
            const QString suffix = QFileInfo(name).suffix();
            for (int n = 2; ; ++n) {
                path = dir.absoluteFilePath(
                            QString("%1-%2.%3").arg(stem).arg(n).arg(suffix));
                if (!QFile::exists(path))
                    break;
            }
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            qWarning() << "Could not create playback temporary file" << path
                       << file.errorString();
            return QString();
        }
#ifndef Q_OS_WIN
        file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#endif
        if (file.write(data) != data.size()) {
            qWarning() << "Could not write playback temporary file" << path
                       << file.errorString();
            file.close();
            QFile::remove(path);
            return QString();
        }
        file.close();
        return path;
    };

    QString path = writeTo(preferredDir, preferredName);
    if (path.isEmpty() && besideSource) {
        // The folder looked writable but was not: use the session directory.
        const QString fallbackDir = sessionTempDir();
        if (!fallbackDir.isEmpty())
            path = writeTo(fallbackDir, baseName);
    }
    return path;
}

void CsoundQt::removePlaybackTempFile(DocumentPage *page)
{
    const QString path = m_playbackTempFiles.take(page);
    if (!path.isEmpty())
        QFile::remove(path);
}

void CsoundQt::cleanupPlaybackTempFiles()
{
    for (auto it = m_playbackTempFiles.cbegin();
         it != m_playbackTempFiles.cend(); ++it) {
        QFile::remove(it.value());
    }
    m_playbackTempFiles.clear();

    if (m_sessionLock) {
        m_sessionLock->unlock();
        delete m_sessionLock;
        m_sessionLock = nullptr;
    }
    if (!m_sessionTempDir.isEmpty()) {
        QDir(m_sessionTempDir).removeRecursively();
        m_sessionTempDir.clear();
    }
}

void CsoundQt::checkForRecoveredFiles()
{
    if (m_recoveryChecked)
        return;
    m_recoveryChecked = true;
    if (m_noRecovery)
        return;

    QDir tempDir(QDir::tempPath());
    const QStringList dirNames = tempDir.entryList(
                QStringList() << "CsoundQt-session-*",
                QDir::Dirs | QDir::NoDotAndDotDot,
                QDir::Time | QDir::Reversed);
    if (dirNames.isEmpty())
        return;

    QStringList staleDirs;
    QString recoveryDir;
    QStringList files;
    for (const QString &name : dirNames) {
        const QString dirPath = tempDir.absoluteFilePath(name);
        if (dirPath == m_sessionTempDir)
            continue;
        // If the lock can be acquired, the previous owner is gone.
        QLockFile lock(dirPath + QDir::separator() + ".lock");
        lock.setStaleLockTime(0);
        if (!lock.tryLock(0))
            continue;
        lock.unlock();
        staleDirs << dirPath;
        if (!recoveryDir.isEmpty())
            continue;
        QDir dir(dirPath);
        const QStringList entries = dir.entryList(
                    QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
        for (const QString &entry : entries) {
            if (entry == ".lock")
                continue;
            if (recoveryDir.isEmpty())
                recoveryDir = dirPath;
            files << dir.absoluteFilePath(entry);
        }
    }

    QStringList selected;
    if (!files.isEmpty()) {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Recover temporary files"));
        auto *layout = new QVBoxLayout(&dialog);
        auto *label = new QLabel(tr("CsoundQt did not shut down normally. "
                                    "These files were being played and were not "
                                    "removed. Select the files to recover:"),
                                 &dialog);
        label->setWordWrap(true);
        layout->addWidget(label);
        auto *list = new QListWidget(&dialog);
        for (const QString &path : files) {
            auto *item = new QListWidgetItem(QFileInfo(path).fileName(), list);
            item->setData(Qt::UserRole, path);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(Qt::Checked);
        }
        layout->addWidget(list);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok
                                             | QDialogButtonBox::Cancel,
                                             &dialog);
        buttons->button(QDialogButtonBox::Ok)->setText(tr("Recover"));
        buttons->button(QDialogButtonBox::Ok)->setDefault(true);
        buttons->button(QDialogButtonBox::Cancel)->setText(tr("Discard"));
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addWidget(buttons);
        dialog.resize(560, 320);

        if (dialog.exec() == QDialog::Accepted) {
            for (int i = 0; i < list->count(); ++i) {
                QListWidgetItem *item = list->item(i);
                if (item->checkState() == Qt::Checked)
                    selected << item->data(Qt::UserRole).toString();
            }
        }
    }

    if (!selected.isEmpty()) {
        // The initial empty document is only a placeholder. Remove it before
        // adding the recovered documents, unless the user already opened a
        // real file (or restored a session) in the meantime.
        if (documentPages.size() == 1
                && documentPages[0]->getFileName().isEmpty()
                && !documentPages[0]->isModified()) {
            deleteTab(0);
        }
        for (const QString &path : selected)
            openRecoveredFile(path);
        if (documentPages.isEmpty())
            newFile();
    }

    // The old session is over; do not offer these files again next time.
    for (const QString &dirPath : staleDirs) {
        if (dirPath != m_sessionTempDir)
            QDir(dirPath).removeRecursively();
    }
}

void CsoundQt::openRecoveredFile(const QString &path)
{
    const QString displayName = QFileInfo(path).fileName();
    const QString oldLastUsedDir = lastUsedDir;
    const int index = loadFile(path);
    if (index < 0 || index >= documentPages.size())
        return;
    DocumentPage *page = documentPages[index];
    if (page->getFileName() != path)
        return; // e.g. a PDF opened in a viewer instead of a tab

    // The copy only holds the text that was being played. The open document
    // must not keep pointing at it: it is deleted after recovery, and Save must
    // ask for a real file name.
    m_fileWatcher->removePath(path);
    recentFiles.removeAll(path);
    lastUsedDir = oldLastUsedDir;
    page->setFileName("");
    page->setTemporaryName(displayName);
    setCurrentFile("");
    // DocumentPage::setModified(true) only announces the change; the actual
    // state lives in the view and is what closeTab()/save() query.
    page->getView()->setModified(true);
    page->setModified(true);
    updateTabText(index);
    if (index == curPage)
        setWindowModified(true);
    fillFileMenu();
}

void CsoundQt::runInTerm(bool realtime)
{
    if (isUdoFile(documentPages[curPage]->getFileName())) {
        showUdoNotRunnable();
        runAct->setChecked(false);
        return;
    }
    QString fileName = documentPages[curPage]->getFileName();
    QTemporaryFile tempFile(QDir::tempPath() + QDir::separator() + "CsoundQtExample-XXXXXX.csd");
    tempFile.setAutoRemove(false);
    if (fileName.isEmpty() || fileName.startsWith(":/")) {
        if (!tempFile.open()) {
            QMessageBox::critical(this, tr("Error running terminal"),
                                  tr("Error creating temp file"));
            runAct->setChecked(false);
            return;
        }
        QString csdText = documentPages[curPage]->getTextWithoutWidgets();
        fileName = tempFile.fileName();
        tempFile.write(csdText.toUtf8());
        tempFile.flush();
        if (!tempScriptFiles.contains(fileName))
            tempScriptFiles << fileName;
    }
    QString script = generateScript(realtime, fileName);
    QTemporaryFile scriptFile(QDir::tempPath() + QDir::separator() + SCRIPT_NAME);
    scriptFile.setAutoRemove(false);
    if (!scriptFile.open()) {
        runAct->setChecked(false);
        QMessageBox::critical(this, tr("Error running terminal"),
                              tr("Error generating the script to be run at the terminal"));
        return;
    }
    QTextStream out(&scriptFile);
    out << script;
    scriptFile.close();
    scriptFile.setPermissions(QFile::ExeOwner| QFile::WriteOwner| QFile::ReadOwner);
    QString scriptFileName = scriptFile.fileName();
    QStringList args;
    QString termexe = m_options->terminal;
#if defined(FLATPAK_BUILD)
    // Inside a flatpak the terminal set in the preferences is not accessible,
    // so always use the foot terminal bundled with the flatpak.
    termexe = QStringLiteral(FLATPAK_TERM_EXECUTABLE);
#endif
    if (termexe.isEmpty()) {
        QMessageBox::information(this, tr("Run in Terminal"),
                                 tr("No terminal application is configured.\n"
                                    "Set one in Settings > External."));
        runAct->setChecked(false);
        return;
    }
#if defined(Q_OS_MACOS)
    args << "-a" << termexe << scriptFileName;
    termexe = "open";
#elif defined(Q_OS_WIN32)
    args << scriptFileName;
#else
    args << "-e" << scriptFileName;
#endif
    if(startProcess(termexe, args, nullptr, u"terminal"_s)) {
        QMessageBox::critical(this, tr("Error running terminal"),
                              tr("Could not run terminal program: '%1'\nArgs: %2\n"
                                 "Check environment tab in preferences.").arg(termexe, args.join(" ")));
    }
    runAct->setChecked(false);
    if (!tempScriptFiles.contains(scriptFileName))
        tempScriptFiles << scriptFileName;
}

void CsoundQt::pause(int index)
{
    if (index == -1) {
        if (WidgetWindow *window = activeWidgetWindow()) {
            window->page()->pause();
            return;
        }
    }
    int docIndex = index;
    if (docIndex == -1) {
        docIndex = curPage;
    }
    if (docIndex >= 0 && docIndex < documentPages.size()) {
        documentPages[docIndex]->pause();
        if (documentPages[docIndex]->getEngine()->isPaused() ) {
            documentTabs->setTabIcon(docIndex, ThemedIcons::icon(QString(":/themes/%1/media-pause.svg").arg(m_options->theme )));
        } else {
            documentTabs->setTabIcon(docIndex, ThemedIcons::icon(QString(":/themes/%1/media-play.svg").arg(m_options->theme )));
        }
    }
}

void CsoundQt::stop(int index)
{
    if (index == -1) {
        if (WidgetWindow *window = activeWidgetWindow()) {
            stopDetached(window->page());
            return;
        }
    }
    // Must guarantee that csound has stopped when it returns
    int docIndex = index;
    if (docIndex == -1) {
        docIndex = curPage;
    }
    if (curPage >= documentPages.size()) {
        return; // A bit of a hack to avoid crashing when documents are deleted very quickly...
    }
#if defined(CSQT_QTHTML)
    csoundHtmlView->stop();
    //csoundHtmlView->setCsoundEngine(nullptr); // probably crashes it...
#endif
    Q_ASSERT(docIndex >= 0);
    if (docIndex >= documentPages.size()) {
        qDebug() << "CsoundQt::stop : document index" << docIndex
                 << "out of range (max=" << documentPages.size() << ")";
        markStopped();
        return;
    }



    if (documentPages[docIndex]->isRunning()) {
        documentPages[docIndex]->stop();
        updateTabIcon(docIndex);

#ifdef Q_OS_WIN
        // necessary since sometimes fltk plugin closes the OLE/COM connection on csoundCleanup
        HRESULT result = OleInitialize(NULL);
        if (result) {
            qDebug()<<"Problem with OleInitialization" << result;
        }
#endif

    }
    removePlaybackTempFile(documentPages[docIndex]);
    updateTabIcon(docIndex);
    markStopped();
}

void CsoundQt::stopAll()
{
    for (int i = 0; i < documentPages.size(); i++) {
        if (documentPages[i]->isRunning())
            documentPages[i]->stop();
        removePlaybackTempFile(documentPages[i]);
        updateTabIcon(i);
    }
    for (WidgetWindow *window : m_widgetWindows) {
        if (window->page()->isRunning())
            window->page()->stop();
        removePlaybackTempFile(window->page());
    }
    markStopped();
}

void CsoundQt::stopAllOthers()
{
    for (int i = 0; i < documentPages.size(); i++) {
        if (i != curPage) {
            DocumentPage *documentPage = documentPages[i];
            if (documentPage->isRunning())
                documentPage->stop();
            removePlaybackTempFile(documentPage);
            updateTabIcon(i);
        }
    }
    // The main document is being started, so detached widget-only documents
    // are "others" too.
    for (WidgetWindow *window : m_widgetWindows) {
        if (window->page()->isRunning())
            window->page()->stop();
        removePlaybackTempFile(window->page());
    }
    //	markStopped();
}

void CsoundQt::markStopped()
{
    DocumentPage * senderPage = dynamic_cast<DocumentPage *>(sender());
    if (senderPage) {
        int index = documentPages.indexOf(senderPage);
        //qDebug() << "Stop was sent from: " << index;
        finishRecording(senderPage);
        removePlaybackTempFile(senderPage);
        updateTabIcon(index);
    }
    if (DocumentPage *currentPage = getCurrentDocumentPage())
        finishRecording(currentPage);
    updateTabIcon(curPage);
    runAct->setChecked(false);
    if (recAct != nullptr && recAct->isChecked()) {
        QSignalBlocker blocker(recAct);
        recAct->setChecked(false);
    }
    updateEvaluateAction();
    updatePerformanceInfo(nullptr);
#ifdef CSQT_DEBUGGER
    m_debugPanel->stopDebug();
#endif
}

void CsoundQt::perfEnded()
{
    finishRecording(getCurrentDocumentPage());
    runAct->setChecked(false);
    updateEvaluateAction();
    updatePerformanceInfo(nullptr);
}

void CsoundQt::record(bool rec) {
    if (WidgetWindow *window = activeWidgetWindow()) {
        if (!recordOnPage(window->page(), rec) && rec && recAct != nullptr) {
            QSignalBlocker blocker(recAct);
            recAct->setChecked(false);
        }
        return;
    }
    record(rec, curPage);
}

bool CsoundQt::recordOnPage(DocumentPage *page, bool rec)
{
    if (page == nullptr)
        return false;
    if (rec && isUdoFile(page->getFileName())) {
        showUdoNotRunnable();
        return false;
    }
    if (rec && !page->isRunning()) {
        showRecordingRequiresPerformance();
        return false;
    }
    if (rec) {
        if (page == getCurrentDocumentPage() && page->getFileName().isEmpty()) {
            if (!saveAs())
                return false;
        }
        const QString documentName = page->getFileName();
        if (documentName.startsWith(':'_L1)) {
            QMessageBox::critical(static_cast<QWidget *>(parent()),
                                  tr("CsoundQt"),
                                  tr("You must save the examples to use Record."),
                                  QMessageBox::Ok);
            return false;
        }
        QString targetDir;
        if (m_fullKiosk) {
            // A kiosk app is independent of a document/render folder; use the
            // platform's user music directory.
            targetDir = userMusicDirectory();
        } else {
            const QString csdDir = QFileInfo(documentName).absolutePath();
            const QString renderFolder = resolveRenderFolder(
                        m_options->renderFolder, csdDir);
            targetDir = renderFolder.isEmpty() ? csdDir : renderFolder;
        }
        if (!targetDir.isEmpty() && !QDir().mkpath(targetDir)) {
            Notification::showTransient(
                        this, tr("Cannot create the recording folder:\n%1")
                        .arg(QDir::toNativeSeparators(targetDir)), 5000);
            return false;
        }
        const QString baseName = QFileInfo(documentName).completeBaseName().isEmpty()
                ? u"untitled"_s : QFileInfo(documentName).completeBaseName();
        QString recordingPath;
        for (int suffix = 1; ; ++suffix) {
            const QString candidate = QDir(targetDir).filePath(
                        baseName + u"-"_s + QStringLiteral("%1")
                        .arg(suffix, 2, 10, QLatin1Char('0'))
                        + u".wav"_s);
            if (!QFileInfo::exists(candidate)) {
                recordingPath = candidate;
                break;
            }
        }
        finishRecording(page);
        const int ret = page->record(m_options->sampleFormat, recordingPath);
        const int index = documentPages.indexOf(page);
        if (index >= 0)
            updateTabIcon(index);
        if (ret != 0)
            return false;
        ActiveRecording recording;
        recording.page = page;
        recording.outputPath = recordingPath;
        recording.csdFile = documentName.isEmpty()
                ? tr("(untitled)")
                : QFileInfo(documentName).absoluteFilePath();
        switch (m_options->sampleFormat) {
        case 0: recording.formatName = tr("16 bit int"); break;
        case 1: recording.formatName = tr("24 bit int"); break;
        default: recording.formatName = tr("32 bit float"); break;
        }
        if (CsoundEngine *engine = page->getEngine())
            recording.sampleRate = engine->currentSampleRate();
        recording.startMs = QDateTime::currentMSecsSinceEpoch();
        m_activeRecordings.append(recording);
        currentAudioFile = recordingPath;
        if (m_recordingClockTimer != nullptr
                && !m_recordingClockTimer->isActive()) {
            m_recordingClockTimer->start();
        }
        QWidget *context = QApplication::activeWindow();
        Notification::showTransient(
                    context != nullptr ? context : this,
                    tr("Recording started"), 2500);
        updatePerformanceInfo(index == curPage
                              ? page : getCurrentDocumentPage());
        emit recordingStateChanged(page, true);
        return true;
    }
    page->stopRecording();
    finishRecording(page);
    const int index = documentPages.indexOf(page);
    if (index >= 0)
        updateTabIcon(index);
    return true;
}

void CsoundQt::record(bool rec, int index=-1)
{
    if (index==-1) index=curPage;
    if (index < 0 || index >= documentPages.size()) {
        if (recAct != nullptr) {
            QSignalBlocker blocker(recAct);
            recAct->setChecked(false);
        }
        return;
    }
    if (!recordOnPage(documentPages[index], rec) && rec && recAct != nullptr) {
        QSignalBlocker blocker(recAct);
        recAct->setChecked(false);
    }
}

bool CsoundQt::isRecordingPage(DocumentPage *page) const
{
    if (page == nullptr)
        return false;
    for (const ActiveRecording &recording : m_activeRecordings) {
        if (recording.page.data() == page)
            return true;
    }
    return false;
}

QString CsoundQt::recordingElapsedTime(DocumentPage *page) const
{
    if (page == nullptr)
        return {};
    for (const ActiveRecording &recording : m_activeRecordings) {
        if (recording.page.data() != page)
            continue;
        const qint64 elapsedMs = qMax<qint64>(
                    0, QDateTime::currentMSecsSinceEpoch() - recording.startMs);
        const int totalSeconds = int(elapsedMs / 1000);
        return QStringLiteral("%1:%2")
                .arg(totalSeconds / 60, 2, 10, '0'_L1)
                .arg(totalSeconds % 60, 2, 10, '0'_L1);
    }
    return {};
}

void CsoundQt::finalizeRecording(const ActiveRecording &recording)
{
    if (recording.outputPath.isEmpty())
        return;
    const qint64 elapsedMs = qMax<qint64>(
                0, QDateTime::currentMSecsSinceEpoch() - recording.startMs);
    const double duration = double(elapsedMs) / 1000.0;
    RenderJob job;
    job.id = m_nextRenderJobId++;
    job.csdFile = recording.csdFile;
    job.soundFile = recording.outputPath;
    job.format = recording.formatName;
    job.duration = duration;
    job.sampleRate = recording.sampleRate;
    job.peakComputed = false;
    m_renderHistory.append(job);
    refreshRenderHistoryTable();

    DocumentPage *page = recording.page.data();
    if (page != nullptr && documentPages.contains(page)) {
        const QFileInfo fileInfo(recording.outputPath);
        FinishedRender finished;
        finished.path = recording.outputPath;
        finished.duration = duration;
        finished.size = fileInfo.size();
        finished.fileExists = fileInfo.isFile();
        finished.text = tr("Recorded %1").arg(recording.outputPath);
        m_renderFinished.insert(page, finished);
        if (page == getCurrentDocumentPage())
            updateRenderStatusForCurrentPage();
    }

    QWidget *notificationParent = nullptr;
    for (WidgetWindow *window : m_widgetWindows) {
        if (window != nullptr && window->page() == page) {
            notificationParent = window;
            break;
        }
    }
    if (notificationParent == nullptr) {
        QWidget *active = QApplication::activeWindow();
        notificationParent = active != nullptr ? active : this;
    }
    Notification::showTransient(
                notificationParent,
                tr("Finished recording %1.").arg(
                    QFileInfo(recording.outputPath).fileName()),
                3000, false, Notification::Horizontal::Right,
                Notification::Vertical::Top,
                [this]() { showRenderHistory(); });
    emit recordingStateChanged(page, false);
}

void CsoundQt::finishRecording(DocumentPage *page)
{
    if (page == nullptr)
        return;
    bool finalized = false;
    for (int i = m_activeRecordings.size() - 1; i >= 0; --i) {
        if (m_activeRecordings.at(i).page.data() != page)
            continue;
        const ActiveRecording recording = m_activeRecordings.takeAt(i);
        finalizeRecording(recording);
        finalized = true;
    }
    if (m_activeRecordings.isEmpty() && m_recordingClockTimer != nullptr)
        m_recordingClockTimer->stop();
    if (finalized)
        updatePerformanceInfo(nullptr);
}

void CsoundQt::updateRecordingClock()
{
    for (int i = m_activeRecordings.size() - 1; i >= 0; --i) {
        const ActiveRecording &recording = m_activeRecordings.at(i);
        DocumentPage *page = recording.page.data();
        if (page != nullptr && page->isRunning() && page->isRecording())
            continue;
        const ActiveRecording ended = m_activeRecordings.takeAt(i);
        finalizeRecording(ended);
    }
    if (m_activeRecordings.isEmpty() && m_recordingClockTimer != nullptr)
        m_recordingClockTimer->stop();
    updatePerformanceInfo(nullptr);
}


void CsoundQt::sendEvent(QString eventLine, double delay)
{
    sendEvent(curCsdPage, eventLine, delay);
}

void CsoundQt::sendEvent(int index, QString eventLine, double delay)
{
    int docIndex = index;
    if (docIndex == -1) {
        docIndex = curPage;
    }
    if (docIndex >= 0 && docIndex < documentPages.size()) {
        documentPages[docIndex]->queueEvent(eventLine, delay);
    }
}

void CsoundQt::render()
{
    renderDocument(true);
}

void CsoundQt::renderWithoutDialog()
{
    renderDocument(false);
}

bool CsoundQt::isRendering() const
{
    return !m_renderStates.isEmpty();
}

void CsoundQt::renderDocument(bool showDialog)
{
    if (curPage >= 0 && curPage < documentPages.size()
            && isUdoFile(documentPages[curPage]->getFileName())) {
        showUdoNotRunnable();
        return;
    }

    DocumentPage *page = documentPages[curPage];

    // A document can perform only one thing at a time. Refuse cleanly instead
    // of resetting the status bar for a render the engine would not start.
    if (m_renderStates.contains(page)) {
        Notification::showTransient(
                    this, tr("This document is already being rendered"), 4000);
        return;
    }
    if (page->isRunning()) {
        Notification::showTransient(
                    this, tr("Stop the performance before rendering"), 4000);
        return;
    }

    const QString documentName = page->getFileName();
    const bool hasDocumentFile = !documentName.isEmpty()
            && !documentName.startsWith(':'_L1);
    const QString csdDir = hasDocumentFile
            ? QFileInfo(documentName).absolutePath()
            : QString();

    // Find an output file given in the options. Command-line options
    // ("Additional flags") take precedence over <CsOptions>; the render tab's
    // "Ignore CsOptions" setting suppresses the latter. As with Csound, the
    // last -o in a given source wins.
    QString outputOption;
    if (m_options->additionalFlagsActive)
        outputOption = lastOutputOption(m_options->additionalFlags);
    if (outputOption.isEmpty() && !m_renderDialogSettings.ignoreCsOptions)
        outputOption = lastOutputOption(stripOptionComments(page->getOptionsText()));

    // A --nosound/-n flag in the options suppresses sound output. The dialog
    // reflects it but lets the user override it for this render.
    bool documentHasNoSound = false;
    if (m_options->additionalFlagsActive)
        documentHasNoSound = hasNoSoundOption(m_options->additionalFlags);
    if (!documentHasNoSound && !m_renderDialogSettings.ignoreCsOptions)
        documentHasNoSound = hasNoSoundOption(page->getOptionsText());

    const bool outputOptionIsFile = !outputOption.isEmpty()
            && !isSpecialOutputName(outputOption);
    const QString optionPath = outputOptionIsFile
            ? resolveRenderOutput(outputOption, documentName, csdDir)
            : outputOption;

    const QString renderFolder = resolveRenderFolder(m_options->renderFolder, csdDir);

    // The extension follows the file type remembered by the render dialog; the
    // dialog retypes it when another type is chosen.
    const int rememberedFileType = qBound(
                0, m_renderDialogSettings.fileType,
                qMax(0, m_configlists.renderFileTypeExtensions.size() - 1));
    const QString extension = firstFileTypeExtension(
                m_configlists.renderFileTypeExtensions.value(rememberedFileType));
    const QString baseName = hasDocumentFile
            ? QFileInfo(documentName).completeBaseName()
            : u"untitled"_s;

    // Default automatic output:
    // <render folder or csd folder>/<csd basename>.<extension>
    QString automaticPath;
    const QString baseDir = renderFolder.isEmpty() ? csdDir : renderFolder;
    if (!baseName.isEmpty() && !extension.isEmpty() && !baseDir.isEmpty())
        automaticPath = QDir(baseDir).filePath(baseName + extension);

    // The file the dialog's filename line starts with.
    QString suggestedPath = automaticPath;
    if (outputOptionIsFile) {
        // A directory in -o means "this folder", not "this file".
        suggestedPath = QFileInfo(optionPath).isDir()
                ? QDir(optionPath).filePath(baseName + extension)
                : optionPath;
    } else if (suggestedPath.isEmpty()) {
        const QString folder = !renderFolder.isEmpty() ? renderFolder
                : (!csdDir.isEmpty() ? csdDir : QDir::homePath());
        suggestedPath = QDir(folder).filePath(baseName + extension);
    }

    // What the score says about the render length; the dialog shows it and
    // can replace the end marker for this render. A .csd without a score
    // section has no score at all (Csound waits until it is stopped), so its
    // length is unknown and the render copy gets a score section.
    const QString documentText = page->getFullText();
    const bool hasScoreSection = documentText.contains(u"<CsScore"_s);
    const bool isCsdDocument = documentName.isEmpty()
            || documentName.endsWith(u".csd"_s, Qt::CaseInsensitive);
    const ScoreDuration::Result scoreDuration = ScoreDuration::parse(
                isCsdDocument && hasScoreSection ? page->getSco() : QString());

    QString outputPath;
    bool noSound = false;
    bool overridingNoSound = false;
    if (showDialog) {
        RenderDialog dialog(&m_configlists, this);
        dialog.setSettings(m_renderDialogSettings);
        dialog.setFileName(suggestedPath);
        dialog.setDocumentNoSound(documentHasNoSound);
        dialog.setScoreDuration(isCsdDocument && scoreDuration.defined,
                                scoreDuration.seconds);
        if (dialog.exec() != QDialog::Accepted)
            return;
        m_renderDialogSettings = dialog.settings();
        outputPath = dialog.fileName();
        overridingNoSound = dialog.overridingDocumentNoSound();
        noSound = m_renderDialogSettings.noSound || outputPath.isEmpty();
        if (noSound)
            outputPath.clear();

        // A score of unknown length with no End Time set may render forever.
        if (isCsdDocument && m_renderDialogSettings.duration <= 0.0
                && (!hasScoreSection || !scoreDuration.defined)) {
            const QMessageBox::StandardButton answer = QMessageBox::question(
                        this, tr("Render"),
                        tr("The current file has an unbounded duration and "
                           "'End Time' is unset. This render job might "
                           "continue indefinitely. Do you want to continue?"),
                        QMessageBox::Ok | QMessageBox::Cancel,
                        QMessageBox::Cancel);
            if (answer != QMessageBox::Ok)
                return;
        }
    } else {
        // --render on the command line: no dialog, no questions.
        outputPath = suggestedPath;
    }

    if (outputPath.isEmpty() && !noSound)
        return;
    if (!outputPath.isEmpty()) {
        outputPath = QDir::cleanPath(outputPath);
        if (!isSpecialOutputName(outputPath)) {
            const QString outputDir = QFileInfo(outputPath).absolutePath();
            if (!outputDir.isEmpty() && !QDir().mkpath(outputDir)) {
                QMessageBox::warning(this, tr("Render"),
                                     tr("Cannot create the render folder:\n%1")
                                         .arg(outputDir));
                return;
            }
            if (showDialog && QFile::exists(outputPath)) {
                const int ret = QMessageBox::warning(
                            this, tr("CsoundQt"),
                            tr("The file %1 already exists.\n Do you want to overwrite it?")
                                .arg(outputPath),
                            QMessageBox::Save|QMessageBox::Cancel,
                            QMessageBox::Save);
                if (ret == QMessageBox::Cancel)
                    return;
            }
        }
    }

    // The engine copies the options when the performance starts; these
    // per-render values are cleared again below so they do not leak into later
    // realtime or external runs.
    m_options->renderOutputFilename = outputPath;
    m_options->renderNoSound = noSound;
    // Unchecking the checkbox when the document has --nosound must override
    // that option, which otherwise stays in force through <CsOptions>.
    const bool ignoreCsOptions = m_renderDialogSettings.ignoreCsOptions
            || overridingNoSound;
    m_options->renderIgnoreCsOptions = ignoreCsOptions ? 1 : 0;
    m_options->renderFileType = m_renderDialogSettings.fileType;
    m_options->renderSampleFormat = m_renderDialogSettings.sampleFormat;
    m_options->renderSampleRate = m_renderDialogSettings.sampleRate;
    m_options->renderKsmps = m_renderDialogSettings.ksmpsActive
            ? m_renderDialogSettings.ksmps : 0;
    m_options->renderDisableDisplays = m_renderDialogSettings.disableDisplays
            ? 1 : 0;
    m_options->renderMeasurePeak = true;
    if (!outputPath.isEmpty())
        setCurrentAudioFile(outputPath);

    // The progress bar follows the length the render will have: the score's,
    // cut to the requested duration when one is set (0 shows no percentage).
    double renderLength = estimateScoreDuration(
                isCsdDocument && hasScoreSection ? page->getSco() : QString());
    const double durationLimit = m_renderDialogSettings.duration;
    if (durationLimit > 0.0) {
        renderLength = renderLength > 0.0 ? qMin(renderLength, durationLimit)
                                          : durationLimit;
    }

    RenderState state;
    state.outputPath = outputPath;
    state.noSound = noSound;
    state.csdFile = documentName.isEmpty()
            ? tr("(untitled)")
            : (documentName.startsWith(':'_L1)
               ? documentName
               : QFileInfo(documentName).absoluteFilePath());
    const int formatIndex = m_configlists.fileFormatFlags.indexOf(
                m_renderDialogSettings.sampleFormat);
    state.formatName = formatIndex >= 0
            ? m_configlists.fileFormatNames.value(formatIndex)
            : m_renderDialogSettings.sampleFormat;
    state.duration = renderLength;
    m_renderStates.insert(page, state);
    m_renderFinished.remove(page);

    // A render with its own length performs a session copy of the document
    // whose score is limited to that length. The file on disk is not touched.
    // finishRenderStatus() removes the copy.
    if (durationLimit > 0.0 && isCsdDocument) {
        const QString scoreFile = writePlaybackTempFile(page, documentName,
                                                        durationLimit);
        if (scoreFile.isEmpty()) {
            m_renderStates.remove(page);
            QMessageBox::warning(
                        this, tr("Render"),
                        tr("Cannot write a temporary copy of the document."));
            return;
        }
        m_renderStates[page].scoreFile = scoreFile;
    }

    page->setWidgetDrawingEnabled(false);
    startRenderStatus();
    play(false);
    // The engine copied the options at start; do not leak the transient
    // render values into later realtime or external runs.
    m_options->renderOutputFilename.clear();
    m_options->renderNoSound = false;
    m_options->renderIgnoreCsOptions = -1;
    m_options->renderFileType = -1;
    m_options->renderSampleFormat.clear();
    m_options->renderSampleRate = 0;
    m_options->renderKsmps = 0;
    m_options->renderDisableDisplays = -1;
    m_options->renderMeasurePeak = false;
    // A compile error or an immediately rejected start never reaches a poll
    // tick; do not leave the progress display running.
    if (m_renderStates.contains(page) && !page->isRunning())
        finishRenderStatus(page);
}

void CsoundQt::startRenderStatus()
{
    if (m_renderProgressTimer != nullptr && !m_renderStates.isEmpty())
        m_renderProgressTimer->start();
    updateRenderStatusForCurrentPage();
}

void CsoundQt::updateRenderStatusForCurrentPage()
{
    if (m_renderStatusWidget == nullptr || m_renderFileButton == nullptr)
        return;
    DocumentPage *page = getCurrentDocumentPage();

    // A render of the current tab is running: show its progress, how much has
    // been rendered and how big the output already is.
    if (page != nullptr && m_renderStates.contains(page)) {
        const RenderState state = m_renderStates.value(page);
        m_renderFilePath = state.outputPath;
        m_renderFileCanOpen = false;
        const QString displayPath = state.outputPath.isEmpty()
                ? tr("(no sound)") : state.outputPath;
        m_renderFileButton->setText(m_renderFileButton->fontMetrics().elidedText(
                                        displayPath, Qt::ElideMiddle, 420));
        m_renderFileButton->setToolTip(QDir::toNativeSeparators(displayPath));
        m_renderFileButton->setCursor(Qt::ArrowCursor);
        m_renderInfoLabel->setText(
                    QString("%1 · %2").arg(
                        QString::number(state.scoreTime, 'f', 2) + u" s"_s,
                        formatByteSize(state.fileSize)));
        if (state.duration > 0.0) {
            m_renderProgressBar->setRange(0, 100);
            m_renderProgressBar->setValue(qMax(0, state.percent));
            m_renderPercentLabel->setText(
                        QString::number(qMax(0, state.percent)) + '%'_L1);
        }
        else {
            // No reliable length: show a busy indicator and no percentage.
            m_renderProgressBar->setRange(0, 0);
            m_renderPercentLabel->clear();
        }
        m_renderStopButton->setEnabled(!state.stopped);
        m_renderStopButton->show();
        m_renderStatusWidget->show();
        if (lineAndColumnLabel != nullptr)
            lineAndColumnLabel->hide();
        return;
    }

    // The last render of this tab finished: keep the result (with its length
    // and size) visible until Escape, a new performance or a new render.
    const auto finished = m_renderFinished.constFind(page);
    if (page != nullptr && finished != m_renderFinished.constEnd()) {
        m_renderFilePath = finished->path;
        m_renderFileCanOpen = finished->fileExists;
        m_renderFileButton->setText(m_renderFileButton->fontMetrics().elidedText(
                                        finished->text, Qt::ElideMiddle, 420));
        m_renderFileButton->setToolTip(QDir::toNativeSeparators(finished->path));
        m_renderFileButton->setCursor(m_renderFileCanOpen
                                      ? Qt::PointingHandCursor : Qt::ArrowCursor);
        m_renderInfoLabel->setText(
                    QString("%1 · %2").arg(
                        QString::number(finished->duration, 'f', 2) + u" s"_s,
                        formatByteSize(finished->size)));
        m_renderProgressBar->setRange(0, 100);
        m_renderProgressBar->setValue(100);
        m_renderPercentLabel->setText(u"100%"_s);
        m_renderStopButton->hide();
        m_renderStatusWidget->show();
        if (lineAndColumnLabel != nullptr)
            lineAndColumnLabel->hide();
        return;
    }

    hideRenderStatus();
}

void CsoundQt::hideRenderStatus()
{
    if (m_renderStatusWidget != nullptr)
        m_renderStatusWidget->hide();
    // The line/column indicator was hidden while a render of this tab was
    // shown; bring it back with the rest of the right side.
    if (lineAndColumnLabel != nullptr)
        lineAndColumnLabel->show();
    m_renderFileCanOpen = false;
    if (m_renderFileButton != nullptr)
        m_renderFileButton->setCursor(Qt::ArrowCursor);
}

void CsoundQt::updateRenderProgress()
{
    if (m_renderStates.isEmpty()) {
        if (m_renderProgressTimer != nullptr)
            m_renderProgressTimer->stop();
        return;
    }

    // The page's own stopSignal is disconnected whenever tabs change, so the
    // end of a render is detected by polling the engine instead.
    QVector<DocumentPage *> finished;
    for (auto it = m_renderStates.begin(); it != m_renderStates.end(); ++it) {
        DocumentPage *page = it.key();
        if (page == nullptr || !page->isRunning()) {
            finished.append(page);
            continue;
        }
        CsoundEngine *engine = page->getEngine();
        if (engine == nullptr) {
            finished.append(page);
            continue;
        }
        const double scoreTime = engine->scoreTime();
        it->scoreTime = qMax(it->scoreTime, scoreTime);
        it->fileSize = QFileInfo(it->outputPath).size();
        if (engine->currentSampleRate() > 0) {
            it->sampleRate = engine->currentSampleRate();
        }
        if (it->duration > 0.0)
            it->percent = qBound(0, int(100.0 * scoreTime / it->duration), 99);
    }
    for (DocumentPage *page : finished) {
        if (page != nullptr)
            finishRenderStatus(page);
    }

    updateRenderStatusForCurrentPage();
    if (m_renderStates.isEmpty() && m_renderProgressTimer != nullptr)
        m_renderProgressTimer->stop();
}

void CsoundQt::stopRender(DocumentPage *page)
{
    auto it = m_renderStates.find(page);
    if (it == m_renderStates.end())
        return;
    it->stopped = true;
    // Take the performance time now: scoreTime() reads 0 once stopped.
    if (page != nullptr) {
        if (CsoundEngine *engine = page->getEngine())
            it->scoreTime = qMax(it->scoreTime, engine->scoreTime());
    }
    if (m_renderStopButton != nullptr)
        m_renderStopButton->setEnabled(false);
    // Stops Csound and closes the output file; the result is a valid file with
    // everything rendered so far.
    if (page != nullptr && page->isRunning())
        page->stop();
    finishRenderStatus(page);
}

void CsoundQt::finishRenderStatus(DocumentPage *page)
{
    auto it = m_renderStates.find(page);
    if (it == m_renderStates.end())
        return;
    RenderState state = it.value();
    m_renderStates.erase(it);

    if (!state.scoreFile.isEmpty())
        QFile::remove(state.scoreFile);
    if (page != nullptr) {
        // A short render may end before a poll saw the sample rate.
        CsoundEngine *engine = page->getEngine();
        if (state.sampleRate <= 0 && engine != nullptr) {
            state.sampleRate = engine->currentSampleRate();
        }
        page->setWidgetDrawingEnabled(true);
        const int index = documentPages.indexOf(page);
        if (index >= 0)
            updateTabIcon(index);
    }

    const bool fileWritten = !state.outputPath.isEmpty()
            && QFileInfo(state.outputPath).isFile()
            && QFileInfo(state.outputPath).size() > 0;
    state.fileSize = fileWritten ? QFileInfo(state.outputPath).size()
                                 : state.fileSize;
    // A soundless render still belongs in the history: it produced a result,
    // just no file. Keep the row but leave its sound-file column empty.
    if (state.noSound || fileWritten) {
        RenderJob job;
        job.id = m_nextRenderJobId++;
        job.csdFile = state.csdFile;
        job.soundFile = state.noSound ? QString() : state.outputPath;
        job.format = state.noSound ? QString() : state.formatName;
        job.duration = state.scoreTime > 0.0 ? state.scoreTime : state.duration;
        job.sampleRate = state.sampleRate;
        // The peak was accumulated while the render ran, from the same
        // samples that reached the file. Without a file there is nothing to
        // report.
        if (fileWritten && page != nullptr) {
            if (CsoundEngine *engine = page->getEngine()) {
                const double peak = engine->peakLevel();
                job.peakDb = peak > 0.0
                        ? 20.0 * std::log10(peak)
                        : -std::numeric_limits<double>::infinity();
                job.peakComputed = true;
            }
        }
        m_renderHistory.append(job);
        refreshRenderHistoryTable();
    }

    if (page != nullptr) {
        FinishedRender finished;
        finished.path = state.outputPath;
        finished.duration = state.scoreTime > 0.0 ? state.scoreTime
                                                  : state.duration;
        finished.size = state.fileSize;
        finished.fileExists = fileWritten;
        const QString displayPath = state.outputPath.isEmpty()
                ? tr("(no sound)") : state.outputPath;
        if (state.noSound)
            finished.text = tr("Rendered (no sound)");
        else if (!fileWritten)
            finished.text = tr("Render failed %1").arg(displayPath);
        else if (state.stopped)
            finished.text = tr("Render stopped %1").arg(displayPath);
        else
            finished.text = tr("Rendered %1").arg(displayPath);
        m_renderFinished.insert(page, finished);
        if (page == getCurrentDocumentPage())
            updateRenderStatusForCurrentPage();
    }

    if (m_renderStates.isEmpty() && m_renderProgressTimer != nullptr)
        m_renderProgressTimer->stop();
}

void CsoundQt::discardRenderStatus(DocumentPage *page)
{
    auto it = m_renderStates.find(page);
    if (it != m_renderStates.end()) {
        const RenderState state = it.value();
        m_renderStates.erase(it);
        if (!state.scoreFile.isEmpty())
            QFile::remove(state.scoreFile);
    }
    m_renderFinished.remove(page);
    if (m_renderStates.isEmpty() && m_renderProgressTimer != nullptr)
        m_renderProgressTimer->stop();
    if (page == getCurrentDocumentPage())
        updateRenderStatusForCurrentPage();
}

void CsoundQt::dismissFinishedRender(DocumentPage *page)
{
    if (page == nullptr)
        return;
    if (m_renderFinished.remove(page) > 0 && page == getCurrentDocumentPage())
        updateRenderStatusForCurrentPage();
}

void CsoundQt::showRenderHistory()
{
    if (m_renderHistoryDialog) {
        refreshRenderHistoryTable();
        m_renderHistoryDialog->raise();
        m_renderHistoryDialog->activateWindow();
        return;
    }

    // No parent: a transient dialog would be kept above the main window by
    // many window managers, and the history must not get in the way of
    // working with the documents while a render runs.
    auto *dialog = new QDialog(nullptr);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowModality(Qt::NonModal);
    dialog->setObjectName(u"renderHistoryDialog"_s);
    dialog->setWindowTitle(tr("Render History"));
    dialog->resize(1120, 360);
    auto *layout = new QVBoxLayout(dialog);

    auto *table = new RenderHistoryTable(0, 7, dialog);
    table->setHorizontalHeaderLabels(QStringList{
        tr("Source"), tr("Soundfile"), tr("Format"), tr("Signal Max."),
        tr("Dur"), tr("Sr"), QString()});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->verticalHeader()->setVisible(false);
    table->setDragEnabled(true);
    table->setDragDropMode(QAbstractItemView::DragOnly);
    table->setDefaultDropAction(Qt::CopyAction);
    auto *header = table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(60);
    table->setColumnWidth(0, 280);
    table->setColumnWidth(1, 330);
    table->setColumnWidth(2, 100);
    table->setColumnWidth(3, 100);
    table->setColumnWidth(4, 80);
    table->setColumnWidth(5, 70);
    table->setColumnWidth(6, 110);
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableWidget::cellDoubleClicked, this,
            [this, table](int row, int column) {
        if (column != 1)
            return;
        const QTableWidgetItem *item = table->item(row, column);
        if (item == nullptr)
            return;
        const QString soundFile = item->data(Qt::UserRole).toString();
        if (!soundFile.isEmpty())
            locateSoundFile(this, soundFile);
    });
    connect(table, &QWidget::customContextMenuRequested, this,
            [this, table](const QPoint &pos) {
        const QModelIndex index = table->indexAt(pos);
        if (!index.isValid())
            return;
        const int row = index.row();
        if (row < 0 || row >= m_renderHistory.size())
            return;
        const RenderJob &job = m_renderHistory.at(row);
        const QString soundFile = job.soundFile;
        if (soundFile.isEmpty())
            return;
        QMenu menu(table);
        QAction *copyAction = menu.addAction(tr("Copy path"));
        QAction *openAction = menu.addAction(tr("Open in external application"));
        menu.addSeparator();
        QAction *renameAction = menu.addAction(tr("Rename"));
        QAction *deleteAction = menu.addAction(tr("Delete"));
        QAction *chosen = menu.exec(table->viewport()->mapToGlobal(pos));
        if (chosen == copyAction)
            QGuiApplication::clipboard()->setText(soundFile);
        else if (chosen == openAction)
            openSoundFileInExternalApplication(this, soundFile);
        else if (chosen == renameAction)
            startRenderRename(row);
        else if (chosen == deleteAction)
            deleteRenderJob(row);
    });
    layout->addWidget(table);

    auto *buttons = new QHBoxLayout;
    auto *closeButton = new QPushButton(tr("Close"), dialog);
    connect(closeButton, &QPushButton::clicked, dialog, &QDialog::close);
    buttons->addStretch();
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);

    m_renderHistoryDialog = dialog;
    m_renderHistoryTable = table;
    connect(dialog, &QObject::destroyed, this, [this]() {
        m_renderHistoryDialog = nullptr;
        m_renderHistoryTable = nullptr;
    });
    connect(dialog, &QDialog::finished, this, [this]() {
        stopRenderPlayback();
    });
    refreshRenderHistoryTable();
    dialog->move(frameGeometry().center()
                 - QPoint(dialog->width() / 2, dialog->height() / 2));
    dialog->show();
}

void CsoundQt::refreshRenderHistoryTable()
{
    if (!m_renderHistoryTable)
        return;
    auto *table = m_renderHistoryTable;
    // Rebuilding the rows must not throw away where the user was.
    const int selectedRow = table->currentRow();
    const int scrollValue = table->verticalScrollBar() != nullptr
            ? table->verticalScrollBar()->value() : 0;
    table->clearContents();
    table->setRowCount(m_renderHistory.size());

    // A render that wrote to the same file again makes the earlier rows
    // stale: the audio they produced no longer exists. Rows are in completion
    // order, so a later row is the newer render. A row whose file was deleted
    // or moved away is stale as well.
    QSet<QString> seenFiles;
    QVector<bool> overwritten(m_renderHistory.size(), false);
    QVector<bool> missing(m_renderHistory.size(), false);
    for (int row = m_renderHistory.size() - 1; row >= 0; --row) {
        const QString soundFile = m_renderHistory.at(row).soundFile;
        if (soundFile.isEmpty())
            continue; // Soundless render: no file to compare or check.
        const QString path = QFileInfo(soundFile).absoluteFilePath();
        const QString key = path.toCaseFolded();
        if (seenFiles.contains(key))
            overwritten[row] = true;
        else
            seenFiles.insert(key);
        missing[row] = !QFileInfo(soundFile).isFile();
    }
    const QBrush staleText = table->palette().brush(QPalette::Disabled,
                                                    QPalette::Text);
    int actionColumnWidth = 0;

    for (int row = 0; row < m_renderHistory.size(); ++row) {
        const RenderJob &job = m_renderHistory.at(row);
        const bool gone = missing.at(row);
        const bool stale = gone || overwritten.at(row);

        auto *csdItem = new QTableWidgetItem(
                    QDir::toNativeSeparators(job.csdFile));
        csdItem->setToolTip(job.csdFile);
        table->setItem(row, 0, csdItem);

        const bool hasSoundFile = !job.soundFile.isEmpty();
        auto *soundItem = new QTableWidgetItem(
                    hasSoundFile ? QDir::toNativeSeparators(job.soundFile)
                                 : tr("(no sound)"));
        soundItem->setData(Qt::UserRole, job.soundFile);
        if (hasSoundFile)
            soundItem->setFlags(soundItem->flags() | Qt::ItemIsDragEnabled);
        if (!hasSoundFile) {
            soundItem->setToolTip(tr("This render produced no sound file"));
        }
        else if (gone) {
            soundItem->setToolTip(tr("The file no longer exists")
                                  + '\n' + job.soundFile);
        }
        else if (stale) {
            soundItem->setToolTip(
                        tr("Replaced by a later render of the same file")
                        + '\n' + job.soundFile);
        }
        else {
            soundItem->setToolTip(job.soundFile);
        }
        table->setItem(row, 1, soundItem);

        auto *formatItem = new QTableWidgetItem(
                    job.format.isEmpty() ? u"-"_s : job.format);
        table->setItem(row, 2, formatItem);

        auto *peakItem = new QTableWidgetItem(
                    formatPeakDb(job.peakDb, job.peakComputed));
        peakItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        peakItem->setToolTip(tr("Maximum sample peak of the file, in dBFS"));
        table->setItem(row, 3, peakItem);

        auto *durationItem = new QTableWidgetItem(formatRenderDuration(job.duration));
        durationItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(row, 4, durationItem);

        auto *rateItem = new QTableWidgetItem(
                    job.sampleRate > 0 ? QString::number(job.sampleRate) : u"-"_s);
        rateItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(row, 5, rateItem);

        const bool playingThis = !m_playingRenderFile.isEmpty()
                && m_playingRenderFile == job.soundFile;
        auto *actions = new QWidget(table);
        auto *actionsLayout = new QHBoxLayout(actions);
        actionsLayout->setContentsMargins(4, 0, 4, 0);
        actionsLayout->setSpacing(4);
        actionsLayout->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *playButton = new QToolButton(actions);
        playButton->setAutoRaise(true);
        playButton->setFixedWidth(28);
        playButton->setIconSize(QSize(18, 18));
        playButton->setIcon(ThemedIcons::icon(
                    QString(":/themes/%1/%2").arg(
                        m_options->theme,
                        playingThis ? u"media-stop.svg"_s : u"media-play.svg"_s)));
        playButton->setToolTip(playingThis ? tr("Stop playback")
                                           : tr("Play sound file"));
        playButton->setEnabled(!stale && hasSoundFile);
        connect(playButton, &QToolButton::clicked, this, [this, job, playingThis]() {
            QTimer::singleShot(0, this, [this, job, playingThis]() {
                if (playingThis && m_renderPlayer != nullptr
                        && m_renderPlayer->isPlaying()) {
                    stopRenderPlayback();
                } else {
                    startRenderPlayback(job);
                }
            });
        });
        actionsLayout->addWidget(playButton);

        auto *locateButton = new QPushButton(tr("Locate"), actions);
        locateButton->setToolTip(
                    tr("Open the folder in the default file manager"));
        locateButton->setEnabled(!stale && hasSoundFile);
        connect(locateButton, &QPushButton::clicked, this,
                [this, soundFile = job.soundFile]() {
            locateSoundFile(this, soundFile);
        });
        actionsLayout->addWidget(locateButton);
        actionColumnWidth = qMax(actionColumnWidth, actions->sizeHint().width());
        table->setCellWidget(row, 6, actions);

        if (stale) {
            for (int column = 0; column < 6; ++column) {
                if (QTableWidgetItem *item = table->item(row, column))
                    item->setForeground(staleText);
            }
        }
    }

    if (actionColumnWidth > 0)
        table->setColumnWidth(
                    6, qMax(table->horizontalHeader()->minimumSectionSize(),
                            actionColumnWidth));
    if (selectedRow >= 0 && selectedRow < table->rowCount())
        table->selectRow(selectedRow);
    if (table->verticalScrollBar() != nullptr)
        table->verticalScrollBar()->setValue(scrollValue);
}

bool CsoundQt::startRenderPlayback(const RenderJob &job)
{
    stopRenderPlayback();
    if (job.soundFile.isEmpty() || !QFileInfo(job.soundFile).isFile()) {
        Notification::showTransient(
                    m_renderHistoryDialog != nullptr
                    ? static_cast<QWidget *>(m_renderHistoryDialog.data()) : this,
                    tr("The sound file no longer exists."), 3000);
        return false;
    }
    if (m_renderPlayer == nullptr)
        m_renderPlayer = new RenderFilePlayer;
    QString error;
    if (!m_renderPlayer->play(job.soundFile, job.duration, job.sampleRate,
                             *m_options, &error)) {
        Notification::showTransient(
                    m_renderHistoryDialog != nullptr
                    ? static_cast<QWidget *>(m_renderHistoryDialog.data()) : this,
                    error.isEmpty() ? tr("Could not play the sound file.") : error,
                    4000);
        return false;
    }
    m_playingRenderFile = job.soundFile;
    if (m_renderPlaybackTimer == nullptr) {
        m_renderPlaybackTimer = new QTimer(this);
        m_renderPlaybackTimer->setInterval(250);
        connect(m_renderPlaybackTimer, &QTimer::timeout, this, [this]() {
            if (m_renderPlayer != nullptr && m_renderPlayer->isPlaying())
                return;
            stopRenderPlayback();
        });
    }
    m_renderPlaybackTimer->start();
    refreshRenderHistoryTable();
    return true;
}

void CsoundQt::stopRenderPlayback()
{
    const bool wasPlaying = !m_playingRenderFile.isEmpty();
    if (m_renderPlaybackTimer != nullptr)
        m_renderPlaybackTimer->stop();
    if (m_renderPlayer != nullptr)
        m_renderPlayer->stop();
    m_playingRenderFile.clear();
    if (wasPlaying)
        refreshRenderHistoryTable();
}

void CsoundQt::startRenderRename(int row)
{
    if (m_renderHistoryTable == nullptr || row < 0
            || row >= m_renderHistory.size() || m_renderRenameEdit != nullptr)
        return;
    const RenderJob &job = m_renderHistory.at(row);
    const QFileInfo info(job.soundFile);
    auto *edit = new QLineEdit(info.fileName(), m_renderHistoryTable);
    edit->setFrame(false);
    edit->setToolTip(tr("Folder: %1")
                     .arg(QDir::toNativeSeparators(info.absolutePath())));
    edit->selectAll();
    m_renderRenameEdit = edit;
    m_renderRenameRow = row;
    m_renderHistoryTable->setCellWidget(row, 1, edit);
    m_renderHistoryTable->setCurrentCell(row, 1);
    edit->setFocus();
    connect(edit, &QLineEdit::editingFinished,
            this, &CsoundQt::commitRenderRename);
}

void CsoundQt::commitRenderRename()
{
    QLineEdit *edit = m_renderRenameEdit;
    if (edit == nullptr)
        return;
    const int row = m_renderRenameRow;
    const QString text = edit->text().trimmed();
    m_renderRenameEdit = nullptr;
    m_renderRenameRow = -1;
    edit->disconnect(this);
    if (m_renderHistoryTable != nullptr)
        m_renderHistoryTable->removeCellWidget(row, 1);
    if (row < 0 || row >= m_renderHistory.size()) {
        refreshRenderHistoryTable();
        return;
    }

    RenderJob &job = m_renderHistory[row];
    const QFileInfo info(job.soundFile);
    const QString oldPath = job.soundFile;
    // Only the name may change: no folder separators, no empty name.
    if (text.isEmpty() || text == info.fileName()
            || text.contains('/'_L1) || text.contains('\\'_L1)) {
        refreshRenderHistoryTable();
        return;
    }
    const QString newPath = QDir(info.absolutePath()).filePath(text);
    if (QFileInfo::exists(newPath)) {
        QMessageBox::warning(this, tr("Rename"),
                             tr("A file named %1 already exists.").arg(text));
        refreshRenderHistoryTable();
        return;
    }
    if (!QFile::rename(oldPath, newPath)) {
        QMessageBox::warning(this, tr("Rename"),
                             tr("Could not rename the file:\n%1").arg(oldPath));
        refreshRenderHistoryTable();
        return;
    }
    job.soundFile = newPath;

    // Keep a finished-render message pointing at the file in step.
    bool statusChanged = false;
    for (auto it = m_renderFinished.begin(); it != m_renderFinished.end(); ++it) {
        if (it->path == oldPath) {
            it->path = newPath;
            it->text.replace(oldPath, newPath);
            if (it.key() == getCurrentDocumentPage())
                statusChanged = true;
        }
    }
    if (statusChanged)
        updateRenderStatusForCurrentPage();
    refreshRenderHistoryTable();
}

void CsoundQt::cancelRenderRename()
{
    if (m_renderRenameEdit == nullptr)
        return;
    QLineEdit *edit = m_renderRenameEdit;
    const int row = m_renderRenameRow;
    m_renderRenameEdit = nullptr;
    m_renderRenameRow = -1;
    edit->disconnect(this);
    if (m_renderHistoryTable != nullptr)
        m_renderHistoryTable->removeCellWidget(row, 1);
    refreshRenderHistoryTable();
}

void CsoundQt::confirmAndDeleteRenderRow(int row)
{
    if (row < 0 || row >= m_renderHistory.size())
        return;
    const QString path = m_renderHistory.at(row).soundFile;
    QWidget *parent = m_renderHistoryDialog != nullptr
            ? static_cast<QWidget *>(m_renderHistoryDialog.data()) : this;
    QMessageBox box(QMessageBox::Question, tr("Remove"),
                    tr("Remove %1?").arg(QDir::toNativeSeparators(path)),
                    QMessageBox::NoButton, parent);
    QPushButton *removeButton = box.addButton(tr("Remove"),
                                              QMessageBox::AcceptRole);
    box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(removeButton);
    box.exec();
    if (box.clickedButton() == removeButton)
        deleteRenderJob(row);
}

void CsoundQt::deleteRenderJob(int row)
{
    if (row < 0 || row >= m_renderHistory.size())
        return;
    const RenderJob job = m_renderHistory.at(row);
    if (!job.soundFile.isEmpty() && job.soundFile == m_playingRenderFile) {
        if (m_renderPlaybackTimer != nullptr)
            m_renderPlaybackTimer->stop();
        if (m_renderPlayer != nullptr)
            m_renderPlayer->stop();
        m_playingRenderFile.clear();
    }
    if (!job.soundFile.isEmpty() && QFileInfo(job.soundFile).isFile()) {
        if (!trashSoundFile(this, job.soundFile))
            return;
    }
    // A finished-render message that refers to the deleted file goes away.
    for (auto it = m_renderFinished.begin(); it != m_renderFinished.end(); ) {
        if (it->path == job.soundFile) {
            const bool wasCurrent = it.key() == getCurrentDocumentPage();
            it = m_renderFinished.erase(it);
            if (wasCurrent)
                updateRenderStatusForCurrentPage();
        }
        else {
            ++it;
        }
    }
    m_renderHistory.removeAt(row);
    refreshRenderHistoryTable();
}

void CsoundQt::setEditorFocus()
{
    documentPages[curPage]->setEditorFocus();
    this->raise();
}


// Resolve a manual page case-insensitively. Opcodes have an old syntax that
// mixes upper and lower case ("OSClisten") and a new all-lowercase spelling
// ("osclisten"); both must find the same single page. Only used when the exact
// path does not exist.
static QString resolveHelpFileCaseInsensitive(const QString &path)
{
    if (QFile::exists(path))
        return path;
    const QFileInfo info(path);
    const QString wanted = info.fileName();
    if (wanted.isEmpty())
        return path;
    const QDir dir = info.dir();
    const QStringList entries = dir.entryList(QDir::Files | QDir::Hidden);
    for (const QString &name : entries) {
        if (name.compare(wanted, Qt::CaseInsensitive) == 0)
            return dir.filePath(name);
    }
    return path;
}

/**
 * @brief CsoundQt::helpForEntry open help for given entry
 * @param entry - The entry to find help for (normally an opcode)
 * @param external - If true, open in an external browser (default=false)
 */
void CsoundQt::helpForEntry(QString entry, bool external, bool focusHelpPanel) {
    QDEBUG << "searching help for" << entry;
    if (entry.startsWith('#')) { // For #define and friends
        entry.remove(0,1);
    }
    // Fall back to the manual located by findManualDirectory() (possibly the
    // one CsoundQt downloaded) when no directory is configured, so opcode help
    // also works in an external browser after the preferences were reset.
    QString dir = m_options->csdocdir.isEmpty() ? helpPanel->docDir : m_options->csdocdir;
    if (external && (dir.isEmpty() || !QFile::exists(dir + "/index.html"))) {
        QMessageBox::critical(this, tr("Error"),
                              tr("HTML Documentation directory is not set or does not contain index.html.\n"
                                 "Please set it in Settings → Environment → Csound Manual Path."));
        return;
    }
    if (entry.startsWith("https://")) {
        openExternalBrowser(QUrl(entry));
        return;
    }
    QString errmsg;

    if(!external && m_rissetReady && risset->isInstalled && risset->opcodeToPlugin.contains(entry)) {
        // Check external help sources
        QDEBUG << "Found an opcode from an external plugin: " << entry;
        auto pluginName = risset->opcodeToPlugin[entry];
        if(!risset->pluginInstalled[pluginName]) {
            QDEBUG << "The opcode " << entry << "is defined in the plugin " << pluginName << ", but this plugin is not installed";
            QMessageBox::information(this, "Risset",
                                     QString("The plugin '%1' containing the opcode '%2' is not installed "
                                             "You can install it via risset: 'risset install %1'").arg(pluginName, entry));
        }
        QString fileName = risset->htmlManpage(entry);
        if(!fileName.isEmpty()) {
            openHtmlHelp(fileName, entry, external, focusHelpPanel);
        }
        else {
            QDEBUG << "Did not find html page for opcode" << entry;
            auto reply = QMessageBox::question(this, "Risset",
                                               "Risset documentation not found. Do you want to fetch it? "
                                               " (it may take a few seconds)",
                                               QMessageBox::Yes|QMessageBox::No);
            if(reply == QMessageBox::Yes) {
                risset->generateDocumentation([=](int exitCode) {
                    if(exitCode==0) {
                        QMessageBox::information(this, "Risset", "Fetched documentation");
                        helpForEntry(entry, external, focusHelpPanel);
                    }
                    else {
                        qDebug() << "Generate documentation exit code: " << exitCode;
                        QMessageBox::warning(this, "Risset",
                                             "Failed to fetch documentation");
                    }
                });
            }
            return;
        }
    }
    else if (dir.isEmpty()) {
        QMessageBox::critical(this, tr("Error"),
            tr("HTML Documentation directory not set!\n"
               "Please go to Edit->Options->Environment and select directory\n"));
        return;
    }
    else if(entry.startsWith("--") || entry.startsWith("-+")) {
        openHtmlHelp(dir+"/CommandFlagsCategory.html", "", external, focusHelpPanel);
    }
    else {
        helpPanel->docDir = dir;
        QString fileName;
        // changes here for the new manual system ----
        if (entry == "0dbfs")
            fileName = dir + "/opcodes/0dbfs.html";
        else if (QSet<QString>({"CsoundSynthesizer", "CsOptions",
            "CsInstruments", "CsScore", "CsFileB", "CsFile",
            "CsVersion", "CsLicense", "html"}).contains(entry)) {
            fileName = dir + "/invoke/the-csd-file-format.html";
        }
        else if (entry.startsWith("chn_"))
            fileName = dir + "/opcodes/chn.html";
        else {
            fileName = dir + "/opcodes/" + entry + ".html";
        }
        fileName = resolveHelpFileCaseInsensitive(fileName);

        if (!QFile::exists(fileName)) {
            QDEBUG << "Did not find help file for entry" << entry;
            if (external) {
                QMessageBox::warning(this, tr("Opcode Entry"),
                                     tr("Could not find the manual page for '%1' in:\n%2")
                                         .arg(entry, dir));
            }
            return;
        }
        openHtmlHelp(fileName, entry, external, focusHelpPanel);
    }
}


void CsoundQt::showHelpPanelForAction(bool focusHelpPanel)
{
    // The requested page has already been loaded by the caller. Mark the
    // initial manual load as done before showing the dock: showing it for the
    // first time emits visibilityChanged, which would otherwise start the
    // asynchronous default-page load and overwrite the requested entry.
    m_helpLoaded = true;
    QWidget *previousFocus = QApplication::focusWidget();
    helpPanel->show();
    helpPanel->raise();
    if (focusHelpPanel) {
        helpPanel->focusText();
        return;
    }
    // Keep the focus where it was (in the editor or the Insert Opcode panel).
    // Showing/raising a floating dock can otherwise activate its window.
    if (previousFocus != nullptr && previousFocus->isVisible()
            && previousFocus != helpPanel
            && !helpPanel->isAncestorOf(previousFocus)) {
        if (QWidget *window = previousFocus->window())
            window->activateWindow();
        previousFocus->setFocus(Qt::OtherFocusReason);
    }
}

void CsoundQt::openHtmlHelp(QString fileName, QString entry, bool external,
                            bool focusHelpPanel)
{
    if(external) {
        openExternalBrowser(fileName);
    } else {
        helpPanel->loadFile(fileName, entry);
        showHelpPanelForAction(focusHelpPanel);
    }
}


QString CsoundQt::helpEntryWord()
{
    if (curPage < 0 || curPage >= documentPages.size())
        return QString();
    // A long option on the line wins: the word under the cursor would only be
    // the part after its dashes.
    const QString line = documentPages[curPage]->lineUnderCursor();
    const QRegularExpressionMatch option =
            QRegularExpression(uR"(-[-\+][a-zA-Z-_]+)"_s).match(line);
    if (option.hasMatch() && m_longOptions.contains(option.captured()))
        return option.captured();
    return documentPages[curPage]->getView()->helpWordUnderCursor();
}


void CsoundQt::setHelpEntry()
{
    // If the Insert Opcode panel is open, its selected opcode takes precedence
    // over the word under the editor cursor.
    QString word;
    bool fromInsertPanel = false;
    if (DocumentView *view = activeEditorView()) {
        word = view->selectedOpcodeForHelp();
        fromInsertPanel = !word.isEmpty();
    }
    if (word.isEmpty())
        word = helpEntryWord();
    if (word.isEmpty())
        return;

    // Triggering help from the Insert Opcode panel keeps the focus in that
    // panel; otherwise the setting controls whether the Help panel gets focus.
    const bool focusHelpPanel = m_options->focusHelpPanelAfterHelpAction
            && !fromInsertPanel;

    // A user-defined opcode has no page in the manual. Its help page is built
    // from the scan instead: the name is the page title, followed by the call
    // signature and the docstring, whose headings start below the title.
    DocumentPage *page = getCurrentDocumentPage();
    QString signature, docstring;
    if (page != nullptr && page->udoInfo(word, &signature, &docstring)) {
        helpPanel->showHtml(word, definitionHelpHtml(signature, docstring, true));
        showHelpPanelForAction(focusHelpPanel);
        return;
    }

    // An instrument's help page is built the same way: the name is the page
    // title, the p-field assignments are the signature (inline code, as a call
    // would pass them), and the docstring follows.
    if (page != nullptr && page->instrInfo(word, &signature, &docstring)) {
        helpPanel->showHtml(word, definitionHelpHtml(signature, docstring, false));
        showHelpPanelForAction(focusHelpPanel);
        return;
    }

    return helpForEntry(word, false, focusHelpPanel);
}


QString CsoundQt::quickReferenceHtml(const QString &word, DocumentPage *page)
{
    if (page == nullptr || word.isEmpty())
        return QString();

    // A UDO or an instrument has an ad-hoc page built from the scan: the same
    // page Opcode Entry shows in the help panel.
    QString signature, docstring;
    if (page->udoInfo(word, &signature, &docstring))
        return definitionHelpHtml(signature, docstring, true);
    if (page->instrInfo(word, &signature, &docstring))
        return definitionHelpHtml(signature, docstring, false);

    // A built-in opcode has a manual page, but the quick reference is made from
    // the opcode data instead, so it does not need the manual directory.
    const Opcode opcode = quickReferenceOpcode(m_opcodeTree, word);
    if (opcode.opcodeName.isEmpty())
        return QString();
    return m_opcodeTree->quickReferenceHtml(opcode.opcodeName);
}


void CsoundQt::showQuickReference()
{
    const QString word = helpEntryWord();
    if (word.isEmpty() || curPage < 0 || curPage >= documentPages.size())
        return;
    DocumentPage *page = documentPages[curPage];
    const QString html = quickReferenceHtml(word, page);
    if (html.isEmpty())
        return;
    page->showQuickHelp(word, html);
}


void CsoundQt::showQuickReferenceAt(DocumentPage *page, const QString &word,
                                    const QPoint &globalAnchor)
{
    const QString html = quickReferenceHtml(word, page);
    if (html.isEmpty())
        return;
    // Passive: the pointer keeps tracking the name, the editor keeps focus.
    page->showQuickHelpAt(word, html, globalAnchor, true);
}


void CsoundQt::setFullScreen(bool full)
{
    if (full) {
        checkFullScreen();
        this->showFullScreen();
        m_fullScreenComponent = "mainwindow";
    }
    else {
        checkFullScreen(); // if something is still fullscreen by error, reset it;
        this->showNormal();
        m_fullScreenComponent = "";
    }
}

void CsoundQt::checkFullScreen() // checks if some component is already fullscreen and resets it
{
    //qDebug()<< " fullScreenComponent: " << m_fullScreenComponent << "state bytes: " << m_preFullScreenState.size();
    if (m_fullScreenComponent.isEmpty()) {
        return;
    }
    if (m_fullScreenComponent == "mainwindow") {
        viewFullScreenAct->setChecked(false);
    } else {
        // A panel (editor/html/help/widgets) is maximized through the single
        // Maximize Panel action: untoggling it restores the panel.
        maximizePanelAct->setChecked(false);
    }
}

void CsoundQt::setEditorFullScreen(bool full)
{
    if (full) {
        checkFullScreen();
        m_preFullScreenState = this->saveState();
        m_editorWasMaximized = isMaximized();
        QList<QDockWidget *> dockWidgets = findChildren<QDockWidget *>();
        foreach (QDockWidget *dockWidget, dockWidgets) {
            dockWidget->hide();
        }
        this->showFullScreen();
        m_fullScreenComponent = "editor";
    }
    else {
        this->restoreState(m_preFullScreenState);
        // Leave fullscreen first. Some window managers ignore a direct
        // fullscreen -> maximized transition, which made the unmaximize
        // action appear to do nothing.
        this->showNormal();
        if (m_editorWasMaximized)
            this->showMaximized();
        m_editorWasMaximized = false;
        m_fullScreenComponent = "";
    }
}


void CsoundQt::setHtmlFullScreen(bool full)
{
#ifdef CSQT_QTHTML
    if (full) {
        checkFullScreen();
        m_preFullScreenState = this->saveState();
        this->csoundHtmlView->setFloating(true);
#ifndef Q_OS_WIN // this was Q_OS_MACOS before -  try now showMaximized for all expect Windows
        this->csoundHtmlView->showMaximized();
#else
        this->csoundHtmlView->showFullScreen();
#endif
        m_fullScreenComponent = "html";
    }
    else {
        this->restoreState(m_preFullScreenState);
        this->csoundHtmlView->setFloating(false);
        //this->showNormal();
        m_fullScreenComponent = "";
    }
# else
    Q_UNUSED(full);
#endif
}

void CsoundQt::setHelpFullScreen(bool full)
{
    if (full) {
        checkFullScreen();
        m_preFullScreenState = this->saveState();
        this->helpPanel->setFloating(true);
#ifndef Q_OS_WIN
        this->helpPanel->showMaximized();
#else
        this->helpPanel->showFullScreen();
#endif
        m_fullScreenComponent = "help";
    }
    else {
        this->restoreState(m_preFullScreenState);
        //this->showNormal();
        m_fullScreenComponent = "";
    }
}

void CsoundQt::setWidgetsFullScreen(bool full)
{
    if (full) {
        checkFullScreen();
        m_preFullScreenState = this->saveState();
        if (m_options->widgetsIndependent) {
            auto doc = getCurrentDocumentPage();
            if(doc == nullptr)
                return;
            auto wl = doc->getWidgetLayout();
            wl->setVisible(true);
#ifndef Q_OS_WIN
            wl->showMaximized();
#else
            wl->showFullScreen();
#endif
        } else {
            this->widgetPanel->setFloating(true);
#ifndef Q_OS_WIN
        this->widgetPanel->showMaximized();
#else
            this->widgetPanel->showFullScreen();
#endif
        }
        m_fullScreenComponent = "widgets";
    }
    else {
        if(m_options->widgetsIndependent) {
            auto doc = getCurrentDocumentPage();
            if(doc == nullptr)
                return;
            doc->getWidgetLayout()->showNormal();
            m_fullScreenComponent = "";
        } else {
            this->restoreState(m_preFullScreenState);
            //this->showNormal();
            m_fullScreenComponent = "";
        }

    }
}

void CsoundQt::restoreMaximizedPanel()
{
    // Restores a panel maximized through maximizePanel(). The tracker is
    // cleared first so the nested checkFullScreen() calls stay no-ops and
    // cannot untoggle the Maximize Panel action mid-restore.
    // ("mainwindow" is owned by viewFullScreenAct and never touched here.)
    QString component = m_fullScreenComponent;
    m_fullScreenComponent.clear();
    if (component == "editor") {
        setEditorFullScreen(false);
    } else if (component == "help") {
        setHelpFullScreen(false);
    } else if (component == "widgets") {
        setWidgetsFullScreen(false);
    } else if (component == "html") {
        setHtmlFullScreen(false);
    }
}

void CsoundQt::maximizePanel(bool maximize)
{
    QString component = m_fullScreenComponent;
    if (!component.isEmpty() && component != "mainwindow") {
        // Another panel is maximized: restore it first.
        restoreMaximizedPanel();
    }
    if (!maximize) {
        // Unmaximizing: hand focus back to the restored panel instead of
        // letting it fall to the editor, so a widgets-focused maximize /
        // unmaximize round trip keeps focus on the widgets.
        if (component == "editor") {
            focusEditor();
        } else if (component == "help") {
            focusHelp();
        } else if (component == "widgets") {
            focusWidgets();
        }
#ifdef CSQT_QTHTML
        else if (component == "html" && csoundHtmlView != nullptr) {
            activateWindow();
            raise();
            csoundHtmlView->setFocus(Qt::ActiveWindowFocusReason);
        }
#endif
        return;
    }
    // Maximize the panel holding keyboard focus; default to the editor.
    QWidget *fw = QApplication::focusWidget();
    DocumentPage *doc = getCurrentDocumentPage();
    WidgetLayout *wl = (doc != nullptr) ? doc->getWidgetLayout() : nullptr;
    if (fw != nullptr && helpPanel != nullptr && isDescendantOf(fw, helpPanel)) {
        setHelpFullScreen(true);
    } else if (fw != nullptr && widgetPanel != nullptr && isDescendantOf(fw, widgetPanel)) {
        setWidgetsFullScreen(true);
    } else if (fw != nullptr && wl != nullptr && isDescendantOf(fw, wl)) {
        // Widgets in their independent window.
        setWidgetsFullScreen(true);
#ifdef CSQT_QTHTML
    } else if (fw != nullptr && csoundHtmlView != nullptr && isDescendantOf(fw, csoundHtmlView)) {
        setHtmlFullScreen(true);
#endif
    } else {
        setEditorFullScreen(true);
    }
    if (m_fullScreenComponent.isEmpty()) {
        // Maximizing failed (e.g. no document for the widgets panel):
        // untoggle so the action reflects reality. The nested toggled(false)
        // restores nothing since there is nothing maximized.
        maximizePanelAct->setChecked(false);
    }
}


void CsoundQt::showDebugger(bool show)
{
#ifdef CSQT_DEBUGGER
    m_debugPanel->setVisible(show);
#else
    (void) show;
#endif
}

// Qt Quick Controls ignore the application palette and fall back to black text,
// which is unreadable on a dark background. Pass the palette down as context
// properties; the root element of each QML scene installs it on a Pane so the
// child controls inherit it.
static void setQuickControlsPalette(QQmlContext *context)
{
    const QPalette p = qApp->palette();
    context->setContextProperty("windowColor", p.color(QPalette::Window));
    context->setContextProperty("windowTextColor", p.color(QPalette::WindowText));
    context->setContextProperty("textColor", p.color(QPalette::Text));
    context->setContextProperty("baseColor", p.color(QPalette::Base));
    context->setContextProperty("buttonColor", p.color(QPalette::Button));
    context->setContextProperty("buttonTextColor", p.color(QPalette::ButtonText));
    context->setContextProperty("highlightColor", p.color(QPalette::Highlight));
    context->setContextProperty("highlightedTextColor", p.color(QPalette::HighlightedText));
}

void CsoundQt::showVirtualKeyboard(bool show)
{

    if (show) {
        // create here to be able to be able to delete in on close and catch destroyed()
        // to uncheck action button
        m_virtualKeyboard = new QQuickWidget(this);
        m_virtualKeyboard->setAttribute(Qt::WA_DeleteOnClose);
        m_virtualKeyboardPointer = m_virtualKeyboard;  // guarded pointer to check if object is  alive
        m_virtualKeyboard->setWindowTitle(tr("CsoundQt Virtual Keyboard"));
        m_virtualKeyboard->setWindowFlags(Qt::Window);
        // Qt Quick Controls do not use the application palette, so pass it down
        // explicitly (see VirtualKeyboard.qml) to avoid black-on-dark text.
        setQuickControlsPalette(m_virtualKeyboard->rootContext());
        m_virtualKeyboard->setSource(QUrl("qrc:/QML/VirtualKeyboard.qml"));
        // Let the keyboard follow the size of the window (see the table editor
        // below). By default a QQuickWidget sizes the view to the root item and
        // then keeps the root item at the size the QML declares (600x180 for the
        // keyboard), so resizing the window left the keyboard in a corner of a
        // larger, empty window - as good as unresizable.
        m_virtualKeyboard->setResizeMode(QQuickWidget::SizeRootObjectToView);
        QObject *rootObject = m_virtualKeyboard->rootObject();
        // Restore the keyboard settings before showing it. The QML controls
        // bind to these initial values.
        QSettings settings("csoundqt", "csoundqt");
        rootObject->setProperty("initialLayout", qBound(0,
                settings.value("virtualKeyboardLayout", 0).toInt(), 7));
        rootObject->setProperty("initialChannel", qBound(1,
                settings.value("virtualKeyboardChannel", 1).toInt(), 16));
        rootObject->setProperty("initialVelocity", qBound(1,
                settings.value("virtualKeyboardVelocity", 64).toInt(), 127));
        rootObject->setProperty("initialOctave", qBound(0,
                settings.value("virtualKeyboardOctave", 5).toInt(), 12));
        rootObject->setProperty("initialClickPositionVelocity",
                settings.value("virtualKeyboardClickPositionVelocity", false).toBool());
        m_virtualKeyboard->setFocus();
        connect(rootObject, SIGNAL(genNote(QVariant,QVariant,QVariant,QVariant)),
                this, SLOT(virtualMidiIn(QVariant,QVariant,QVariant,QVariant)));
        connect(rootObject, SIGNAL(newCCvalue(int,int,int)), this, SLOT(virtualCCIn(int,int,int)));
        connect(rootObject, SIGNAL(newPitchBend(int,int)), this, SLOT(virtualPitchBendIn(int,int)));
        connect(rootObject, SIGNAL(keyboardSettingsChanged(int,int,int,int,bool)),
                this, SLOT(virtualKeyboardSettingsChanged(int,int,int,int,bool)));
        m_virtualKeyboard->setVisible(true);
        connect(m_virtualKeyboard, SIGNAL(destroyed(QObject*)),
                this, SLOT(virtualKeyboardActOff(QObject*)));
    } else if (!m_virtualKeyboardPointer.isNull()) { // check if object still existing (i.e not on exit)
        // Leave the bend at center if the keyboard is closed while held.
        if (m_virtualKeyboardPitchBendChannel > 0)
            virtualPitchBendIn(m_virtualKeyboardPitchBendChannel, 0);
        m_virtualKeyboard->setVisible(false);
        m_virtualKeyboard->close();
    }

}

void CsoundQt::showTableEditor(bool show)
{

    if (show) {
        m_tableEditor = new QQuickWidget(this); // create here to be able to
        m_tableEditor->setAttribute(Qt::WA_DeleteOnClose); // ... be able to delete in on close and catch destroyed() to uncheck action button
        m_tableEditorPointer = m_tableEditor;  // guarded pointer to check if object is  alive
        m_tableEditor->setWindowTitle(tr("CsoundQt table editor"));
        m_tableEditor->setWindowFlags(Qt::Window);
        // See setQuickControlsPalette(): Theme the Quick Controls (see TableEditor.qml).
        setQuickControlsPalette(m_tableEditor->rootContext());
        m_tableEditor->setSource(QUrl("qrc:/QML/TableEditor.qml"));
        m_tableEditor->setResizeMode(QQuickWidget::SizeRootObjectToView);
        QObject *rootObject = m_tableEditor->rootObject();
        m_tableEditor->setFocus();
        connect(rootObject, SIGNAL(newSyntax(QString)), this, SLOT(handleTableSyntax(QString)));
        // see if selected text contains a ftgen definition, then set in the editor
        QString selectedText = getSelectedText();
        if (selectedText.contains("ftgen") && selectedText.split(",")[3].simplified()=="7") {
            qDebug()<<"This is a ftgen 7 definition: " << selectedText;
            QObject *syntaxField = rootObject->findChild<QObject*>("syntaxField");
            syntaxField->setProperty("text",QVariant(selectedText.simplified())); // display teh text in QML window
            QMetaObject::invokeMethod(rootObject, "syntax2graph",
                    Q_ARG(QVariant, selectedText.simplified() ),
                    Q_ARG(QVariant, 0)); // if 0, finds max from the table parameters
        }

        m_tableEditor->setVisible(true);
        connect(m_tableEditor, SIGNAL(destroyed(QObject*)), this, SLOT(tableEditorActOff(QObject*)));
    } else if (!m_tableEditorPointer.isNull()) { // check if object still existing (i.e not on exit)
        m_tableEditor->setVisible(false);
        m_tableEditor->close();
    }


}

void CsoundQt::virtualKeyboardActOff(QObject *parent)
{
    (void) parent;

    //qDebug()<<"VirtualKeyboard destroyed";
    if (m_virtualKeyboardPitchBendChannel > 0) {
        virtualPitchBendIn(m_virtualKeyboardPitchBendChannel, 0);
        m_virtualKeyboardPitchBendChannel = 0;
    }
    if (!m_virtualKeyboardPointer.isNull()) {
        // check if object still existing (i.e application not exiting)
        if (showVirtualKeyboardAct->isChecked()) {
            showVirtualKeyboardAct->setChecked(false);
        }
        // The keyboard was the active window. Give activation back to the main
        // window instead of leaving the application without one.
        activateWindow();
    }

}

void CsoundQt::tableEditorActOff(QObject *parent)
{
    (void) parent;

    //qDebug()<<"VirtualKeyboard destroyed";
    if (!m_tableEditorPointer.isNull()) { // check if object still existing (i.e application not exiting)
        if (showTableEditorAct->isChecked()) {
            showTableEditorAct->setChecked(false);
        }
    }

}


void CsoundQt::showHtml5Gui(bool show)
{
#if defined(CSQT_QTHTML)
    csoundHtmlView->setVisible(show);
#else
    Q_UNUSED(show);
#endif
}

void CsoundQt::showMidiLearn()
{
    m_midiLearn->show();
}

void CsoundQt::virtualMidiIn(QVariant on, QVariant note, QVariant channel, QVariant velocity)
{
    std::vector<unsigned char> message;
    unsigned char status = (8 << 4) | on.toInt() << 4 | (channel.toInt() -1);
    message.push_back(status);
    message.push_back(note.toInt());
    message.push_back(velocity.toInt());
    if (DocumentPage *page = virtualMidiTargetPage())
        page->queueVirtualMidiIn(message);
}

void CsoundQt::virtualCCIn(int channel, int cc, int value)
{
    //qDebug()<<"CC event: "<<channel<< cc<<value;
    std::vector<unsigned char> message;
    unsigned char status = (11 << 4 | (channel - 1));
    message.push_back(status);
    message.push_back(cc);
    message.push_back(value);
    if (DocumentPage *page = virtualMidiTargetPage())
        page->queueVirtualMidiIn(message);
}

void CsoundQt::virtualPitchBendIn(int channel, int value)
{
    channel = qBound(1, channel, 16);
    value = qBound(-8192, value, 8191);
    if (value != 0)
        m_virtualKeyboardPitchBendChannel = channel;
    // MIDI pitch bend is a 14-bit unsigned value centered at 8192:
    // data byte 1 is the low 7 bits, data byte 2 the high 7 bits.
    const int bend = value + 8192;
    std::vector<unsigned char> message;
    message.push_back(static_cast<unsigned char>(0xE0 | (channel - 1)));
    message.push_back(static_cast<unsigned char>(bend & 0x7F));
    message.push_back(static_cast<unsigned char>((bend >> 7) & 0x7F));
    if (DocumentPage *page = virtualMidiTargetPage())
        page->queueVirtualMidiIn(message);
    if (value == 0 && m_virtualKeyboardPitchBendChannel == channel)
        m_virtualKeyboardPitchBendChannel = 0;
}

DocumentPage *CsoundQt::virtualMidiTargetPage() const
{
    if (m_virtualMidiTargetPage != nullptr)
        return m_virtualMidiTargetPage;
    if (curPage >= 0 && curPage < documentPages.size())
        return documentPages[curPage];
    return nullptr;
}

void CsoundQt::virtualKeyboardSettingsChanged(int layout, int channel,
                                              int velocity, int octave,
                                              bool clickPositionVelocity)
{
    QSettings settings("csoundqt", "csoundqt");
    settings.setValue("virtualKeyboardLayout", qBound(0, layout, 7));
    settings.setValue("virtualKeyboardChannel", qBound(1, channel, 16));
    settings.setValue("virtualKeyboardVelocity", qBound(1, velocity, 127));
    settings.setValue("virtualKeyboardOctave", qBound(0, octave, 12));
    settings.setValue("virtualKeyboardClickPositionVelocity",
                      clickPositionVelocity);
}

void CsoundQt::handleTableSyntax(QString syntax)
{
    qDebug() << syntax;
    insertText(syntax+"\n");
}

void CsoundQt::openManualExample(QString fileName)
{
#ifdef Q_OS_WIN // on windows poper path is not forwarded. Add it if necessary.
    if (!fileName.startsWith(helpPanel->docDir)) {
        fileName =  helpPanel->docDir + fileName;
    }
#endif
    loadFile(fileName);
}

void CsoundQt::reportExternalLaunchFailure(const QString &tool, const QString &toolPath,
                                           const QUrl &url, const QString &errorString)
{
    QStringList lines;
    lines << u"CsoundQt version: "_s + CSQT_VERSION;
    lines << u"Qt version: "_s + QString::fromLatin1(qVersion());
    lines << u"OS: "_s + QSysInfo::prettyProductName()
                 + u" ("_s + QSysInfo::kernelType() + ' '_L1
                 + QSysInfo::kernelVersion() + ')'_L1;
    lines << u"Action: open "_s + tool;
    lines << u"URL: "_s + url.toString();
    lines << u"Configured "_s + tool + u" path: "_s
                 + (toolPath.isEmpty() ? u"<empty>"_s : toolPath);
    if (!toolPath.isEmpty()) {
        const QFileInfo toolInfo(toolPath);
        lines << u"  exists=%1 isFile=%2 isDir=%3 isExecutable=%4"_s
                     .arg(toolInfo.exists()).arg(toolInfo.isFile())
                     .arg(toolInfo.isDir()).arg(toolInfo.isExecutable());
        if (toolInfo.isSymLink()) {
            lines << u"  symLinkTarget="_s + toolInfo.symLinkTarget();
        }
    }
    lines << u"Error: "_s
                 + (errorString.isEmpty() ? u"<none>"_s : errorString);
    const QString details = lines.join('\n'_L1);

    qWarning().noquote() << "Could not open external" << tool << ":\n" << details;
    if (m_console != nullptr) {
        m_console->appendMessage(tr("Could not open external %1:\n%2\n").arg(tool, details));
    }

    // A modal dialog is shown at most once per tool and session, so a broken
    // configuration is reported without nagging on every invocation.
    static QSet<QString> reportedTools;
    if (reportedTools.contains(tool)) {
        return;
    }
    reportedTools.insert(tool);

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(tr("External program could not be opened"));
    box.setText(tr("CsoundQt could not open the external %1.").arg(tool));
    box.setInformativeText(tr("Please expand \"Show Details...\" and copy the information "
                              "into your bug report."));
    box.setDetailedText(details);
    box.setStandardButtons(QMessageBox::Ok);
    box.exec();
}

void CsoundQt::openExternalBrowser(QUrl url)
{
    if (url.isEmpty()) {
        return;
    }

    QString errorString;
    if (!ExternalLauncher::openBrowser(m_options->browser, url, &errorString)) {
        reportExternalLaunchFailure(tr("browser"), m_options->browser, url, errorString);
    }
}

void CsoundQt::increaseFontSize()
{
    changeFontSize(1);
}

void CsoundQt::decreaseFontSize()
{
    changeFontSize(-1);
}

double CsoundQt::editorDisplayFontPointSize() const
{
    const double base = double(m_options->fontPointSize);
    return qBound(MIN_EDITOR_FONT_POINT_SIZE,
                  base + m_editorFontZoomDelta,
                  MAX_EDITOR_FONT_POINT_SIZE);
}

double CsoundQt::codePadDisplayFontPointSize() const
{
    const double base = double(m_options->codePadFontPointSize);
    return qBound(MIN_EDITOR_FONT_POINT_SIZE,
                  base + m_codePadFontZoomDelta,
                  MAX_EDITOR_FONT_POINT_SIZE);
}

double CsoundQt::consoleDisplayFontPointSize() const
{
    const double base = double(m_options->consoleFontPointSize);
    return qMax(1.0, base + m_consoleFontZoomDelta);
}

void CsoundQt::setWrapLines(bool enabled)
{
    m_options->wrapLines = enabled;
    for (int i = 0; i < documentPages.size(); i++) {
        documentPages[i]->setLineWrapMode(enabled ? QTextEdit::WidgetWidth
                                                  : QTextEdit::NoWrap);
    }
}

void CsoundQt::setToolbarVisible(bool visible)
{
    m_options->showToolbar = visible;
    if (controlToolBar)
        controlToolBar->setVisible(visible);
    if (configureToolBar)
        configureToolBar->setVisible(visible);
}

void CsoundQt::setEditorScrollBarVisible(bool visible)
{
    m_options->showScrollBar = visible;
    for (DocumentPage *page : documentPages)
        page->setScrollBarVisible(visible);
}

void CsoundQt::changeFontSize(int change)
{
    if (helpPanel->hasFocus() ) {
        QDEBUG << "change helpPanel size" << change;
        helpPanel->changeFontSize(change);
    } else if (m_console->widgetHasFocus()) {
        // Session-only magnification: the configured base console font size is
        // left untouched so it is never persisted by Ctrl++/Ctrl+-.
        const double next = qMax(1.0, consoleDisplayFontPointSize() + change);
        m_consoleFontZoomDelta = next - double(m_options->consoleFontPointSize);
        QFont consoleFont(m_options->consoleFont);
        consoleFont.setPointSizeF(next);
        for (DocumentPage *page : documentPages) {
            if (page != nullptr)
                page->setConsoleFont(consoleFont);
        }
        for (WidgetWindow *window : std::as_const(m_widgetWindows)) {
            if (window != nullptr && window->page() != nullptr)
                window->page()->setConsoleFont(consoleFont);
        }
    } else if (m_scratchPad->widget() != nullptr
               && m_scratchPad->isAncestorOf(QApplication::focusWidget())) {
        const double next = qBound(
                    MIN_EDITOR_FONT_POINT_SIZE,
                    codePadDisplayFontPointSize() + change,
                    MAX_EDITOR_FONT_POINT_SIZE);
        m_codePadFontZoomDelta = next - double(m_options->codePadFontPointSize);
        applyCodePadAppearance();
    } else {
        const double next = qBound(
                    MIN_EDITOR_FONT_POINT_SIZE,
                    editorDisplayFontPointSize() + change,
                    MAX_EDITOR_FONT_POINT_SIZE);
        m_editorFontZoomDelta = next - double(m_options->fontPointSize);
        QFont editorFont(m_options->font);
        editorFont.setPointSizeF(next);
        for (DocumentPage *page : documentPages) {
            if (page != nullptr)
                page->setTextFont(editorFont);
        }
    }
    // console live changing not supported now, possible only through Configuration Dialog
}

void CsoundQt::openPdfFile(QString name)
{
    openUrlWithDiagnostics(u"pdfviewer-default"_s, QUrl::fromLocalFile(name));
}

void CsoundQt::openFLOSSManual()
{
    openExternalBrowser(QUrl("https://flossmanual.csound.com/introduction/preface"));
}

void CsoundQt::openQuickRef()
{
    openPdfFile(quickRefFileName);
}

void CsoundQt::openOnlineDocumentation()
{
     openExternalBrowser(QUrl("https://csoundqt.github.io/doc/"));
}


void CsoundQt::showManualOnline()
{
    openExternalBrowser(QUrl("https://csound.com/manual"));
}

void CsoundQt::resetPreferences()
{
    // Remove the stored configuration immediately. Waiting for the normal
    // shutdown would write the current state (window geometry, open files,
    // recent files, ...) straight back and undo the reset.
    clearSettings();
    // Keep this set until the process exits: no later storeSettings() call may
    // recreate the state we have just removed.
    m_resetPrefs = true;
    Notification::showTransient(this,
        tr("Preferences have been reset. Restart CsoundQt to apply the defaults."),
        6000);
}

void CsoundQt::reportBug()
{
    openExternalBrowser(QUrl("https://github.com/CsoundQt/CsoundQt/issues"));
}

void CsoundQt::downloadManual()
{
    if (m_manualDownloadInProgress)
        return;

    const QString installedManualPath = downloadedManualDirectory();
    const QString manualParentPath = QFileInfo(installedManualPath).absolutePath();
    if (!QDir().mkpath(manualParentPath)) {
        QMessageBox::warning(this, tr("Download Csound Manual"),
                             tr("Could not create a writable location for the manual."));
        return;
    }

    auto *downloadFile = new QTemporaryFile(this);
    if (!downloadFile->open()) {
        delete downloadFile;
        QMessageBox::warning(this, tr("Download Csound Manual"),
                             tr("Could not create a temporary file for the manual download."));
        return;
    }

    m_manualDownloadInProgress = true;
    downloadManualAct->setEnabled(false);
    statusBar()->showMessage(tr("Downloading Csound manual..."));

    auto *manager = new QNetworkAccessManager(this);
    QNetworkRequest request(QUrl("https://github.com/csound/manual/releases/download/latest/csound7-manual-offline.zip"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);

    connect(reply, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
        if (total > 0) {
            statusBar()->showMessage(tr("Downloading Csound manual (%1%)")
                                         .arg(received * 100 / total));
        }
    });
    connect(reply, &QIODevice::readyRead, this, [reply, downloadFile]() {
        const QByteArray data = reply->readAll();
        if (downloadFile->write(data) != data.size())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this,
            [this, manager, reply, downloadFile, manualParentPath, installedManualPath]() {
        const QByteArray remainingData = reply->readAll();
        const bool writeFailed = !remainingData.isEmpty()
                                 && downloadFile->write(remainingData) != remainingData.size();
        const QString networkError = reply->errorString();
        const bool requestFailed = reply->error() != QNetworkReply::NoError;
        reply->deleteLater();
        manager->deleteLater();

        auto fail = [this, downloadFile](const QString &message) {
            downloadFile->deleteLater();
            m_manualDownloadInProgress = false;
            downloadManualAct->setEnabled(true);
            statusBar()->showMessage(tr("Csound manual installation failed"), 5000);
            QMessageBox::warning(this, tr("Download Csound Manual"), message);
        };

        if (requestFailed || writeFailed || downloadFile->error() != QFileDevice::NoError) {
            fail(requestFailed ? tr("Could not download the Csound manual: %1").arg(networkError)
                               : tr("Could not save the downloaded Csound manual."));
            return;
        }
        if (!downloadFile->flush()) {
            fail(tr("Could not save the downloaded Csound manual."));
            return;
        }
        downloadFile->close();

        const QString extractionTemplate = QDir(manualParentPath).filePath("manual-extract-XXXXXX");
        auto extractionDir = std::make_shared<QTemporaryDir>(extractionTemplate);
        if (!extractionDir->isValid()) {
            fail(tr("Could not create a writable location to extract the manual."));
            return;
        }

        statusBar()->showMessage(tr("Download complete; extracting Csound manual..."));
        auto *extractor = new QProcess(this);
        connect(extractor,
                static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
                this, [this, extractor, downloadFile, extractionDir, fail, installedManualPath](int exitCode,
                                                                           QProcess::ExitStatus exitStatus) {
            const QString processError = QString::fromLocal8Bit(extractor->readAllStandardError()).trimmed();
            extractor->deleteLater();
            downloadFile->deleteLater();

            if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                fail(tr("Could not extract the Csound manual: %1")
                         .arg(processError.isEmpty() ? tr("archive extraction failed") : processError));
                return;
            }

            QStringList manualDirectories;
            QDirIterator htmlFiles(extractionDir->path(), {"index.html"}, QDir::Files,
                                   QDirIterator::Subdirectories);
            while (htmlFiles.hasNext()) {
                htmlFiles.next();
                const QString directory = QFileInfo(htmlFiles.filePath()).absolutePath();
                if (!manualDirectories.contains(directory))
                    manualDirectories.append(directory);
            }

            QString extractedManualPath;
            const QString expectedFolder = "csound7-manual-offline";
            for (const QString &directory : manualDirectories) {
                if (QFileInfo(directory).fileName() == expectedFolder) {
                    extractedManualPath = directory;
                    break;
                }
            }
            if (extractedManualPath.isEmpty() && manualDirectories.size() == 1)
                extractedManualPath = manualDirectories.first();

            if (extractedManualPath.isEmpty()) {
                extractionDir->setAutoRemove(false);
                const QString reason = manualDirectories.isEmpty()
                                           ? tr("The downloaded archive does not contain an index.html file.")
                                           : tr("The downloaded archive contains multiple possible manual folders.");
                fail(tr("%1\nThe extracted folder was kept here so you can inspect it:\n%2")
                         .arg(reason, extractionDir->path()));
                return;
            }

            if (QFileInfo::exists(installedManualPath)) {
                const bool removed = QFileInfo(installedManualPath).isDir()
                                         ? QDir(installedManualPath).removeRecursively()
                                         : QFile::remove(installedManualPath);
                if (!removed) {
                    fail(tr("Could not replace the previously installed Csound manual."));
                    return;
                }
            }
            if (!QDir().rename(extractedManualPath, installedManualPath)) {
                fail(tr("Could not install the downloaded Csound manual."));
                return;
            }

            m_options->csdocdir = installedManualPath;
            applyManualDirectory(true);

            QSettings settings("csoundqt", "csoundqt");
            settings.setValue("Options/Environment/csdocdir", installedManualPath);
            settings.sync();

            m_manualDownloadInProgress = false;
            downloadManualAct->setEnabled(true);
            statusBar()->showMessage(tr("Csound manual downloaded and installed."), 5000);
            QMessageBox::information(this, tr("Download Csound Manual"),
                                     tr("The Csound manual was downloaded and installed.\n"
                                        "The Csound Manual Path is now set to:\n%1")
                                         .arg(installedManualPath));
        });
        connect(extractor, &QProcess::errorOccurred, this,
                [extractor, downloadFile, fail](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart)
                return;
            extractor->deleteLater();
            downloadFile->deleteLater();
            fail(QObject::tr("Could not start the program needed to extract the manual."));
        });

        QString program;
        QStringList arguments;
#if defined(Q_OS_MACOS)
        program = "/usr/bin/ditto";
        arguments << "-x" << "-k" << downloadFile->fileName() << extractionDir->path();
#elif defined(Q_OS_WIN)
        program = "tar.exe";
        arguments << "-xf" << downloadFile->fileName() << "-C" << extractionDir->path();
#else
        program = "unzip";
        arguments << "-q" << downloadFile->fileName() << "-d" << extractionDir->path();
#endif
        extractor->start(program, arguments);
    });
}

void CsoundQt::about()
{
    About *msgBox = new About(this);

    QString text ="<h2>";
    text += tr("Original Author: Andres Cabrera, Tarmo Johannes, Eduardo Moguillansky and others") + "</h2><h2>";
    text += tr("Authors: Eduardo Moguillansky, Tarmo Johannes and others") + "</h2><h2>";
    text += tr("Version %1").arg(CSQT_VERSION) + "</h2>";
    text += "<h3>" + tr("Released under the LGPLv2 or GPLv3") + "</h3>";
    text += tr("Using Csound version: <strong>%1</strong>, precision: <strong>%2</strong><br/>").arg(
                QString::number(csoundGetVersion()),
                csoundGetSizeOfCsFloat() == 8 ? "double (64-bit)" : "float (32-bit)");
    initRisset();
    if(m_rissetReady && risset->isInstalled) {
        text += "<hr>";
        text += "<h3>Risset</h3>";
        text += tr("Risset package manager found, version: <strong>%1</strong><br/>").arg(risset->rissetVersion);
        text += tr("Plugins installed:<br/>");
        if(!risset->installedPlugins.isEmpty()) {
            text += "<ul>";
            for(auto pluginName : risset->installedPlugins) {
                auto opcodesInPlugin = risset->pluginOpcodes[pluginName];
                auto opcodesStr = opcodesInPlugin.join(", ");

                text += QString("<li><strong>%1</strong>: %2</li>").arg(pluginName, opcodesStr);
            }
            text += "</ul>";
        } else {
            text += "No plugins installed<br/>";
        }

    } else if(m_rissetReady) {
        text += tr("Risset package manager not found. See <center><a href=\"https://github.com/csound-plugins/risset\">github.com/csound-plugins/risset</a></center>");
    }
    text += "<hr>";
    text += tr("Documentation viewer based on litehtml")+"<br />";

#ifdef CSQT_QTHTML
    text += tr("HTML5 GUI support based on QtWebEngine")+"<br />";
#endif

    text += "<br />";
    text += tr("Spanish translation: Andrés Cabrera and Guillermo Senna") + "<br />";
    text += tr("French translation: Fran&ccedil;ois Pinot") + "<br />";
    text += tr("German translation: Joachim Heintz") + "<br />";
    text += tr("Portuguese translation: Victor Lazzarini") + "<br />";
    text += tr("Italian translation: Francesco") + "<br />";
    text += tr("Turkish translation: Ali Isciler") + "<br />";
    text += tr("Finnish translation: Niko Humalam&auml;ki") + "<br />";
    text += tr("Russian translation: Gleb Rogozinski") + "<br />";
    text += tr("Persian translation: Amin Khoshsabk") + "<br />";
    text += tr("Korean translation: Jieun Jun") + "<br />";
    text += QString("<center><a href=\"http://csoundqt.github.io\">csoundqt.github.io</a></center>");
    text += QString("<center><a href=\"mailto:mantaraya36@gmail.com\">mantaraya36@gmail.com</a><br /> <a href=\"mailto:trmjhnns@gmail.com\">trmjhnns@gmail.com</a> </center><br />");
    text += tr("If you find CsoundQt useful, please consider donating to the project:");
    text += "<center><a href=\"http://sourceforge.net/donate/index.php?group_id=227265\">Support this project!</a></center><br>";

    text += tr("Please file bug reports and feature suggestions in the ");
    text += "<a href=\"https://github.com/CsoundQt/CsoundQt/issues\">";
    text += tr("CsoundQt tracker") + "</a>.<br><br />";

    text +=tr("Mailing Lists:");
    text += "<br /><a href=\"http://lists.sourceforge.net/lists/listinfo/qutecsound-users\">Join/Read CsoundQt Mailing List</a><br />";
        text += "<a href=\"http://lists.sourceforge.net/lists/listinfo/qutecsound-devel\">Join/Read CsoundQt Developer List</a><br />";
    text += "<a href=\"https://listserv.heanet.ie/cgi-bin/wa?A0=CSOUND\">Join/Read Csound Mailing List</a><br />";
    text += "<a href=\"https://listserv.heanet.ie/cgi-bin/wa?A0=CSOUND-DEV\"> Join/Read Csound Developer List</a><br />";

    text += "<br />"+ tr("Other Resources:") + "<br />";
    text += "<a href=\"http://csound.github.io\">Csound official homepage</a><br />";
    text += "<a href=\"http://www.csoundjournal.com/\">Csound Journal</a><br />";
    text += "<a href=\"http://csound.noisepages.com/\">The Csound Blog</a><br />";
    text +=  "<br />" + tr("Supported by:") +"<br />";
    text +=  "<a href=\"http://www.incontri.hmtm-hannover.de/\">Incontri - HMTM Hannover</a><br />";
    text += "<a href=\"http://sourceforge.net/project/project_donations.php?group_id=227265\">";
    text +=  tr("And other generous users.") + "</a><br />";

    msgBox->getTextEdit()->setOpenLinks(false);
    msgBox->setHtmlText(text);
    connect(msgBox->getTextEdit(), SIGNAL(anchorClicked(QUrl)), this, SLOT(openExternalBrowser(QUrl)));
    msgBox->exec();
    delete msgBox;
}

void CsoundQt::donate()
{
    openExternalBrowser(QUrl("https://www.paypal.com/paypalme/tarmojohannes"));
}

void CsoundQt::updateTabIcon(int index)
{
    if (index < 0 || index >= documentPages.size())
        return;
    DocumentPage *page = documentPages[index];
    if (page->isRunning()) {
        documentTabs->setTabIcon(index,
                ThemedIcons::icon(QString(":/themes/%1/media-play.svg").arg(m_options->theme)));
    }
    else if (page->isRecording()) {
        documentTabs->setTabIcon(index,
                ThemedIcons::icon(QString(":/themes/%1/media-record.svg").arg(m_options->theme)));
    }
    else {
        documentTabs->setTabIcon(index, QIcon());
    }
}

void CsoundQt::updateTabText(int index)
{
    if (index < 0 || index >= documentPages.size())
        return;
    QString name = documentTabs->tabText(index);
    // Toggle only the marker, so special labels like "default.csd" and the
    // display name of a recovered document are preserved.
    if (name.endsWith('*'_L1))
        name.chop(1);
    if (documentPages[index]->isModified())
        name += '*'_L1;
    documentTabs->setTabText(index, name);
}

void CsoundQt::documentWasModified(bool status)
{
    if(status) {
        setWindowModified(true);
    }
    else {
        setWindowModified(false);
    }
    updateTabIcon(curPage);
    updateTabText(curPage);
}

void CsoundQt::configure()
{
    // The dialog needs the current module/device lists and, on first use, the
    // resolved default module and device channel counts.
    const bool discoveryAlreadyRan = m_audioMidiDiscovered;
    ensureAudioMidiDiscovery();
    m_realtimeAudioValidated = false;
    // Settings is an explicit request to inspect devices, so refresh the
    // device snapshot there. ConfigDialog will query it once and the next
    // performance can reuse that fresh result instead of querying on Ctrl+R.
    if (discoveryAlreadyRan)
        m_configlists.clearAudioDeviceCache();
    ConfigDialog dialog(this,  m_options, &m_configlists, m_keyActions,
                        m_defaultShortcuts);
    dialog.setCurrentTab(configureTab);
    // dialog.newParserCheckBox->setEnabled(csoundGetVersion() > 5125);
    dialog.multicoreCheckBox->setEnabled(csoundGetVersion() > 5125);
    dialog.numThreadsSpinBox->setEnabled(csoundGetVersion() > 5125);
    connect(dialog.applyButton, SIGNAL(released()),
            this, SLOT(applySettings()));
    connect(&dialog, SIGNAL(disableInternalRtMidi()),
            this, SLOT(disableInternalRtMidi()) );
    connect(&dialog, SIGNAL(restoreDefaultShortcuts()),
            this, SLOT(setDefaultKeyboardShortcuts()));
    connect(dialog.testAudioSetupButton, SIGNAL(released()),
            this, SLOT(testAudioSetup()));
    // Shift+F1 is the standard What's This shortcut. The main window's
    // "Opcode Entry" action also uses it as an application-wide shortcut,
    // which would shadow the dialog's help. Disable it while the dialog is
    // open and restore its previous state afterwards.
    const bool helpEntryWasEnabled = setHelpEntryAct->isEnabled();
    setHelpEntryAct->setEnabled(false);
    const int result = dialog.exec();
    QWhatsThis::leaveWhatsThisMode();
    setHelpEntryAct->setEnabled(helpEntryWasEnabled);
    // Shortcuts are applied and permanent as soon as they are assigned, so
    // they are kept whatever button closes the dialog: store them even on
    // Cancel, where nothing else is written.
    const bool shortcutsChanged = dialog.shortcutsModified();
    if (result == QDialog::Accepted) {
        applySettings();
        storeSettings();
    } else if (shortcutsChanged) {
        writeSettings(QStringList(), 0);
    }
    if (shortcutsChanged) {
        // The .udo shortcut guards mirror the current assignments.
        updateFileTypeActions();
    }
    configureTab = dialog.currentTab();
}

void CsoundQt::applyWidgetStyle()
{
    // Apply the configured widget style (see widgetstyle.h for the defaults:
    // Fusion on Linux, Qt's native style on macOS/Windows). An empty name means
    // "keep Qt's platform default", in which case there is nothing to switch to
    // unless the current style differs from the requested one.
    const QString name = resolveWidgetStyleName(m_options->widgetStyle);
    if (name.isEmpty()
            || name.compare(currentWidgetStyleName(), Qt::CaseInsensitive) == 0)
        return; // already active (or platform default)

    if (QStyle *style = createWidgetStyle(name))
        installWidgetStyle(style, name);
}

void CsoundQt::applyPaletteToChrome()
{
    // Some styles (notably Breeze on Linux) give the tool bar and the menu bar
    // their own widget palette during polish(), so an application-wide
    // setPalette() never reaches them: with a forced dark palette the rest of
    // the window turns dark while the tool/menu bars stay light, making the
    // light "breeze-dark" icons unreadable on them. Re-assert the (already
    // computed) application palette on those widgets so the whole window honours
    // the chosen Colour theme. Fusion and similar palette-driven styles render
    // from the palette anyway, so this is a harmless no-op there.
    //
    // Linux only: on macOS and Windows the native styles (macOS, windows11/
    // windowsvista) are deliberately driven by the OS theme, so we do not fight
    // them with an application palette (use "auto", or Fusion, there).
#ifdef Q_OS_LINUX
    // In "auto" mode no application palette is forced: the style/desktop theme
    // governs the chrome too, so there is nothing to re-assert.
    if (m_options->themeMode == "auto")
        return;
    const QPalette pal = qApp->palette();
    const QList<QToolBar *> toolBars = { controlToolBar, configureToolBar };
    for (QToolBar *toolBar : toolBars) {
        if (!toolBar)
            continue;
        toolBar->setPalette(pal);
        toolBar->setAutoFillBackground(true);
    }
    if (QMenuBar *bar = menuBar()) {
        bar->setPalette(pal);
        bar->setAutoFillBackground(true);
    }
    // The status bar is polished by some styles too. Give it the application
    // palette explicitly so its text and background always contrast, and make
    // the flat filename button use the same text colour as the labels.
    if (QStatusBar *bar = statusBar()) {
        bar->setPalette(pal);
        bar->setAutoFillBackground(true);
    }
    if (m_renderFileButton != nullptr) {
        QPalette buttonPalette = pal;
        buttonPalette.setColor(QPalette::ButtonText,
                               pal.color(QPalette::WindowText));
        m_renderFileButton->setPalette(buttonPalette);
    }
    for (WidgetWindow *window : m_widgetWindows)
        window->applyPaletteToChrome();
#endif
}

void CsoundQt::applySettings()
{
    DockPanelUtils::TitleBarController::setHideDockedPanelTitles(
                m_options->hideDockedPanelTitles);
    m_realtimeAudioValidated = false;
    // A new base font size from the settings dialog replaces the transient
    // magnification; an unchanged base keeps the current session zoom.
    auto syncFontBase = [](double currentBase, double &lastBase, double &zoomDelta) {
        if (lastBase < 0.0) {
            lastBase = currentBase;
        } else if (!qFuzzyCompare(lastBase, currentBase)) {
            lastBase = currentBase;
            zoomDelta = 0.0;
        }
    };
    syncFontBase(double(m_options->fontPointSize),
                 m_editorBaseFontPointSize, m_editorFontZoomDelta);
    syncFontBase(double(m_options->codePadFontPointSize),
                 m_codePadBaseFontPointSize, m_codePadFontZoomDelta);
    syncFontBase(double(m_options->consoleFontPointSize),
                 m_consoleBaseFontPointSize, m_consoleFontZoomDelta);
    // Flat scrollbars are a Fusion-only extra: remember the setting before the
    // style is applied, so the widgets' StyleChange handlers already see the
    // new value.
    flatScrollBarsEnabled() = m_options->flatScrollBars;
    // The widget mode may have been changed in the dialog: the layouts then
    // have to move between the dock panel and their own windows.
    if (m_options->widgetsIndependent != m_appliedWidgetsIndependent)
        applyWidgetModeChange();
    applyWidgetStyle();
    updateAllFlatScrollBarStyles();
    qApp->setProperty("flatStyleNewWidgets", m_options->flatStyleNewWidgets);
    // New layouts read this while constructing their widgets.
    qApp->setProperty("widgetScale", m_options->widgetScale);
    auto applyWidgetScale = [this](BaseDocument *document) {
        if (document == nullptr)
            return;
        for (WidgetLayout *layout : document->widgetLayouts()) {
            if (layout != nullptr)
                layout->setLayoutZoom(m_options->widgetScale);
        }
    };
    for (DocumentPage *page : documentPages)
        applyWidgetScale(page);
    // Detached Widget-Only windows keep their page outside documentPages.
    for (WidgetWindow *window : m_widgetWindows) {
        if (window != nullptr)
            applyWidgetScale(window->page());
    }
    qApp->setProperty("editModeWhilePlaying", m_options->editModeWhilePlaying);
    qApp->setProperty("zoomWhilePlaying", m_options->zoomWhilePlaying);
    qApp->setProperty("showWidgetToolbar", m_options->showWidgetToolbar);
    qApp->setProperty("defaultWidgetFont", m_options->defaultWidgetFont);
    for (DocumentPage *page : documentPages) {
        if (page != nullptr) {
            page->updateWidgetToolbar();
            page->updateWidgetScrollBars();
        }
    }
    // Detached Widget-Only windows keep their page outside documentPages.
    for (WidgetWindow *window : m_widgetWindows) {
        if (window != nullptr && window->page() != nullptr)
            window->page()->updateWidgetScrollBars();
    }
    DialogButtonStyle::setToolTipWakeUpDelay(m_options->tooltipWakeUpDelay);

    // Document tabs: use the application font plus the configured relative
    // adjustment. Always start from qApp->font(), so repeated applySettings()
    // calls do not accumulate the offset.
    if (documentTabs != nullptr) {
        QFont tabFont = qApp->font();
        if (tabFont.pointSizeF() > 0.0) {
            tabFont.setPointSizeF(qMax(1.0, tabFont.pointSizeF()
                                       + m_options->tabFontSizeOffset));
        } else if (tabFont.pixelSize() > 0) {
            tabFont.setPixelSize(qMax(1, tabFont.pixelSize()
                                      + m_options->tabFontSizeOffset));
        }
        documentTabs->tabBar()->setFont(tabFont);
    }

    setColors(m_options->themeMode);  // Centralized theme handling

    // Apply the debug logging preference (may have been changed in the dialog).
    DebugLog::setEnabled(m_options->logDebug);

    // Load/reload the manual when its directory was changed in the dialog.
    if (m_options->csdocdir != m_appliedCsdocdir)
        applyManualDirectory(true);

    ScopeWidget::setGlobalAntialias(m_options->antialiasScopes);
    QuteWidget::setInvertVerticalScroll(m_options->invertVerticalScroll);
    WidgetLayout::setFocusIndicatorAppearance(
                m_options->widgetFocusEnabled, m_options->widgetFocusSize,
                m_options->widgetFocusLineWidth, m_options->widgetFocusOffset,
                m_options->widgetFocusColor, m_options->widgetFocusOpacity);
    for (int i = 0; i < documentPages.size(); i++) {
        setCurrentOptionsForPage(documentPages[i]);
        if (DocumentPage *page = documentPages[i]; page != nullptr
                && page->getWidgetLayout() != nullptr) {
            page->getWidgetLayout()->refreshFocusIndicator();
        }
    }

    // The Settings/Editor checkbox and the View menu action are two views of
    // the same option. Avoid re-emitting toggled() while syncing the action.
    if (wrapLinesAct) {
        QSignalBlocker blocker(wrapLinesAct);
        wrapLinesAct->setChecked(m_options->wrapLines);
    }
    if (toggleToolbarAct) {
        QSignalBlocker blocker(toggleToolbarAct);
        toggleToolbarAct->setChecked(m_options->showToolbar);
    }
    if (toggleScrollBarAct) {
        QSignalBlocker blocker(toggleScrollBarAct);
        toggleScrollBarAct->setChecked(m_options->showScrollBar);
    }
    if (toggleWidgetToolbarAct) {
        QSignalBlocker blocker(toggleWidgetToolbarAct);
        toggleWidgetToolbarAct->setChecked(m_options->showWidgetToolbar);
    }
    if (toggleWidgetNameOverlayAct) {
        // Unlike the other toggles, this action's checked state also drives the
        // widget-toolbar button, so let the signal through.
        toggleWidgetNameOverlayAct->setChecked(m_options->showWidgetNameOverlay);
    }
    auto toolButtonStyle = (m_options->iconText ? Qt::ToolButtonTextUnderIcon :
                                                  Qt::ToolButtonIconOnly);

    //	setUnifiedTitleAndToolBarOnMac(m_options->iconText);
    //	fileToolBar->setToolButtonStyle(toolButtonStyle);
    //	editToolBar->setToolButtonStyle(toolButtonStyle);
    controlToolBar->setToolButtonStyle(toolButtonStyle);
    configureToolBar->setToolButtonStyle(toolButtonStyle);
    //	fileToolBar->setVisible(m_options->showToolbar);
    //	editToolBar->setVisible(m_options->showToolbar);
    controlToolBar->setVisible(m_options->showToolbar);
    configureToolBar->setVisible(m_options->showToolbar);
    controlToolBar->setMovable(!(m_options->lockToolbar));
    configureToolBar->setMovable(!(m_options->lockToolbar));
    documentTabs->setTabsClosable(m_options->tabShowCloseButton);

    updatePlayRenderStatusTips();

    if (! m_options->useCsoundMidi) {
        QString interfaceNotFoundMessage;
        // find midi interface by name; if not found, set to None
        // returns 9999 if not found
        m_options->midiInterface = midiHandler->findMidiInPortByName(m_options->midiInterfaceName);
        midiHandler->setMidiInterface(m_options->midiInterface);
        // close port, if 9999
        if (m_options->midiInterface==9999 && !m_options->midiInterfaceName.contains("None")) {
            qDebug()<<"MIDI In interface "<< m_options->midiInterfaceName << " not found!";
            interfaceNotFoundMessage = tr("MIDI In interface ") +
                    m_options->midiInterfaceName +
                    tr(" not found!\n Switching to None.\n");
        }

        m_options->midiOutInterface = midiHandler->findMidiOutPortByName(m_options->midiOutInterfaceName);
        midiHandler->setMidiOutInterface(m_options->midiOutInterface);
        if (m_options->midiOutInterface == 9999 && !m_options->midiOutInterfaceName.contains("None")) {
            qDebug()<<"MIDI Out interface "<< m_options->midiOutInterfaceName << " not found!";
            interfaceNotFoundMessage += tr("MIDI Out interface ") +
                    m_options->midiOutInterfaceName +
                    tr(" not found!\n Switching to None.");
        }
        //	if (!interfaceNotFoundMessage.isEmpty()) { // probably messagebox alwais is a bit too disturbing. Keep it quiet.
        //		QMessageBox::warning(this, tr("MIDI interface not found"),
        //							 interfaceNotFoundMessage);
        //	}
    }

    applyCodePadAppearance();
    m_inspector->setFontSize(m_options->inspectorFontPointSize);
    if (csoundGetVersion() < 5140) {
        m_options->newParser = false; // Don't use new parser flags
    }
    setupEnvironment();

    // Includes are resolved, scanned and opened using CsoundQt's include path
    // (plus each document's own --env:INCDIR options). Follow a change of the
    // setting immediately.
    const QStringList includePaths = configuredIncludePaths();
    if (includePaths != m_appliedIncludePaths) {
        m_appliedIncludePaths = includePaths;
        for (DocumentPage *page : documentPages)
            page->setIncludeSearchPaths(includePaths);
        m_scanService->reloadDependencies();
    }

    // The window-title setting has no document side effects, but the title has
    // to follow it immediately.
    updateWindowTitle();

    // set editorBgColor also for inspector, codepad
    // Maybe the latter should use the same color as console?
    // auto bgColor= m_options->editorBgColor.name();
    // m_inspector->setStyleSheet(QString("QTreeWidget { background-color: %1; }").arg(bgColor));
    // m_scratchPad->setStyleSheet(QString("QTextEdit { background-color: %1; }").arg(bgColor));
    this->setToolbarIconSize(m_options->toolbarIconSize);

    if (m_fullKiosk)
        applyFullKioskRestrictions();

    //storeSettings(); // save always when something new is changed

}

void CsoundQt::updatePlayRenderStatusTips()
{
    // Display a summary of options on the status bar
    QString playOptions = " (Audio:" + ConfigLists::audioModuleDisplayName(m_options->rtAudioModule) + " ";
    playOptions += "MIDI:" +  m_options->rtMidiModule + ")";
    if (m_options->rtOverrideOptions)
        playOptions += " (" + tr("OverrideCsOptions") + ") ";
    const QString renderOptions = m_renderDialogSettings.ignoreCsOptions
            ? " (" + tr("Ignore CsOptions") + ") " : QString();
    runAct->setStatusTip(tr("Play") + playOptions);
    renderAct->setStatusTip(tr("Render to file") + renderOptions);
}

void CsoundQt::applyDefaultDockLayout()
{
    // First-run default arrangement: the editor and the right-hand dock column
    // share the width roughly evenly. The console already sits below the tabbed
    // Widgets/Help panels (the order in which the docks are added to the right
    // area stacks them vertically).
    const int halfWidth = qMax(width() / 2, 1);
    resizeDocks({m_console}, {halfWidth}, Qt::Horizontal);
    const int consoleHeight = qMax(height() / 3, 1);
    resizeDocks({m_console}, {consoleHeight}, Qt::Vertical);
    // Widgets is the panel people work with; make it the active tab in the
    // group, keeping Help one click away. In independent mode the widgets
    // live in their own windows, so the panel would only be an empty surface.
    if (!m_options->widgetsIndependent) {
        widgetPanel->show();
        widgetPanel->raise();
    }
}

void CsoundQt::applyWidgetModeChange()
{
    const bool independent = m_options->widgetsIndependent;
    m_appliedWidgetsIndependent = independent;

    // Per-document detach is a mode of the normal docked panel; switching the
    // global independent-window mode resets it.
    for (DocumentPage *page : documentPages) {
        if (WidgetLayout *layout = page->getWidgetLayout())
            layout->setProperty("csqtDetached", false);
    }
    m_detachedWidgetPages.clear();

    // Hide the windows first: a layout that is re-parented while it is still
    // visible would flash as a separate window.
    for (DocumentPage *page : documentPages)
        page->hideWidgets();

    // The dock panel owns at most one layout: take it out, so that both modes
    // start from a known state.
    QRect panelGeometry = widgetPanel->geometry();
    if (!widgetPanel->isFloating()) {
        panelGeometry.setX(-1);
        panelGeometry.setY(-1);
    }
    widgetPanel->takeWidgetLayout(panelGeometry);

    DocumentPage *page = getCurrentDocumentPage();
    WidgetLayout *layout = (page != nullptr) ? page->getWidgetLayout() : nullptr;

    if (independent) {
        // The widgets live in their own top-level windows: the docked panel
        // would be an empty surface and must not be shown.
        widgetPanel->hide();
        if (layout != nullptr) {
            layout->setContained(false);
            if (showWidgetsAct->isChecked())
                page->showWidgets(true);
        }
    } else {
        // Back into the dock: only the current document's layout is shown.
        if (layout != nullptr) {
            layout->setContained(false);
            widgetPanel->addWidgetLayout(layout);
        }
        widgetPanel->setVisible(showWidgetsAct->isChecked());
        bringMainWindowToFront();
        syncWidgetEditAction();
    }
}

QWidget *CsoundQt::detachedWidgetWindow(DocumentPage *page) const
{
    auto it = m_detachedWidgetWrappers.constFind(page);
    if (it != m_detachedWidgetWrappers.constEnd() && !it.value().isNull())
        return it.value().data();
    return page != nullptr ? page->getWidgetLayout() : nullptr;
}

void CsoundQt::detachWidgetsForPage(DocumentPage *page)
{
    if (page == nullptr || m_options->widgetsIndependent)
        return;
    WidgetLayout *layout = page->getWidgetLayout();
    if (layout == nullptr)
        return;
    if (m_detachedWidgetPages.contains(page)) {
        QWidget *window = detachedWidgetWindow(page);
        if (window != nullptr) {
            window->show();
            window->raise();
            window->activateWindow();
        }
        showWidgetsAct->setChecked(true);
        return;
    }

    // Detaching is a property of the document currently shown in the dock.
    const int index = documentPages.indexOf(page);
    if (index < 0)
        return;
    if (index != curPage) {
        documentTabs->setCurrentIndex(index);
        changePage(index);
    }

    QRect panelGeometry = widgetPanel->geometry();
    if (!widgetPanel->isFloating()) {
        panelGeometry.setX(-1);
        panelGeometry.setY(-1);
    }
    WidgetLayout *removed = widgetPanel->takeWidgetLayout(panelGeometry);
    if (removed != nullptr && removed != layout) {
        // Defensive: never leave the shared dock holding another document's
        // layout after a failed detach.
        widgetPanel->addWidgetLayout(removed);
        return;
    }

    layout->setProperty("csqtDetached", true);
    // Keep the layout contained in a fixed-size scroll area: zoom then only
    // scales the content inside, with scrollbars when it outgrows the window.
    auto *wrapper = new DetachedPanelWindow(page, this);
    wrapper->setWindowFlags(Qt::Window);
    wrapper->setFrameShape(QFrame::NoFrame);
    wrapper->setWidgetResizable(false);
    wrapper->setBackgroundRole(QPalette::Window);
    wrapper->setAutoFillBackground(true);
    wrapper->setWidget(layout);
    wrapper->viewport()->installEventFilter(
                new WidgetLayoutViewportFilter(layout));
    wrapper->viewport()->setMouseTracking(true);
    layout->setContained(true);
    layout->adjustLayoutSize();
    layout->show();
    wrapper->resize(layout->unzoomedSize().expandedTo(QSize(220, 140))
                    + QSize(10, 10));
    const QRect outer = layout->getOuterGeometry();
    if (outer.x() >= 0 && outer.y() >= 0)
        wrapper->move(outer.topLeft());
    m_detachedWidgetWrappers.insert(page, wrapper);
    wrapper->show();
    wrapper->raise();
    wrapper->activateWindow();
    m_detachedWidgetPages.insert(page);
    widgetPanel->hide();
    showWidgetsAct->setChecked(true);
}

void CsoundQt::attachWidgetsForPage(DocumentPage *page)
{
    if (page == nullptr || !m_detachedWidgetPages.contains(page))
        return;
    WidgetLayout *layout = page->getWidgetLayout();
    if (layout == nullptr)
        return;

    layout->hide();
    // The edit frame lives on the host's viewport while contained. Move it
    // back onto the layout before the host is deleted, otherwise it dangles.
    layout->setContained(false);
    if (auto wrapperRef = m_detachedWidgetWrappers.take(page)) {
        if (auto *wrapper = qobject_cast<QScrollArea *>(wrapperRef.data())) {
            wrapper->takeWidget();
            wrapper->deleteLater();
        }
    }
    layout->setProperty("csqtDetached", false);
    layout->setWindowFlags(Qt::Widget);
    layout->setParent(nullptr);
    m_detachedWidgetPages.remove(page);

    const int index = documentPages.indexOf(page);
    if (index < 0)
        return;
    if (index != curPage) {
        documentTabs->setCurrentIndex(index);
        changePage(index);
    } else {
        widgetPanel->addWidgetLayout(layout);
        setWidgetPanelGeometry();
        widgetPanel->showAndRaise(true);
    }
    showWidgetsAct->setChecked(true);
    bringMainWindowToFront();
    syncWidgetEditAction();
}

void CsoundQt::setCurrentOptionsForPage(DocumentPage *p)
{
    p->setColorVariables(m_options->colorVariables);
    p->setOverriddenHeaderLines(m_options->overridesSampleRate(),
                                m_options->overridesKsmps(),
                                m_options->overridesChannels());
    // The tab size (in spaces) is shared by tab rendering and by the number of
    // spaces the Tab key inserts (see setTabSpaces below).
    p->setTabSize(m_options->tabSpaces);
    p->setTabUseSpaces(m_options->tabUseSpaces);
    p->setTabSpaces(m_options->tabSpaces);
    p->setLineWrapMode(m_options->wrapLines ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
    p->setScrollBarVisible(m_options->showScrollBar);
    p->setAutoComplete(m_options->autoComplete, m_options->autoCompleteDelay);
    p->setAutoCompleteMenuWidth(m_options->autocompleteMenuWidth);
    p->setAutoCompleteMenuMaxLines(m_options->autocompleteMenuMaxLines);
    p->setWidgetEnabled(true);
    p->setChannelHighlightMode(m_options->channelHighlightMode);
    p->setChannelReferenceHighlightMode(m_options->channelReferenceHighlightMode);
    p->showWidgetTooltips(m_options->widgetTooltips);
    p->setWidgetNameOverlayVisible(m_options->showWidgetNameOverlay);
    p->setWidgetFrameColors(m_options->widgetFrameColorUnselected,
                            m_options->widgetFrameColorSelected);
    p->setNameOverlayOpacity(m_options->nameOverlayOpacity);
    p->setNameOverlayCrisp(m_options->nameOverlayCrisp);
    p->setNamePeekModifiers(m_options->namePeekModifiers);
    if (WidgetLayout *layout = p->getWidgetLayout()) {
        // The configurable reset-magnification shortcut is handled by the
        // panel's key filter for single chords, so a panel assignment wins
        // over an application shortcut using the same chord while the panel
        // has focus. Registering the action as well lets Qt handle
        // multi-chord sequences.
        layout->setZoomResetAction(resetWidgetZoomAct);
        if (resetWidgetZoomAct != nullptr
                && !layout->actions().contains(resetWidgetZoomAct)) {
            layout->addAction(resetWidgetZoomAct);
        }
    }
    p->setKeyRepeatMode(m_options->keyRepeat);
    p->setOpenProperties(m_options->openProperties);
    p->setGraphUpdateRate(m_options->graphUpdateRate);
    QFont editorFont(m_options->font);
    editorFont.setPointSizeF(editorDisplayFontPointSize());
    p->setTextFont(editorFont);
    QFont consoleFont(m_options->consoleFont);
    consoleFont.setPointSizeF(consoleDisplayFontPointSize());
    p->setConsoleFont(consoleFont);

    p->setConsoleBufferSize(m_options->consoleBufferSize);
    p->showLineNumbers(m_options->showLineNumberArea);
    p->setAutoCloseBlocks(m_options->autoCloseBlocks);
    p->setFoldingEnabled(m_options->codeFoldingEnabled);
    p->setLineNumberContrast(m_options->lineNumberContrast);
    p->setEditorPadding(m_options->editorPadding);
    p->setQuickHelpOnHover(m_options->quickHelpOnHover);
    p->setQuickHelpHoverDelay(m_options->quickHelpHoverDelay);
    p->setShowVariableOccurrences(m_options->showVariableOccurrences);

    p->enableScoreSyntaxHighlighting(true);


    applyThemeToPage(p);
}

void CsoundQt::applyCodePadAppearance()
{
    auto *editor = qobject_cast<LiveCodeEditor *>(m_scratchPad->widget());
    if (editor == nullptr)
        return;
    DocumentView *pad = editor->getDocumentView();
    QFont padFont(m_options->font);
    padFont.setPointSizeF(codePadDisplayFontPointSize());
    pad->setFont(padFont);
    pad->setTheme(m_options->highlightingTheme);
    pad->setAutoCloseBlocks(m_options->autoCloseBlocks);
    pad->setFoldingEnabled(m_options->codeFoldingEnabled);
    const QTextCharFormat defaultFormat = pad->getDefaultFormat();
    pad->setColors(defaultFormat.foreground().color(),
                   defaultFormat.background().color());
}

void CsoundQt::resolveHighlightingTheme()
{
    if (m_options->editorTheme.isEmpty() || m_options->editorTheme == "auto")
        m_options->highlightingTheme = isDarkPalette ? u"dark"_s : u"light"_s;
    else
        m_options->highlightingTheme = m_options->editorTheme;
}

void CsoundQt::applyThemeToPage(DocumentPage *p)
{
    if (!p) return;
    // Startup and option changes can reach this function several times for
    // the same page. Skip the work if the resolved theme is unchanged.
    const QString theme = m_options->highlightingTheme;
    QColor fontColor = m_options->consoleFontColor;
    QColor bgColor = m_options->consoleBgColor;
    bool fontIsLighter = fontColor.lightness() > bgColor.lightness();
    QColor lighter = fontIsLighter ? fontColor : bgColor;
    QColor darker = fontIsLighter ? bgColor : fontColor;
    if (isDarkPalette) {
        fontColor = lighter;
        bgColor = darker;
    } else {
        fontColor = darker;
        bgColor = lighter;
    }
    const QString signature = theme + u"|"_s + fontColor.name()
            + u"|"_s + bgColor.name();
    if (p->appliedThemeSignature() == signature)
        return;

    // Use current highlighting theme
    p->setHighlightingTheme(theme);
    QDEBUG << theme;
    p->setConsoleColors(fontColor, bgColor);
    p->setAppliedThemeSignature(signature);
}

QPalette CsoundQt::makeAppPalette(bool dark)
{
    QPalette p;

    if (dark) {
        p.setColor(QPalette::Window,          QColor("#31363b"));
        p.setColor(QPalette::WindowText,      QColor("#eff0f1"));
        p.setColor(QPalette::Base,            QColor("#232629"));
        p.setColor(QPalette::AlternateBase,   QColor("#31363b"));
        p.setColor(QPalette::ToolTipBase,     QColor("#31363b"));
        p.setColor(QPalette::ToolTipText,     QColor("#eff0f1"));
        p.setColor(QPalette::Text,            QColor("#eff0f1"));
        p.setColor(QPalette::Button,          QColor("#31363b"));
        p.setColor(QPalette::ButtonText,      QColor("#eff0f1"));
        p.setColor(QPalette::BrightText,      QColor("#ffffff"));
        p.setColor(QPalette::Link,            QColor("#2980b9"));
        p.setColor(QPalette::LinkVisited,     QColor("#7f8c8d"));
        p.setColor(QPalette::Highlight,       QColor("#3daee9"));
        p.setColor(QPalette::HighlightedText, QColor("#eff0f1"));
        // Fusion draws the QTabBar base line (and some bevels) with
        // QPalette::Light. Leaving it at the default white makes a glaring
        // 1-pixel line under the document tabs in the dark colour scheme.
        p.setColor(QPalette::Light, p.color(QPalette::Window).lighter(130));
        // Disabled state tweaks
        p.setColor(QPalette::Disabled, QPalette::Text, QColor("#7f8c8d"));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#7f8c8d"));
        // setColor(role, colour) above sets every group, so the disabled text
        // colour has to be restored explicitly; otherwise disabled labels do
        // not look disabled.
        p.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#7f8c8d"));
    }
    else {
        p.setColor(QPalette::Window,          QColor("#eff0f1"));
        p.setColor(QPalette::WindowText,      QColor("#232627"));
        p.setColor(QPalette::Base,            QColor("#fcfcfc"));
        p.setColor(QPalette::AlternateBase,   QColor("#eff0f1"));
        p.setColor(QPalette::ToolTipBase,     QColor("#232627"));
        p.setColor(QPalette::ToolTipText,     QColor("#fcfcfc"));
        p.setColor(QPalette::Text,            QColor("#232627"));
        p.setColor(QPalette::Button,          QColor("#eff0f1"));
        p.setColor(QPalette::ButtonText,      QColor("#232627"));
        p.setColor(QPalette::BrightText,      QColor("#ffffff"));
        p.setColor(QPalette::Link,            QColor("#2980b9"));
        p.setColor(QPalette::LinkVisited,     QColor("#7f8c8d"));
        p.setColor(QPalette::Highlight,       QColor("#3daee9"));
        p.setColor(QPalette::HighlightedText, QColor("#fcfcfc"));
        p.setColor(QPalette::Disabled, QPalette::Text, QColor("#7f8c8d"));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#7f8c8d"));
        p.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#7f8c8d"));
    }

    // PlaceholderText is not set above, so it would fall back to a default
    // that can be unreadable (dark-on-dark). Derive it from the text colour
    // so it contrasts with the field background in both themes
    // (cf. FindBar::applyPalette()).
    QColor placeholder = p.color(QPalette::Text);
    placeholder.setAlpha(150);
    p.setColor(QPalette::PlaceholderText, placeholder);

    return p;
}


namespace {

// QToolTip text set with QWidget::setToolTip() is displayed by a plain QLabel.
// Wrap it before Qt shows it so long help texts do not become one very wide
// line. Rich text already provides its own layout and is left alone.
class ToolTipWrapFilter : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() != QEvent::ToolTip)
            return QObject::eventFilter(object, event);
        auto *widget = qobject_cast<QWidget *>(object);
        if (widget == nullptr)
            return QObject::eventFilter(object, event);

        const QString text = widget->toolTip();
        if (text.isEmpty() || Qt::mightBeRichText(text)
                || !ToolTipHelper::isTooWide(text, QToolTip::font())) {
            return QObject::eventFilter(object, event);
        }

        const auto *helpEvent = static_cast<const QHelpEvent *>(event);
        QToolTip::showText(helpEvent->globalPos(),
                           ToolTipHelper::wrappedLines(text, QToolTip::font())
                                   .join('\n'_L1),
                           widget);
        return true;
    }
};

} // namespace

static void configureNativeToolTips()
{
    static bool installed = false;
    if (installed)
        return;
    installed = true;

    // Leave shape, border, shadows, and rendering to the platform style.
    // QToolTip's palette and font remain configurable independently.
    QPalette tipPalette = QToolTip::palette();
    tipPalette.setColor(QPalette::ToolTipBase, QColor(0xe0, 0xe0, 0xe0));
    tipPalette.setColor(QPalette::ToolTipText, QColor(0x28, 0x28, 0x28));
    QToolTip::setPalette(tipPalette);

    QFont tipFont = qApp->font();
    tipFont.setPixelSize(11);
    QToolTip::setFont(tipFont);

    // Wrap long plain-text tooltips; Qt itself only wraps them at screen width.
    new ToolTipWrapFilter(qApp);
}


void CsoundQt::setColors(QString themeMode)
{
    // Centralized theme + highlighting + icon + console color handling.
    // themeMode values: "auto", "dark", "light"

    // if (!themeMode.isEmpty()) {
    //     m_options->themeMode = themeMode;
    // }

    if (m_options->themeMode == "auto") {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    auto scheme = qApp->styleHints()->colorScheme();
    isDarkPalette = (scheme == Qt::ColorScheme::Dark);
#else
    // Fallback to palette heuristic -- does not work well on Windows
    const QPalette pal = qApp->palette();
    isDarkPalette = pal.text().color().lightness() > pal.window().color().lightness();
#endif
    } else {
        isDarkPalette = themeMode == "dark";
    }

    // Map the application theme to the icon theme only. The editor's syntax
    // theme is an independent choice (Settings/Editor/Editor theme).
    if (m_options->themeMode == "dark") {
        m_options->theme = "breeze-dark";
    }
    else if (m_options->themeMode == "light") {
        m_options->theme = "breeze";
    }
    else { // auto
        m_options->theme = isDarkPalette ? "breeze-dark" : "breeze";
    }
    qApp->setProperty("iconTheme", m_options->theme);

    if (m_options->themeMode != "auto") {
        QPalette pal = makeAppPalette(isDarkPalette);
        qApp->setPalette(pal);
        applyPaletteToChrome();
        // QString existing = qApp->styleSheet();
        // QString toolTipCss = QString(
        //             "QToolTip { color: %1; background-color: %2; border: 1px solid %3; }")
        //         .arg(pal.color(QPalette::ToolTipText).name(),
        //              pal.color(QPalette::ToolTipBase).name(),
        //              pal.color(QPalette::Highlight).darker(130).name());
        // // Avoid duplicate appends if setColors called multiple times
        // if (!existing.contains("QToolTip {") ) {
        //     existing.append("\n" + toolTipCss);
        //     qApp->setStyleSheet(existing);
        // }
    }

    // Keep the tooltip text/background colours and font, but use native tooltip
    // shape, border, and shadow rendering.
    configureNativeToolTips();

    // Resolve the editor theme. "auto" follows the application palette; any
    // other value is a syntax theme id and is forced regardless of the chrome.
    resolveHighlightingTheme();
    m_options->colorVariables = m_options->highlightingTheme != "none";

    if (helpPanel) {
        helpPanel->setIconTheme(m_options->theme);
    }

    // Helper to set an icon if the action exists. Local menus/toolbars paint
    // the bundled app-themed pixels; global-menu exporters use the freedesktop
    // name so the shell can choose an icon that contrasts with its own palette.
    auto setIcon = [&](QAction *act, const QString &iconName) {
        if (act) {
            act->setIcon(ThemedIcons::forMenu(QString(":/themes/%1/%2").arg(m_options->theme, iconName)));
        }
    };

    // Prononounce a bit more the checked buttons on toolbars
    // on Linux it seems ok + whole toolbar background is not switched on system theme change
#if defined(Q_OS_WIN) || defined(Q_OS_MAC)

    QString toolbarStyle;

    QString baseStyle =
        "QToolButton {"
        "   border: 1px solid transparent;" // Reserve space for the border
        "   border-radius: 4px;"
        "   padding: 1px;"
        "}";

    if (isDarkPalette) {
        toolbarStyle = baseStyle +
            "QToolButton:checked {"
            "   background-color: rgba(255, 255, 255, 30);"
            "   border-color: rgba(255, 255, 255, 50);"
            "}";
    } else {
        toolbarStyle = baseStyle +
            "QToolButton:checked {"
            "   background-color: rgba(0, 0, 0, 20);"
            "   border-color: rgba(0, 0, 0, 30);"
            "}";
    }

        controlToolBar->setStyleSheet(toolbarStyle);
        configureToolBar->setStyleSheet(toolbarStyle);

#endif

    // Update all toolbar/menu actions (single source of truth)
    setIcon(newAct, "edit-new.svg");
    setIcon(openAct, "folder.svg");
    setIcon(reloadAct, "reload.svg");
    setIcon(saveAct, "floppy.svg");
    setIcon(closeTabAct, "edit-close.svg");
    setIcon(undoAct, "edit-undo.svg");
    setIcon(redoAct, "edit-redo.svg");
    setIcon(cutAct, "edit-cut.svg");
    setIcon(copyAct, "edit-copy.svg");
    setIcon(pasteAct, "edit-paste.svg");
    setIcon(runAct, "media-play.svg");
    setIcon(runTermAct, "terminal.svg");
    setIcon(stopAct, "media-stop.svg");
    setIcon(pauseAct, "media-pause.svg");
    setIcon(stopAllAct, "media-stop.svg");
    setIcon(recAct, "media-record.svg");
    setIcon(renderAct, "render.svg");
    setIcon(showWidgetsAct, "widgets.svg");
    setIcon(toggleWidgetNameOverlayAct, "widgets/widget-name-overlay.svg");
    setIcon(toggleWidgetKeyboardShortcutsOverlayAct, "widgets/widget-name-overlay.svg");
    setIcon(increaseFontAction, "zoom-in.svg");
    setIcon(decreaseFontAction, "zoom-out.svg");
    setIcon(resetWidgetZoomAct, "zoom-original.svg");
    setIcon(widgetPropertiesAct, "settings.svg");
    setIcon(presetManagerAct, "presets.svg");
    setIcon(resetWidgetsAct, "edit-reset.svg");
    setIcon(viewFullScreenAct, "view-fullscreen.svg");
    setIcon(showInspectorAct, "edit-find.svg");
    setIcon(renderHistoryAct, "view-history.svg");
    setIcon(checkSyntaxAct, "dialog-ok-apply.svg");
    setIcon(goBackAct, "go-previous-skip.svg");
    setIcon(commentAct, "comment.svg");
    setIcon(showHelpAct, "info.svg");
    setIcon(showConsoleAct, "terminal.svg");
    setIcon(showScratchPadAct, "scratchpad.svg");
    setIcon(showUtilitiesAct, "devel.svg");
    setIcon(showVirtualKeyboardAct, "midi-keyboard.svg");
    setIcon(aboutAct, "about.svg");
    setIcon(configureAct, "settings.svg");
    setIcon(setHelpEntryAct, "info.svg");
    setIcon(quickReferenceAct, "info.svg");

    if (controlToolBar)  controlToolBar->update();
    if (configureToolBar) configureToolBar->update();
    for (WidgetWindow *window : m_widgetWindows)
        window->applyTheme();
    for (DocumentPage *page : documentPages) {
        if (page != nullptr) {
            if (WidgetLayout *layout = page->getWidgetLayout())
                layout->refreshThemeIcons();
        }
    }
    for (WidgetWindow *window : m_widgetWindows) {
        if (window != nullptr && window->page() != nullptr) {
            if (WidgetLayout *layout = window->page()->getWidgetLayout())
                layout->refreshThemeIcons();
        }
    }
    applyCodePadAppearance();

    // Decide console colors:
    // Keep user-set colors for explicit modes; optionally adapt in "auto"
    QColor fontColor = m_options->consoleFontColor;
    QColor bgColor   = m_options->consoleBgColor;

    if (m_options->themeMode == "auto") {
        bool fontIsLighter = fontColor.lightness() > bgColor.lightness();
        QColor lighter = fontIsLighter ? fontColor : bgColor;
        QColor darker  = fontIsLighter ? bgColor  : fontColor;
        if (isDarkPalette) {
            fontColor = lighter;
            bgColor   = darker;
        } else {
            fontColor = darker;
            bgColor   = lighter;
        }
    }

    // Apply to all open documents
    for (int i = 0; i < documentPages.size(); ++i) {

        applyThemeToPage(documentPages[i]);

        DocumentPage *p = documentPages[i];
        if (!p) continue;

        //p->setHighlightingTheme(m_options->highlightingTheme);
        //p->setConsoleColors(fontColor, bgColor);

        updateTabIcon(i);
    }

#ifdef CSQT_DEBUGGER
    if (m_debugPanel != nullptr)
        m_debugPanel->setIconTheme(m_options->theme);
#endif

    QDEBUG << "Theme mode:" << m_options->themeMode
           << "theme:" << m_options->theme
           << "highlighting:" << m_options->highlightingTheme
           << "isDarkPalette:" << isDarkPalette;
    updatePerformanceInfo(nullptr);
}

void CsoundQt::runUtility(QString flags)
{
    qDebug("CsoundQt::runUtility");
#ifdef MACOSX_PRE_SNOW
    //Remember menu bar to set it after FLTK grabs it
    menuBarHandle = GetMenuBar();
#endif
    //    m_console->reset();
    static char *argv[33];
    QString name = "";
    QString fileFlags = flags.mid(flags.indexOf("\""));
    flags.remove(fileFlags);
    QStringList indFlags= flags.split(" ", SKIP_EMPTY_PARTS);
    QStringList files = fileFlags.split("\"", SKIP_EMPTY_PARTS);
    if (indFlags.size() < 2) {
        qDebug("CsoundQt::runUtility: Error: empty flags");
        return;
    }
    if (indFlags[0] == "-U") {
        indFlags.removeAt(0);
        name = indFlags[0];
        indFlags.removeAt(0);
    }
    else {
        qDebug("CsoundQt::runUtility: Error: unexpected flag!");
        return;
    }
    int index = 0;
    for (const QString& flag : indFlags) {
        QByteArray flagBytes = flag.toLocal8Bit();
        argv[index] = (char *) calloc(flagBytes.size() + 1, sizeof(char));
        qstrncpy(argv[index], flagBytes.constData(), flagBytes.size() + 1);
        index++;
    }
    argv[index] = (char *) calloc(files[0].size()+1, sizeof(char));
    QByteArray fileBytes = files[0].toLocal8Bit();
    qstrncpy(argv[index++], fileBytes.constData(), fileBytes.size() + 1);
    argv[index] = (char *) calloc(files[2].size()+1, sizeof(char));
    fileBytes = files[2].toLocal8Bit();
    qstrncpy(argv[index++], fileBytes.constData(), fileBytes.size() + 1);
    int argc = index;
    CSOUND *csoundU;
    csoundU=csoundCreate(nullptr, nullptr);
    csoundSetHostData(csoundU, (void *) m_console);
    csoundSetMessageCallback(csoundU, &CsoundQt::utilitiesMessageCallback);
    // Utilities always run in the same thread as CsoundQt
    csoundRunUtility(csoundU, name.toLocal8Bit(), argc, argv);
    csoundDestroy(csoundU);
    for (int i = 0; i < argc; i++) {
        free(argv[i]);
    }
#ifdef MACOSX_PRE_SNOW
    // Put menu bar back
    SetMenuBar(menuBarHandle);
#endif
}


void CsoundQt::setDefaultKeyboardShortcuts()
{
    newAct->setShortcut(tr("Ctrl+N"));
    openAct->setShortcut(tr("Ctrl+O"));
    reloadAct->setShortcut(tr("Alt+R"));
    saveAct->setShortcut(tr("Ctrl+S"));
    saveAsAct->setShortcut(tr("Shift+Ctrl+S"));
    closeTabAct->setShortcut(tr("Ctrl+W"));
    previousTabAct->setShortcut(QKeySequence(Qt::ALT | Qt::Key_PageUp));
    nextTabAct->setShortcut(QKeySequence(Qt::ALT | Qt::Key_PageDown));
    toggleWidgetOnlyAct->setShortcut(tr("Ctrl+T, K"));
    toggleWidgetsDockAct->setShortcut(tr("Ctrl+T, D"));
    presetManagerAct->setShortcut(tr("Ctrl+T, P"));

    exportPdfAct->setShortcut(tr("Ctrl+P"));
    exitAct->setShortcut(tr("Ctrl+Q"));

    undoAct->setShortcut(tr("Ctrl+Z"));
    redoAct->setShortcut(tr("Shift+Ctrl+Z"));

    cutAct->setShortcut(tr("Ctrl+X"));
    copyAct->setShortcut(tr("Ctrl+C"));
    pasteAct->setShortcut(tr("Ctrl+V"));
    duplicateAct->setShortcut(tr("Ctrl+D"));
    toggleLockedWidgetAct->setShortcut(tr("Ctrl+L"));
    alignLeftAct->setShortcut(tr("Ctrl+Alt+Left"));
    alignRightAct->setShortcut(tr("Ctrl+Alt+Right"));
    alignTopAct->setShortcut(tr("Ctrl+Alt+Up"));
    alignBottomAct->setShortcut(tr("Ctrl+Alt+Down"));
    sendToBackAct->setShortcut(QKeySequence(Qt::Key_PageDown));
    sendBackwardAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageDown));
    bringForwardAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageUp));
    sendToFrontAct->setShortcut(QKeySequence(Qt::Key_PageUp));
    resetWidgetZoomAct->setShortcut(tr("Ctrl+Alt+0"));
    newWidgetAct->setShortcut(tr("N"));
    inToGetAct->setShortcut(tr(""));
    getToInAct->setShortcut(tr(""));
    highlightWidgetChannelAct->setShortcut(tr("Ctrl+Shift+H"));
    highlightWidgetChannelsAct->setShortcut(tr("Ctrl+Shift+J"));
    midiControlAct->setShortcut(tr(""));
    findAct->setShortcut(tr("Ctrl+F"));
    findAgainAct->setShortcut(QKeySequence("F3"));
    findPreviousAct->setShortcut(QKeySequence("Shift+F3"));
    configureAct->setShortcut(tr("Ctrl+,"));
    editAct->setShortcut(tr("CTRL+E"));
    runAct->setShortcut(tr("CTRL+R"));
    runTermAct->setShortcut(QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_T));
    pauseAct->setShortcut(tr("Ctrl+Shift+Space"));

    stopAct->setShortcut(tr("Ctrl+."));
    stopAllAct->setShortcut(QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_Period));

    recAct->setShortcut(tr("Ctrl+Shift+R"));
    renderAct->setShortcut(tr("Alt+F"));
    showWidgetsAct->setShortcut(tr("Ctrl+Shift+1"));
    showHelpAct->setShortcut(tr("Ctrl+Shift+2"));
    showScratchPadAct->setShortcut(tr("Ctrl+Shift+4"));
    focusEditorAct->setShortcut(tr("Ctrl+0"));
    focusWidgetsAct->setShortcut(tr("Ctrl+1"));
    focusHelpAct->setShortcut(tr("Ctrl+2"));
    focusInspectorAct->setShortcut(tr("Ctrl+3"));
    showGenAct->setShortcut(tr(""));
    raiseConsoleAct->setShortcut(tr("Ctrl+6"));
    autocompleteAct->setShortcut(tr("Ctrl+M"));
    insertOpcodeAct->setShortcut(tr("F2"));
    queryOpcodeSignaturesAct->setShortcut(tr("Ctrl+H, S"));
    increaseFontAction->setShortcut(QKeySequence::ZoomIn);
    decreaseFontAction->setShortcut(QKeySequence::ZoomOut);
#ifdef Q_OS_MACOS
    viewFullScreenAct->setShortcut(tr("Ctrl+Shift+F"));
#else
    viewFullScreenAct->setShortcut(tr("F11"));
#endif
    maximizePanelAct->setShortcut(tr("Alt+Ctrl+M"));
#ifdef CSQT_DEBUGGER
    showDebugAct->setShortcut(tr("F5"));
#endif
    showVirtualKeyboardAct->setShortcut(tr("Ctrl+Shift+V"));
    showTableEditorAct->setShortcut(tr(""));
    midiLearnAct->setShortcut(tr("Ctrl+Shift+M"));

#ifdef CSQT_QTHTML
    raiseHtml5Act->setShortcut(tr("Ctrl+4"));
#endif
    openDocumentationAct->setShortcut(tr("Ctrl+F1"));
    showUtilitiesAct->setShortcut(tr("Ctrl+9"));

    quickReferenceAct->setShortcut(tr("F1"));
    setHelpEntryAct->setShortcut(QKeySequence(Qt::SHIFT + Qt::Key_F1));
    externalBrowserAct->setShortcut(tr("Shift+Alt+F1"));
    showInspectorAct->setShortcut(tr("Ctrl+T, I"));
    showConsoleAct->setShortcut(tr("Ctrl+T, C"));

    browseBackAct->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_Left));
    browseForwardAct->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_Right));
    openQuickRefAct->setShortcut(tr(""));
    commentAct->setShortcut(tr("Ctrl+/"));
    //  uncommentAct->setShortcut(tr("Shift+Ctrl+/"));
    evaluateAct->setShortcut(tr("Ctrl+Return"));
    selectInstrOpcodeAct->setShortcut(tr("Ctrl+Shift+W"));
    raiseScratchPadAct->setShortcut(tr("Ctrl+8"));
    killLineAct->setShortcut(tr("Ctrl+K"));
    killToEndAct->setShortcut(tr("Shift+Alt+K"));
    duplicateLineAct->setShortcut(tr("Ctrl+Shift+D"));
    moveLineUpAct->setShortcut(tr("Ctrl+Shift+Up"));
    moveLineDownAct->setShortcut(tr("Ctrl+Shift+Down"));
    toggleFoldAct->setShortcut(tr("Ctrl+Shift+["));
    foldAllAct->setShortcut(tr("Ctrl+Shift+Alt+["));
    unfoldAllAct->setShortcut(tr("Ctrl+Shift+Alt+]"));
    scrollDownAct->setShortcut(tr("Ctrl+Down"));
    scrollUpAct->setShortcut(tr("Ctrl+Up"));
    gotoLineAct->setShortcut(tr("Ctrl+L"));
    goToAnythingAct->setShortcut(tr("Ctrl+Shift+P"));
    goBackAct->setShortcut(QKeySequence(Qt::ALT + Qt::Key_Left));
    goToSourceAct->setShortcut(tr("Ctrl+B"));
    lineNumbersAct->setShortcut(tr("Shift+Alt+L"));
    showOccurrencesAct->setShortcut(tr("Ctrl+Shift+A"));
    toggleToolbarAct->setShortcut(tr("Ctrl+T, T"));
    toggleScrollBarAct->setShortcut(tr("Ctrl+T, S"));
    toggleWidgetNameOverlayAct->setShortcut(tr("Ctrl+T, N"));
    toggleWidgetKeyboardShortcutsOverlayAct->setShortcut(tr("Ctrl+T, O"));
    parameterModeAct->setShortcut(tr("Shift+Alt+P"));
    //	showParametersAct->setShortcut(tr("Alt+P"));

    // Do not store settings here: this slot is also called while readSettings()
    // is still loading the other option groups, and an early write would
    // replace the stored values with their defaults. The Settings dialog
    // stores the result after it closes.
}


void CsoundQt::toggleLineArea()
{
    if (DocumentView *view = activeEditorView())
        view->toggleLineArea();
}

void CsoundQt::toggleParameterMode()
{
    if (DocumentView *view = activeEditorView())
        view->toggleParameterMode();
}

void CsoundQt::autocomplete()
{
    if (DocumentView *view = activeEditorView())
        view->autoCompleteAtCursor(true);
}

void CsoundQt::insertOpcode()
{
    if (DocumentView *view = activeEditorView())
        view->showOpcodeInsertBar();
}

void CsoundQt::highlightWidgetChannel()
{
    DocumentPage *page = getCurrentDocumentPage();
    if (page)
        page->highlightWidgetChannel();
}

void CsoundQt::highlightSelectedWidgetChannels()
{
    DocumentPage *page = getCurrentDocumentPage();
    if (page)
        page->highlightSelectedWidgetChannels();
}

#ifdef CSQT_DEBUGGER

void CsoundQt::runDebugger()
{
    m_debugEngine = documentPages[curPage]->getEngine();
    m_debugEngine->setDebug();

    m_debugPanel->setDebugFilename(documentPages[curPage]->getFileName());
    connect(m_debugEngine, SIGNAL(breakpointReached()),
            this, SLOT(breakpointReached()));
    connect(m_debugPanel, SIGNAL(stopSignal()),
            this, SLOT(stopDebugger()));
    m_debugEngine->setStartingBreakpoints(m_debugPanel->getBreakpoints());

    documentPages[curPage]->getView()->m_mainEditor->setCurrentDebugLine(-1);
    play();
}

void CsoundQt::stopDebugger()
{
    if (m_debugEngine) {
        disconnect(m_debugEngine, SIGNAL(breakpointReached()), 0, 0);
        disconnect(m_debugPanel, SIGNAL(stopSignal()), 0, 0);
        m_debugEngine->stopDebug();
        m_debugEngine = 0;
        documentPages[curPage]->getView()->m_mainEditor->setCurrentDebugLine(-1);
    }
    markStopped();
}

void CsoundQt::pauseDebugger()
{
    if(m_debugEngine) {
        m_debugEngine->pauseDebug();
    }
}

void CsoundQt::continueDebugger()
{
    if(m_debugEngine) {
        m_debugEngine->continueDebug();
        documentPages[curPage]->getView()->m_mainEditor->setCurrentDebugLine(-1);
    }
}

void CsoundQt::addBreakpoint(int line, int instr, int skip)
{
    if (instr == 0) {
        documentPages[curPage]->getView()->m_mainEditor->markDebugLine(line);
    }
    if(m_debugEngine) {
        m_debugEngine->addBreakpoint(line, instr, skip);
    }
}

void CsoundQt::addInstrumentBreakpoint(double instr, int skip)
{
    if(m_debugEngine) {
        m_debugEngine->addInstrumentBreakpoint(instr, skip);
    }
}

void CsoundQt::removeBreakpoint(int line, int instr)
{
    if (instr == 0) {
        documentPages[curPage]->getView()->m_mainEditor->unmarkDebugLine(line);
    }
    if(m_debugEngine) {
        m_debugEngine->removeBreakpoint(line, instr);
    }
}

void CsoundQt::removeInstrumentBreakpoint(double instr)
{
    if(m_debugEngine) {
        m_debugEngine->removeInstrumentBreakpoint(instr);
    }
}

#endif

//void CsoundQt::showParametersInEditor()
//{
//	documentPages[curPage]->showParametersInEditor();
//}

void CsoundQt::createActions()
{
    //NB! when you need a new action with icon, set it also in function setColors() - otherwise will audo theme will not work.

    // Actions that are not connected here depend on the active document, so they are
    // connected with connectActions() and are changed when the document changes.
    QString theme = m_options->theme;
    QString prefix = ":/themes/" + theme + "/";
    // Keep painting our bundled icon here, but expose the matching freedesktop
    // name so a global-menu shell resolves it in the system icon theme. See
    // ThemedIcons::forMenu().
    auto icon = [&prefix](const QString &fileName) {
        return ThemedIcons::forMenu(prefix + fileName);
    };
    newAct = new QAction(icon("edit-new.svg"), tr("&New"), this);
    newAct->setStatusTip(tr("Create a new file"));
    newAct->setIconText(tr("New"));
    newAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(newAct, SIGNAL(triggered()), this, SLOT(newFile()));

    openAct = new QAction(icon("folder.svg"), tr("&Open..."), this);
    openAct->setStatusTip(tr("Open an existing file"));
    openAct->setIconText(tr("Open"));
    openAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(openAct, SIGNAL(triggered()), this, SLOT(open()));

    reloadAct = new QAction(icon("reload.svg"), tr("Reload"), this);
    reloadAct->setStatusTip(tr("Reload the file and its included files from disk, discarding changes"));
    //   reloadAct->setIconText(tr("Reload"));
    reloadAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(reloadAct, SIGNAL(triggered()), this, SLOT(reload()));

    saveAct = new QAction(icon("floppy.svg"), tr("&Save"), this);
    saveAct->setStatusTip(tr("Save the document to disk"));
    saveAct->setIconText(tr("Save"));
    saveAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(saveAct, SIGNAL(triggered()), this, SLOT(save()));

    saveAsAct = new QAction(tr("Save &As..."), this);
    saveAsAct->setStatusTip(tr("Save the document under a new name"));
    saveAsAct->setIconText(tr("Save as"));
    saveAsAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(saveAsAct, SIGNAL(triggered()), this, SLOT(saveAs()));

    saveNoWidgetsAct = new QAction(tr("Export without widgets"), this);
    saveNoWidgetsAct->setStatusTip(tr("Save to new file without including widget sections"));
    //   saveNoWidgetsAct->setIconText(tr("Save as"));
    saveNoWidgetsAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(saveNoWidgetsAct, SIGNAL(triggered()), this, SLOT(saveNoWidgets()));

    switchOrcScoAct = new QAction(tr("Switch orc/sco"), this);
    switchOrcScoAct->setStatusTip(
                tr("Switch between the .orc and .sco files with the same name"));
    switchOrcScoAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(switchOrcScoAct, SIGNAL(triggered()), this, SLOT(switchOrcSco()));

    convertToCsdAct = new QAction(tr("Convert to .csd"), this);
    convertToCsdAct->setStatusTip(
                tr("Convert the current .orc to a .csd file"));
    convertToCsdAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(convertToCsdAct, SIGNAL(triggered()), this, SLOT(convertToCsd()));

    closeTabAct = new QAction(tr("Close Tab"), this);
    closeTabAct->setStatusTip(tr("Close the current tab"));
    //   closeTabAct->setIconText(tr("Close"));
    closeTabAct->setIcon(icon("edit-close.svg"));
    closeTabAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(closeTabAct, SIGNAL(triggered()), this, SLOT(closeTab()));

    previousTabAct = new QAction(tr("Previous Tab"), this);
    previousTabAct->setProperty("shortcutKey", u"Previous Tab"_s);
    previousTabAct->setProperty("shortcutName", tr("Previous Tab"));
    previousTabAct->setStatusTip(tr("Switch to the previous tab"));
    previousTabAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(previousTabAct, &QAction::triggered, this, &CsoundQt::pageLeft);
    addAction(previousTabAct);

    nextTabAct = new QAction(tr("Next Tab"), this);
    nextTabAct->setProperty("shortcutKey", u"Next Tab"_s);
    nextTabAct->setProperty("shortcutName", tr("Next Tab"));
    nextTabAct->setStatusTip(tr("Switch to the next tab"));
    nextTabAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(nextTabAct, &QAction::triggered, this, &CsoundQt::pageRight);
    addAction(nextTabAct);

    toggleWidgetOnlyAct = new QAction(tr("Switch to Widget-Only mode"), this);
    toggleWidgetOnlyAct->setProperty("shortcutKey", u"Toggle Widget-Only mode"_s);
    toggleWidgetOnlyAct->setProperty("shortcutName", tr("Toggle Widget-Only mode"));
    toggleWidgetOnlyAct->setStatusTip(
                tr("Switch between the editor and a widget-only window"));
    toggleWidgetOnlyAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleWidgetOnlyAct, &QAction::triggered,
            this, &CsoundQt::toggleWidgetOnlyMode);

    toggleWidgetsDockAct = new QAction(tr("Dock / Undock"), this);
    toggleWidgetsDockAct->setProperty("shortcutKey", u"Dock/Undock Widgets"_s);
    toggleWidgetsDockAct->setProperty("shortcutName", tr("Dock / Undock"));
    toggleWidgetsDockAct->setStatusTip(
                tr("Detach the widget panel as a window or dock it back into the main window"));
    toggleWidgetsDockAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleWidgetsDockAct, &QAction::triggered,
            this, &CsoundQt::toggleWidgetsDockMode);

    exportPdfAct = new QAction(tr("Export to PDF..."), this);
    exportPdfAct->setStatusTip(tr("Export the current document as a PDF file"));
    exportPdfAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(exportPdfAct, SIGNAL(triggered()), this, SLOT(exportPdf()));

    //  for (int i = 0; i < CSQT_MAX_RECENT_FILES; i++) {
    //    QAction *newAction = new QAction(this);
    //    openRecentAct.append(newAction);
    //    connect(newAction, SIGNAL(triggered()), this, SLOT(openFromAction()));
    //  }

    infoAct = new QAction(tr("File Information"), this);
    infoAct->setStatusTip(tr("Show information for the current file"));
    //   exitAct->setIconText(tr("Exit"));
    infoAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(infoAct, SIGNAL(triggered()), this, SLOT(info()));

    embeddedFilesAct = new QAction(tr("Embedded Files..."), this);
    embeddedFilesAct->setStatusTip(
                tr("Show and manage the files embedded in the current document"));
    embeddedFilesAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(embeddedFilesAct, &QAction::triggered,
            this, &CsoundQt::showEmbeddedFiles);

    pluginsAct = new QAction(tr("Plugins..."), this);
    pluginsAct->setStatusTip(tr("Manage external opcode plugins"));
    pluginsAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(pluginsAct, &QAction::triggered,
            this, &CsoundQt::showPlugins);

    exitAct = new QAction(tr("E&xit"), this);
    exitAct->setStatusTip(tr("Exit the application"));
    //   exitAct->setIconText(tr("Exit"));
    exitAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(exitAct, SIGNAL(triggered()), this, SLOT(close()));

    undoAct = new QAction(icon("edit-undo.svg"), tr("Undo"), this);
    undoAct->setStatusTip(tr("Undo last action"));
    undoAct->setIconText(tr("Undo"));
    undoAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(undoAct, SIGNAL(triggered()), this, SLOT(undo()));

    redoAct = new QAction(icon("edit-redo.svg"), tr("Redo"), this);
    redoAct->setStatusTip(tr("Redo last action"));
    redoAct->setIconText(tr("Redo"));
    redoAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(redoAct, SIGNAL(triggered()), this, SLOT(redo()));

    cutAct = new QAction(icon("edit-cut.svg"), tr("Cu&t"), this);
    cutAct->setStatusTip(tr("Cut the current selection's contents to the "
                            "clipboard"));
    cutAct->setIconText(tr("Cut"));
    cutAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(cutAct, SIGNAL(triggered()), this, SLOT(cut()));

    copyAct = new QAction(icon("edit-copy.svg"), tr("&Copy"), this);
    copyAct->setStatusTip(tr("Copy the current selection's contents to the "
                             "clipboard"));
    copyAct->setIconText(tr("Copy"));
    copyAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(copyAct, SIGNAL(triggered()), this, SLOT(copy()));

    pasteAct = new QAction(icon("edit-paste.svg"), tr("&Paste"), this);
    pasteAct->setStatusTip(tr("Paste the clipboard's contents into the current "
                              "selection"));
    pasteAct->setIconText(tr("Paste"));
    pasteAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(pasteAct, SIGNAL(triggered()), this, SLOT(paste()));

    evaluateAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Evaluate Selection/Line"), this);
    evaluateAct->setStatusTip(tr("Evaluate the selection or the current line"));
    evaluateAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    evaluateAct->setProperty("shortcutScope", "editor");
    evaluateAct->setEnabled(false);
    connect(evaluateAct, SIGNAL(triggered()), this, SLOT(evaluate()));

    selectInstrOpcodeAct = new QAction(tr("Select instr/opcode"), this);
    selectInstrOpcodeAct->setStatusTip(tr("Select the current instrument or opcode block"));
    selectInstrOpcodeAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(selectInstrOpcodeAct, SIGNAL(triggered()), this, SLOT(selectCurrentSection()));

    inToGetAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Invalue→Chnget"), this);
    inToGetAct->setStatusTip(tr("Convert invalue/outvalue to chnget/chnset"));
    inToGetAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(inToGetAct, SIGNAL(triggered()), this, SLOT(inToGet()));

    getToInAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Chnget→Invalue"), this);
    getToInAct->setStatusTip(tr("Convert chnget/chnset to invalue/outvalue"));
    getToInAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(getToInAct, SIGNAL(triggered()), this, SLOT(getToIn()));

    // Experimental channel probe. It deliberately has no menu entry yet, but
    // it is registered with the global actions so it appears in the Shortcuts
    // page of the configuration and can be rebound there.
    highlightWidgetChannelAct = new QAction(tr("Highlight Widgets for Channel"), this);
    highlightWidgetChannelAct->setStatusTip(tr("Outline widgets using the literal channel at the cursor"));
    highlightWidgetChannelAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(highlightWidgetChannelAct, &QAction::triggered,
            this, &CsoundQt::highlightWidgetChannel);
    // The action has no menu entry yet, but it must be attached to the window
    // for its shortcut to be active.
    addAction(highlightWidgetChannelAct);

    // Experimental: mark lines referring to the single selected widget.
    highlightWidgetChannelsAct = new QAction(tr("Highlight Selected Widget Channels"), this);
    highlightWidgetChannelsAct->setStatusTip(
                tr("Mark editor lines that read or write the selected widget's channels"));
    highlightWidgetChannelsAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(highlightWidgetChannelsAct, &QAction::triggered,
            this, &CsoundQt::highlightSelectedWidgetChannels);
    addAction(highlightWidgetChannelsAct);

    midiControlAct = new QAction(tr("Insert MidiControl instrument"), this);
    midiControlAct->setStatusTip(tr("Generate instrument according to MIDI bindings of widgets"));
    midiControlAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(midiControlAct, SIGNAL(triggered()), this, SLOT(insertMidiControlInstrument()));

    qmlAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Export widgets to QML"), this);
    qmlAct->setStatusTip(tr("Export widgets in QML format"));
    qmlAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(qmlAct, SIGNAL(triggered()), this, SLOT(saveWidgetsToQml()));

    findAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("&Find and Replace"), this);
    findAct->setStatusTip(tr("Find and replace strings in file"));
    //   findAct->setIconText(tr("Find"));
    findAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(findAct, SIGNAL(triggered()), this, SLOT(findReplace()));

    findAgainAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Find again"), this);
    findAgainAct->setStatusTip(tr("Find next appearance of string"));
    //   findAgainAct->setIconText(tr("Find"));
    findAgainAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(findAgainAct, SIGNAL(triggered()), this, SLOT(findString()));

    findPreviousAct = new QAction(/*QIcon(prefix + "gtk-paste.png"),*/ tr("Find previous"), this);
    findPreviousAct->setStatusTip(tr("Find previous appearance of string"));
    findPreviousAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(findPreviousAct, SIGNAL(triggered()), this, SLOT(findPrevious()));


    configureAct = new QAction(icon("settings.svg"), tr("Configuration"), this);
    configureAct->setStatusTip(tr("Open configuration dialog"));
    configureAct->setIconText(tr("Configure"));
    configureAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(configureAct, SIGNAL(triggered()), this, SLOT(configure()));

    editAct = new QAction(/*QIcon(prefix + "gtk-media-play-ltr.png"),*/ tr("Edit Mode"), this);
    editAct->setProperty("shortcutKey", u"Widget Edit Mode"_s);
    editAct->setStatusTip(tr("Activate Edit Mode for Widget Panel"));
    //   editAct->setIconText("Play");
    editAct->setCheckable(true);
    editAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(editAct, SIGNAL(triggered(bool)), this, SLOT(setWidgetEditMode(bool)));



    runAct = new QAction(icon("media-play.svg"), tr("Run Csound"), this);
    runAct->setStatusTip(tr("Run current file"));
    runAct->setIconText(tr("Run"));
    runAct->setCheckable(true);
    runAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(runAct, SIGNAL(triggered()), this, SLOT(play()));
    // Published so widget panels can disable zoom during a performance.
    connect(runAct, &QAction::toggled, this, [](bool checked) {
        qApp->setProperty("csoundRunning", checked);
    });

    runTermAct = new QAction(icon("terminal.svg"), tr("Run in Terminal"), this);
    runTermAct->setStatusTip(tr("Run in external shell"));
    runTermAct->setIconText(tr("Run in Term"));
    runTermAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(runTermAct, SIGNAL(triggered()), this, SLOT(runInTerm()));

    stopAct = new QAction(icon("media-stop.svg"), tr("Stop"), this);
    stopAct->setStatusTip(tr("Stop"));
    stopAct->setIconText(tr("Stop"));
    stopAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(stopAct, SIGNAL(triggered()), this, SLOT(stop()));

    pauseAct = new QAction(icon("media-pause.svg"), tr("Pause"), this);
    pauseAct->setStatusTip(tr("Pause"));
    pauseAct->setIconText(tr("Pause"));
    pauseAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(pauseAct, SIGNAL(triggered()), this, SLOT(pause()));

    stopAllAct = new QAction(icon("media-stop.svg"), tr("Stop All"), this);
    stopAllAct->setStatusTip(tr("Stop all running documents"));
    stopAllAct->setIconText(tr("Stop All"));
    stopAllAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(stopAllAct, SIGNAL(triggered()), this, SLOT(stopAll()));

    recAct = new QAction(icon("media-record.svg"), tr("Record"), this);
    recAct->setStatusTip(tr("Record"));
    recAct->setIconText(tr("Record"));
    recAct->setCheckable(true);
    recAct->setShortcutContext(Qt::ApplicationShortcut);
    recAct->setChecked(false);
    connect(recAct, SIGNAL(toggled(bool)), this, SLOT(record(bool)));

    // renderAct = new QAction(QIcon(prefix + "render.png"), tr("Render to file"), this);
    renderAct = new QAction(icon("render.svg"), tr("Render to file"), this);
    renderAct->setStatusTip(tr("Render to file"));
    renderAct->setIconText(tr("Render"));
    renderAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(renderAct, SIGNAL(triggered()), this, SLOT(render()));

    checkSyntaxAct = new QAction(tr("Check Syntax"), this);
    // Editor action: scoped to the editor by applyEditorActions().
    checkSyntaxAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(checkSyntaxAct, SIGNAL(triggered()), this, SLOT(checkSyntaxMenuAction()));

    renderHistoryAct = new QAction(tr("Render History"), this);
    renderHistoryAct->setStatusTip(tr("Show files rendered during this session"));
    renderHistoryAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(renderHistoryAct, SIGNAL(triggered()), this, SLOT(showRenderHistory()));

    showWidgetsAct = new QAction(icon("widgets.svg"),
                                 tr("Widgets"), this);
    showWidgetsAct->setCheckable(true);
    //showWidgetsAct->setChecked(true);
    showWidgetsAct->setStatusTip(tr("Show Realtime Widgets"));
    showWidgetsAct->setIconText(tr("Widgets"));
    showWidgetsAct->setProperty("shortcutName", tr("Toggle Widgets"));
    showWidgetsAct->setShortcutContext(Qt::ApplicationShortcut);

    focusWidgetsAct = new QAction(tr("Focus Widgets"), this);
    focusWidgetsAct->setStatusTip(tr("Show the widgets panel and give it keyboard focus"));
    focusWidgetsAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(focusWidgetsAct, SIGNAL(triggered()), this, SLOT(focusWidgets()));
    this->addAction(focusWidgetsAct);

    showInspectorAct = new QAction(icon("edit-find.svg"), tr("Inspector"), this);
    showInspectorAct->setCheckable(true);
    showInspectorAct->setStatusTip(tr("Show Inspector"));
    showInspectorAct->setIconText(tr("Inspector"));
    showInspectorAct->setProperty("shortcutName", tr("Toggle Inspector"));
    showInspectorAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showInspectorAct, &QAction::triggered, this, &CsoundQt::toggleInspectorPanel);
    connect(m_inspector, SIGNAL(Close(bool)), showInspectorAct, SLOT(setChecked(bool)));

    focusInspectorAct = new QAction(tr("Focus Inspector"), this);
    focusInspectorAct->setStatusTip(tr("Show the inspector panel and give it keyboard focus"));
    focusInspectorAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(focusInspectorAct, SIGNAL(triggered()), this, SLOT(focusInspector()));
    this->addAction(focusInspectorAct);

    focusEditorAct = new QAction(tr("Focus Editor"), this);
    focusEditorAct->setStatusTip(tr("Show the text editor and give it keyboard focus"));
    focusEditorAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(focusEditorAct, SIGNAL(triggered()), this, SLOT(focusEditor()));
    this->addAction(focusEditorAct);

    showHelpAct = new QAction(icon("info.svg"), tr("Help Panel"), this);
    showHelpAct->setCheckable(true);
    showHelpAct->setChecked(true);
    showHelpAct->setStatusTip(tr("Show the Csound Manual Panel"));
    showHelpAct->setIconText(tr("Manual"));
    showHelpAct->setProperty("shortcutName", tr("Toggle Help"));
    showHelpAct->setShortcutContext(Qt::ApplicationShortcut);
    // connect(showHelpAct, SIGNAL(toggled(bool)), helpPanel, SLOT(setVisible(bool)));
    connect(showHelpAct, &QAction::triggered, this, &CsoundQt::toggleHelpPanel);
    connect(helpPanel, SIGNAL(Close(bool)), showHelpAct, SLOT(setChecked(bool)));
    connect(helpPanel, SIGNAL(requestExternalBrowser(QUrl)), this, SLOT(openExternalBrowser(QUrl)) );

    focusHelpAct = new QAction(tr("Focus Help"), this);
    focusHelpAct->setStatusTip(tr("Show the help panel and give it keyboard focus"));
    focusHelpAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(focusHelpAct, SIGNAL(triggered()), this, SLOT(focusHelp()));
    connect(focusMapper, SIGNAL(mappedInt(int)), this, SLOT(focusToTab(int)));
    this->addAction(focusHelpAct);

    showScratchPadAct = new QAction(icon("scratchpad.svg"), tr("Codepad"), this);
    showScratchPadAct->setCheckable(true);
    showScratchPadAct->setStatusTip(tr("Show Codepad"));
    showScratchPadAct->setIconText(tr("Codepad"));
    showScratchPadAct->setProperty("shortcutName", tr("Toggle Codepad"));
    showScratchPadAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showScratchPadAct, SIGNAL(triggered(bool)), m_scratchPad, SLOT(setVisible(bool)));
    connect(m_scratchPad, SIGNAL(visibilityChanged(bool)), showScratchPadAct, SLOT(setChecked(bool)));

    raiseScratchPadAct = new QAction(this);
    raiseScratchPadAct->setText(tr("Show/Raise Codepad"));
    raiseScratchPadAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(raiseScratchPadAct, SIGNAL(triggered()), focusMapper, SLOT(map()));
    focusMapper->setMapping(raiseScratchPadAct, 8);
    this->addAction(raiseScratchPadAct);

    showManualOnlineAct = new QAction(tr("Csound Manual Online"), this);
    showManualOnlineAct->setStatusTip(tr("Show the Csound manual online"));
    showManualOnlineAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showManualOnlineAct, SIGNAL(triggered()), this, SLOT(showManualOnline()));

    showFlossManualAct = new QAction(tr("Csound Floss Manual"), this);
    showFlossManualAct->setStatusTip(tr("Open the Csound FLOSS manual online"));
    showFlossManualAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showFlossManualAct, SIGNAL(triggered()), this, SLOT(openFLOSSManual()));

    downloadManualAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */tr("Download/Update Csound Manual"), this);
    downloadManualAct->setStatusTip(tr("Download or update the Csound manual"));
    downloadManualAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(downloadManualAct, SIGNAL(triggered()), this, SLOT(downloadManual()));


    showGenAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */tr("GEN Routines"), this);
    showGenAct->setStatusTip(tr("Show the GEN Routines Manual page"));
    showGenAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showGenAct, SIGNAL(triggered()), helpPanel, SLOT(showGen()));

    showOpcodeQuickRefAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */tr("Opcode Quick Reference"), this);
    showOpcodeQuickRefAct->setStatusTip(tr("Show opcode quick reference page"));
    showOpcodeQuickRefAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showOpcodeQuickRefAct, SIGNAL(triggered()), helpPanel, SLOT(showOpcodeQuickRef()));

    showConsoleAct = new QAction(icon("terminal.svg"), tr("Console"), this);
    showConsoleAct->setCheckable(true);
    showConsoleAct->setChecked(true);
    showConsoleAct->setStatusTip(tr("Show Csound's message console"));
    showConsoleAct->setIconText(tr("Console"));
    showConsoleAct->setProperty("shortcutName", tr("Toggle Console"));
    showConsoleAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showConsoleAct, &QAction::triggered, this, &CsoundQt::toggleConsolePanel);
    connect(m_console, SIGNAL(Close(bool)), showConsoleAct, SLOT(setChecked(bool)));

    raiseConsoleAct = new QAction(this);
    raiseConsoleAct->setText(tr("Show/Raise Console"));
    raiseConsoleAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(raiseConsoleAct, SIGNAL(triggered()), focusMapper, SLOT(map()));
    focusMapper->setMapping(raiseConsoleAct, 3);
    this->addAction(raiseConsoleAct);

    viewFullScreenAct = new QAction(/*QIcon(prefix + "gksu-root-terminal.png"),*/ tr("Fullscreen"), this);
    viewFullScreenAct->setCheckable(true);
    viewFullScreenAct->setChecked(false);
    viewFullScreenAct->setStatusTip(tr("Have CsoundQt occupy all available screen space"));
    viewFullScreenAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(viewFullScreenAct, SIGNAL(toggled(bool)), this, SLOT(setFullScreen(bool)));

    maximizePanelAct = new QAction(tr("Maximize Panel"), this);
    maximizePanelAct->setCheckable(true);
    maximizePanelAct->setChecked(false);
    maximizePanelAct->setStatusTip(tr("Maximize the currently focused panel (editor, help, widgets, ...)"));
    maximizePanelAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(maximizePanelAct, SIGNAL(toggled(bool)), this, SLOT(maximizePanel(bool)));

#ifdef CSQT_DEBUGGER
    showDebugAct = new QAction(/*QIcon(prefix + "gksu-root-terminal.png"),*/ tr("Show debugger"), this);
    showDebugAct->setCheckable(true);
    showDebugAct->setChecked(false);
    showDebugAct->setStatusTip(tr("Show the Csound debugger"));
    showDebugAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showDebugAct, SIGNAL(toggled(bool)), this, SLOT(showDebugger(bool)));
#endif
    showVirtualKeyboardAct = new QAction(icon("midi-keyboard.svg"), tr("MIDI Keyboard"), this);
    showVirtualKeyboardAct->setCheckable(true);
    showVirtualKeyboardAct->setChecked(false);
    showVirtualKeyboardAct->setStatusTip(tr("Show the MIDI Keyboard"));
    showVirtualKeyboardAct->setIconText(tr("Keyboard"));
    showVirtualKeyboardAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showVirtualKeyboardAct, SIGNAL(toggled(bool)), this, SLOT(showVirtualKeyboard(bool)));

    showTableEditorAct = new QAction(tr("Table Editor"), this);
    showTableEditorAct->setCheckable(true); // TODO: make it clickable, ie not checkable
    showTableEditorAct->setChecked(false);
    showTableEditorAct->setStatusTip(tr("Show Table Editor"));
    showTableEditorAct->setIconText(tr("Table Editor"));
    showTableEditorAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showTableEditorAct, SIGNAL(toggled(bool)), this, SLOT(showTableEditor(bool)));


#if defined(CSQT_QTHTML)
    showHtml5Act = new QAction(QIcon(":/images/html5.png"), tr("HTML View"), this);
    showHtml5Act->setIconText(tr("HTML"));
    showHtml5Act->setCheckable(true);
    showHtml5Act->setChecked(true);
    showHtml5Act->setStatusTip(tr("Show the HTML view"));
    showHtml5Act->setShortcutContext(Qt::ApplicationShortcut);
    connect(showHtml5Act, SIGNAL(toggled(bool)), this, SLOT(showHtml5Gui(bool)));
    //connect(csoundHtmlView, SIGNAL(Close(bool)), showHtml5Act, SLOT(setChecked(bool)));

    raiseHtml5Act = new QAction(this);
    raiseHtml5Act->setText(tr("Show/Raise HtmlView"));
    raiseHtml5Act->setShortcutContext(Qt::ApplicationShortcut);
    connect(raiseHtml5Act, SIGNAL(triggered()), focusMapper, SLOT(map()));
    focusMapper->setMapping(raiseHtml5Act, 4);
    this->addAction(raiseHtml5Act);
#endif
    midiLearnAct = new QAction(/*QIcon(prefix + "gksu-root-terminal.png"),*/ tr("MIDI Learn"), this);
    midiLearnAct->setStatusTip(tr("Show MIDI Learn Window for widgets"));
    midiLearnAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(midiLearnAct, SIGNAL(triggered()), this, SLOT(showMidiLearn()));

    setHelpEntryAct = new QAction(icon("info.svg"), tr("Opcode Entry"), this);
    setHelpEntryAct->setStatusTip(tr("Show Opcode Entry in help panel"));
    setHelpEntryAct->setIconText(tr("Manual for opcode"));
    setHelpEntryAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(setHelpEntryAct, SIGNAL(triggered()), this, SLOT(setHelpEntry()));

    quickReferenceAct = new QAction(icon("info.svg"), tr("Quick Reference"), this);
    quickReferenceAct->setStatusTip(
                tr("Show a quick reference for the opcode, UDO or instrument under the cursor"));
    quickReferenceAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(quickReferenceAct, SIGNAL(triggered()), this, SLOT(showQuickReference()));

    browseBackAct = new QAction(tr("Help Back"), this);
    browseBackAct->setStatusTip(tr("Go back in help page"));
    browseBackAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(browseBackAct, SIGNAL(triggered()), helpPanel, SLOT(browseBack()));

    browseForwardAct = new QAction(tr("Help Forward"), this);
    browseForwardAct->setStatusTip(tr("Go forward in help page"));
    browseForwardAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(browseForwardAct, SIGNAL(triggered()), helpPanel, SLOT(browseForward()));

    externalBrowserAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */ tr("Opcode Entry in External Browser"), this);
    externalBrowserAct->setStatusTip(tr("Show Opcode Entry in external browser"));
    externalBrowserAct->setShortcutContext(Qt::ApplicationShortcut);

    connect(externalBrowserAct, &QAction::triggered, this,
            [this](){this->helpForEntry(documentPages[curPage]->getView()->helpWordUnderCursor(), true);});

    openDocumentationAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */ tr("CsoundQt Documentation (online)"), this);
    openDocumentationAct->setStatusTip(tr("open CsoundQt Documentation in browser"));
    openDocumentationAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(openDocumentationAct, SIGNAL(triggered()), this, SLOT(openOnlineDocumentation()));

    openQuickRefAct = new QAction(/*QIcon(prefix + "gtk-info.png"), */ tr("Quick Reference Guide"), this);
    openQuickRefAct->setStatusTip(tr("Open Quick Reference Guide in PDF viewer"));
    openQuickRefAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(openQuickRefAct, SIGNAL(triggered()), this, SLOT(openQuickRef()));

    showUtilitiesAct = new QAction(icon("devel.svg"), tr("Utilities"), this);
    showUtilitiesAct->setCheckable(true);
    showUtilitiesAct->setChecked(false);
    showUtilitiesAct->setStatusTip(tr("Show the Csound Utilities dialog"));
    showUtilitiesAct->setIconText(tr("Utilities"));
    showUtilitiesAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(showUtilitiesAct, SIGNAL(triggered(bool)), this, SLOT(showUtilities(bool)));

    commentAct = new QAction(tr("Comment/Uncomment"), this);
    commentAct->setStatusTip(tr("Comment/Uncomment selection"));
    commentAct->setShortcutContext(Qt::ApplicationShortcut);
    //  commentAct->setIconText(tr("Comment"));
    //  connect(commentAct, SIGNAL(triggered()), this, SLOT(controlD()));

    //  uncommentAct = new QAction(tr("Uncomment"), this);
    //  uncommentAct->setStatusTip(tr("Uncomment selection"));
    //  uncommentAct->setShortcutContext(Qt::ApplicationShortcut);
    //   uncommentAct->setIconText(tr("Uncomment"));
    //   connect(uncommentAct, SIGNAL(triggered()), this, SLOT(uncomment()));

    tabsToSpacesAct = new QAction(tr("Convert Tabs to Spaces"), this);
    tabsToSpacesAct->setStatusTip(tr("Replace leading indentation tabs with spaces in the whole document"));
    tabsToSpacesAct->setShortcutContext(Qt::ApplicationShortcut);

    killLineAct = new QAction(tr("Kill Line"), this);
    killLineAct->setStatusTip(tr("Completely delete current line"));
    // A line-editing action: its shortcut is registered on the editor itself
    // (see applyEditorActions), so it only fires while the editor has focus.
    killLineAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    killToEndAct = new QAction(tr("Kill to End of Line"), this);
    killToEndAct->setStatusTip(tr("Delete everything from cursor to the end of the current line"));
    killToEndAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    duplicateLineAct = new QAction(tr("Duplicate Line"), this);
    duplicateLineAct->setStatusTip(tr("Insert a copy of the current line below it"));
    duplicateLineAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    moveLineUpAct = new QAction(tr("Move Line Up"), this);
    moveLineUpAct->setStatusTip(tr("Swap the current line with the one above it"));
    moveLineUpAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    moveLineDownAct = new QAction(tr("Move Line Down"), this);
    moveLineDownAct->setStatusTip(tr("Swap the current line with the one below it"));
    moveLineDownAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    toggleFoldAct = new QAction(tr("Toggle Fold"), this);
    toggleFoldAct->setStatusTip(tr("Fold or unfold the instrument, opcode or if block at the cursor"));
    toggleFoldAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    foldAllAct = new QAction(tr("Fold All"), this);
    foldAllAct->setStatusTip(tr("Fold all instrument, opcode and long if blocks"));
    foldAllAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    unfoldAllAct = new QAction(tr("Unfold All"), this);
    unfoldAllAct->setStatusTip(tr("Unfold all folded blocks"));
    unfoldAllAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    scrollDownAct = new QAction(tr("Scroll down"), this);
    scrollDownAct->setStatusTip(tr("Scroll the editor view down by one line"));
    scrollDownAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    scrollUpAct = new QAction(tr("Scroll up"), this);
    scrollUpAct->setStatusTip(tr("Scroll the editor view up by one line"));
    scrollUpAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    gotoLineAct = new QAction(tr("Goto Line"), this);
    gotoLineAct->setStatusTip(tr("Go to a given line"));
    gotoLineAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(gotoLineAct, SIGNAL(triggered()), this, SLOT(gotoLineDialog()));

    goToAnythingAct = new QAction(tr("Go to Anything"), this);
    goToAnythingAct->setStatusTip(
                tr("Jump to an opcode, instrument or the CsScore tag"));
    goToAnythingAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(goToAnythingAct, &QAction::triggered, this, &CsoundQt::goToAnything);

    goBackAct = new QAction(tr("Go Back"), this);
    goBackAct->setStatusTip(tr("Go back to previous position"));
    goBackAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(goBackAct, &QAction::triggered, this, &CsoundQt::goBack);
    // Sync with the current focus: the widget panel may already hold it.
    onFocusChanged(nullptr, QApplication::focusWidget());

    goToSourceAct = new QAction(tr("Go to Source"), this);
    goToSourceAct->setStatusTip(tr("Go to the definition of the opcode or instrument at the cursor"));
    goToSourceAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(goToSourceAct, &QAction::triggered, [this]() { this->goToSource(); });

    aboutAct = new QAction(tr("About"), this);
    aboutAct->setStatusTip(tr("Show the application's About box"));
    //   aboutAct->setIconText(tr("About"));
    aboutAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(aboutAct, SIGNAL(triggered()), this, SLOT(about()));

    donateAct = new QAction(tr("Donate to CsoundQt"), this);
    donateAct->setStatusTip(tr("Donate to support development of CsoundQt"));
    //   aboutAct->setIconText(tr("About"));
    donateAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(donateAct, SIGNAL(triggered()), this, SLOT(donate()));

    //  aboutQtAct = new QAction(tr("About &Qt"), this);
    //  aboutQtAct->setStatusTip(tr("Show the Qt library's About box"));
    ////   aboutQtAct->setIconText(tr("About Qt"));
    //  aboutQtAct->setShortcutContext(Qt::ApplicationShortcut);
    //  connect(aboutQtAct, SIGNAL(triggered()), qApp, SLOT(aboutQt()));

    resetPreferencesAct = new QAction(tr("Reset Preferences"), this);
    resetPreferencesAct->setStatusTip(tr("Reset CsoundQt's preferences to their original default state"));
    resetPreferencesAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(resetPreferencesAct, SIGNAL(triggered()), this, SLOT(resetPreferences()));

    reportBugAct = new QAction(tr("Report a bug"), this);
    reportBugAct->setStatusTip(tr("Report a bug that is clearly related to the front-end"));
    reportBugAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(reportBugAct, SIGNAL(triggered()), this, SLOT(reportBug()));

    duplicateAct = new QAction(tr("Duplicate Widgets"), this);
    // Only meaningful while working with the widgets of the panel: it is
    // registered on the widget layout in connectActions().
    duplicateAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    duplicateAct->setProperty("shortcutScope", "widgetPanel");
    connect(duplicateAct, SIGNAL(triggered()), this, SLOT(duplicate()));

    toggleLockedWidgetAct = new QAction(tr("Toggle locked"), this);
    toggleLockedWidgetAct->setStatusTip(tr("Lock or unlock the selected widgets"));
    // Widget-panel-only action: registered on the current widget layout in
    // connectActions(), and enabled there only with a selection in edit mode.
    toggleLockedWidgetAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    toggleLockedWidgetAct->setProperty("shortcutScope", "widgetPanel");
    connect(toggleLockedWidgetAct, &QAction::triggered,
            this, &CsoundQt::toggleLockedWidgets);

    // Alignment and z-level shortcuts. The widget panel's context menu keeps
    // its own actions (with icons); these exist so the keys are configurable
    // like the other panel commands, and so they act on the focused panel
    // rather than on a particular page.
    const auto makeWidgetPanelAction = [this](const QString &text,
                                              const char *objectName,
                                              const QString &key,
                                              void (WidgetLayout::*method)()) {
        auto *action = new QAction(text, this);
        action->setObjectName(QString::fromLatin1(objectName));
        action->setProperty("shortcutKey", key);
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        action->setProperty("shortcutScope", "widgetPanel");
        action->setEnabled(false);
        connect(action, &QAction::triggered, this, [this, method]() {
            WidgetLayout *layout = activeWidgetLayout();
            if (layout != nullptr && layout->isEditMode())
                (layout->*method)();
        });
        return action;
    };
    alignLeftAct = makeWidgetPanelAction(tr("Align Left"), "alignWidgetsLeftAct",
                                         u"Align Left"_s, &WidgetLayout::alignLeft);
    alignRightAct = makeWidgetPanelAction(tr("Align Right"), "alignWidgetsRightAct",
                                          u"Align Right"_s, &WidgetLayout::alignRight);
    alignTopAct = makeWidgetPanelAction(tr("Align Top"), "alignWidgetsTopAct",
                                        u"Align Top"_s, &WidgetLayout::alignTop);
    alignBottomAct = makeWidgetPanelAction(tr("Align Bottom"), "alignWidgetsBottomAct",
                                           u"Align Bottom"_s,
                                           &WidgetLayout::alignBottom);
    sendToBackAct = makeWidgetPanelAction(tr("Lower to Bottom"), "lowerToBottomAct",
                                          u"Lower to Bottom"_s,
                                          &WidgetLayout::sendToBack);
    sendBackwardAct = makeWidgetPanelAction(tr("Lower"), "lowerAct",
                                            u"Lower"_s,
                                            &WidgetLayout::sendBackward);
    bringForwardAct = makeWidgetPanelAction(tr("Raise"), "raiseAct",
                                            u"Raise"_s,
                                            &WidgetLayout::bringForward);
    sendToFrontAct = makeWidgetPanelAction(tr("Raise to Top"), "raiseToTopAct",
                                           u"Raise to Top"_s,
                                           &WidgetLayout::sendToFront);

    resetWidgetZoomAct = new QAction(tr("Reset Zoom"), this);
    resetWidgetZoomAct->setObjectName(u"resetWidgetZoomAct"_s);
    resetWidgetZoomAct->setProperty("shortcutKey", u"Reset Zoom"_s);
    resetWidgetZoomAct->setStatusTip(
                tr("Reset the zoom of the editor or focused panel"));
    // Universal action: it resets the editor/console/codepad magnification or
    // the widget panel zoom depending on where the keyboard focus is.
    resetWidgetZoomAct->setShortcutContext(Qt::ApplicationShortcut);
    addAction(resetWidgetZoomAct);
    // Single-chord assignments on a focused widget panel are claimed by the
    // panel's key filter; multi-chord sequences and the editor reach this slot.
    connect(resetWidgetZoomAct, &QAction::triggered, this, [this]() {
        if (helpPanel != nullptr && helpPanel->hasFocus()) {
            helpPanel->resetFontSize();
            return;
        }
        if (m_console != nullptr && m_console->widgetHasFocus()) {
            m_consoleFontZoomDelta = 0.0;
            QFont consoleFont(m_options->consoleFont);
            consoleFont.setPointSizeF(consoleDisplayFontPointSize());
            for (DocumentPage *page : documentPages) {
                if (page != nullptr)
                    page->setConsoleFont(consoleFont);
            }
            for (WidgetWindow *window : std::as_const(m_widgetWindows)) {
                if (window != nullptr && window->page() != nullptr)
                    window->page()->setConsoleFont(consoleFont);
            }
            return;
        }
        if (m_scratchPad != nullptr && m_scratchPad->widget() != nullptr
                && m_scratchPad->isAncestorOf(QApplication::focusWidget())) {
            m_codePadFontZoomDelta = 0.0;
            applyCodePadAppearance();
            return;
        }

        WidgetWindow *widgetWindow = activeWidgetWindow();
        WidgetLayout *activeLayout = activeWidgetLayout();
        QWidget *focus = QApplication::focusWidget();
        bool panelFocused = widgetWindow != nullptr;
        if (!panelFocused && activeLayout != nullptr && focus != nullptr) {
            if (focus == activeLayout || activeLayout->isAncestorOf(focus)) {
                panelFocused = true;
            } else if (widgetPanel != nullptr
                       && (focus == widgetPanel
                           || widgetPanel->isAncestorOf(focus))) {
                panelFocused = true;
            } else {
                QWidget *layoutWindow = activeLayout->window();
                if (layoutWindow != nullptr && layoutWindow != this
                        && (focus == layoutWindow
                            || layoutWindow->isAncestorOf(focus))) {
                    panelFocused = true;
                }
            }
        }
        if (panelFocused && activeLayout != nullptr) {
            activeLayout->setPanelZoom(1.0);
            return;
        }

        m_editorFontZoomDelta = 0.0;
        QFont editorFont(m_options->font);
        editorFont.setPointSizeF(editorDisplayFontPointSize());
        for (DocumentPage *page : documentPages) {
            if (page != nullptr)
                page->setTextFont(editorFont);
        }
    });

    toggleWidgetToolbarAct = new QAction(tr("Toolbar"), this);
    toggleWidgetToolbarAct->setProperty("shortcutKey", u"Widget Toolbar"_s);
    toggleWidgetToolbarAct->setCheckable(true);
    toggleWidgetToolbarAct->setChecked(m_options->showWidgetToolbar);
    toggleWidgetToolbarAct->setStatusTip(
                tr("Show the widget-type toolbar in the widgets panel while editing"));
    toggleWidgetToolbarAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleWidgetToolbarAct, &QAction::toggled,
            this, [this](bool checked) {
        m_options->showWidgetToolbar = checked;
        qApp->setProperty("showWidgetToolbar", checked);
        for (DocumentPage *page : documentPages) {
            if (page != nullptr)
                page->updateWidgetToolbar();
        }
        for (WidgetWindow *window : std::as_const(m_widgetWindows)) {
            if (window != nullptr && window->page() != nullptr)
                window->page()->updateWidgetToolbar();
        }
    });
    addAction(toggleWidgetToolbarAct);

    toggleWidgetNameOverlayAct = new QAction(tr("Name Overlay"), this);
    toggleWidgetNameOverlayAct->setProperty("shortcutKey", u"Toggle Widget Name Overlay"_s);
    toggleWidgetNameOverlayAct->setCheckable(true);
    toggleWidgetNameOverlayAct->setStatusTip(
                tr("Show or hide widget names and channels on top of widgets in edit mode"));
    toggleWidgetNameOverlayAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleWidgetNameOverlayAct, &QAction::toggled,
            this, [this](bool checked) {
        m_options->showWidgetNameOverlay = checked;
        for (DocumentPage *page : documentPages) {
            if (page != nullptr)
                page->setWidgetNameOverlayVisible(checked);
        }
        for (WidgetWindow *window : std::as_const(m_widgetWindows)) {
            if (window != nullptr && window->page() != nullptr)
                window->page()->setWidgetNameOverlayVisible(checked);
        }
    });

    toggleWidgetKeyboardShortcutsOverlayAct =
            new QAction(tr("Toggle Keyboard Shortcuts Overlay"), this);
    toggleWidgetKeyboardShortcutsOverlayAct->setProperty(
                "shortcutKey", u"Toggle Keyboard Shortcuts Overlay"_s);
    toggleWidgetKeyboardShortcutsOverlayAct->setProperty(
                "shortcutName", tr("Toggle Keyboard Shortcuts Overlay"));
    toggleWidgetKeyboardShortcutsOverlayAct->setCheckable(true);
    toggleWidgetKeyboardShortcutsOverlayAct->setStatusTip(
                tr("Show only widget keyboard shortcuts on top of widgets, hiding names and channels"));
    toggleWidgetKeyboardShortcutsOverlayAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleWidgetKeyboardShortcutsOverlayAct, &QAction::toggled,
            this, [this](bool checked) {
        if (WidgetLayout *layout = activeWidgetLayout())
            layout->setWidgetKeyboardShortcutsOverlayVisible(checked);
    });

    widgetPropertiesAct = new QAction(tr("Properties"), this);
    widgetPropertiesAct->setStatusTip(tr("Show properties of the widget panel"));
    widgetPropertiesAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(widgetPropertiesAct, &QAction::triggered, this, [this]() {
        if (WidgetLayout *layout = activeWidgetLayout())
            layout->propertiesDialog();
    });

    presetManagerAct = new QAction(tr("Preset Manager"), this);
    presetManagerAct->setStatusTip(tr("Manage the widget panel presets"));
    presetManagerAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(presetManagerAct, &QAction::triggered, this, [this]() {
        if (WidgetLayout *layout = activeWidgetLayout())
            layout->managePresets();
    });

    newWidgetAct = new QAction(icon("widgets.svg"), tr("Add Widget"), this);
    newWidgetAct->setStatusTip(tr("Show the New Widget palette"));
    // Registered on the current widget layout in connectActions(); N is safe
    // there because the panel does not accept text input.
    newWidgetAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    newWidgetAct->setProperty("shortcutScope", "widgetPanel");
    newWidgetAct->setEnabled(false);
    connect(newWidgetAct, &QAction::triggered, this, [this]() {
        WidgetLayout *layout = activeWidgetLayout();
        if (layout == nullptr || !layout->isEditMode())
            return;
        if (widgetPanel != nullptr && widgetPanel->isAncestorOf(layout)) {
            widgetPanel->show();
            widgetPanel->raise();
        }
        QPoint pos = QCursor::pos();
        QWidget *panelSurface = layout;
        for (QWidget *ancestor = layout->parentWidget(); ancestor != nullptr;
             ancestor = ancestor->parentWidget()) {
            if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
                panelSurface = scrollArea->viewport();
                break;
            }
        }
        const QRect panelRect(panelSurface->mapToGlobal(QPoint(0, 0)),
                              panelSurface->size());
        if (!panelRect.contains(pos))
            pos = panelRect.center();
        layout->showNewWidgetPopup(pos);
    });

    lineNumbersAct = new QAction(tr("Show Line Numbers"),this);
    lineNumbersAct->setProperty("shortcutKey", u"Toggle line numbers"_s);
    // Editor action: scoped to the editor by applyEditorActions().
    lineNumbersAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(lineNumbersAct,SIGNAL(triggered()), this, SLOT(toggleLineArea()));

    showOccurrencesAct = new QAction(tr("Show all occurrences of word"), this);
    showOccurrencesAct->setStatusTip(
                tr("Highlight every occurrence of the word under the cursor in "
                   "the current instrument or opcode. Escape clears it."));
    // Connected to the current page and scoped to the editor in connectActions().
    showOccurrencesAct->setShortcutContext(Qt::WidgetWithChildrenShortcut);

    parameterModeAct = new QAction(tr("Toggle parameter mode"),this);
    connect(parameterModeAct,SIGNAL(triggered()), this, SLOT(toggleParameterMode()));

    autocompleteAct = new QAction(tr("Autocomplete"), this);
    autocompleteAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(autocompleteAct, SIGNAL(triggered()), this, SLOT(autocomplete()));

    insertOpcodeAct = new QAction(tr("Insert Opcode"), this);
    insertOpcodeAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(insertOpcodeAct, SIGNAL(triggered()), this, SLOT(insertOpcode()));

    queryOpcodeSignaturesAct = new QAction(tr("Query Opcode Signatures"), this);
    queryOpcodeSignaturesAct->setStatusTip(
                tr("List opcode overload signatures and filter them"));
    queryOpcodeSignaturesAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(queryOpcodeSignaturesAct, &QAction::triggered,
            this, &CsoundQt::showOpcodeSignatures);

    //	showParametersAct = new QAction(tr("Show available parameters"),this);
    //	connect(showParametersAct,SIGNAL(triggered()), this, SLOT(showParametersInEditor()));

    // Editor zoom. The same Zoom In/Zoom Out shortcuts act on the focused
    // editor or widget panel.
    increaseFontAction = new QAction(tr("Zoom In"), this);
    decreaseFontAction = new QAction(tr("Zoom Out"), this);
    increaseFontAction->setStatusTip(tr("Zoom in the editor or the focused panel"));
    decreaseFontAction->setStatusTip(tr("Zoom out the editor or the focused panel"));
    increaseFontAction->setShortcut(QKeySequence::ZoomIn);
    decreaseFontAction->setShortcut(QKeySequence::ZoomOut);
    increaseFontAction->setShortcutContext(Qt::ApplicationShortcut);
    decreaseFontAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(increaseFontAction, &QAction::triggered, this, &CsoundQt::increaseFontSize );
    connect(decreaseFontAction, &QAction::triggered, this, &CsoundQt::decreaseFontSize);
    addAction(increaseFontAction);
    addAction(decreaseFontAction);

    // Editing option also exposed in the View menu. Kept in sync with the
    // Settings/Editor checkbox through Options::wrapLines.
    wrapLinesAct = new QAction(tr("Wrap lines"), this);
    wrapLinesAct->setCheckable(true);
    wrapLinesAct->setChecked(m_options->wrapLines);
    connect(wrapLinesAct, &QAction::toggled, this, &CsoundQt::setWrapLines);
    addAction(wrapLinesAct);

    // View menu toggles for the application chrome and the editor scrollbar.
    // Both are checkable so they show the current state, and both options are
    // persisted with the rest of the GUI settings.
    toggleToolbarAct = new QAction(tr("Show Toolbar"), this);
    toggleToolbarAct->setProperty("shortcutKey", u"Toggle Toolbar"_s);
    toggleToolbarAct->setCheckable(true);
    toggleToolbarAct->setChecked(m_options->showToolbar);
    toggleToolbarAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleToolbarAct, &QAction::toggled,
            this, &CsoundQt::setToolbarVisible);
    addAction(toggleToolbarAct);

    toggleScrollBarAct = new QAction(tr("Show Scrollbar"), this);
    toggleScrollBarAct->setProperty("shortcutKey", u"Toggle Scrollbar"_s);
    toggleScrollBarAct->setCheckable(true);
    toggleScrollBarAct->setChecked(m_options->showScrollBar);
    toggleScrollBarAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(toggleScrollBarAct, &QAction::toggled,
            this, &CsoundQt::setEditorScrollBarVisible);
    addAction(toggleScrollBarAct);

    // "Find again" / "Find previous" are no longer menu entries, but their
    // actions (and configurable shortcuts) must remain active, so register them
    // on the window.
    addAction(findAgainAct);
    addAction(findPreviousAct);

    setKeyboardShortcutsList();
    setDefaultKeyboardShortcuts();
}

void CsoundQt::setKeyboardShortcutsList()
{
    m_keyActions.append(newAct);
    m_keyActions.append(openAct);
    m_keyActions.append(reloadAct);
    m_keyActions.append(saveAct);
    m_keyActions.append(saveAsAct);
    m_keyActions.append(closeTabAct);
    m_keyActions.append(previousTabAct);
    m_keyActions.append(nextTabAct);
    m_keyActions.append(toggleWidgetOnlyAct);
    m_keyActions.append(toggleWidgetsDockAct);
    m_keyActions.append(presetManagerAct);
    m_keyActions.append(exportPdfAct);
    m_keyActions.append(exitAct);
    m_keyActions.append(undoAct);
    m_keyActions.append(redoAct);
    m_keyActions.append(cutAct);
    m_keyActions.append(copyAct);
    m_keyActions.append(pasteAct);
    m_keyActions.append(duplicateAct);
    m_keyActions.append(toggleLockedWidgetAct);
    m_keyActions.append(alignLeftAct);
    m_keyActions.append(alignRightAct);
    m_keyActions.append(alignTopAct);
    m_keyActions.append(alignBottomAct);
    m_keyActions.append(sendToBackAct);
    m_keyActions.append(sendBackwardAct);
    m_keyActions.append(bringForwardAct);
    m_keyActions.append(sendToFrontAct);
    m_keyActions.append(resetWidgetZoomAct);
    m_keyActions.append(toggleWidgetNameOverlayAct);
    m_keyActions.append(toggleWidgetKeyboardShortcutsOverlayAct);
    m_keyActions.append(newWidgetAct);
    m_keyActions.append(inToGetAct);
    m_keyActions.append(getToInAct);
    m_keyActions.append(highlightWidgetChannelAct);
    m_keyActions.append(highlightWidgetChannelsAct);
    m_keyActions.append(findAct);
    m_keyActions.append(findAgainAct);
    m_keyActions.append(findPreviousAct);
    m_keyActions.append(configureAct);
    m_keyActions.append(editAct);
    m_keyActions.append(runAct);
    m_keyActions.append(runTermAct);
    m_keyActions.append(stopAct);
    m_keyActions.append(pauseAct);
    m_keyActions.append(stopAllAct);
    m_keyActions.append(recAct);
    m_keyActions.append(renderAct);
    m_keyActions.append(commentAct);
    m_keyActions.append(tabsToSpacesAct);
    m_keyActions.append(renderHistoryAct);
    m_keyActions.append(showWidgetsAct);
    m_keyActions.append(showHelpAct);
    m_keyActions.append(showConsoleAct);
    m_keyActions.append(showInspectorAct);
    m_keyActions.append(showScratchPadAct);
    m_keyActions.append(focusEditorAct);
    m_keyActions.append(focusWidgetsAct);
    m_keyActions.append(focusHelpAct);
    m_keyActions.append(focusInspectorAct);
    m_keyActions.append(showGenAct);
    m_keyActions.append(raiseConsoleAct);
    m_keyActions.append(raiseScratchPadAct);
    m_keyActions.append(showUtilitiesAct);
    m_keyActions.append(showVirtualKeyboardAct);
    m_keyActions.append(showTableEditorAct);
    m_keyActions.append(autocompleteAct);
    m_keyActions.append(insertOpcodeAct);
    m_keyActions.append(queryOpcodeSignaturesAct);
    m_keyActions.append(increaseFontAction);
    m_keyActions.append(decreaseFontAction);
#if defined(CSQT_QTHTML)
    m_keyActions.append(raiseHtml5Act);
#endif
    m_keyActions.append(setHelpEntryAct);
    m_keyActions.append(quickReferenceAct);
    m_keyActions.append(browseBackAct);
    m_keyActions.append(browseForwardAct);
    m_keyActions.append(externalBrowserAct);
    m_keyActions.append(openQuickRefAct);
    m_keyActions.append(openDocumentationAct);
    // m_keyActions.append(showOpcodeQuickRefAct);
    m_keyActions.append(infoAct);
    m_keyActions.append(embeddedFilesAct);
    m_keyActions.append(viewFullScreenAct);
    m_keyActions.append(maximizePanelAct);
#ifdef CSQT_DEBUGGER
    m_keyActions.append(showDebugAct);
#endif
    m_keyActions.append(midiLearnAct);
    m_keyActions.append(killLineAct);
    m_keyActions.append(killToEndAct);
    m_keyActions.append(duplicateLineAct);
    m_keyActions.append(moveLineUpAct);
    m_keyActions.append(moveLineDownAct);
    m_keyActions.append(toggleFoldAct);
    m_keyActions.append(foldAllAct);
    m_keyActions.append(unfoldAllAct);
    m_keyActions.append(scrollDownAct);
    m_keyActions.append(scrollUpAct);
    m_keyActions.append(gotoLineAct);
    m_keyActions.append(goToAnythingAct);
    m_keyActions.append(goBackAct);
    m_keyActions.append(goToSourceAct);
    m_keyActions.append(evaluateAct);
    m_keyActions.append(selectInstrOpcodeAct);
    m_keyActions.append(lineNumbersAct);
    m_keyActions.append(showOccurrencesAct);
    m_keyActions.append(toggleToolbarAct);
    m_keyActions.append(toggleScrollBarAct);
    m_keyActions.append(parameterModeAct);
    //	m_keyActions.append(showParametersAct);
}

void CsoundQt::connectActions()
{
    DocumentPage * doc = documentPages[curPage];
    syncWidgetKeyboardShortcutsOverlayAction();

    // These actions dispatch to whichever editor has focus (the current
    // document or the codepad), so their shortcuts work in both.
    disconnect(commentAct, 0, 0, 0);
    disconnect(tabsToSpacesAct, 0, 0, 0);
    disconnect(killLineAct, 0, 0, 0);
    disconnect(killToEndAct, 0, 0, 0);
    disconnect(duplicateLineAct, 0, 0, 0);
    disconnect(moveLineUpAct, 0, 0, 0);
    disconnect(moveLineDownAct, 0, 0, 0);
    disconnect(toggleFoldAct, 0, 0, 0);
    disconnect(foldAllAct, 0, 0, 0);
    disconnect(unfoldAllAct, 0, 0, 0);
    disconnect(scrollDownAct, 0, 0, 0);
    disconnect(scrollUpAct, 0, 0, 0);
    disconnect(showOccurrencesAct, 0, 0, 0);
    connect(commentAct, &QAction::triggered, this, &CsoundQt::comment);
    connect(showOccurrencesAct, &QAction::triggered,
            this, &CsoundQt::showWordOccurrences);
    connect(tabsToSpacesAct, &QAction::triggered, this, &CsoundQt::tabsToSpaces);
    connect(killLineAct, &QAction::triggered, this, &CsoundQt::killLine);
    connect(killToEndAct, &QAction::triggered, this, &CsoundQt::killToEnd);
    connect(duplicateLineAct, &QAction::triggered, this, &CsoundQt::duplicateLine);
    connect(moveLineUpAct, &QAction::triggered, this, &CsoundQt::moveLineUp);
    connect(moveLineDownAct, &QAction::triggered, this, &CsoundQt::moveLineDown);
    connect(toggleFoldAct, &QAction::triggered, this, &CsoundQt::toggleFold);
    connect(foldAllAct, &QAction::triggered, this, &CsoundQt::foldAll);
    connect(unfoldAllAct, &QAction::triggered, this, &CsoundQt::unfoldAll);
    connect(scrollDownAct, &QAction::triggered, this, &CsoundQt::scrollDown);
    connect(scrollUpAct, &QAction::triggered, this, &CsoundQt::scrollUp);

    // Line-editing and other editor actions are editor shortcuts: their
    // shortcuts must only fire while the editor has focus, not from the
    // console, the inspector or a widget in the panel. Register them on the
    // page that is becoming current; this also drops them from the editor of
    // the previous page.
    //
    // Undo/redo and cut/copy/paste are deliberately NOT in this list: they are
    // application-level actions whose slots dispatch to the focused panel
    // (editor or widget layout, see DocumentPage::undo()/cut()/...). Scoping
    // them to the editor would disable Ctrl+Z and clipboard shortcuts while
    // the widget panel has focus.
    const QList<QAction *> editorActions = {
        // Text editing.
        commentAct, tabsToSpacesAct,
        killLineAct, killToEndAct, duplicateLineAct,
        moveLineUpAct, moveLineDownAct,
        toggleFoldAct, foldAllAct, unfoldAllAct,
        scrollDownAct, scrollUpAct,
        autocompleteAct, insertOpcodeAct,
        inToGetAct, getToInAct,
        // Moving around the edited text.
        gotoLineAct, goBackAct, goToSourceAct, goToAnythingAct,
        // Editor modes and highlights.
        parameterModeAct, highlightWidgetChannelAct,
        highlightWidgetChannelsAct,
        showOccurrencesAct,
        // Evaluation is editor-only, not application-global.
        evaluateAct,
        // Document-level editor commands.
        checkSyntaxAct, lineNumbersAct, selectInstrOpcodeAct
    };
    doc->applyEditorActions(editorActions);
    if (auto *codePad = qobject_cast<LiveCodeEditor *>(m_scratchPad->widget()))
        codePad->getDocumentView()->addEditorActions(editorActions);

    // Duplicate Widgets and Toggle locked belong to the widgets panel.
    // Register them on the page's widget layout: it is the parent of the
    // widgets both when the panel is docked and when the widgets live in their
    // own window. Take them back from the layout of the previous page first.
    if (WidgetLayout *layout = doc->getWidgetLayout()) {
        const auto registerWidgetPanelAction = [layout](QAction *action) {
            const QList<QObject *> associated = action->associatedObjects();
            for (QObject *object : associated) {
                if (auto *oldLayout = qobject_cast<WidgetLayout *>(object))
                    oldLayout->removeAction(action);
            }
            layout->addAction(action);
        };
        registerWidgetPanelAction(duplicateAct);
        registerWidgetPanelAction(toggleLockedWidgetAct);
        registerWidgetPanelAction(alignLeftAct);
        registerWidgetPanelAction(alignRightAct);
        registerWidgetPanelAction(alignTopAct);
        registerWidgetPanelAction(alignBottomAct);
        registerWidgetPanelAction(sendToBackAct);
        registerWidgetPanelAction(sendBackwardAct);
        registerWidgetPanelAction(bringForwardAct);
        registerWidgetPanelAction(sendToFrontAct);
        registerWidgetPanelAction(newWidgetAct);
        layout->setContextShortcutSource(layout->alignLeftAct, alignLeftAct);
        layout->setContextShortcutSource(layout->alignRightAct, alignRightAct);
        layout->setContextShortcutSource(layout->alignTopAct, alignTopAct);
        layout->setContextShortcutSource(layout->alignBottomAct, alignBottomAct);
        layout->setContextShortcutSource(layout->sendToBackAct, sendToBackAct);
        layout->setContextShortcutSource(layout->sendBackwardAct, sendBackwardAct);
        layout->setContextShortcutSource(layout->bringForwardAct, bringForwardAct);
        layout->setContextShortcutSource(layout->sendToFrontAct, sendToFrontAct);
        layout->setContextShortcutSource(layout->duplicateAct, duplicateAct);
        layout->setToggleLockedAction(toggleLockedWidgetAct);
        layout->setEditModeAction(editAct);
        layout->setDockWidgetsAction(toggleWidgetsDockAct);
        layout->setWidgetNameOverlayAction(toggleWidgetNameOverlayAct);
        layout->setZoomResetAction(resetWidgetZoomAct);
        layout->updateCreateOverlayVisibility();
    }

    // line and column number connection
    connect(doc->getView(), SIGNAL(newLineAndColumn(int, int)), this, SLOT(setLineAndColumn(int,int)));

    // file drop connection (UniqueConnection: connectActions() runs again on
    // every tab change, and a duplicate would open one menu per connection)
    connect(doc->getView(), &BaseView::fileDropped, this, &CsoundQt::handleDroppedFiles,
            Qt::UniqueConnection);

    // connect(gotoLineAct, SIGNAL(triggered()), doc, SLOT(gotoLineDialog()));
    //  disconnect(doc, SIGNAL(copyAvailable(bool)), 0, 0);
    //  disconnect(doc, SIGNAL(copyAvailable(bool)), 0, 0);
    //TODO put these back
    //   connect(doc, SIGNAL(copyAvailable(bool)),
    //           cutAct, SLOT(setEnabled(bool)));
    //   connect(doc, SIGNAL(copyAvailable(bool)),
    //           copyAct, SLOT(setEnabled(bool)));

    //  disconnect(doc, SIGNAL(textChanged()), 0, 0);
    //  disconnect(doc, SIGNAL(cursorPositionChanged()), 0, 0);

    // Connect inspector actions to document
    // Disconnect only the inspector signals rebound below. A wildcard
    // disconnect also targets QObject::destroyed(), which Qt warns about and
    // which is not part of changing the active document.
    disconnect(m_inspector, SIGNAL(jumpToLine(int)), nullptr, nullptr);
    disconnect(m_inspector, SIGNAL(jumpToLineAndFocus(int)), nullptr, nullptr);
    disconnect(m_inspector, SIGNAL(focusEditorRequested()), nullptr, nullptr);
    disconnect(m_inspector, SIGNAL(Close(bool)), nullptr, nullptr);
    // Click / Space: navigate but keep focus in the inspector tree.
    connect(m_inspector, SIGNAL(jumpToLine(int)),
            doc, SLOT(jumpToLineWithoutFocus(int)));
    // Enter / double-click: navigate and focus the editor.
    connect(m_inspector, SIGNAL(jumpToLineAndFocus(int)),
            doc, SLOT(jumpToLine(int)));
    // Tab: always move focus to the editor.
    connect(m_inspector, SIGNAL(focusEditorRequested()),
            this, SLOT(focusEditor()));
    connect(m_inspector, SIGNAL(Close(bool)), showInspectorAct, SLOT(setChecked(bool)));

    // Disconnect only the signals that are reconnected here. A blanket
    // disconnect(doc, nullptr, nullptr, nullptr) also dropped connections made
    // when the page was created, such as playRequested/stopRequested (widget
    // buttons) or pluginDependenciesChanged.
    disconnect(doc, SIGNAL(stopSignal()), this, SLOT(markStopped()));
    disconnect(doc, SIGNAL(setHelpSignal()), this, SLOT(setHelpEntry()));
    disconnect(doc, &DocumentPage::goToSourceFileRequested,
               this, &CsoundQt::openFileAtLine);
    disconnect(doc, SIGNAL(embeddedFilesChanged()), this, nullptr);
    disconnect(doc, SIGNAL(modified()), this, SLOT(documentWasModified()));
    disconnect(doc, SIGNAL(unmodified()), this, nullptr);
    disconnect(doc, SIGNAL(setCurrentAudioFile(QString)),
               this, SLOT(setCurrentAudioFile(QString)));
    connect(doc, SIGNAL(stopSignal()), this, SLOT(markStopped()));
    connect(doc, SIGNAL(setHelpSignal()), this, SLOT(setHelpEntry()));
    connect(doc, &DocumentPage::goToSourceFileRequested,
            this, &CsoundQt::openFileAtLine);
    // The embedded files of the current document feed the inspector tree.
    connect(doc, &DocumentPage::embeddedFilesChanged, this, [this, doc]() {
        if (documentPages.indexOf(doc) == curPage)
            m_inspector->setEmbeddedFiles(doc->embeddedFileNames());
    });

    connect(doc->getView(), SIGNAL(opcodeSyntaxSignal(QString)),
            this, SLOT(showOpcodeSyntax(QString)));
    connect(doc->getView(), &DocumentView::statusMessageRequested,
            this, &CsoundQt::statusBarMessage, Qt::UniqueConnection);
    // The inspector marks the instrument/opcode containing the editor cursor.
    // DocumentView debounces the cursor first; the sender check in the slot
    // ignores a late signal from a page the user has already left.
    connect(doc->getView(), &DocumentView::currentScopeLineChanged,
            this, &CsoundQt::updateInspectorScope, Qt::UniqueConnection);
    m_inspector->setCurrentScopeLine(doc->getView()->currentScopeLine());
    // Ctrl+hover over an opcode, UDO or instrument in the editor: show the
    // same card as Quick Reference, next to the mouse.
    connect(doc->getView(), &DocumentView::quickReferenceRequested, doc,
            [this, doc](const QString &word, const QPoint &globalAnchor) {
                showQuickReferenceAt(doc, word, globalAnchor);
            });

    connect(doc, SIGNAL(modified()), this, SLOT(documentWasModified()));
    connect(doc, &DocumentPage::unmodified, [this](){this->documentWasModified(false);});

    //  connect(documentPages[curPage], SIGNAL(setWidgetClipboardSignal(QString)),
    //          this, SLOT(setWidgetClipboard(QString)));
    connect(doc, SIGNAL(setCurrentAudioFile(QString)),
            this, SLOT(setCurrentAudioFile(QString)));

    disconnect(showWidgetsAct, 0,0,0);
    connect(showWidgetsAct, &QAction::triggered, this, &CsoundQt::toggleWidgetsPanel);
    if (m_options->widgetsIndependent) {
        auto wl = doc->getWidgetLayout();
        connect(wl, SIGNAL(windowStatus(bool)), showWidgetsAct, SLOT(setChecked(bool)));
        //    connect(widgetPanel, SIGNAL(Close(bool)), showWidgetsAct, SLOT(setChecked(bool)));
    }
    else {
        connect(widgetPanel, SIGNAL( Close(bool)), showWidgetsAct, SLOT(setChecked(bool)));
    }
}

QString CsoundQt::getExamplePath(QString dir)
{
    QStringList candidateRoots;

    // An explicitly configured directory takes precedence. Accept both the
    // Examples directory itself and its parent (e.g. /usr/share/csoundqt).
    if (!m_options->examplePath.isEmpty()) {
        const QString configured =
                QDir::fromNativeSeparators(m_options->examplePath);
        candidateRoots << configured
                       << configured + "/Examples";
    }

#ifdef Q_OS_WIN32
    candidateRoots << qApp->applicationDirPath() + "/Examples";
    const QString programFilesPath =
            QDir::fromNativeSeparators(qgetenv("PROGRAMFILES"));
    // NB: with csound6.0.6 no Floss/mCcurdy/Stria examples are installed
    // there, but keep looking in case they were copied manually.
    candidateRoots << programFilesPath + "/Csound6/bin/Examples"
                   << programFilesPath + "/Csound7/bin/Examples";
#elif defined(Q_OS_MAC)
    candidateRoots << qApp->applicationDirPath() + "/../Resources/Examples"
                   << qApp->applicationDirPath() + "/../share/csoundqt/Examples";
#else
    candidateRoots << qApp->applicationDirPath() + "/Examples"
                   << qApp->applicationDirPath() + "/../share/csoundqt/Examples"
                   << QDir::homePath() + "/.local/share/csoundqt/Examples"
                   << "/usr/share/csoundqt/Examples"
                   << "/usr/local/share/csoundqt/Examples";
#endif

    // Also try the working directory, for builds launched from the source
    // tree (e.g. ./bin/csoundqt from the repository root).
    candidateRoots << QDir::currentPath() + "/Examples"
                   << QDir::currentPath() + "/src/Examples";

    // Shadow builds keep the binary in <repo>/build/<kit>/bin while the
    // examples stay in <repo>/src/Examples. Walk up from the executable
    // instead of hard-coding a particular build layout, so the Examples menu
    // also works in Qt Creator and other shadow builds.
    QDir appDir(qApp->applicationDirPath());
    for (int level = 0; level < 6; ++level) {
        candidateRoots << appDir.absolutePath() + "/Examples"
                       << appDir.absolutePath() + "/src/Examples";
        if (!appDir.cdUp())
            break;
    }

    for (const QString &root : candidateRoots) {
        const QString path = QDir::cleanPath(
                    dir.isEmpty() ? root : root + "/" + dir);
        if (QDir(path).exists()) {
            qDebug() << "ExamplePath: " << path;
            return path;
        }
    }

    qDebug() << "ExamplePath: not found!";
    return QString();
}



void CsoundQt::createMenus()
{
    fileMenu = menuBar()->addMenu(tr("File"));
    fileMenu->addAction(newAct);
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addAction(closeTabAct);
    fileMenu->addAction(reloadAct);
    fileMenu->addAction(switchOrcScoAct);
    fileMenu->addAction(convertToCsdAct);
    fileMenu->addAction(toggleWidgetOnlyAct);
    fileMenu->addAction(embeddedFilesAct);
    fileMenu->addAction(pluginsAct);
    QMenu *exportMenu = fileMenu->addMenu(tr("Export"));
    exportMenu->addAction(saveNoWidgetsAct);
    exportMenu->addAction(qmlAct);
    exportMenu->addAction(exportPdfAct);
    fileMenu->addSeparator();
    recentMenu = fileMenu->addMenu(tr("Recent files"));
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    editMenu = menuBar()->addMenu(tr("Edit"));
    editMenu->addAction(undoAct);
    editMenu->addAction(redoAct);
    editMenu->addSeparator();
    editMenu->addAction(cutAct);
    editMenu->addAction(copyAct);
    editMenu->addAction(pasteAct);
    editMenu->addSeparator();
    editMenu->addAction(autocompleteAct);
    editMenu->addAction(insertOpcodeAct);
    editMenu->addAction(queryOpcodeSignaturesAct);
    editMenu->addAction(evaluateAct);
    editMenu->addAction(selectInstrOpcodeAct);

    editMenu->addSeparator();
    editMenu->addAction(findAct);
    editMenu->addAction(showOccurrencesAct);
    editMenu->addAction(gotoLineAct);
    editMenu->addAction(goToAnythingAct);
    editMenu->addAction(goBackAct);
    editMenu->addAction(goToSourceAct);
    editMenu->addSeparator();
    editMenu->addAction(commentAct);
    //  editMenu->addAction(uncommentAct);
    // editMenu->addAction(killLineAct);
    // editMenu->addAction(killToEndAct);
    editMenu->addAction(parameterModeAct);
    editMenu->addSeparator();
    editMenu->addAction(wrapLinesAct);
    editMenu->addAction(lineNumbersAct);
    editMenu->addSeparator();
    editMenu->addAction(toggleFoldAct);
    editMenu->addAction(foldAllAct);
    editMenu->addAction(unfoldAllAct);
    editMenu->addSeparator();
    auto *transformMenu = editMenu->addMenu(tr("Transform"));
    transformMenu->addAction(inToGetAct);
    transformMenu->addAction(getToInAct);
    transformMenu->addAction(tabsToSpacesAct);
    editMenu->addSeparator();
    editMenu->addAction(configureAct);

    controlMenu = menuBar()->addMenu(tr("Control"));
    controlMenu->addAction(runAct);
    controlMenu->addAction(runTermAct);
    controlMenu->addAction(pauseAct);
    controlMenu->addAction(renderAct);
    controlMenu->addAction(recAct);
    controlMenu->addAction(stopAct);
    controlMenu->addAction(stopAllAct);
    controlMenu->addSeparator();
    controlMenu->addAction(renderHistoryAct);
    controlMenu->addAction(checkSyntaxAct);


    viewMenu = menuBar()->addMenu(tr("View"));
    viewMenu->addAction(showWidgetsAct);
    viewMenu->addAction(showHelpAct);
    viewMenu->addAction(showConsoleAct);
    viewMenu->addAction(showUtilitiesAct);
    viewMenu->addAction(showInspectorAct);
    viewMenu->addAction(showScratchPadAct);
#if defined(CSQT_QTHTML)
    viewMenu->addAction(showHtml5Act);
#endif
    viewMenu->addAction(showUtilitiesAct);
#ifdef CSQT_DEBUGGER
    viewMenu->addAction(showDebugAct);
#endif
    viewMenu->addAction(showVirtualKeyboardAct);
    viewMenu->addAction(showTableEditorAct);
    viewMenu->addSeparator();
    viewMenu->addAction(viewFullScreenAct);
    viewMenu->addAction(maximizePanelAct);
    viewMenu->addSeparator();
    viewMenu->addAction(toggleToolbarAct);
    viewMenu->addAction(toggleScrollBarAct);

    QMenu *widgetsMenu = menuBar()->addMenu(tr("Widgets"));
    widgetsMenu->addAction(toggleWidgetNameOverlayAct);
    widgetsMenu->addAction(toggleWidgetKeyboardShortcutsOverlayAct);
    widgetsMenu->addAction(toggleWidgetToolbarAct);
    widgetsMenu->addSeparator();
    widgetsMenu->addAction(increaseFontAction);
    widgetsMenu->addAction(decreaseFontAction);
    widgetsMenu->addAction(resetWidgetZoomAct);
    widgetsMenu->addSeparator();
    widgetsMenu->addAction(widgetPropertiesAct);
    widgetsMenu->addAction(presetManagerAct);
    resetWidgetsAct =
            widgetsMenu->addAction(tr("Reset Widgets to Original State"));
    resetWidgetsAct->setStatusTip(
                tr("Restore the widget values the document was opened with"));
    connect(resetWidgetsAct, &QAction::triggered, this, [this]() {
        if (DocumentPage *page = getCurrentDocumentPage()) {
            if (WidgetLayout *layout = page->getWidgetLayout())
                layout->resetToOriginalState();
        }
    });
    widgetsMenu->addAction(toggleWidgetsDockAct);
    widgetsMenu->addAction(editAct);
    widgetsMenu->addAction(newWidgetAct);
    widgetsMenu->addAction(midiLearnAct);


    fillExampleMenu();

    helpMenu = menuBar()->addMenu(tr("Help"));
    helpMenu->addAction(setHelpEntryAct);
    helpMenu->addAction(quickReferenceAct);
    helpMenu->addAction(externalBrowserAct);
    helpMenu->addAction(showGenAct);
    helpMenu->addAction(downloadManualAct);
    
    // helpMenu->addSeparator();
    // helpMenu->addAction(browseBackAct);
    // helpMenu->addAction(browseForwardAct);
    helpMenu->addSeparator();
    helpMenu->addAction(openDocumentationAct);
    helpMenu->addAction(showManualOnlineAct);
    helpMenu->addAction(showFlossManualAct);
    // helpMenu->addAction(openQuickRefAct);
    helpMenu->addSeparator();
    helpMenu->addAction(resetPreferencesAct);
    helpMenu->addSeparator();
    helpMenu->addAction(reportBugAct);
    helpMenu->addAction(aboutAct);
    // helpMenu->addAction(donateAct);
    // uhelpMenu->addAction(aboutQtAct);

}


void CsoundQt::fillExampleMenu()
{
    // Always create the menu. Previously it was only added when the examples
    // directory could be found, which made the whole menu silently disappear
    // when a build layout was not recognised.
    QMenu *examplesMenu = menuBar()->addMenu(tr("Examples"));

    const QString examplePath = getExamplePath("");
    if (examplePath.isEmpty()) {
        QAction *notFoundAct =
                examplesMenu->addAction(tr("Examples folder not found"));
        notFoundAct->setEnabled(false);
        examplesMenu->addAction(
                    tr("Set the Examples Folder in the Configuration Window"),
                    this, SLOT(configure()));
        return;
    }

    QDir dir(examplePath);
    if (dir.count() > 0) {
        fillExampleSubmenu(dir.absolutePath(), examplesMenu, 0);
    }

    examplesMenu->addSeparator();
    openExamplesFolderAct = new QAction(tr("Open Examples Folder"), this);
    openExamplesFolderAct->setStatusTip(
                tr("Open the folder containing the bundled examples"));
    openExamplesFolderAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(openExamplesFolderAct, SIGNAL(triggered()), this, SLOT(openExamplesFolder()));
    examplesMenu->addAction(openExamplesFolderAct);
}

void CsoundQt::fillExampleSubmenu(QDir dir, QMenu *m, int depth)
{
    static constexpr int kMaxMenuDepth = 5;
    if (depth > kMaxMenuDepth) {
        return;
    }

    // add extra entry for FLOSS manual
    if (dir.dirName().startsWith("FLOSS")) {
        m->addAction(tr("Read FLOSS Manual Online"),this, SLOT(openFLOSSManual()));
        m->addSeparator();
    }

    QStringList filters;
    filters << "*.csd" << "*.pdf" << "*.html";
    dir.setNameFilters(filters);
    const QStringList files = dir.entryList(QDir::Files, QDir::Name);
    QStringList dirs = dir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot,
                                     QDir::Name);
    dirs.removeAll(u"SourceMaterials"_s);

    // An optional .order file lists the directory's entries one per line, in
    // the order they should appear in the menu. Entries it does not mention
    // are added afterwards, directories first as before.
    QStringList order;
    QFile orderFile(dir.absoluteFilePath(u".order"_s));
    if (orderFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!orderFile.atEnd()) {
            QString entry = QDir::fromNativeSeparators(
                        QString::fromUtf8(orderFile.readLine()).trimmed());
            while (entry.endsWith('/'_L1))
                entry.chop(1);
            if (!entry.isEmpty())
                order.append(entry);
        }
    }

    const auto findEntry = [&](const QString &name) -> QString {
        for (const QString &file : files) {
            if (file.compare(name, Qt::CaseInsensitive) == 0)
                return file;
        }
        for (const QString &subdir : dirs) {
            if (subdir.compare(name, Qt::CaseInsensitive) == 0)
                return subdir;
        }
        return QString();
    };

    QStringList entries;
    const auto appendEntry = [&](const QString &name) {
        if (!name.isEmpty() && !entries.contains(name))
            entries.append(name);
    };
    for (const QString &name : order)
        appendEntry(findEntry(name));
    for (const QString &name : dirs)
        appendEntry(name);
    for (const QString &name : files)
        appendEntry(name);

    for (int i = 0; i < entries.size() && i < 256; i++) {
        const QString name = entries.at(i);
        if (files.contains(name)) {
            QAction *newAction = m->addAction(name,
                                              this, SLOT(openExample()));
            newAction->setData(dir.absoluteFilePath(name));
            continue;
        }
        QDir newDir(dir.absoluteFilePath(name));
        newDir.setNameFilters(filters);
        QStringList newFiles = newDir.entryList(QDir::Files, QDir::Name);
        QStringList newDirs = newDir.entryList(
                    QDir::AllDirs | QDir::NoDotAndDotDot, QDir::Name);
        if (!newFiles.isEmpty() || !newDirs.isEmpty()) {
            QMenu *menu = m->addMenu(name);
            fillExampleSubmenu(newDir.absolutePath(), menu, depth + 1);
        }
    }
}


void CsoundQt::fillFileMenu()
{
    recentMenu->clear();
    for (int i = 0; i < recentFiles.size(); i++) {
        if (recentFiles[i] != "" && QFile::exists(recentFiles[i])) {
            QAction *a = recentMenu->addAction(recentFiles[i], this, SLOT(openFromAction()));
            a->setData(recentFiles[i]);
        }
    }
}

void CsoundQt::addToRecentFiles(const QString &fileName)
{
    if (fileName.isEmpty() || fileName.startsWith(":/"))
        return;
    // Avoid duplicates while keeping the most recently used file first.
    recentFiles.removeAll(fileName);
    recentFiles.prepend(fileName);
    while (recentFiles.size() > CSQT_MAX_RECENT_FILES)
        recentFiles.removeLast();
    fillFileMenu();
}

//#include "flowlayout.h"

void CsoundQt::createToolBars()
{
    //	fileToolBar = addToolBar(tr("File"));
    //	fileToolBar->setObjectName("fileToolBar");
    //	fileToolBar->addAction(newAct);
    //	fileToolBar->addAction(openAct);
    //	fileToolBar->addAction(saveAct);

    //	editToolBar = addToolBar(tr("Edit"));
    //	editToolBar->setObjectName("editToolBar");
    //	editToolBar->addAction(undoAct);
    //	editToolBar->addAction(redoAct);
    //	editToolBar->addAction(cutAct);
    //	editToolBar->addAction(copyAct);
    //	editToolBar->addAction(pasteAct);

    //	QDockWidget *toolWidget = new QDockWidget(tr("Tools"), this);
    //	QWidget *w = new QWidget(toolWidget);
    //	FlowLayout * flowlayout = new FlowLayout(w);
    //	toolWidget->setWidget(w);
    //	w->setLayout(flowlayout);
    //	QVector<QAction *> actions;
    //	actions << runAct << pauseAct << stopAct << recAct << runTermAct << renderAct;
    //	foreach (QAction * act, actions) {
    //		QToolButton *b = new QToolButton(w);
    //		b->setDefaultAction(act);
    //		flowlayout->addWidget(b);
    //	}
    //	addDockWidget(Qt::AllDockWidgetAreas, toolWidget);
    //	toolWidget->show();
    const int iconSize = this->m_options->toolbarIconSize;
    controlToolBar = addToolBar(tr("Control"));
    controlToolBar->setObjectName("controlToolBar");
    controlToolBar->addAction(runAct);
    controlToolBar->addAction(pauseAct);
    controlToolBar->addAction(stopAct);
    controlToolBar->addAction(recAct);
    controlToolBar->addSeparator();
    controlToolBar->addAction(renderAct);
    controlToolBar->addAction(configureAct);
    controlToolBar->setIconSize(QSize(iconSize, iconSize));
    controlToolBar->setFloatable(false);

    configureToolBar = addToolBar(tr("Panels"));
    configureToolBar->setObjectName("panelToolBar");
#if defined(CSQT_QTHTML)
    configureToolBar->addAction(showHtml5Act);
#endif
    configureToolBar->addAction(showWidgetsAct);
    configureToolBar->addAction(showHelpAct);
    configureToolBar->addAction(showConsoleAct);
    configureToolBar->addAction(showInspectorAct);
    // configureToolBar->addAction(showLiveEventsAct);
    configureToolBar->addAction(showVirtualKeyboardAct);
    //configureToolBar->addAction(showTableEditorAct);

    // configureToolBar->addAction(showScratchPadAct);
    configureToolBar->addAction(showUtilitiesAct);
    configureToolBar->setFloatable(false);

    Qt::ToolButtonStyle toolButtonStyle = (m_options->iconText?
                                           Qt::ToolButtonTextUnderIcon: Qt::ToolButtonIconOnly);
    //	fileToolBar->setToolButtonStyle(toolButtonStyle);
    //	editToolBar->setToolButtonStyle(toolButtonStyle);
    controlToolBar->setToolButtonStyle(toolButtonStyle);
    configureToolBar->setToolButtonStyle(toolButtonStyle);
    configureToolBar->setIconSize(QSize(iconSize, iconSize));

    // test Mac
// seems not necessary any more...
//     if (m_options->theme=="breeze-dark") { // TODO: check this on MacOS!
//         QColor textColor = QGuiApplication::palette().color(QPalette::Text);
//         qDebug() << "Textcolor: " << textColor;
//         QString styleString = QString("color: %1").arg(textColor.name());
//         controlToolBar->setStyleSheet(styleString);
//         configureToolBar->setStyleSheet(styleString);
//     }
// #endif
}

void CsoundQt::setToolbarIconSize(int size) {
    controlToolBar->setIconSize(QSize(size, size));
    // if using local styleSheet (maybe bad idea!) - take care also of setting the background colour!
    // controlToolBar->setContentsMargins(3, 0, 3, 0); // instead of padding in stylesheet, but seems not needed
    //controlToolBar->setStyleSheet("QToolBar { padding: 0 3px }"); // this does not allow to change light/dark background
    configureToolBar->setIconSize(QSize(size, size));
    for (WidgetWindow *window : m_widgetWindows)
        window->setToolbarIconSize(size);
}

QMenu *CsoundQt::createPopupMenu()
{
    // Context menu shown when right-clicking a tool bar (or a dock area). Add a
    // checkable "Lock Toolbars" action that mirrors Settings > Editor.
    QMenu *menu = QMainWindow::createPopupMenu();
    if (!menu)
        return nullptr;

    menu->addSeparator();
    QAction *lockAction = menu->addAction(tr("Lock Toolbars"));
    lockAction->setCheckable(true);
    lockAction->setChecked(m_options->lockToolbar);
    connect(lockAction, &QAction::toggled, this, [this](bool locked) {
        m_options->lockToolbar = locked;
        if (controlToolBar)
            controlToolBar->setMovable(!locked);
        if (configureToolBar)
            configureToolBar->setMovable(!locked);
        QSettings settings("csoundqt", "csoundqt");
        settings.beginGroup("GUI");
        settings.setValue("lockToolbar", locked);
    });
    return menu;
}

void CsoundQt::createStatusBar()
{
    auto statusbar = statusBar();
    statusbar->showMessage(tr("Ready"));

    m_renderStatusWidget = new QWidget(statusbar);
    auto *renderLayout = new QHBoxLayout(m_renderStatusWidget);
    renderLayout->setContentsMargins(0, 0, 0, 0);
    renderLayout->setSpacing(6);
    m_renderProgressBar = new QProgressBar(m_renderStatusWidget);
    m_renderProgressBar->setMaximumWidth(180);
    // A QProgressBar's default height hint is taller than the status bar and
    // would make the whole bar grow. Keep it compact; the percentage is shown
    // in its own label instead.
    m_renderProgressBar->setTextVisible(false);
    m_renderProgressBar->setMaximumHeight(statusbar->fontMetrics().height());
    m_renderProgressBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_renderPercentLabel = new QLabel(m_renderStatusWidget);
    m_renderPercentLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_renderPercentLabel->setMinimumWidth(38);
    // Elapsed render time and the size the output file has reached.
    m_renderInfoLabel = new QLabel(m_renderStatusWidget);
    m_renderInfoLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_renderInfoLabel->setMinimumWidth(130);
    // The filename looks like text while the render runs and becomes a
    // button that reveals the file once the render is done.
    m_renderFileButton = new QPushButton(m_renderStatusWidget);
    m_renderFileButton->setFlat(true);
    m_renderFileButton->setFocusPolicy(Qt::NoFocus);
    m_renderFileButton->setCursor(Qt::ArrowCursor);
    m_renderFileButton->setMaximumHeight(statusbar->fontMetrics().height() + 4);
    // A flat push button normally paints with ButtonText; on the status bar it
    // stands on the window background, so follow the label colour instead.
    {
        QPalette filePalette = statusbar->palette();
        filePalette.setColor(QPalette::ButtonText,
                             filePalette.color(QPalette::WindowText));
        m_renderFileButton->setPalette(filePalette);
    }
    connect(m_renderFileButton, &QPushButton::clicked, this, [this]() {
        if (m_renderFileCanOpen)
            locateSoundFile(this, m_renderFilePath);
    });
    m_renderHistoryButton = new QPushButton(tr("Render History"),
                                           m_renderStatusWidget);
    m_renderHistoryButton->setFocusPolicy(Qt::NoFocus);
    m_renderHistoryButton->setMaximumHeight(statusbar->fontMetrics().height() + 4);
    connect(m_renderHistoryButton, &QPushButton::clicked,
            this, &CsoundQt::showRenderHistory);
    m_renderStopButton = new QPushButton(tr("Stop"), m_renderStatusWidget);
    m_renderStopButton->setFocusPolicy(Qt::NoFocus);
    m_renderStopButton->setMaximumHeight(statusbar->fontMetrics().height() + 4);
    m_renderStopButton->setToolTip(tr("Stop rendering and keep the file written so far"));
    connect(m_renderStopButton, &QPushButton::clicked, this, [this]() {
        if (DocumentPage *page = getCurrentDocumentPage())
            stopRender(page);
    });
    renderLayout->addWidget(m_renderProgressBar, 0, Qt::AlignVCenter);
    renderLayout->addWidget(m_renderPercentLabel, 0, Qt::AlignVCenter);
    renderLayout->addWidget(m_renderInfoLabel, 0, Qt::AlignVCenter);
    renderLayout->addWidget(m_renderFileButton, 0, Qt::AlignRight | Qt::AlignVCenter);
    renderLayout->addWidget(m_renderHistoryButton, 0, Qt::AlignVCenter);
    renderLayout->addWidget(m_renderStopButton, 0, Qt::AlignVCenter);
    // Permanent widgets are not hidden by transient status messages (for
    // example the opcode help text shown when moving the cursor), so the
    // render progress remains visible while the user keeps editing.
    statusbar->addPermanentWidget(m_renderStatusWidget, 0);
    m_renderStatusWidget->hide();

    m_renderProgressTimer = new QTimer(this);
    // Offline renders can run many times faster than realtime; poll often so
    // the shown elapsed time and file size follow closely.
    m_renderProgressTimer->setInterval(50);
    connect(m_renderProgressTimer, &QTimer::timeout,
            this, &CsoundQt::updateRenderProgress);

    // The opcode signature needs a subdued colour for optional arguments and
    // the description, but QStatusBar paints its temporary message as plain
    // text. Use a rich-text label on the left instead. Transient messages
    // (menu help, syntax check results, ...) still use showMessage(), which
    // hides this label while they are visible.
    m_statusMessageLabel = new QLabel(statusbar);
    m_statusMessageLabel->setTextFormat(Qt::RichText);
    m_statusMessageLabel->setTextInteractionFlags(Qt::NoTextInteraction);
    m_statusMessageLabel->setWordWrap(false);
    m_statusMessageLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_statusMessageLabel->setSizePolicy(QSizePolicy::Ignored,
                                        QSizePolicy::Preferred);
    m_statusMessageLabel->setContentsMargins(0, 0, 0, 0);
    statusbar->addWidget(m_statusMessageLabel, 1);

    readonlyLabel = new QLabel(tr("Readonly"), statusbar);
    readonlyLabel->setToolTip(tr("This document is read-only"));
    {
        QFont font = readonlyLabel->font();
        font.setBold(true);
        readonlyLabel->setFont(font);
    }
    readonlyLabel->hide();
    statusbar->addPermanentWidget(readonlyLabel);

    lineAndColumnLabel = new QLabel();
    setLineAndColumn(0,0);
    statusbar->addPermanentWidget(lineAndColumnLabel);

    performanceInfoLabel = new QLabel(statusbar);
    performanceInfoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    performanceInfoLabel->hide();
    statusbar->addPermanentWidget(performanceInfoLabel);

    m_recordingStatusWidget = new QWidget(statusbar);
    auto *recordingLayout = new QHBoxLayout(m_recordingStatusWidget);
    recordingLayout->setContentsMargins(0, 0, 0, 0);
    recordingLayout->setSpacing(4);
    auto *recordingDot = new QLabel(m_recordingStatusWidget);
    recordingDot->setPixmap(recordingDotPixmap(statusbar->fontMetrics().height() - 4));
    recordingDot->setAlignment(Qt::AlignCenter);
    m_recordingTimeLabel = new QLabel(u"00:00"_s, m_recordingStatusWidget);
    m_recordingTimeLabel->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_recordingTimeLabel->setAlignment(Qt::AlignVCenter);
    recordingLayout->addWidget(recordingDot, 0, Qt::AlignVCenter);
    recordingLayout->addWidget(m_recordingTimeLabel, 0, Qt::AlignVCenter);
    statusbar->addPermanentWidget(m_recordingStatusWidget);
    m_recordingStatusWidget->hide();

    m_recordingClockTimer = new QTimer(this);
    m_recordingClockTimer->setInterval(250);
    connect(m_recordingClockTimer, &QTimer::timeout,
            this, &CsoundQt::updateRecordingClock);
}

void CsoundQt::readSettings()
{
    QSettings settings("csoundqt", "csoundqt");
    // Only settings written by version 7 or newer are accepted. Older files
    // are not migrated; they are discarded and the user is told once. Version 7
    // introduced the Ctrl+T panel-toggle chords and made the Widgets/Help/
    // Console toggles configurable.
    const bool hasStoredConfig = !settings.allKeys().isEmpty();
    const int storedVersion = settings.value("settingsVersion", 0).toInt();
    if (hasStoredConfig && storedVersion < 7) {
        QDEBUG << "Discarding settings from incompatible version" << storedVersion;
        settings.clear();
        settings.setValue("settingsVersion", 7);
        settings.sync();
        // The main window is not shown yet; tell the user once it is.
        QTimer::singleShot(0, this, [this]() {
            QMessageBox::information(this, tr("Settings reset"),
                tr("The settings from an older version of CsoundQt are not "
                   "compatible with this version and have been reset to their "
                   "default values."));
        });
    }

    settings.beginGroup("GUI");
    m_options->theme = settings.value("theme", "breeze").toString();
    m_options->themeMode = settings.value("themeMode", "auto").toString();
    // "light-classic" was removed; keep existing configurations usable.
    if (m_options->themeMode == "light-classic")
        m_options->themeMode = "light";
    else if (m_options->themeMode != "auto"
             && m_options->themeMode != "light"
             && m_options->themeMode != "dark")
        m_options->themeMode = "auto";
    m_options->widgetStyle = settings.value("widgetStyle",
                                           defaultWidgetStyleName()).toString();
    m_options->flatScrollBars = settings.value("flatScrollBars", true).toBool();
    m_options->tabFontSizeOffset =
            qBound(-20, settings.value("tabFontSizeOffset", -1).toInt(), 0);
    m_options->tooltipWakeUpDelay = qBound(
                0, settings.value("tooltipWakeUpDelay", 500).toInt(), 5000);
    QPoint pos = settings.value("pos", QPoint(200, 200)).toPoint();
    if(!pos.isNull())
        move(pos);
    else
        QDEBUG << "Settings: invalid pos value";

    const QSize defaultWindowSize(1280, 800);
    QSize size = settings.value("size", defaultWindowSize).toSize();
    // 960x640 was the first-run default in early development builds only; bump
    // it so the larger default takes effect for anyone who already ran one.
    // Deliberately-resized windows keep their size.
    if (size == QSize(960, 640))
        size = defaultWindowSize;
    if(size.isValid()) {
        resize(size); // does not work here for MacOS Mojave
        // Re-applied in showEvent() so the size is guaranteed once the window
        // is mapped (a pre-show resize is not always honoured).
        m_pendingWindowSize = size;
    }
    else
        QDEBUG << "Settings: invalid size";

    if (settings.contains("dockstate")) {
        auto dockstate = settings.value("dockstate").toByteArray();
        if(!dockstate.isEmpty()) {
            restoreState(settings.value("dockstate").toByteArray());
            m_hasSavedDockState = true;
        }
    }
    // No saved layout: arrange the docks once the window is shown.
    if (!m_hasSavedDockState)
        m_applyDefaultDockLayout = true;
    lastUsedDir = settings.value("lastuseddir", "").toString();
    lastFileDir = settings.value("lastfiledir", "").toString();
    //  showLiveEventsAct->setChecked(settings.value("liveEventsActive", true).toBool());
    m_options->language = m_configlists.languageCodes.indexOf(settings.value("language", QLocale::system().name()).toString());
    if (m_options->language < 0)
        m_options->language = 0;
    recentFiles.clear();
    recentFiles = settings.value("recentFiles").toStringList();
    // Drop duplicates left behind by older versions, keeping the first
    // (most recent) occurrence so the ordering is preserved.
    QStringList uniqueRecentFiles;
    for (const QString &recentFile : recentFiles) {
        if (!uniqueRecentFiles.contains(recentFile)) {
            uniqueRecentFiles.append(recentFile);
        }
    }
    recentFiles = uniqueRecentFiles;
    setDefaultKeyboardShortcuts();
    // Remember the defaults before the stored assignments replace them: the
    // Shortcuts page marks deviations from them and can restore a row.
    m_defaultShortcuts.clear();
    for (QAction *action : m_keyActions) {
        m_defaultShortcuts.insert(action, action->shortcut());
    }
    QHash<QString, QVariant> actionList = settings.value("shortcuts").toHash();

    if (actionList.count() != 0) {
        QHashIterator<QString, QVariant> i(actionList);
        while (i.hasNext()) {
            i.next();
            QString shortcut = i.value().toString();
            foreach (QAction *act, m_keyActions) {
                if (actionShortcutKey(act) == i.key()) {
                    act->setShortcut(shortcut);
                    break;
                }
            }
        }
    }
    // The Widget-Only toggle used to be called "Toggle Kiosk Mode". Carry a
    // custom binding stored under the old key over to the renamed action.
    if (toggleWidgetOnlyAct != nullptr
            && actionList.contains(u"Toggle Kiosk Mode"_s)
            && !actionList.contains(u"Toggle Widget-Only mode"_s)) {
        toggleWidgetOnlyAct->setShortcut(
                    actionList.value(u"Toggle Kiosk Mode"_s).toString());
    }
    // The editor zoom actions used to be named "Increase font"/"Decrease font".
    if (increaseFontAction != nullptr
            && actionList.contains(u"Increase font"_s)
            && !actionList.contains(u"Zoom In"_s)) {
        increaseFontAction->setShortcut(
                    actionList.value(u"Increase font"_s).toString());
    }
    if (decreaseFontAction != nullptr
            && actionList.contains(u"Decrease font"_s)
            && !actionList.contains(u"Zoom Out"_s)) {
        decreaseFontAction->setShortcut(
                    actionList.value(u"Decrease font"_s).toString());
    }
    // The widget-panel magnification reset is now the universal Reset Zoom.
    if (resetWidgetZoomAct != nullptr
            && actionList.contains(u"Reset Widget Magnification"_s)
            && !actionList.contains(u"Reset Zoom"_s)) {
        resetWidgetZoomAct->setShortcut(
                    actionList.value(u"Reset Widget Magnification"_s).toString());
    }
    // Ctrl+Shift+arrows now jump and extend the widget selection. Move the
    // alignment actions which used those defaults to Ctrl+Alt+arrows.
    if (alignLeftAct
            && alignLeftAct->shortcut() == QKeySequence("Ctrl+Shift+Left"))
        alignLeftAct->setShortcut(QKeySequence("Ctrl+Alt+Left"));
    if (alignRightAct
            && alignRightAct->shortcut() == QKeySequence("Ctrl+Shift+Right"))
        alignRightAct->setShortcut(QKeySequence("Ctrl+Alt+Right"));
    if (alignTopAct
            && alignTopAct->shortcut() == QKeySequence("Ctrl+Shift+Up"))
        alignTopAct->setShortcut(QKeySequence("Ctrl+Alt+Up"));
    if (alignBottomAct
            && alignBottomAct->shortcut() == QKeySequence("Ctrl+Shift+Down"))
        alignBottomAct->setShortcut(QKeySequence("Ctrl+Alt+Down"));
    // Record used to default to Ctrl+Space.
    if (recAct != nullptr
            && recAct->shortcut() == QKeySequence("Ctrl+Space")) {
        recAct->setShortcut(QKeySequence("Ctrl+Shift+R"));
    }
    // Check Syntax is intentionally not bound: it can crash Csound. Clear any
    // shortcut stored by an older settings file.
    if (checkSyntaxAct != nullptr)
        checkSyntaxAct->setShortcut(QKeySequence());
    // "Show all occurrences of word" is new. Older settings still bind Pause
    // to Ctrl+Shift+M (its former default, which also clashed with MIDI Learn);
    // move Pause to its new default. MIDI Learn keeps Ctrl+Shift+M. If the
    // previous development default put MIDI Learn on Ctrl+Shift+L, restore it.
    if (!actionList.contains(showOccurrencesAct->text().remove("&"))) {
        if (pauseAct && pauseAct->shortcut() == QKeySequence("Ctrl+Shift+M"))
            pauseAct->setShortcut(QKeySequence("Ctrl+Shift+Space"));
        if (midiLearnAct && midiLearnAct->shortcut() == QKeySequence("Ctrl+Shift+L"))
            midiLearnAct->setShortcut(QKeySequence("Ctrl+Shift+M"));
    }
    // Older versions stored Ctrl+G for Find again. Move that inherited default
    // to F3; an explicitly different user binding is left untouched.
    if (findAgainAct && findAgainAct->shortcut() == QKeySequence("Ctrl+G"))
        findAgainAct->setShortcut(QKeySequence("F3"));
    // Evaluate Selection/Line moved from the old global default to Ctrl+Enter
    // and is now editor-scoped.
    if (evaluateAct && evaluateAct->shortcut() == QKeySequence("Shift+Ctrl+E"))
        evaluateAct->setShortcut(QKeySequence("Ctrl+Return"));
    // F1 used to open the documentation, but Quick Reference took it over.
    // Settings that still map the documentation to that old default follow it
    // to Ctrl+F1. A stored Quick Reference binding means the user has seen the
    // new defaults, and then F1 on the documentation is deliberate.
    if (quickReferenceAct != nullptr
            && !actionList.contains(quickReferenceAct->text().remove("&"))
            && openDocumentationAct->shortcut() == QKeySequence("F1")) {
        openDocumentationAct->setShortcut(QKeySequence("Ctrl+F1"));
    }

    settings.endGroup();
    settings.beginGroup("Options");
    settings.beginGroup("Editor");
    // The editor and console fonts are bundled with CsoundQt (see
    // bundledfonts.cpp), so they are available on every platform; default to
    // them unconditionally.
    m_options->font = settings.value("font", "JetBrains Mono").toString();
    m_options->fontPointSize = qBound(MIN_EDITOR_FONT_POINT_SIZE,
                                      settings.value("fontsize", 10).toDouble(),
                                      MAX_EDITOR_FONT_POINT_SIZE);
    m_options->codePadFontPointSize = qBound(
                MIN_EDITOR_FONT_POINT_SIZE,
                settings.value("codepadfontsize", 10).toDouble(),
                MAX_EDITOR_FONT_POINT_SIZE);
    m_options->inspectorFontPointSize = qBound(
                0, settings.value("inspectorfontsize", 0).toInt(), 48);
    m_options->consoleFont = settings.value("consolefont", "JetBrains Mono").toString();
    m_options->consoleFontPointSize = settings.value("consolefontsize", 8).toDouble();
    m_options->showLineNumberArea = settings.value("showLineNumberArea", true).toBool();
    m_options->autoCloseBlocks = settings.value("autoCloseBlocks", true).toBool();
    m_options->codeFoldingEnabled = settings.value("codeFoldingEnabled", true).toBool();
    m_options->lineNumberContrast = settings.value("lineNumberContrast", 50).toInt();

    //m_options->consoleFont = settings.value("consolefont", "Courier").toString();  // platform specific
    //m_options->consoleFontPointSize = settings.value("consolefontsize", 10).toDouble();

    m_options->consoleFontColor = settings.value("consoleFontColor",
                                                 QVariant(QColor("#1e1e1e"))).value<QColor>();
    m_options->consoleBgColor = settings.value("consoleBgColor",
                                               QVariant(QColor("#eeeeee"))).value<QColor>();
    // m_options->editorBgColor = settings.value("editorBgColor",
    //                                           QVariant(QColor(Qt::white))).value<QColor>();

    m_options->widgetFrameColorUnselected =
            settings.value("widgetFrameColorUnselected",
                           QVariant(FrameWidget::frameColorUnselected())).value<QColor>();
    m_options->widgetFrameColorSelected =
            settings.value("widgetFrameColorSelected",
                           QVariant(FrameWidget::frameColorSelected())).value<QColor>();
    // An invalid colour means the focus brackets follow the panel foreground.
    m_options->widgetFocusEnabled = settings.value("widgetFocusEnabled", true).toBool();
    m_options->widgetFocusSize = settings.value("widgetFocusSize", 8).toInt();
    m_options->widgetFocusLineWidth = settings.value("widgetFocusLineWidth", 1).toInt();
    m_options->widgetFocusOffset = settings.value("widgetFocusOffset", 0).toInt();
    m_options->widgetFocusColor =
            settings.value("widgetFocusColor", QVariant(QColor())).value<QColor>();
    if (!m_options->widgetFocusColor.isValid()) {
        // Older settings and the removed "use foreground colour" option stored
        // an invalid colour. Start from the default orange hue instead.
        m_options->widgetFocusColor = QColor(u"#f57c00"_s);
    }
    m_options->widgetFocusOpacity =
            settings.value("widgetFocusOpacity", 1.0).toDouble();

    m_options->tabUseSpaces = settings.value("tabUseSpaces", true).toBool();
    m_options->tabSpaces = settings.value("tabSpaces", 2).toInt();
    m_options->editorPadding = settings.value("editorPadding", 8).toInt();
    // "auto" keeps the editor theme following the application theme. The
    // resolved theme is computed in CsoundQt::setColors().
    m_options->editorTheme = settings.value("editorTheme", "auto").toString();
    // "classic" was used briefly before editor themes became name-based.
    if (m_options->editorTheme == "classic")
        m_options->editorTheme = "light classic";
    if (m_options->editorTheme != "auto"
            && !EditorThemes::exists(m_options->editorTheme)) {
        qDebug() << "CsoundQt: editor theme" << m_options->editorTheme
                 << "does not exist; falling back to auto";
        m_options->editorTheme = "auto";
    }
    // setColors() is only called from the settings dialog, so the resolved
    // theme must be ready before the first document is created at startup.
    if (m_options->themeMode == "auto") {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        isDarkPalette = qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#endif
    } else {
        isDarkPalette = m_options->themeMode == "dark";
    }
    if (m_options->themeMode == "dark")
        m_options->theme = "breeze-dark";
    else if (m_options->themeMode == "light")
        m_options->theme = "breeze";
    else
        m_options->theme = isDarkPalette ? "breeze-dark" : "breeze";
    qApp->setProperty("iconTheme", m_options->theme);
    resolveHighlightingTheme();

    m_options->saveChanges = settings.value("savechanges", false).toBool();
    m_options->rememberFile = settings.value("rememberfile", true).toBool();
    m_options->midiCcToCurrentPageOnly = settings.value("midiCcToActivePageOnly", false).toBool();
    m_options->widgetsIndependent = settings.value("widgetsIndependent", false).toBool();
    // Migrate the old boolean: false meant "cursor only" because cursor
    // highlighting was already always on when the hover option was unchecked.
    const QVariant oldHover = settings.value("highlightWidgetsOnChannelHover");
    const int defaultMode = oldHover.isValid()
            ? (oldHover.toBool() ? int(ChannelHighlightMode::Full)
                                 : int(ChannelHighlightMode::CursorOnly))
            : int(ChannelHighlightMode::CursorOnly);
    const int mode = settings.value("channelHighlightMode", defaultMode).toInt();
    m_options->channelHighlightMode = static_cast<ChannelHighlightMode>(
                qBound(0, mode, int(ChannelHighlightMode::MouseOnly)));
    const QVariant oldReferences = settings.value("highlightChannelReferences");
    const int defaultReferenceMode = oldReferences.isValid()
            ? (oldReferences.toBool()
               ? int(ChannelReferenceHighlightMode::Always)
               : int(ChannelReferenceHighlightMode::Never))
            : int(ChannelReferenceHighlightMode::NotPerforming);
    const int referenceMode = settings.value("channelReferenceHighlightMode",
                                             defaultReferenceMode).toInt();
    m_options->channelReferenceHighlightMode =
            static_cast<ChannelReferenceHighlightMode>(
                qBound(0, referenceMode, int(ChannelReferenceHighlightMode::NotPerforming)));
    m_options->iconText = settings.value("iconText", false).toBool();
    m_options->showToolbar = settings.value("showToolbar", true).toBool();
    m_options->lockToolbar = settings.value("lockToolbar", false).toBool();
    m_options->toolbarIconSize = settings.value("toolbarIconSize", 16).toInt();
    m_options->wrapLines = settings.value("wrapLines", true).toBool();
    m_options->showScrollBar = settings.value("showScrollBar", true).toBool();
    m_options->autoComplete = settings.value("autoComplete", true).toBool();
    m_options->quickHelpOnHover = settings.value("quickHelpOnHover", true).toBool();
    m_options->showVariableOccurrences =
            settings.value("showVariableOccurrences", true).toBool();
    m_options->quickHelpHoverDelay = settings.value("quickHelpHoverDelay", 500).toInt();
    m_options->autoCompleteDelay = settings.value("autoCompleteDelay", 250).toInt();
    m_options->autocompleteMenuWidth = settings.value("autocompleteMenuWidth", 42).toInt();
    m_options->autocompleteMenuMaxLines = settings.value("autocompleteMenuMaxLines", 20).toInt();
    m_options->antialiasScopes = settings.value("antialiasScopes", true).toBool();
    m_options->invertVerticalScroll =
            settings.value("invertVerticalScroll", true).toBool();
    m_options->showWidgetsOnRun = settings.value("showWidgetsOnRun", true).toBool();
    m_options->showWidgetToolbar = settings.value("showWidgetToolbar", true).toBool();
    // Migrate the old Show Tooltips checkbox: unchecked -> Disabled, checked
    // -> Full. Otherwise use the three-way mode, defaulting to Description.
    if (settings.contains(u"widgetTooltips"_s)) {
        m_options->widgetTooltips = static_cast<WidgetTooltipMode>(
                    qBound(0, settings.value(u"widgetTooltips"_s, 1).toInt(), 2));
    } else if (settings.contains(u"showTooltips"_s)) {
        m_options->widgetTooltips = settings.value(u"showTooltips"_s, true).toBool()
                ? WidgetTooltipMode::Full : WidgetTooltipMode::Disabled;
    } else {
        m_options->widgetTooltips = WidgetTooltipMode::Description;
    }
    m_options->showWidgetNameOverlay =
            settings.value("showWidgetNameOverlay", false).toBool();
    m_options->nameOverlayOpacity =
            settings.value("nameOverlayOpacity", 0.85).toDouble();
    m_options->nameOverlayCrisp =
            settings.value("nameOverlayCrisp", false).toBool();
    m_options->namePeekModifiers = Qt::KeyboardModifiers(
            settings.value("namePeekModifiers",
                           (Qt::ControlModifier | Qt::AltModifier).toInt()).toInt());
    m_options->defaultWidgetFont =
            settings.value("defaultWidgetFont", "Liberation Sans").toString();
    m_options->flatStyleNewWidgets = settings.value("flatStyleNewWidgets", true).toBool();
    m_options->widgetScale = settings.value("widgetScale", 1.0).toDouble();
    if (m_options->widgetScale <= 0.0)
        m_options->widgetScale = 1.0;
    m_options->editModeWhilePlaying = settings.value("editModeWhilePlaying", false).toBool();
    m_options->zoomWhilePlaying = settings.value("zoomWhilePlaying", false).toBool();
    m_options->openProperties = settings.value("openProperties", true).toBool();
    m_options->graphUpdateRate = settings.value("graphUpdateRate", 30).toInt();
    lastFiles = settings.value("lastfiles", QStringList()).toStringList();
    lastTabIndex = settings.value("lasttabindex", "").toInt();
    m_options->debugPort = settings.value("debugPort",34711).toInt();
    m_options->tabShowCloseButton = settings.value("tabShowCloseButton", false).toBool();

    settings.endGroup();
    settings.beginGroup("Run");
    m_options->keyRepeat = settings.value("keyRepeat", false).toBool();
    m_options->debugLiveEvents = settings.value("debugLiveEvents", false).toBool();
    m_options->consoleBufferSize = settings.value("consoleBufferSize", 1024).toInt();
    m_options->midiInterface = settings.value("midiInterface", 9999).toInt();
    m_options->midiInterfaceName = settings.value("midiInterfaceName", "None").toString();
    m_options->midiOutInterface = settings.value("midiOutInterface", 9999).toInt();
    m_options->midiOutInterfaceName = settings.value("midiOutInterfaceName", "None").toString();
    m_options->messageVersion =
            settings.value("messageVersion", true).toBool();
    m_options->messageInfo =
            settings.value("messageInfo", true).toBool();
    m_options->messageEvents =
            settings.value("messageEvents", false).toBool();
    m_options->messageBenchmarks =
            settings.value("messageBenchmarks", true).toBool();


    //experimental: enable setting internal RtMidi API in settings file. See RtMidi.h
#ifdef CSQT_RTMIDI
    QString rtMidiApiString = settings.value("rtMidiApi","UNSPECIFIED").toString();
    if (rtMidiApiString.toUpper()=="LINUX_ALSA" )
        m_options->rtMidiApi = RtMidi::LINUX_ALSA;
    else if (rtMidiApiString.toUpper()=="UNIX_JACK" )
                m_options->rtMidiApi = RtMidi::UNIX_JACK;
    else if (rtMidiApiString.toUpper()=="MACOSX_CORE" )
                m_options->rtMidiApi = RtMidi::MACOSX_CORE;
    else if (rtMidiApiString.toUpper()=="WINDOWS_MM" )
        m_options->rtMidiApi = RtMidi::WINDOWS_MM;
    else
        m_options->rtMidiApi = RtMidi::UNSPECIFIED;
#endif

    m_options->bufferSize = settings.value("bufferSize", 1024).toInt();
    m_options->bufferSizeActive = settings.value("bufferSizeActive", false).toBool();
    m_options->HwBufferSize = settings.value("HwBufferSize", 1024).toInt();
    m_options->HwBufferSizeActive = settings.value("HwBufferSizeActive", false).toBool();
    m_options->dither = settings.value("dither", false).toBool();
    m_options->newParser = settings.value("newParser", false).toBool();
    m_options->multicore = settings.value("multicore", false).toBool();
    m_options->numThreads = settings.value("numThreads", 1).toInt();
    m_options->additionalFlags = settings.value("additionalFlags", "").toString();
    m_options->samplerate = settings.value("overrideSamplerate", 0).toInt();
    m_options->ksmps = settings.value("ksmps", 64).toInt();
    m_options->ksmpsUseOrchestra = settings.value("ksmpsUseOrchestra", false).toBool();
    const int defaultChannelsMethod = settings.value("overrideNumChannels", false).toBool()
            ? int(ChannelsSetupMethod::Override)
            : int(ChannelsSetupMethod::Device);
    const int channelsMethod = settings.value("channelsSetupMethod",
                                              defaultChannelsMethod).toInt();
    m_options->channelsSetupMethod = static_cast<ChannelsSetupMethod>(
                qBound(0, channelsMethod, int(ChannelsSetupMethod::Orchestra)));
    m_options->deviceNumChannels = -1;
    m_options->deviceNumInputChannels = -1;
    m_options->numChannels = settings.value("numChannels", 2).toInt();
    m_options->numInputChannels = settings.value("numInputChannels", 2).toInt();

    m_options->useLimiter = settings.value("useLimiter", false).toBool();
    m_options->limitValue = settings.value("limitValue", 1.0).toDouble();

    m_options->realtimeFlag = settings.value("realtimeFlag", false).toBool();
    m_options->sampleAccurateFlag = settings.value("sampleAccurateFlag", false).toBool();
    m_options->additionalFlagsActive = settings.value("additionalFlagsActive", false).toBool();
    // Render tab options always take precedence over matching CsOptions; the
    // old "Override" toggle has been removed.
    // The render dialog remembers its own choices. First use follows the
    // defaults: wave, 32 bit float, the orchestra's sr, ksmps left to Csound
    // and displays off.
    m_renderDialogSettings = RenderDialog::Settings();
    m_renderDialogSettings.fileType = qBound(
                0, settings.value("renderDialogFileType", 0).toInt(),
                qMax(0, m_configlists.renderFileTypeNames.size() - 1));
    const QString dialogFormat =
            settings.value("renderDialogSampleFormat", u"float"_s).toString();
    const QStringList dialogFormats = m_configlists.sampleFormatFlagsForFileType(
                m_configlists.renderFileTypeNames.value(
                    m_renderDialogSettings.fileType, u"wav"_s));
    m_renderDialogSettings.sampleFormat =
            dialogFormats.contains(dialogFormat) ? dialogFormat
                                                 : dialogFormats.value(0, u"short"_s);
    m_renderDialogSettings.sampleRate = settings.value("renderDialogSampleRate", 0).toInt();
    m_renderDialogSettings.ksmpsActive =
            settings.value("renderDialogKsmpsActive", false).toBool();
    m_renderDialogSettings.ksmps =
            settings.value("renderDialogKsmps", m_options->ksmps).toInt();
    if (m_renderDialogSettings.ksmps < 1)
        m_renderDialogSettings.ksmps = qMax(1, m_options->ksmps);
    m_renderDialogSettings.disableDisplays =
            settings.value("renderDialogDisableDisplays", true).toBool();
    m_renderDialogSettings.ignoreCsOptions =
            settings.value("renderDialogIgnoreCsOptions",
                           settings.value("fileOverrideOptions", false)).toBool();
    m_options->rtOverrideOptions = settings.value("rtOverrideOptions", false).toBool();
    m_options->rtAudioModule = settings.value("rtAudioModule").toString();
    m_options->rtInputDevice = settings.value("rtInputDevice", "adc").toString();
    m_options->rtOutputDevice = settings.value("rtOutputDevice", "dac").toString();
    m_options->rtJackName = settings.value("rtJackName", "").toString();
    m_options->rtMidiModule = settings.value("rtMidiModule", "portmidi").toString();
    if (m_options->rtMidiModule.isEmpty()) { m_options->rtMidiModule = "portmidi"; }
    m_options->rtMidiInputDevice = settings.value("rtMidiInputDevice", "0").toString();
    m_options->rtMidiOutputDevice = settings.value("rtMidiOutputDevice", "").toString();
    m_options->useCsoundMidi = settings.value("useCsoundMidi", false).toBool();
    m_options->simultaneousRun = settings.value("simultaneousRun", true).toBool();
    m_options->quitOnLastTabClosed = settings.value("quitOnLastTabClosed", false).toBool();
    m_options->includeActiveFileInTitle = settings.value("includeActiveFileInTitle", true).toBool();
    m_options->focusToggledPanel = settings.value("focusToggledPanel", false).toBool();
    m_options->focusHelpPanelAfterHelpAction =
            settings.value("focusHelpPanelAfterHelpAction", true).toBool();
    m_options->hideDockedPanelTitles =
            settings.value("hideDockedPanelTitles", false).toBool();
    m_options->sampleFormat = settings.value("sampleFormat", 0).toInt();
    settings.endGroup();
    settings.beginGroup("Environment");
    m_options->csdocdir = settings.value("csdocdir", "").toString();
    m_options->opcode7dir64 = settings.value("opcode7dir64","").toString();
    m_options->opcode7dir64Active = settings.value("opcode7dir64Active",false).toBool();
    m_options->sadir = settings.value("sadir","").toString();
    m_options->sadirActive = settings.value("sadirActive","").toBool();
    m_options->ssdir = settings.value("ssdir","").toString();
    m_options->ssdirActive = settings.value("ssdirActive","").toBool();
    m_options->incdir = settings.value("incdir","").toString();
    m_options->incdirActive = settings.value("incdirActive","").toBool();
    m_options->defaultCsd = settings.value("defaultCsd","").toString();
    m_options->defaultCsdActive = settings.value("defaultCsdActive","").toBool();
    m_options->examplePath = settings.value("examplePath", "").toString();
    m_options->renderFolder = settings.value("renderFolder", "").toString();
    m_options->csoundExecutable = settings.value("csoundExecutable","csound").toString();
    m_options->logDebug = settings.value("logDebug", false).toBool();
    m_options->opcodexmldir = settings.value("opcodexmldir", "").toString();
    m_options->opcodexmldirActive = settings.value("opcodexmldirActive","").toBool();
    settings.endGroup();
    settings.beginGroup("External");
    m_options->terminal = settings.value("terminal", DEFAULT_TERM_EXECUTABLE).toString();
    m_options->browser = settings.value("browser", DEFAULT_BROWSER_EXECUTABLE).toString();
    m_options->waveplayer = settings.value("waveplayer",
                                           DEFAULT_WAVEPLAYER_EXECUTABLE
                                           ).toString();
#ifdef Q_OS_MACOS
    if (QOperatingSystemVersion::current() >  QOperatingSystemVersion::MacOSMojave )  { // fix path change to /System/Applications on MacOS Catalina

        QList <QString *> apps;
        apps << &m_options->terminal << &m_options->browser << &m_options->waveplayer;

        foreach (QString * app, apps) {
            if (app->startsWith("/Applications")) {
                app->prepend("/System");
            }
        }

        if (m_options->browser.contains("Safary")) { // fix for typo in 0.9.8.1
            m_options->browser.replace("Safary", "Safari");
        }
    }
#endif
    settings.endGroup();
    settings.beginGroup("Template");
    m_options->csdTemplate = settings.value("csdTemplate", CSQT_DEFAULT_TEMPLATE).toString();
    settings.endGroup();
    settings.endGroup();
}

void CsoundQt::storeSettings()
{
    QStringList files;
    if (m_options->rememberFile) {
        for (int i = 0; i < documentPages.size(); i++ ) {
            files.append(documentPages[i]->getFileName());
        }
    }
    // sometimes settings are stored in startup when there is no pages open
    if (documentPages.size() > 0) {
        writeSettings(files, documentTabs->currentIndex());
    } /*else {
        qDebug() << "No files open. Will not store settings (for any case - testing)";
    }*/
}

void CsoundQt::writeSettings(QStringList openFiles, int lastIndex)
{
    if (m_resetPrefs) {
        // Preferences were reset during this session. Writing the current
        // state would restore the geometry, open documents and recent files
        // that were just removed, so keep the cleared defaults for the next
        // start instead.
        QDEBUG << "Not writing settings after a preference reset";
        return;
    }
    QSettings settings("csoundqt", "csoundqt");
    QDEBUG << "writing settings";

    settings.setValue("settingsVersion", 7);

    QHash<QString, QVariant> shortcuts;
    foreach (QAction *act, m_keyActions) {
        shortcuts[actionShortcutKey(act)] = QVariant(act->shortcut().toString());
    }

    settings.beginGroup("GUI");
    settings.setValue("shortcuts", QVariant(shortcuts));
    if (!m_fullKiosk) {
        // The hidden main window must not overwrite the normal session's
        // geometry, open files or recent list when a kiosk app is closed.
        settings.setValue("pos", pos());
        settings.setValue("size", size());
        settings.setValue("dockstate", saveState());
        settings.setValue("lastuseddir", lastUsedDir);
        settings.setValue("lastfiledir", lastFileDir);
        settings.setValue("recentFiles", recentFiles);
        settings.setValue("windowState", saveState());
        settings.setValue("windowGeometry", saveGeometry());
    }
    settings.setValue("language", m_configlists.languageCodes[m_options->language]);
    settings.setValue("theme", m_options->theme);
    settings.setValue("themeMode", m_options->themeMode);
    settings.setValue("widgetStyle", m_options->widgetStyle);
    settings.setValue("flatScrollBars", m_options->flatScrollBars);
    settings.setValue("tabFontSizeOffset", m_options->tabFontSizeOffset);
    settings.setValue("tooltipWakeUpDelay", m_options->tooltipWakeUpDelay);
    settings.endGroup();

    settings.beginGroup("Options");
    settings.beginGroup("Editor");
    settings.setValue("font", m_options->font );
    settings.setValue("fontsize", m_options->fontPointSize);
    settings.setValue("codepadfontsize", m_options->codePadFontPointSize);
    settings.setValue("inspectorfontsize", m_options->inspectorFontPointSize);
    settings.setValue("showLineNumberArea", m_options->showLineNumberArea);
    settings.setValue("autoCloseBlocks", m_options->autoCloseBlocks);
    settings.setValue("codeFoldingEnabled", m_options->codeFoldingEnabled);
    settings.setValue("lineNumberContrast", m_options->lineNumberContrast);
    settings.setValue("consolefont", m_options->consoleFont );
    settings.setValue("consolefontsize", m_options->consoleFontPointSize);
    settings.setValue("consoleFontColor", QVariant(m_options->consoleFontColor));
    settings.setValue("consoleBgColor", QVariant(m_options->consoleBgColor));
    // settings.setValue("editorBgColor", QVariant(m_options->editorBgColor));
    settings.setValue("widgetFrameColorUnselected", QVariant(m_options->widgetFrameColorUnselected));
    settings.setValue("widgetFrameColorSelected", QVariant(m_options->widgetFrameColorSelected));
    settings.setValue("widgetFocusEnabled", m_options->widgetFocusEnabled);
    settings.setValue("widgetFocusSize", m_options->widgetFocusSize);
    settings.setValue("widgetFocusLineWidth", m_options->widgetFocusLineWidth);
    settings.setValue("widgetFocusOffset", m_options->widgetFocusOffset);
    settings.setValue("widgetFocusColor", QVariant(m_options->widgetFocusColor));
    settings.setValue("widgetFocusOpacity", m_options->widgetFocusOpacity);
    settings.setValue("tabUseSpaces", m_options->tabUseSpaces);
    settings.setValue("tabSpaces", m_options->tabSpaces);
    settings.setValue("editorPadding", m_options->editorPadding);
    settings.setValue("colorvariables", m_options->colorVariables);
    settings.setValue("editorTheme", m_options->editorTheme);
    settings.setValue("savechanges", m_options->saveChanges);
    settings.setValue("rememberfile", m_options->rememberFile);
    settings.setValue("midiCcToActivePageOnly", m_options->midiCcToCurrentPageOnly);
    settings.setValue("widgetsIndependent", m_options->widgetsIndependent);
    settings.setValue("channelHighlightMode",
                      int(m_options->channelHighlightMode));
    settings.setValue("channelReferenceHighlightMode",
                      int(m_options->channelReferenceHighlightMode));
    settings.setValue("iconText", m_options->iconText);
    settings.setValue("showToolbar", m_options->showToolbar);
    settings.setValue("lockToolbar", m_options->lockToolbar);
    settings.setValue("toolbarIconSize", m_options->toolbarIconSize);
    settings.setValue("wrapLines", m_options->wrapLines);
    settings.setValue("showScrollBar", m_options->showScrollBar);
    settings.setValue("quickHelpOnHover", m_options->quickHelpOnHover);
    settings.setValue("showVariableOccurrences", m_options->showVariableOccurrences);
    settings.setValue("quickHelpHoverDelay", m_options->quickHelpHoverDelay);
    settings.setValue("autoComplete", m_options->autoComplete);
    settings.setValue("autoCompleteDelay", m_options->autoCompleteDelay);
    settings.setValue("autocompleteMenuWidth", m_options->autocompleteMenuWidth);
    settings.setValue("autocompleteMenuMaxLines", m_options->autocompleteMenuMaxLines);
    settings.setValue("antialiasScopes", m_options->antialiasScopes);
    settings.setValue("invertVerticalScroll", m_options->invertVerticalScroll);
    settings.setValue("showWidgetsOnRun", m_options->showWidgetsOnRun);
    settings.setValue("showWidgetToolbar", m_options->showWidgetToolbar);
    settings.setValue("graphUpdateRate", m_options->graphUpdateRate);
    settings.setValue("widgetTooltips", static_cast<int>(m_options->widgetTooltips));
    settings.setValue("showWidgetNameOverlay", m_options->showWidgetNameOverlay);
    settings.setValue("nameOverlayOpacity", m_options->nameOverlayOpacity);
    settings.setValue("nameOverlayCrisp", m_options->nameOverlayCrisp);
    settings.setValue("namePeekModifiers", m_options->namePeekModifiers.toInt());
    settings.setValue("defaultWidgetFont", m_options->defaultWidgetFont);
    settings.setValue("flatStyleNewWidgets", m_options->flatStyleNewWidgets);
    settings.setValue("widgetScale", m_options->widgetScale);
    settings.setValue("editModeWhilePlaying", m_options->editModeWhilePlaying);
    settings.setValue("zoomWhilePlaying", m_options->zoomWhilePlaying);
    settings.setValue("openProperties", m_options->openProperties);
    settings.setValue("debugPort", m_options->debugPort);
    settings.setValue("tabShowCloseButton", m_options->tabShowCloseButton);

    if (!m_fullKiosk) {
        settings.setValue("lastfiles", openFiles);
        settings.setValue("lasttabindex", lastIndex);
        // if(openFiles.size() > 0 && lastIndex != 0) {
        if(openFiles.size() > 0) {
             settings.setValue("lastfiles", openFiles);
             if(lastIndex > 0) {
                settings.setValue("lasttabindex", lastIndex);
             }
        }
    }
    settings.endGroup(); // Options/Editor

    settings.beginGroup("Run");
    settings.setValue("keyRepeat", m_options->keyRepeat);
    settings.setValue("debugLiveEvents", m_options->debugLiveEvents);
    settings.setValue("consoleBufferSize", m_options->consoleBufferSize);
    settings.setValue("midiInterface", m_options->midiInterface);
    settings.setValue("midiInterfaceName", m_options->midiInterfaceName);
    settings.setValue("midiOutInterface", m_options->midiOutInterface);
    settings.setValue("midiOutInterfaceName", m_options->midiOutInterfaceName);
    settings.setValue("messageVersion", m_options->messageVersion);
    settings.setValue("messageInfo", m_options->messageInfo);
    settings.setValue("messageEvents", m_options->messageEvents);
    settings.setValue("messageBenchmarks", m_options->messageBenchmarks);
    settings.setValue("bufferSize", m_options->bufferSize);
    settings.setValue("bufferSizeActive", m_options->bufferSizeActive);
    settings.setValue("HwBufferSize",m_options->HwBufferSize);
    settings.setValue("HwBufferSizeActive", m_options->HwBufferSizeActive);
    settings.setValue("dither", m_options->dither);
    settings.setValue("realtimeFlag", m_options->realtimeFlag);
    settings.setValue("sampleAccurateFlag", m_options->sampleAccurateFlag);
    settings.setValue("newParser", m_options->newParser);
    settings.setValue("multicore", m_options->multicore);
    settings.setValue("numThreads", m_options->numThreads);
    settings.setValue("overrideSamplerate", m_options->samplerate);
    settings.setValue("ksmps", m_options->ksmps);
    settings.setValue("ksmpsUseOrchestra", m_options->ksmpsUseOrchestra);
    settings.setValue("channelsSetupMethod", int(m_options->channelsSetupMethod));
    settings.setValue("numChannels", m_options->numChannels);
    settings.setValue("numInputChannels", m_options->numInputChannels);
    settings.setValue("useLimiter", m_options->useLimiter);
    settings.setValue("limitValue", m_options->limitValue);
    settings.setValue("additionalFlags", m_options->additionalFlags);
    settings.setValue("additionalFlagsActive", m_options->additionalFlagsActive);
    settings.setValue("renderDialogFileType", m_renderDialogSettings.fileType);
    settings.setValue("renderDialogSampleFormat", m_renderDialogSettings.sampleFormat);
    settings.setValue("renderDialogSampleRate", m_renderDialogSettings.sampleRate);
    settings.setValue("renderDialogKsmpsActive", m_renderDialogSettings.ksmpsActive);
    settings.setValue("renderDialogKsmps", m_renderDialogSettings.ksmps);
    settings.setValue("renderDialogDisableDisplays",
                      m_renderDialogSettings.disableDisplays);
    settings.setValue("renderDialogIgnoreCsOptions",
                      m_renderDialogSettings.ignoreCsOptions);
    settings.setValue("rtOverrideOptions", m_options->rtOverrideOptions);
    settings.setValue("rtAudioModule", m_options->rtAudioModule);
    settings.setValue("rtInputDevice", m_options->rtInputDevice);
    settings.setValue("rtOutputDevice", m_options->rtOutputDevice);
    settings.setValue("rtJackName", m_options->rtJackName);
    settings.setValue("rtMidiModule", m_options->rtMidiModule);
    settings.setValue("rtMidiInputDevice", m_options->rtMidiInputDevice);
    settings.setValue("rtMidiOutputDevice", m_options->rtMidiOutputDevice);
    settings.setValue("useCsoundMidi", m_options->useCsoundMidi);
    settings.setValue("simultaneousRun", m_options->simultaneousRun);
    settings.setValue("quitOnLastTabClosed", m_options->quitOnLastTabClosed);
    settings.setValue("includeActiveFileInTitle", m_options->includeActiveFileInTitle);
    settings.setValue("focusToggledPanel", m_options->focusToggledPanel);
    settings.setValue("focusHelpPanelAfterHelpAction",
                      m_options->focusHelpPanelAfterHelpAction);
    settings.setValue("hideDockedPanelTitles", m_options->hideDockedPanelTitles);
    settings.setValue("sampleFormat", m_options->sampleFormat);
    settings.endGroup(); // Options/Run

    settings.beginGroup("Environment");
    settings.setValue("csdocdir", m_options->csdocdir);
    settings.setValue("opcode7dir64",m_options->opcode7dir64);
    settings.setValue("opcode7dir64Active",m_options->opcode7dir64Active);
    settings.setValue("sadir",m_options->sadir);
    settings.setValue("sadirActive",m_options->sadirActive);
    settings.setValue("ssdir",m_options->ssdir);
    settings.setValue("ssdirActive",m_options->ssdirActive);
    settings.setValue("incdir",m_options->incdir);
    settings.setValue("incdirActive",m_options->incdirActive);
    settings.setValue("defaultCsd",m_options->defaultCsd);
    settings.setValue("defaultCsdActive",m_options->defaultCsdActive);
    settings.setValue("examplePath", m_options->examplePath);
    settings.setValue("renderFolder", m_options->renderFolder);
    settings.setValue("csoundExecutable", m_options->csoundExecutable);
    settings.setValue("logDebug", m_options->logDebug);
    settings.setValue("opcodexmldir", m_options->opcodexmldir); // TEST can be that this is the reason for crash MacOS -  dir set wrong from corrupted plist file
    settings.setValue("opcodexmldirActive",m_options->opcodexmldirActive);
    settings.endGroup(); // options/environment

    settings.beginGroup("External");
    settings.setValue("terminal", m_options->terminal);
    settings.setValue("browser", m_options->browser);
    settings.setValue("waveplayer", m_options->waveplayer);
    settings.endGroup(); // options/external

    settings.beginGroup("Template");
    settings.setValue("csdTemplate", m_options->csdTemplate);
    settings.endGroup(); // options/template

    settings.endGroup(); // options

    settings.sync();
    return;

}

void CsoundQt::clearSettings()
{
    QSettings settings("csoundqt", "csoundqt");
    settings.remove("");
    settings.beginGroup("GUI");
    settings.beginGroup("Shortcuts");
    settings.remove("");
    settings.endGroup();
    settings.endGroup();
    settings.beginGroup("Options");
    settings.remove("");
    settings.beginGroup("Editor");
    settings.remove("");
    settings.endGroup();
    settings.beginGroup("Run");
    settings.remove("");
    settings.endGroup();
    settings.beginGroup("Environment");
    settings.remove("");
    settings.endGroup();
    settings.beginGroup("External");
    settings.remove("");
    settings.endGroup();
    settings.endGroup();

    settings.sync();
}

int CsoundQt::startProcess(QString executable, const QStringList &args, QString *errorString,
                           const QString &feature) {
    QString path = documentPages[curPage]->getFilePath();
    if (path.startsWith(":", Qt::CaseInsensitive) ) {
        // example or other embedded file
        path = QDir::tempPath();   // copy of example is saved there
    }
    return ExternalLauncher::launchExecutable(executable, args, path, errorString, feature) ? 0 : 1;
}

int CsoundQt::execute(QString executable, QString options)
{
    int ret = 0;

#if defined(Q_OS_MAC)
    QString commandLine = "open -a \"" + executable + "\" " + options;
#elif defined(Q_OS_HAIKU) || defined(Q_OS_SOLARIS)
    QString commandLine = "\"" + executable + "\" " + options;
#elif defined(Q_OS_WIN32)
    QString commandLine = "\"" + executable + "\" " + (executable.startsWith("cmd")? " /k " : " ") + options;
#else
    QString commandLine = executable + " " + options;
#endif

#ifdef Q_OS_WIN32
    auto command_line = commandLine.toUtf8();
    qDebug() << "command_line: " << command_line;
    std::thread system_thread([command_line]{std::system(command_line);});
    system_thread.detach();
#else
    QString path = documentPages[curPage]->getFilePath();
    if (path.startsWith(":/examples/", Qt::CaseInsensitive)) {
        // example or other embedded file
        path = QDir::tempPath();   // copy of example is saved there
    }
    qDebug() << "CsoundQt::execute " << commandLine;
    auto p = new QProcess();
    p->setProgram(executable);
    auto args = options.split(" ");
    p->setArguments(args);
    p->setWorkingDirectory(path);
    p->start();
    qDebug() << "Launched external program with id:" << p->processId();
    ret = !p->waitForStarted() ? 1 : 0;
#endif
    return ret;
}

int CsoundQt::loadFileFromSystem(QString fileName)
{
    if (m_fullKiosk)
        return -1;
    return loadFile(fileName);
}

void CsoundQt::handleDroppedFiles(QList<QUrl> urls, QPoint globalPos)
{
    QStringList insertFiles;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile())
            continue;
        const QString fileName = url.toLocalFile();
        const QString suffix = QFileInfo(fileName).suffix().toLower();
        // Csound source files are opened directly; any other file is offered
        // as text/table material to insert.
        if (suffix == "csd"_L1
                || suffix == "udo"_L1
                || suffix == "orc"_L1) {
            loadFile(fileName);
        }
        else {
            insertFiles << fileName;
        }
    }
    if (insertFiles.isEmpty())
        return;
    // Defer the menu(s): showing a modal popup directly from inside the drop
    // event can break the (still active) drag on some platforms. All files are
    // handled by one deferred call so the menus appear one after the other
    // instead of nesting (exec() runs a nested event loop).
    QTimer::singleShot(0, this, [this, insertFiles, globalPos]() {
        for (const QString &fileName : insertFiles)
            showDroppedFileMenu(fileName, globalPos);
    });
}

// Path of a dropped file as Csound should see it: absolute or relative to the
// current document, always with forward slashes.
QString CsoundQt::droppedFilePath(const QString &fileName, bool absolute) const
{
    const QFileInfo info(fileName);
    QString path;
    if (absolute) {
        path = info.absoluteFilePath();
    }
    else {
        QString baseDir;
        if (curPage >= 0 && curPage < documentPages.size())
            baseDir = documentPages[curPage]->getFilePath();
        if (baseDir.isEmpty())
            baseDir = QDir::currentPath();
        path = QDir(baseDir).relativeFilePath(info.absoluteFilePath());
    }
    return QDir::fromNativeSeparators(path);
}

void CsoundQt::showDroppedFileMenu(const QString &fileName, const QPoint &globalPos)
{
    if (curPage < 0 || curPage >= documentPages.size())
        return; // No document to insert into.

    const bool soundFile = m_configlists.isSoundFile(fileName);

    QMenu menu(this);
    QAction *absoluteAct = menu.addAction(tr("Insert absolute path"));
    QAction *relativeAct = menu.addAction(tr("Insert relative path"));
    QAction *ftgenAct = nullptr;
    QAction *scoreTableAct = nullptr;
    if (soundFile) {
        menu.addSeparator();
        ftgenAct = menu.addAction(tr("Read soundfile as ftgen"));
        scoreTableAct = menu.addAction(tr("Read soundfile as score table"));
    }

    QAction *selected = menu.exec(globalPos);
    if (!selected)
        return;

    if (selected == absoluteAct) {
        documentPages[curPage]->insertPathAtCursor(droppedFilePath(fileName, true));
    }
    else if (selected == relativeAct) {
        documentPages[curPage]->insertPathAtCursor(droppedFilePath(fileName, false));
    }
    else if (selected == ftgenAct) {
        insertDroppedFtgen(fileName);
    }
    else if (selected == scoreTableAct) {
        insertDroppedScoreTable(fileName);
    }
}

void CsoundQt::insertDroppedFtgen(const QString &fileName)
{
    const QString path = droppedFilePath(fileName, true);
    QString name = QFileInfo(fileName).completeBaseName();
    name.replace(QRegularExpression(uR"([^A-Za-z0-9_])"_s),
                 u"_"_s);
    if (name.isEmpty())
        name = u"soundfile"_s;
    // GEN01 with a deferred (0) table size, so Csound reads the file length
    // and format from the soundfile header.
    const QString line = u"gi_%1 ftgen 0, 0, 0, 1, \"%2\", 0, 0, 0\n"_s
            .arg(name, path);
    documentPages[curPage]->insertOrchestraGlobal(line);
}

void CsoundQt::insertDroppedScoreTable(const QString &fileName)
{
    const QString path = droppedFilePath(fileName, true);
    const int tableNumber = nextFreeTableNumber();
    // GEN01 read from the score, with a deferred table size.
    const QString line = u"f %1 0 0 1 \"%2\" 0 0 0\n"_s
            .arg(tableNumber).arg(path);
    documentPages[curPage]->insertAtScoreStart(line);
}

int CsoundQt::nextFreeTableNumber()
{
    int highest = 0;
    if (curPage >= 0 && curPage < documentPages.size()) {
        const QString text = documentPages[curPage]->getFullText();
        static const QRegularExpression scoreRx(
                    uR"(^\s*f\s+(\d+))"_s,
                    QRegularExpression::MultilineOption);
        static const QRegularExpression ftgenRx(
                    uR"(\bftgen\s+(\d+))"_s);
        auto collect = [&highest](const QRegularExpression &rx, const QString &text) {
            auto it = rx.globalMatch(text);
            while (it.hasNext()) {
                const int number = it.next().captured(1).toInt();
                if (number > highest)
                    highest = number;
            }
        };
        collect(scoreRx, text);
        collect(ftgenRx, text);
    }
    return highest + 1;
}

void changeNewLines(QByteArray &line) {
    while(line.contains("\r\n")) {
        line.replace("\r\n", "\n");
    }
    while (line.contains("\r")) {
        line.replace("\r", "\n");
    }
}

// Migrate the deprecated Graph widget when opening a CSD that still uses it.
// The conversion is done in memory; the file is only updated when the user
// saves the document. Failures are non-fatal: the original document loads.
static QString migrateGraphWidgetsOnLoad(const QString &fileName,
                                         const QString &text,
                                         bool *changed, QString *error)
{
    if (changed != nullptr)
        *changed = false;
    if (error != nullptr)
        error->clear();
    static const QRegularExpression graphWidget(
                uR"(<bsbObject\b[^>]*\btype\s*=\s*["']BSBGraph["'])"_s);
    if (!graphWidget.match(text).hasMatch())
        return text;
    QString migrated;
    QString migrationError;
    if (!PythonRuntime::migrateGraphCsd(text, &migrated, &migrationError)) {
        if (error != nullptr)
            *error = migrationError;
        qWarning() << "Graph widget migration failed for" << fileName
                   << ":" << migrationError;
        return text;
    }
    if (migrated != text) {
        if (changed != nullptr)
            *changed = true;
        return migrated;
    }
    return text;
}

// Stable key for matching an open document to a file path. Resource paths are
// kept as-is; normal files use the canonical path when available so symlinks
// and relative/absolute spellings do not create duplicate opens.
static QString documentPathKey(const QString &fileName)
{
    if (fileName.isEmpty() || fileName.startsWith(":/"_L1))
        return fileName;
    const QFileInfo info(fileName);
    const QString canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? info.absoluteFilePath() : canonical;
}

void CsoundQt::loadPendingSessionFile()
{
    if (m_pendingSessionFiles.isEmpty())
        return;
    const PendingSessionFile pending = m_pendingSessionFiles.takeFirst();
    int insertAt = documentPages.size();
    if (pending.beforeAnchor && m_sessionAnchorPage) {
        const int anchorIndex = documentPages.indexOf(m_sessionAnchorPage);
        if (anchorIndex >= 0)
            insertAt = anchorIndex;
    }
    loadFile(pending.path, false, false, insertAt);
    if (m_pendingSessionFiles.isEmpty()) {
        m_sessionAnchorPage = nullptr;
        StartupTiming::mark("CsoundQt session: all pending files loaded");
    } else {
        QTimer::singleShot(0, this, &CsoundQt::loadPendingSessionFile);
    }
}

int CsoundQt::loadFile(QString fileName, bool runNow, bool activate, int insertAt,
                       bool readOnly, bool widgetOnly)
{
    // Full kiosk mode accepts only the file it was started with. Internal
    // widget-only documents (the audio/MIDI test) are still allowed.
    if (m_fullKiosk && m_fullKioskReady && !widgetOnly)
        return -1;
    if (fileName.endsWith(".pdf")) {
        openPdfFile(fileName);
        return 0;
    }
    if (!widgetOnly && !fileName.isEmpty()) {
        // A file open in a Widget-Only window is deliberately exclusive:
        // opening the same path in the editor again would create two live
        // copies of the same document.
        const QString key = documentPathKey(fileName);
        for (WidgetWindow *window : m_widgetWindows) {
            if (window != nullptr
                    && documentPathKey(window->fileName()) == key) {
                window->showWidgets();
                QMessageBox::information(
                            this, tr("CsoundQt"),
                            tr("\"%1\" is already open in Widget-Only mode.")
                            .arg(QFileInfo(fileName).fileName()));
                return -1;
            }
        }
    }
    if (widgetOnly) {
        // Widget-only documents are detached from the editor: they are not
        // added to the main window's tabs and do not change its layout.
        return openWidgetWindow(fileName, readOnly) != nullptr ? 0 : -1;
    }
    int index = isOpen(fileName);
    if (index != -1) {
        QDEBUG << "File " << fileName << "already open, switching to index " << index;
        if (readOnly) {
            documentPages[index]->setReadOnly(true);
            if (index == curPage)
                updateReadOnlyIndicator();
        }
        if (activate) {
            documentTabs->setCurrentIndex(index);
            changePage(index);
        }
        return index;
    }
    // QDEBUG << "loading file" << fileName;
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly)) {
        QMessageBox::warning(this, tr("CsoundQt"),
                             tr("Cannot read file %1:\n%2.")
                             .arg(fileName)
                             .arg(file.errorString()));
        return -1;
    }
    const bool showWaitCursor = activate;
    if (showWaitCursor)
        QApplication::setOverrideCursor(Qt::WaitCursor);

    QString text;
    QStringList lines;
    bool inEncFile = false;
    while (!file.atEnd()) {
        QByteArray line = file.readLine();
        if (line.contains("<CsFileB ")) {
            inEncFile = true;
        }
        if (!inEncFile) {
            changeNewLines(line);
            //QTextDecoder decoder(QTextCodec::codecForLocale());
            QStringDecoder decoder(QStringDecoder::Utf8); // Fixed: use UTF-8 instead of system locale
            // text = text + decoder.toUnicode(line);
            if (!line.endsWith("\n"))
                text += "\n";
            lines << text + decoder(line); // TEST ON WINDOWS!!!
        }
        else {
            // text += line;
            lines << line;
            if (line.contains("</CsFileB>") && !line.contains("<CsFileB ")) {
                inEncFile = false;
            }
        }
    }
    text = lines.join("");

    bool graphMigrated = false;
    QString graphMigrationError;
    text = migrateGraphWidgetsOnLoad(fileName, text,
                                     &graphMigrated, &graphMigrationError);

    if (fileName == ":/default.csd") {
        fileName = QString("");
    }

    const int newPageIndex = makeNewPage(fileName, text, activate, insertAt,
                                         readOnly);
    if (newPageIndex < 0) {
        if (showWaitCursor)
            QApplication::restoreOverrideCursor();
        return -1;
    }

    if (fileName.endsWith(".sco") || fileName.endsWith(".orc")) {
        // load companion, when the new page is made, otherwise isOpen works uncorrect
        loadCompanionFile(fileName, activate, newPageIndex + 1, readOnly);
    }

    documentPages[newPageIndex]->setModified(false);
    if (activate)
        setWindowModified(false);
    documentTabs->setTabIcon(newPageIndex, QIcon());

    // Ensure the tab has its final name even when the page was loaded in the
    // background (no changePage()/setCurrentFile() call).
    setTabTextForPage(newPageIndex, fileName);

    if (fileName.startsWith(m_options->csdocdir) && !m_options->csdocdir.isEmpty()) {
        documentPages[newPageIndex]->readOnly = true;
    }
    QString examplePath = getExamplePath("");
    if (fileName.startsWith(examplePath) && !examplePath.isEmpty()) {
        documentPages[newPageIndex]->readOnly = true;
    }
    if (graphMigrated && !documentPages[newPageIndex]->readOnly) {
        if (DocumentView *view = documentPages[newPageIndex]->getView())
            view->setModified(true);
        updateTabText(newPageIndex);
    }

    if (showWaitCursor)
        QApplication::restoreOverrideCursor();

    if (activate) {
        if (graphMigrated) {
            Notification::showTransient(
                        this,
                        tr("Deprecated Graph widgets were migrated to "
                           "TablePlot, Spectrograph or Scope widgets. "
                           "Save the document to keep the changes."), 7000);
        } else if (!graphMigrationError.isEmpty()) {
            Notification::showTransient(
                        this,
                        tr("Could not migrate deprecated Graph widgets: %1")
                            .arg(graphMigrationError.left(300)), 10000);
        }
    }

    // Watch for external changes (skip internal/example files)
    if (!fileName.isEmpty() && !fileName.startsWith(":/") && QFile::exists(fileName)) {
        m_fileWatcher->addPath(fileName);
    }

    // FIXME put back
    //  widgetPanel->clearHistory();
    if (runNow && activate) {
        play();
    }
    //QDEBUG << "loadFile" << fileName << "finished, curPage:" << curPage;
    return activate ? curPage : newPageIndex;
}

int CsoundQt::makeNewPage(QString fileName, QString text, bool activate, int insertAt,
                          bool readOnly)
{
    if (documentPages.size() >= MAX_THREAD_COUNT) {
        QMessageBox::warning(this, tr("Document number limit"),
                             tr("Please close a document before opening another."));
        return -1;
    }
    // auto t0 = std::chrono::high_resolution_clock::now();
    DocumentPage *newPage = new DocumentPage(this, m_opcodeTree, &m_configlists, m_midiLearn);
    newPage->setScanService(m_scanService);
    newPage->setIncludeSearchPaths(configuredIncludePaths());
    connect(newPage, &DocumentPage::pluginDependenciesChanged,
            this, [this, newPage]() {
        if (documentTabs != nullptr
                && documentTabs->currentWidget() == newPage->getView()) {
            updatePluginDependencyBanner();
        }
    });
    // Play/render/pause/stop buttons in the widget layout now report through
    // DocumentPage; tabbed documents act on their own tab.
    connect(newPage, &DocumentPage::playRequested, this, [this, newPage]() {
        const int index = documentPages.indexOf(newPage);
        if (index >= 0)
            play(true, index);
    });
    connect(newPage, &DocumentPage::pauseRequested, this, [this, newPage]() {
        const int index = documentPages.indexOf(newPage);
        if (index >= 0)
            pause(index);
    });
    connect(newPage, &DocumentPage::stopRequested, this, [this, newPage]() {
        const int index = documentPages.indexOf(newPage);
        if (index >= 0)
            stop(index);
    });
    connect(newPage, &DocumentPage::renderRequested, this, &CsoundQt::render);
    connect(newPage, &DocumentPage::escapePressed, this, [this, newPage]() {
        dismissFinishedRender(newPage);
    });
    if (WidgetLayout *layout = newPage->getWidgetLayout()) {
        connect(layout, &WidgetLayout::detachRequested, this,
                [this, newPage]() { detachWidgetsForPage(newPage); });
        connect(layout, &WidgetLayout::attachRequested, this,
                [this, newPage]() { attachWidgetsForPage(newPage); });
        connect(layout, &WidgetLayout::windowStatus, this,
                [this, newPage](bool visible) {
            if (documentPages.value(curPage) == newPage
                    && m_detachedWidgetPages.contains(newPage)) {
                showWidgetsAct->setChecked(visible);
            }
        });
    }

    int insertPoint;
    if (documentPages.isEmpty() || curPage < 0) {
        insertPoint = documentPages.isEmpty()
                ? 0 : qBound(0, curPage + 1, documentPages.size());
        // The first/only page must become visible.
        activate = true;
    } else if (insertAt >= 0) {
        insertPoint = qBound(0, insertAt, documentPages.size());
    } else {
        insertPoint = qBound(0, curPage + 1, documentPages.size());
    }

    documentPages.insert(insertPoint, newPage);
    if (documentPages.size() == 1) {
        curPage = 0;
    } else if (activate) {
        curPage = insertPoint;
    } else if (insertPoint <= curPage) {
        ++curPage;
    }

    newPage->setReadOnly(readOnly);
    setCurrentOptionsForPage(newPage);
    // Must set before sending text to set highlighting mode
    newPage->setFileName(fileName);

    if (activate)
        connectActions();
    newPage->loadTextString(text);
    if (m_options->widgetsIndependent) {
        //		documentPages[curPage]->setWidgetLayoutOuterGeometry(documentPages[curPage]->getWidgetLayoutOuterGeometry());
        newPage->getWidgetLayout()->setGeometry(newPage->getWidgetLayoutOuterGeometry());
    }
    //	setWidgetPanelGeometry();

    if (!fileName.startsWith(":/")) {  // Don't store internal examples in recents menu
        lastUsedDir = fileName;
        lastUsedDir.resize(fileName.lastIndexOf(QRegularExpression(uR"([/])"_s)) + 1);
    }
    addToRecentFiles(fileName);

    if (activate) {
        documentTabs->insertTab(insertPoint, newPage->getView(), "");
        setTabTextForPage(insertPoint, fileName);
        documentTabs->setCurrentIndex(curPage);
    } else {
        // Restoring session files must not steal focus from the current tab.
        // Block currentChanged so changePage() is not called for this page.
        const bool signalsBlocked = documentTabs->blockSignals(true);
        documentTabs->insertTab(insertPoint, newPage->getView(), "");
        setTabTextForPage(insertPoint, fileName);
        if (documentTabs->currentIndex() != curPage)
            documentTabs->setCurrentIndex(curPage);
        documentTabs->blockSignals(signalsBlocked);
    }
    updatePluginDependencyBanner();

    midiHandler->addListener(newPage);
    newPage->getEngine()->setMidiHandler(midiHandler);

    setCurrentOptionsForPage(newPage); // Redundant but does the trick of setting the font properly now that stylesheets are being used...
    // auto t1 = std::chrono::high_resolution_clock::now();
    // auto elapsed = std::chrono::duration<double, std::milli>(t1-t0).count();
    // QDEBUG << "makeNewPage finished in (ms)" << elapsed;
    return insertPoint;
}

bool CsoundQt::loadCompanionFile(const QString &fileName, bool activate, int insertAt,
                                 bool readOnly)
{
    QString companionFileName = fileName;
    if (fileName.endsWith(".orc")) {
        companionFileName.replace(".orc", ".sco");
    }
    else if (fileName.endsWith(".sco")) {
        companionFileName.replace(".sco", ".orc");
    }
    else {
        return false;
    }
    if (QFile::exists(companionFileName)) {
        return (loadFile(companionFileName, false, activate, insertAt,
                         readOnly) != -1);
    }
    return false;
}

bool CsoundQt::saveFile(const QString &fileName, bool saveWidgets)
{
    //  qDebug("CsoundQt::saveFile");
    // update htmlview on Save
#if defined(CSQT_QTHTML)
    if (!documentPages.isEmpty() && !documentPages[curPage]->getHtmlText().isEmpty()) {
        qDebug()<<"Update html on save";
        updateHtmlView();
    }
#endif
    QString text;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    if (!m_options->widgetsIndependent) { // Update outer geometry information for writing
        QWidget *s = widgetPanel->widget();
        //			widgetPanel->applySize(); //Store size of outer panel as size of widget
        if (s != 0) {
            QRect panelGeometry = widgetPanel->geometry();
            if (!widgetPanel->isFloating()) {
                panelGeometry.setX(-1);
                panelGeometry.setY(-1);
            }
            documentPages[curPage]->setWidgetLayoutOuterGeometry(panelGeometry);
        } else {
            documentPages[curPage]->setWidgetLayoutOuterGeometry(QRect());
        }
    }
    if (saveWidgets)
        text = documentPages[curPage]->getFullText();
    else
        text = documentPages[curPage]->getTextWithoutWidgets();
    QApplication::restoreOverrideCursor();

    if (fileName != documentPages[curPage]->getFileName()) {
        documentPages[curPage]->setFileName(fileName);
        // The document now has a real destination; the recovery label is gone.
        documentPages[curPage]->setTemporaryName(QString());
        setCurrentFile(fileName);
    }
    lastUsedDir = fileName;
    lastUsedDir.resize(fileName.lastIndexOf("/") + 1);
    addToRecentFiles(fileName);
    // Stop watching the old path while we write to avoid a self-triggered reload.
    // For saveAs the old path differs from fileName, so we remove both.
    const QString oldWatchedPath = documentPages[curPage]->getFileName();
    m_fileWatcher->removePath(oldWatchedPath);
    if (oldWatchedPath != fileName)
        m_fileWatcher->removePath(fileName);

    QFile file(fileName);
    if (!file.open(QFile::WriteOnly)) {
        QMessageBox::warning(this, tr("Application"),
                             tr("Cannot write file %1:\n%2.")
                             .arg(fileName)
                             .arg(file.errorString()));
        // Restore watch on the old path since the write failed
        if (!oldWatchedPath.isEmpty() && !oldWatchedPath.startsWith(":/"))
            m_fileWatcher->addPath(oldWatchedPath);
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << text;

    // Re-watch the saved file (new path in case of saveAs).
    // Mark it as a self-save so onExternalFileChanged ignores the
    // spurious inotify event that Linux delivers after re-adding the watch.
    if (!fileName.isEmpty() && !fileName.startsWith(":/")) {
        m_selfSavedPaths.insert(fileName);
        m_fileWatcher->addPath(fileName);
    }

    // The document now has a real destination we may write to, even when it
    // started as a read-only example or manual page. Without this, saving an
    // example under a new name would keep asking for a file name on every
    // later Save.
    documentPages[curPage]->readOnly = false;
    documentPages[curPage]->setModified(false);
    setWindowModified(false);
    documentTabs->setTabIcon(curPage, QIcon());
    return true;
}

void CsoundQt::showUdoNotRunnable()
{
    Notification::showTransient(this, tr(".udo files cannot be run"), 3000);
}

void CsoundQt::updateEvaluateAction()
{
    if (evaluateAct != nullptr) {
        DocumentPage *page = getCurrentDocumentPage();
        evaluateAct->setEnabled(page != nullptr && page->isRunning());
    }
    updateRecordAction();
}

void CsoundQt::updateRecordAction()
{
    if (recAct == nullptr)
        return;
    DocumentPage *page = getCurrentDocumentPage();
    const bool udo = page != nullptr && isUdoFile(page->getFileName());
    const bool running = page != nullptr && page->isRunning();
    const bool enabled = running && !udo && !m_fullKiosk;
    if (!enabled && recAct->isChecked()) {
        QSignalBlocker blocker(recAct);
        recAct->setChecked(false);
    }
    recAct->setEnabled(enabled);
    rebuildRecordShortcutGuards(!enabled && !udo && !m_fullKiosk);
}

void CsoundQt::rebuildRecordShortcutGuards(bool install)
{
    qDeleteAll(m_recordShortcutGuards);
    m_recordShortcutGuards.clear();
    m_recordShortcutSequences.clear();
    if (!install || recAct == nullptr)
        return;
    for (const QKeySequence &sequence : recAct->shortcuts()) {
        if (sequence.isEmpty())
            continue;
        if (sequence.count() == 1)
            m_recordShortcutSequences.append(sequence);
        auto *guard = new QShortcut(sequence, this);
        guard->setContext(Qt::ApplicationShortcut);
        connect(guard, &QShortcut::activated,
                this, &CsoundQt::showRecordingRequiresPerformance);
        m_recordShortcutGuards.append(guard);
    }
}

void CsoundQt::showRecordingRequiresPerformance()
{
    QWidget *context = QApplication::activeWindow();
    if (context == nullptr)
        context = this;
    Notification::showTransient(
                context, tr("Recording is only enabled during performance"), 3500);
}

void CsoundQt::applyFullKioskRestrictions()
{
    if (!m_fullKiosk)
        return;

    // Help is not part of a kiosk application, even if a saved dock layout
    // restored the panel as visible.
    if (helpPanel != nullptr) {
        helpPanel->hide();
        if (showHelpAct != nullptr) {
            QSignalBlocker blocker(showHelpAct);
            showHelpAct->setChecked(false);
        }
    }

    // Only the widget window and the settings dialog may be used. Disable every
    // main-window action that could open a file or dialog, activate the hidden
    // editor, or open the help panel. The widget window owns the performance
    // shortcuts (Run/Stop/Pause), Configuration and Close; an application
    // shortcut on a hidden main window is not active anyway.
    for (QAction *action : std::as_const(m_keyActions)) {
        if (action != nullptr && action != toggleWidgetKeyboardShortcutsOverlayAct)
            action->setEnabled(false);
    }
}

void CsoundQt::updateFileTypeActions()
{
    DocumentPage *page = getCurrentDocumentPage();
    const QString fileName = page ? page->getFileName() : QString();
    const bool udo = isUdoFile(fileName);
    const bool orc = isOrcFile(fileName);
    const bool sco = fileName.endsWith(".sco"_L1, Qt::CaseInsensitive);

    const QList<QAction *> performActions{
        runAct, runTermAct, pauseAct, renderAct, recAct, stopAct
    };
    for (QAction *action : performActions) {
        if (action != recAct)
            action->setEnabled(!udo);
    }
    updateRecordAction();

    // Switching works in both directions; conversion is for .orc only.
    if (switchOrcScoAct != nullptr)
        switchOrcScoAct->setEnabled(orc || sco);
    if (convertToCsdAct != nullptr)
        convertToCsdAct->setEnabled(orc);
    if (toggleWidgetOnlyAct != nullptr)
        toggleWidgetOnlyAct->setEnabled(!m_fullKiosk);
    if (toggleWidgetsDockAct != nullptr)
        toggleWidgetsDockAct->setEnabled(!m_fullKiosk);
    if (embeddedFilesAct != nullptr) {
        // <CsFileB> belongs to the CSD format; an unsaved page is a CSD.
        embeddedFilesAct->setEnabled(fileName.isEmpty()
                || fileName.endsWith(".csd"_L1, Qt::CaseInsensitive));
    }

    // A disabled QAction also disables its shortcut, so the normal shortcut
    // never fires for a .udo. Install replacements for exactly those key
    // sequences that explain why nothing happened. Rebuilding them here also
    // picks up shortcut changes from the configuration dialog.
    qDeleteAll(m_udoShortcutGuards);
    m_udoShortcutGuards.clear();
    m_udoShortcutSequences.clear();
    if (!udo) {
        if (m_fullKiosk)
            applyFullKioskRestrictions();
        return;
    }

    QSet<QString> seen;
    for (QAction *action : performActions) {
        const QList<QKeySequence> sequences = action->shortcuts();
        for (const QKeySequence &sequence : sequences) {
            if (sequence.isEmpty())
                continue;
            const QString key = sequence.toString(QKeySequence::PortableText);
            if (seen.contains(key))
                continue;
            seen.insert(key);
            if (sequence.count() == 1)
                m_udoShortcutSequences.append(sequence);
            auto *guard = new QShortcut(sequence, this);
            guard->setContext(Qt::ApplicationShortcut);
            connect(guard, &QShortcut::activated,
                    this, &CsoundQt::showUdoNotRunnable);
            m_udoShortcutGuards.append(guard);
        }
    }
    if (m_fullKiosk)
        applyFullKioskRestrictions();
}

void CsoundQt::switchOrcSco()
{
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;
    const QFileInfo sourceInfo(page->getFileName());
    const QString sourceName = sourceInfo.fileName();
    QString targetExtension;
    if (isOrcFile(sourceName))
        targetExtension = ".sco"_L1;
    else if (sourceName.endsWith(".sco"_L1, Qt::CaseInsensitive))
        targetExtension = ".orc"_L1;
    else
        return;

    const QString targetName = sourceInfo.completeBaseName() + targetExtension;
    const QString targetFileName =
            QDir(sourceInfo.absolutePath()).filePath(targetName);
    if (!QFile::exists(targetFileName)) {
        Notification::showTransient(this,
            tr("No corresponding %1 found in %2")
                    .arg(targetName, sourceInfo.absolutePath()),
            5000);
        return;
    }

    const int openIndex = isOpen(targetFileName);
    if (openIndex != -1) {
        documentTabs->setCurrentIndex(openIndex);
        return;
    }
    loadFile(targetFileName);
    // Opening a lone .orc or .sco also opens its companion (and therefore
    // switches to it). The action's purpose is the opposite, so select the
    // requested file again once loading has settled.
    const int loadedIndex = isOpen(targetFileName);
    if (loadedIndex != -1 && loadedIndex != documentTabs->currentIndex())
        documentTabs->setCurrentIndex(loadedIndex);
}

void CsoundQt::convertToCsd()
{
    DocumentPage *page = getCurrentDocumentPage();
    if (page == nullptr)
        return;
    const QFileInfo orcInfo(page->getFileName());
    if (!isOrcFile(orcInfo.fileName()))
        return;

    const QString directory = orcInfo.absolutePath();
    const QString baseName = orcInfo.completeBaseName();
    const QString scoreFileName =
            QDir(directory).filePath(baseName + ".sco"_L1);
    const QString destination =
            QDir(directory).filePath(baseName + ".csd"_L1);

    QString orchestra = page->getBasicText();
    if (!orchestra.isEmpty() && !orchestra.endsWith('\n'_L1))
        orchestra += '\n'_L1;

    QString score;
    const int scoreOpenIndex = isOpen(scoreFileName);
    if (scoreOpenIndex != -1) {
        // Prefer the editor state so unsaved score edits end up in the .csd.
        score = documentPages[scoreOpenIndex]->getBasicText();
    }
    else if (QFile::exists(scoreFileName)) {
        score = readUtf8TextFile(scoreFileName);
    }
    if (!score.isEmpty() && !score.endsWith('\n'_L1))
        score += '\n'_L1;

    const int openIndex = isOpen(destination);
    if (QFile::exists(destination)) {
        QString message = tr("%1 already exists. Overwrite it?").arg(destination);
        if (openIndex != -1 && documentPages[openIndex]->isModified())
            message += u"\n\n"_s
                    + tr("The open .csd has unsaved changes that will be discarded.");
        if (QMessageBox::question(this, tr("Convert to .csd"), message,
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
    }

    QString csd = u"<CsoundSynthesizer>\n<CsOptions>\n</CsOptions>\n"
                  "<CsInstruments>\n"_s;
    csd += orchestra;
    csd += u"</CsInstruments>\n<CsScore>\n"_s;
    csd += score;
    csd += u"</CsScore>\n</CsoundSynthesizer>\n"_s;

    QSaveFile file(destination);
    if (!file.open(QFile::WriteOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Convert to .csd"),
                             tr("Cannot write file %1:\n%2.")
                             .arg(destination, file.errorString()));
        return;
    }
    const QByteArray utf8 = csd.toUtf8();
    if (file.write(utf8) != utf8.size() || !file.commit()) {
        QMessageBox::warning(this, tr("Convert to .csd"),
                             tr("Cannot write file %1:\n%2.")
                             .arg(destination, file.errorString()));
        return;
    }

    // The write is ours: keep the file watcher from treating it as an external
    // change, and make sure an already open .csd is refreshed in place.
    m_selfSavedPaths.insert(destination);
    m_fileWatcher->addPath(destination);
    if (openIndex != -1) {
        DocumentPage *target = documentPages[openIndex];
        target->loadTextString(csd);
        target->setModified(false);
        documentTabs->setCurrentIndex(openIndex);
    }
    else {
        loadFile(destination);
    }
    Notification::showTransient(this,
            tr("Converted %1 to %2").arg(orcInfo.fileName(), destination), 4000);
}

void CsoundQt::setTabTextForPage(int index, const QString &fileName)
{
    if (index < 0 || index >= documentPages.size())
        return;
    QString shownName;
    if (fileName.isEmpty()) {
        DocumentPage *page = documentPages.value(index);
        shownName = (page && !page->getTemporaryName().isEmpty())
                ? page->getTemporaryName() : u"untitled.csd"_s;
    } else {
        shownName = strippedName(fileName);
    }
    documentTabs->setTabText(index, shownName);
    const QString toolTip = fileName.isEmpty()
            ? QString()
            : (fileName.startsWith(":/"_L1)
               ? fileName : QFileInfo(fileName).absoluteFilePath());
    documentTabs->setTabToolTip(index, toolTip);
    updateTabText(index);
}

void CsoundQt::setCurrentFile(const QString &fileName)
{
    QString shownName;
    if (fileName.isEmpty()) {
        DocumentPage *page = getCurrentDocumentPage();
        if (page && !page->getTemporaryName().isEmpty())
            shownName = page->getTemporaryName();
        else
            shownName = "untitled.csd";
    } else {
        shownName = strippedName(fileName);
    }

    updateWindowTitle();
    documentTabs->setTabText(curPage, shownName);
    // The tab label shows only the file name; the tooltip has the full path.
    // Resource paths (" :/examples/...") are already complete and must not be
    // turned into a filesystem path.
    QString toolTip;
    if (!fileName.isEmpty()) {
        toolTip = fileName.startsWith(":/"_L1)
                ? fileName : QFileInfo(fileName).absoluteFilePath();
    }
    documentTabs->setTabToolTip(curPage, toolTip);
    updateTabText(curPage);
    updateFileTypeActions();
    //  updateWidgets();
}

void CsoundQt::updateWindowTitle()
{
    QString shownName;
    if (curPage >= 0 && curPage < documentPages.size()) {
        DocumentPage *page = documentPages.at(curPage);
        if (page != nullptr) {
            if (page->getFileName().isEmpty()) {
                shownName = page->getTemporaryName().isEmpty()
                        ? u"untitled.csd"_s : page->getTemporaryName();
            } else {
                shownName = strippedName(page->getFileName());
            }
        }
    }

    if (m_options->includeActiveFileInTitle && !shownName.isEmpty()) {
        setWindowTitle(tr("%1[*] - %2").arg(shownName).arg(tr("CsoundQt")));
    } else {
        // Keep the modified marker, but leave the file out of the title.
        setWindowTitle(tr("CsoundQt[*]"));
    }
}

QString CsoundQt::strippedName(const QString &fullFileName)
{
    return QFileInfo(fullFileName).fileName();
}

static QString shellQuoteArg(const QString &arg)
{
#ifdef Q_OS_WIN32
    if (arg.contains(' '_L1) || arg.contains('"'_L1)) {
        QString quoted = arg;
        quoted.replace('"'_L1, "\\\""_L1);
        return '"'_L1 + quoted + '"'_L1;
    }
    return arg;
#else
    static const QString safe = QStringLiteral(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_@%+=:,./-");
    bool needsQuote = false;
    for (const QChar c : arg) {
        if (!safe.contains(c)) {
            needsQuote = true;
            break;
        }
    }
    if (!needsQuote)
        return arg;
    QString quoted = arg;
    quoted.replace('\''_L1, "'\\''"_L1);
    return '\''_L1 + quoted + '\''_L1;
#endif
}

QString CsoundQt::generateScript(bool realtime, QString tempFileName, QString executable)
{
#ifndef Q_OS_WIN32
    QString script = "#!/bin/sh\n";
#else
    QString script = "";
#endif
    QString cmdLine = "";
    // Only OPCODEDIR left here as it must be present before csound initializes
    // The problem is that it can't be passed when using the API...

    if (m_options->opcode7dir64Active)
        script += "export OPCODE7DIR64=" + m_options->opcode7dir64 + "\n";

#ifndef Q_OS_WIN32
    script += "cd " + QFileInfo(documentPages[curPage]->getFileName()).absolutePath() + "\n";
#else
    QString script_cd = "@pushd " + QFileInfo(documentPages[curPage]->getFileName()).absolutePath() + "\n";
    script_cd.replace("/", "\\");
    script += script_cd;
#endif

    if (executable.isEmpty()) {

        //test if csound is present in the same folder as CsoundQt, then Csound is bundled. Try to copy it to temporary location and run it from there
        // TODO: condition on csound.exe for windows, don't copy but set
#ifdef Q_OS_WIN32
        QString csoundExecutable = "/csound.exe";
#else
        QString csoundExecutable = "/csound";
#endif
        if (QFile::exists(initialDir+csoundExecutable) && !initialDir.startsWith("/usr")) { // if starts with /usr then probably normal install on Linux
            qDebug() << "Using bundled Csound to run in terminal";
            cmdLine = "\"" + initialDir+csoundExecutable + "\" ";
        } else {
            cmdLine = m_options->csoundExecutable+ " ";
        }
        qDebug()<<"Command line: " << cmdLine;
        m_options->rt = realtime;
        const QStringList flags = m_options->generateCmdLineFlagsList();
        for (const QString &flag : flags)
            cmdLine += shellQuoteArg(flag) + " ";
    }
    else {
        cmdLine = executable + " ";
    }

    if (tempFileName == ""){
        QString fileName = documentPages[curPage]->getFileName();
        if (documentPages[curPage]->getCompanionFileName() != "") {
            QString companionFile = documentPages[curPage]->getCompanionFileName();
            if (fileName.endsWith(".orc"))
                cmdLine += "\""  + fileName
                        + "\" \""+ companionFile + "\" ";
            else
                cmdLine += "\""  + companionFile
                        + "\" \""+ fileName + "\" ";
        }
        else if (fileName.endsWith(".csd",Qt::CaseInsensitive)) {
            cmdLine += "\""  + fileName + "\" ";
        }
    }
    else {
        cmdLine += "\""  + tempFileName + "\" ";
    }
    //  cmdLine += m_options->generateCmdLineFlags();
    script += "echo \"" + cmdLine + "\"\n";
    script += cmdLine + "\n";

#ifndef Q_OS_WIN32
    script += "echo \"\nPress return to continue\"\n";
    script += "dummy_var=\"\"\n";
    script += "read dummy_var\n";
    script += "rm $0\n";
#else
    script += "@echo.\n";
    script += "@pause\n";
    script += "@exit\n";
#endif
    return script;
}

void CsoundQt::getCompanionFileName()
{
    QString fileName = "";
    QDialog dialog(this);
    dialog.resize(400, 200);
    dialog.setModal(true);
    QPushButton *button = new QPushButton(tr("Ok"));

    connect(button, SIGNAL(released()), &dialog, SLOT(accept()));

    QSplitter *splitter = new QSplitter(&dialog);
    QListWidget *list = new QListWidget(&dialog);
    QCheckBox *checkbox = new QCheckBox(tr("Do not ask again"), &dialog);
    splitter->addWidget(list);
    splitter->addWidget(checkbox);
    splitter->addWidget(button);
    splitter->resize(400, 200);
    splitter->setOrientation(Qt::Vertical);
    QString extensionComplement = "";
    if (documentPages[curPage]->getFileName().endsWith(".orc"))
        extensionComplement = ".sco";
    else if (documentPages[curPage]->getFileName().endsWith(".sco"))
        extensionComplement = ".orc";
    else if (documentPages[curPage]->getFileName().endsWith(".udo"))
        extensionComplement = ".csd";
    else if (documentPages[curPage]->getFileName().endsWith(".inc"))
        extensionComplement = ".csd";

    for (int i = 0; i < documentPages.size(); i++) {
        QString name = documentPages[i]->getFileName();
        if (name.endsWith(extensionComplement))
            list->addItem(name);
    }
    QList<QListWidgetItem *> itemList = list->findItems(
                documentPages[curPage]->getCompanionFileName(),
                Qt::MatchExactly);
    if (itemList.size() > 0)
        list->setCurrentItem(itemList[0]);
    dialog.exec();
    QListWidgetItem *item = list->currentItem();
    if (!item) {
        qDebug() << "Empty list. Create empty score file";
        QString companion = "";
        if (documentPages[curPage]->getFileName().endsWith(".orc")) {
            // create an empty score file to run the orchestra scorelessly
            companion = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/empty.sco";
            QFile f(companion); // does it create it here
            f.open(QIODevice::ReadWrite | QIODevice::Text);
            f.close();
            qDebug() << "Created empty score file as companion: " << companion;
        }
        documentPages[curPage]->setCompanionFileName(companion);
        return;
    }
    QString itemText = item->text();
    if (checkbox->isChecked())
        documentPages[curPage]->askForFile = false;
    documentPages[curPage]->setCompanionFileName(itemText);
    for (int i = 0; i < documentPages.size(); i++) {
        if (documentPages[i]->getFileName() == documentPages[curPage]->getCompanionFileName()
                && !documentPages[i]->getFileName().endsWith(".csd")) {
            documentPages[i]->setCompanionFileName(documentPages[curPage]->getFileName());
            documentPages[i]->askForFile = documentPages[curPage]->askForFile;
            break;
        }
    }
}

void CsoundQt::setWidgetPanelGeometry()
{
    // Only a floating panel owns its geometry. When docked, QMainWindow lays
    // the panel out; calling setGeometry() here would move it to the document's
    // saved panel coordinates for one frame before the dock layout snaps it
    // back, which shows up as a flash at the top-left of the main window when
    // switching document tabs.
    if (!widgetPanel->isFloating())
        return;
    QRect geometry = documentPages[curPage]->getWidgetLayoutOuterGeometry();
    if (geometry.width() <= 0 || geometry.width() > 4096) {
        geometry.setWidth(400);
        qDebug() << "Warning: width invalid.";
    }
    if (geometry.height() <= 0 || geometry.height() > 4096) {
        geometry.setHeight(300);
        qDebug() << "Warning: height invalid.";
    }
    if (geometry.x() < 0 || geometry.x() > 4096) {
        geometry.setX(20);
        qDebug() << "Warning: X position invalid.";
    }
    if (geometry.y() < 0 || geometry.y() > 4096) {
        geometry.setY(0);
        qDebug() << "Warning: Y position invalid.";
    }
    //	qDebug() << "geom " << widgetPanel->geometry() << " frame " << widgetPanel->frameGeometry();
    widgetPanel->setGeometry(geometry);
}

int CsoundQt::isOpen(QString fileName)
{
    int open = -1;
    int i = 0;
    for (i = 0; i < documentPages.size(); i++) {
        if (documentPages[i]->getFileName() == fileName) {
            open = i;
            break;
        }
    }
    return open;
}


QString CsoundQt::setDocument(int index)
{
    QString name = QString();
    if (index < documentTabs->count() && index >= 0) {
        documentTabs->setCurrentIndex(index);
        name = documentPages[index]->getFileName();
    }
    return name;
}

void CsoundQt::insertText(QString text, int index, int section)
{
    if (index == -1) {
        index = curPage;
    }
    if (section == -1) {
        if (index < documentTabs->count() && index >= 0) {
            documentPages[index]->insertText(text);
        }
    }
    else {
        qDebug() << "Not implemented for sections";
    }
}

void CsoundQt::setCsd(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setBasicText(text);
    }
}

void CsoundQt::setFullText(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setFullText(text);
    }
}

void CsoundQt::setOrc(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setOrc(text);
    }
}

void CsoundQt::setSco(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setSco(text);
    }
}

void CsoundQt::setWidgetsText(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setWidgetsText(text);
    }
}

void CsoundQt::setPresetsText(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setPresetsText(text);
    }
}

void CsoundQt::setOptionsText(QString text, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setOptionsText(text);
    }
}

int CsoundQt::getDocument(QString name)
{
    int index = curPage;
    if (!name.isEmpty()) {
        index = -1;
        for (int i = 0; i < documentPages.size(); i++) {
            QString fileName = documentPages[i]->getFileName();
            QString relName = fileName.mid(fileName.lastIndexOf("/")+1);
            if (name == fileName  || name == relName  ) {
                index = i;
                break;
            }
        }
    }
    return index;
}

QString CsoundQt::getTheme()
{
    return m_options->theme;
}

QString CsoundQt::getSelectedText(int index, int section)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getSelectedText(section);
    }
    return text;
}

QString CsoundQt::getCsd(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getBasicText();
    }
    return text;
}

QString CsoundQt::getFullText(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getFullText();
    }
    return text;
}

QString CsoundQt::getOrc(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getOrc();
    }
    return text;
}

QString CsoundQt::getSco(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getSco();
    }
    return text;
}

QString CsoundQt::getWidgetsText(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getWidgetsText();
    }
    return text;
}

QString CsoundQt::getSelectedWidgetsText(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getSelectedWidgetsText();
    }
    return text;
}

QString CsoundQt::getPresetsText(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getPresetsText();
    }
    return text;
}

QString CsoundQt::getOptionsText(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getOptionsText();
    }
    return text;
}

QString CsoundQt::getFileName(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getFileName();
    }
    return text;
}

QString CsoundQt::getFilePath(int index)
{
    QString text = QString();
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        text = documentPages[index]->getFilePath();
    }
    return text;
}



void CsoundQt::setChannelValue(QString channel, double value, int index)
{

    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setChannelValue(channel, value);
    }
}

double CsoundQt::getChannelValue(QString channel, int index)
{
    double value = 0.0;
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        value = documentPages[index]->getChannelValue(channel);
    }
    return value;
}

void CsoundQt::setChannelString(QString channel, QString value, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setChannelString(channel, value);
    }
}

QString CsoundQt::getChannelString(QString channel, int index)
{
    QString value = "";
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        value = documentPages[index]->getChannelString(channel);
    }
    return value;
}

void CsoundQt::setWidgetProperty(QString widgetid, QString property, QVariant value, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        documentPages[index]->setWidgetProperty(widgetid, property, value);
    }
}

QVariant CsoundQt::getWidgetProperty(QString widgetid, QString property, int index)
{
    QVariant value;
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        value = documentPages[index]->getWidgetProperty(widgetid, property);
    }
    return value;
}


QString CsoundQt::createNewLabel(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewLabel(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewDisplay(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewDisplay(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewScrollNumber(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewScrollNumber(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewLineEdit(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewLineEdit(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewSpinBox(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewSpinBox(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewSlider(int x, int y, QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewSlider(x,y, channel);
    }
    return QString();
}

QString CsoundQt::createNewButton(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewButton(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewKnob(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewKnob(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewCheckBox(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewCheckBox(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewMenu(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewMenu(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewMeter(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewMeter(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewConsole(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewConsole(x,y,channel);
    }
    return QString();
}

QString CsoundQt::createNewScope(int x , int y , QString channel, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->createNewScope(x,y,channel);
    }
    return QString();
}

QStringList CsoundQt::getWidgetUuids(int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->getWidgetUuids();
    }
    return QStringList();
}

QStringList CsoundQt::listWidgetProperties(QString widgetid, int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->listWidgetProperties(widgetid);
    }
    return QStringList();
}

bool CsoundQt::destroyWidget(QString widgetid,int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->destroyWidget(widgetid);
    }
    return false;
}


CsoundEngine *CsoundQt::getEngine(int index)
{
    if (index == -1) {
        index = curPage;
    }
    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->getEngine();
    }
    else {
        return NULL;
    }
}

bool CsoundQt::startServer()
{
    m_server->removeServer("csoundqt"); // for any case, if socket was not cleard due crash before
    return m_server->listen("csoundqt");
}

#if defined(CSQT_QTHTML)
void CsoundQt::updateHtmlView()
{
    QString htmlText = documentPages[curPage]->getHtmlText();
    if (!htmlText.isEmpty()) {
        ///csoundHtmlView->setCsoundEngine(getEngine(curPage));
        csoundHtmlView->load(documentPages[curPage]);
    } else {
        csoundHtmlView->clear();
    }
}
#endif


void CsoundQt::loadPreset(int preSetIndex, int index) {
    if (index == -1) {
        index = curPage;
    }

    if (index < documentTabs->count() && index >= 0) {
        return documentPages[index]->loadPreset(preSetIndex);
    }
    else {
        return;
    }
}

void CsoundQt::gotoLineDialog() {
    if (DocumentView *view = activeEditorView())
        view->gotoLineDialog();
}

void CsoundQt::goToSource() {
    auto doc = this->getCurrentDocumentPage();
    if (doc == nullptr)
        return;
    doc->goToSourceAtCursor();
}

void CsoundQt::goToAnything()
{
    if (DocumentPage *page = getCurrentDocumentPage())
        page->showGoToAnything();
}

void CsoundQt::openFileAtLine(const QString &path, int line, int column)
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    // A file that is already open is shown in its own tab, so the definition
    // is reached without loading a second copy of it.
    for (int i = 0; i < documentPages.size(); ++i) {
        DocumentPage *page = documentPages.at(i);
        const QString pagePath = QFileInfo(page->getFileName()).canonicalFilePath();
        if (!pagePath.isEmpty() && pagePath == canonical) {
            documentTabs->setCurrentIndex(i);
            page->jumpToDefinition(line, column);
            return;
        }
    }
    const int index = loadFile(path, false);
    if (index < 0 || index >= documentPages.size())
        return;
    documentPages[index]->jumpToDefinition(line, column);
}
