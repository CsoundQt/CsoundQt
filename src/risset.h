#ifndef RISSET_H
#define RISSET_H

#include <QString>
#include <QVector>
#include <QJsonDocument>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include "opentryparser.h"

enum class RissetError { Ok, Error, HtmlError, RissetNotInstalled };


class Risset
{
public:
    Risset();

    // User-writable CsoundQt data root and the managed plugin installation
    // locations used by the Plugins window.
    static QDir userDataRoot();
    static QDir pluginRootDir();
    static QDir pluginBinDir();
    static QDir pluginToolDir();
    static QDir pluginPythonDir();
    static QString localRissetExecutable();
    static QString executableSuffix();
    // True if path refers to the executables installed by CsoundQt under
    // pluginRootDir(), as opposed to an existing system/PATH installation.
    static bool isManagedExecutable(const QString &path);
    // True when CsoundQt has its own risset installation under pluginRootDir()
    // (as opposed to a separate risset found on PATH).
    static bool hasManagedRissetInstallation();
    // Remove only the CsoundQt-managed risset installation: managed executable,
    // tool environment, managed Python environment and uv installed by
    // CsoundQt. Installed plugins and user-installed risset are left untouched.
    static bool removeManagedRissetInstallation();
    // CsoundQt requires this risset version or newer. Older installations are
    // treated as broken and are replaced by the installer.
    static QString minimumVersionString();
    static bool isSupportedVersion(const QString &version);
    // Starting with risset 4.3.2, makedocs accepts --split-index and
    // --sidebar hidden.
    static QString documentationOptionsVersionString();
    static bool supportsDocumentationOptions(const QString &version);
    static QStringList documentationArguments(const QString &version);

    // Qt's TLS configuration and the external download tools available for the
    // uv installer fallback. Used by the Plugins window and the self-test
    // report so that a broken Qt TLS backend can be diagnosed from a report.
    static QString networkDiagnostics();

    // Environment for risset child processes. It removes user-wide Python
    // variables and communicates CsoundQt's Csound version through
    // LIBCSOUND_VERSION, so risset does not have to locate libcsound or use
    // ctypes just to query its version.
    static QProcessEnvironment processEnvironment();

    QString htmlManpage(QString opcodeName);
    RissetError generateDocumentation(std::function<void(int)> callback=nullptr);
    RissetError generateOpcodesXml();

    bool downloadDocumentation();
    QString findHtmlDocumentation();
    QString markdownManpage(QString opcodeName);
    void cleanupProcesses();
    void markOpcodeTree(OpEntryParser *tree);
    // One opcode in the scanned text and the 1-based line it was found on.
    struct OpcodeLocation {
        QString opcode;
        int line = 0;
    };
    // The plugin and the opcodes in the text that require it. Each opcode is
    // listed once, at its first occurrence.
    struct PluginUsage {
        QString plugin;
        QVector<OpcodeLocation> opcodes;
    };
    // Plugins whose opcodes appear in Csound source text, with where they were
    // found. Uses the opcode-to-plugin table, which comes from
    // "risset info --full" when risset is installed and from the bundled opcode
    // map otherwise. Comments and string literals are ignored, as are UDOs
    // defined in the text.
    QVector<PluginUsage> pluginUsagesInText(const QString &text) const;
    QString defaultOpcodesXmlPath() { return rissetRoot.filePath("opcodes.xml"); }

    bool isInstalled = false;
    QString rissetVersion;
    // Path of the executable that was detected (managed install or PATH).
    QString executablePath() const { return m_rissetPath; }
    // Raw JSON printed by "risset info --full".
    QString infoText() const { return m_infoText; }
    // Human-readable reason why detection failed, for the diagnostics report.
    QString detectionError() const { return m_detectionError; }
    QDir rissetRoot;
    QString rissetOpcodesXml;
    QDir rissetHtmlDocs;
    QDir rissetDocsRepoPath;
    QDir rissetManpages;
    QStringList installedPlugins;
    QDir csoundqtDataRoot;
    QStringList opcodeNames;                     // list of all opcodes (not installed opcodes might be excluded)
    QHash<QString, bool> pluginInstalled;        // maps plugin to installed status
    QHash<QString, bool> pluginAvailable;         // binary supports this platform/Csound
    QHash<QString, QString> opcodeToPlugin;      // maps an opcode to its plugin
    QHash<QString, QStringList> pluginOpcodes;   // list of opcodes per plugin


private:
    QString m_infoText;
    QString m_detectionError;
    QString m_rissetPath;
    bool opcodeIndexDone;
    QList<QProcess*> runningProcesses;

    void initIndex();
    // Fill opcodeToPlugin from the opcode map compiled into CsoundQt. Used
    // when risset is not installed, so missing plugins can still be detected.
    void loadBundledOpcodeMap();


};

#endif // RISSET_H
