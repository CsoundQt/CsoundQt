#include <QtTest>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <cstdio>

#include "risset.h"

using namespace Qt::StringLiterals;

class TestRisset : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pluginPaths();
    void managedRissetInstallation();
    void networkDiagnostics();
    void rissetEnvironment();
    void versionRequirement();
    void documentationOptions();
    void missingRissetDoesNotInvokePython();
    void detectsRissetScript();
    void rejectsOldRisset();
    void prefersManagedRisset();
    void generatesOpcodesXml();
    void bundledOpcodeMap();
    void pluginUsagesInText();

private:
    QString installFakeExecutable(const QString &directory,
                                  const QString &name,
                                  const QString &version,
                                  const QString &opcodesPath);
    void useFakePath(const QString &directory);
    QTemporaryDir m_home;
    QTemporaryDir m_emptyBin;
    QString m_originalPath;
};

void TestRisset::initTestCase()
{
    QVERIFY(m_home.isValid());
    QVERIFY(m_emptyBin.isValid());

    // Risset's plugin installation lives under the user's CsoundQt data root.
    // Redirect that root to the temporary directory, and keep PATH free of a
    // real risset installation.
    m_originalPath = qEnvironmentVariable("PATH");
    qputenv("HOME", m_home.path().toUtf8());
    qputenv("LOCALAPPDATA", m_home.path().toUtf8());
    qputenv("PATH", m_emptyBin.path().toUtf8());

    // Remove a fake managed risset left behind by an interrupted earlier run.
    QDir managed(Risset::pluginBinDir().absolutePath());
    managed.remove(u"risset"_s + Risset::executableSuffix());
    managed.remove(u"risset-json.txt"_s);
    managed.remove(u"opcodes.xml"_s);
}

QString TestRisset::installFakeExecutable(const QString &directory,
                                          const QString &name,
                                          const QString &version,
                                          const QString &opcodesPath)
{
    QDir().mkpath(directory);
    const QString target = QDir(directory).filePath(name + Risset::executableSuffix());
    QFile::remove(target);
    if (!QFile::copy(QCoreApplication::applicationFilePath(), target))
        return {};
    QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner
                          | QFile::ExeOwner | QFile::ReadGroup
                          | QFile::ExeGroup | QFile::ReadOther
                          | QFile::ExeOther);

    // The fake executable reads this file when invoked as "risset info --full".
    // Each directory has its own copy, which lets the managed/path preference
    // test distinguish the two installations.
    const QString payload = QStringLiteral(
                "{\"version\":\"%1\",\"rissetroot\":\"%2\","
                "\"htmldocs\":\"%2\",\"opcodesxml\":\"%3\","
                "\"plugins\":{}}")
            .arg(version, directory, opcodesPath);
    QFile json(QDir(directory).filePath(u"risset-json.txt"_s));
    if (!json.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return {};
    json.write(payload.toUtf8());
    json.close();
    return target;
}

void TestRisset::useFakePath(const QString &directory)
{
    // Keep the original PATH so a copied fake executable still finds Qt's
    // DLLs on Windows, but put the fake directory first so it wins over a real
    // risset that may be installed further down PATH.
    qputenv("PATH", (directory + QDir::listSeparator() + m_originalPath)
            .toUtf8());
}

void TestRisset::pluginPaths()
{
    const QString dataRoot = QDir::cleanPath(Risset::userDataRoot().absolutePath());
    QCOMPARE(QDir::cleanPath(Risset::pluginRootDir().absolutePath()),
             QDir::cleanPath(QDir(dataRoot).filePath("plugins")));
    QCOMPARE(QDir::cleanPath(Risset::pluginBinDir().absolutePath()),
             QDir::cleanPath(QDir(dataRoot).filePath("plugins/bin")));
    QCOMPARE(QDir::cleanPath(Risset::pluginToolDir().absolutePath()),
             QDir::cleanPath(QDir(dataRoot).filePath("plugins/tools")));
    QCOMPARE(QDir::cleanPath(Risset::pluginPythonDir().absolutePath()),
             QDir::cleanPath(QDir(dataRoot).filePath("plugins/python")));

    const QString expected = QDir(Risset::pluginBinDir().absolutePath())
            .filePath(u"risset"_s + Risset::executableSuffix());
    QCOMPARE(QDir::cleanPath(Risset::localRissetExecutable()),
             QDir::cleanPath(expected));
}

void TestRisset::managedRissetInstallation()
{
    auto writeFile = [](const QString &path, const QByteArray &contents) {
        if (!QDir().mkpath(QFileInfo(path).absolutePath()))
            return false;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        return file.write(contents) == contents.size();
    };

    // A user risset on PATH is not a managed installation.
    const QString userRisset = QDir(m_home.path())
            .filePath(u".local/bin/risset"_s + Risset::executableSuffix());
    QVERIFY(writeFile(userRisset, "user risset"));
    QVERIFY(!Risset::hasManagedRissetInstallation());
    QVERIFY(!Risset::isManagedExecutable(userRisset));
    QVERIFY(!Risset::isManagedExecutable(QString()));

    const QString managedExecutable = Risset::localRissetExecutable();
    QVERIFY(writeFile(managedExecutable, "managed risset"));
    QVERIFY(Risset::isManagedExecutable(managedExecutable));
    QVERIFY(!Risset::isManagedExecutable(userRisset));
    const QDir toolDir(Risset::pluginToolDir().filePath(u"risset"_s));
    QVERIFY(writeFile(toolDir.filePath(u"pyvenv.cfg"_s), "home = /tmp"));
    const QDir pythonDir(Risset::pluginPythonDir().absolutePath());
    QVERIFY(writeFile(pythonDir.filePath(u"cpython/bin/python"_s), "python"));
    const QString uv = Risset::pluginBinDir()
            .filePath(u"uv"_s + Risset::executableSuffix());
    QVERIFY(writeFile(uv, "uv"));

    // Files belonging to plugins and to a user risset must survive uninstall.
    const QString pluginFile = Risset::pluginRootDir()
            .filePath(u"plugins64/libkeep.so"_s);
    QVERIFY(writeFile(pluginFile, "plugin"));
    const QString userPlugin = QDir(m_home.path())
            .filePath(u".local/lib/csound/7.0/plugins64/libuser.so"_s);
    QVERIFY(writeFile(userPlugin, "user plugin"));

    QVERIFY(Risset::hasManagedRissetInstallation());
    QVERIFY(Risset::removeManagedRissetInstallation());
    QVERIFY(!QFileInfo::exists(managedExecutable));
    QVERIFY(!toolDir.exists());
    QVERIFY(!pythonDir.exists());
    QVERIFY(!QFileInfo::exists(uv));
    QVERIFY(!Risset::hasManagedRissetInstallation());

    QVERIFY(QFile::exists(pluginFile));
    QVERIFY(QFile::exists(userPlugin));
    QVERIFY(QFile::exists(userRisset));

    // A second removal is a harmless no-op for a user-only installation.
    QVERIFY(Risset::removeManagedRissetInstallation());
    QVERIFY(QFile::exists(userRisset));

    QFile::remove(pluginFile);
    QFile::remove(userPlugin);
    QFile::remove(userRisset);
}

void TestRisset::networkDiagnostics()
{
    const QString text = Risset::networkDiagnostics();
    QVERIFY(text.contains(u"Qt TLS:"_s));
    QVERIFY(text.contains(u"supportsSsl="_s));
    QVERIFY(text.contains(u"library paths:"_s));
    QVERIFY(text.contains(u"curl:"_s));
}

void TestRisset::rissetEnvironment()
{
    qputenv("PYTHONHOME", "/nonexistent");
    qputenv("PYTHONPATH", "/nonexistent");

    const QProcessEnvironment environment = Risset::processEnvironment();
    QCOMPARE(environment.value(u"LIBCSOUND_VERSION"_s), u"7.0"_s);
    QVERIFY(!environment.contains(u"PYTHONHOME"_s));
    QVERIFY(!environment.contains(u"PYTHONPATH"_s));

    qunsetenv("PYTHONHOME");
    qunsetenv("PYTHONPATH");
}

void TestRisset::versionRequirement()
{
    QVERIFY(!Risset::isSupportedVersion(QString()));
    QVERIFY(!Risset::isSupportedVersion(u"nonsense"_s));
    QVERIFY(!Risset::isSupportedVersion(u"3.10.12"_s));
    QVERIFY(!Risset::isSupportedVersion(u"4.1.2"_s));
    QVERIFY(!Risset::isSupportedVersion(u"4.1"_s));
    QVERIFY(Risset::isSupportedVersion(u"4.1.3"_s));
    QVERIFY(Risset::isSupportedVersion(u"4.1.3rc1"_s));
    QVERIFY(Risset::isSupportedVersion(u"4.2.0"_s));
    QVERIFY(Risset::isSupportedVersion(u"risset 4.1.3"_s));
    QVERIFY(Risset::isSupportedVersion(u"v4.2"_s));
}

void TestRisset::documentationOptions()
{
    QVERIFY(!Risset::supportsDocumentationOptions(QString()));
    QVERIFY(!Risset::supportsDocumentationOptions(u"4.3.1"_s));
    QVERIFY(!Risset::supportsDocumentationOptions(u"risset 4.3.1"_s));
    QVERIFY(Risset::supportsDocumentationOptions(u"4.3.2"_s));
    QVERIFY(Risset::supportsDocumentationOptions(u"v4.3.2"_s));
    QVERIFY(Risset::supportsDocumentationOptions(u"4.3.2rc1"_s));
    QVERIFY(Risset::supportsDocumentationOptions(u"4.4.0"_s));

    QCOMPARE(Risset::documentationArguments(u"4.3.1"_s),
             QStringList() << u"makedocs"_s);
    QCOMPARE(Risset::documentationArguments(u"4.3.2"_s),
             QStringList() << u"makedocs"_s << u"--split-index"_s
                           << u"--sidebar"_s << u"hidden"_s);
    QCOMPARE(Risset::documentationArguments(u"5.0"_s),
             QStringList() << u"makedocs"_s << u"--split-index"_s
                           << u"--sidebar"_s << u"hidden"_s);
}

void TestRisset::missingRissetDoesNotInvokePython()
{
    QTemporaryDir bin;
    QVERIFY(bin.isValid());
    const QString opcodes = bin.filePath(u"opcodes.xml"_s);
    QFile opcodesFile(opcodes);
    QVERIFY(opcodesFile.open(QIODevice::WriteOnly));
    opcodesFile.write("<opcodes/>");
    opcodesFile.close();

    // Copy the test binary as a fake python3. If Risset falls back to
    // `python3 -m risset`, the fake executable writes the marker.
    QVERIFY(!installFakeExecutable(bin.path(), u"python3"_s,
                                   u"9.9.9"_s, opcodes).isEmpty());
    qputenv("PATH", bin.path().toUtf8());
    qputenv("CSQT_FAKE_PYTHON", "1");

    Risset risset;
    qunsetenv("CSQT_FAKE_PYTHON");
    QVERIFY(!risset.isInstalled);
    QVERIFY(!QFile::exists(bin.filePath(u"python-called"_s)));
}

void TestRisset::detectsRissetScript()
{
    QTemporaryDir bin;
    QVERIFY(bin.isValid());
    const QString opcodes = bin.filePath(u"opcodes.xml"_s);
    QFile opcodesFile(opcodes);
    QVERIFY(opcodesFile.open(QIODevice::WriteOnly));
    opcodesFile.write("<opcodes/>");
    opcodesFile.close();

    QVERIFY(!installFakeExecutable(bin.path(), u"risset"_s,
                                   u"9.9.9"_s, opcodes).isEmpty());
    useFakePath(bin.path());

    Risset risset;
    QVERIFY(risset.isInstalled);
    QCOMPARE(risset.rissetVersion, u"9.9.9"_s);
}

void TestRisset::rejectsOldRisset()
{
    QTemporaryDir bin;
    QVERIFY(bin.isValid());
    const QString opcodes = bin.filePath(u"opcodes.xml"_s);
    QFile opcodesFile(opcodes);
    QVERIFY(opcodesFile.open(QIODevice::WriteOnly));
    opcodesFile.write("<opcodes/>");
    opcodesFile.close();

    QVERIFY(!installFakeExecutable(bin.path(), u"risset"_s,
                                   u"4.1.2"_s, opcodes).isEmpty());
    useFakePath(bin.path());

    Risset risset;
    QVERIFY(!risset.isInstalled);
    QCOMPARE(risset.rissetVersion, u"4.1.2"_s);
    QVERIFY(risset.detectionError().contains(
                Risset::minimumVersionString()));
}

void TestRisset::prefersManagedRisset()
{
    const QString managedDir = Risset::pluginBinDir().absolutePath();
    QVERIFY(QDir().mkpath(managedDir));
    const QString managedOpcodes = QDir(managedDir).filePath(u"opcodes.xml"_s);
    QFile opcodesFile(managedOpcodes);
    QVERIFY(opcodesFile.open(QIODevice::WriteOnly));
    opcodesFile.write("<opcodes/>");
    opcodesFile.close();

    const QString managed = installFakeExecutable(
                managedDir, u"risset"_s, u"8.8.8"_s, managedOpcodes);
    QVERIFY(!managed.isEmpty());

    QTemporaryDir pathBin;
    QVERIFY(pathBin.isValid());
    QVERIFY(!installFakeExecutable(pathBin.path(), u"risset"_s,
                                   u"9.9.9"_s, managedOpcodes).isEmpty());
    useFakePath(pathBin.path());

    Risset risset;
    QVERIFY(risset.isInstalled);
    QCOMPARE(risset.rissetVersion, u"8.8.8"_s);

    QFile::remove(managed);
    QFile::remove(managedOpcodes);
    QFile::remove(QDir(managedDir).filePath(u"risset-json.txt"_s));
}

void TestRisset::generatesOpcodesXml()
{
    QTemporaryDir bin;
    QVERIFY(bin.isValid());
    const QString opcodes = bin.filePath(u"opcodes.xml"_s);
    QVERIFY(!QFile::exists(opcodes));

    QVERIFY(!installFakeExecutable(bin.path(), u"risset"_s,
                                   u"7.7.7"_s, opcodes).isEmpty());
    useFakePath(bin.path());

    Risset risset;
    QVERIFY(risset.isInstalled);
    QCOMPARE(risset.rissetVersion, u"7.7.7"_s);
    QVERIFY(QFile::exists(opcodes));
    QCOMPARE(risset.rissetOpcodesXml, opcodes);

    // risset 4 expects "dev opcodesxml --outfile PATH". The old argument order
    // is only a fallback for older risset installations.
    QFile argsFile(bin.filePath(u"risset-args.txt"_s));
    QVERIFY(argsFile.open(QIODevice::ReadOnly));
    const QStringList args = QString::fromLocal8Bit(argsFile.readAll())
            .split(u"\n"_s, Qt::SkipEmptyParts);
    QVERIFY2(args.size() >= 5, qPrintable(args.join(u" "_s)));
    QCOMPARE(args.at(0), u"--debug"_s);
    QCOMPARE(args.at(1), u"dev"_s);
    QCOMPARE(args.at(2), u"opcodesxml"_s);
    QCOMPARE(args.at(3), u"--outfile"_s);
    QCOMPARE(args.at(4), opcodes);
}

void TestRisset::bundledOpcodeMap()
{
    // Without risset, the opcode map compiled into CsoundQt still tells which
    // plugin provides each external opcode.
    qputenv("PATH", m_emptyBin.path().toUtf8());
    Risset risset;
    QVERIFY(!risset.isInstalled);
    QVERIFY(!risset.opcodeToPlugin.isEmpty());
    QCOMPARE(risset.opcodeToPlugin.value(u"dict_new"_s), u"klib"_s);
    QCOMPARE(risset.opcodeToPlugin.value(u"poly"_s), u"poly"_s);
    QVERIFY(risset.pluginOpcodes.value(u"klib"_s).contains(u"dict_new"_s));
}

void TestRisset::pluginUsagesInText()
{
    qputenv("PATH", m_emptyBin.path().toUtf8());
    Risset risset;

    const QString csd = uR"(<CsoundSynthesizer>
<CsInstruments>
instr 1
    ; dict_del is only a comment
    // jsfx is only a comment
    /* sndmeta is only a comment */
    Sname = "else pathSplit filereadmeta"
    idict:k = dict_new()
    ijoin:i = findFileInPath("x")
    asig:a = poly(1)
endin
</CsInstruments>
<CsScore>
; filereadmeta is outside the orchestra
i1 0 1
</CsScore>
</CsoundSynthesizer>)"_s;
    const QVector<Risset::PluginUsage> usages =
            risset.pluginUsagesInText(csd);
    QCOMPARE(usages.size(), 3);
    QCOMPARE(usages.at(0).plugin, u"klib"_s);
    QCOMPARE(usages.at(0).opcodes.size(), 1);
    QCOMPARE(usages.at(0).opcodes.first().opcode, u"dict_new"_s);
    QCOMPARE(usages.at(0).opcodes.first().line, 8);
    QCOMPARE(usages.at(1).plugin, u"pathtools"_s);
    QCOMPARE(usages.at(1).opcodes.first().opcode, u"findFileInPath"_s);
    QCOMPARE(usages.at(1).opcodes.first().line, 9);
    QCOMPARE(usages.at(2).plugin, u"poly"_s);
    QCOMPARE(usages.at(2).opcodes.first().opcode, u"poly"_s);
    QCOMPARE(usages.at(2).opcodes.first().line, 10);

    // A UDO defined in the text shadows a plugin opcode with the same name.
    const QString udo = u"opcode poly, a, a\n"
                        "    aout = ain\n"
                        "endop\n"
                        "asig:a = poly(asig)\n"_s;
    QVERIFY(risset.pluginUsagesInText(udo).isEmpty());

    // Typed variables and assignment targets are variables, not opcodes.
    const QString variables = u"instr 1\n"
                              "    accum:k init 0\n"
                              "    accum = accum + 1\n"
                              "    asig:a = oscil(0.5, 440)\n"
                              "endin\n"_s;
    QVERIFY(risset.pluginUsagesInText(variables).isEmpty());

    // Semicolon comments and {{ }} strings are not code either.
    const QString comments = u"instr 1\n"
                             "    accum = 0\n"
                             "    Sname = \"accum\"\n"
                             "    {{ accum }}\n"
                             "endin\n"_s;
    QVERIFY(risset.pluginUsagesInText(comments).isEmpty());

    // Orchestra-only text has no CsInstruments tags to isolate, and repeated
    // uses of one opcode keep only the first line.
    const QString orc = u"/* a\n"
                        "   comment */\n"
                        "asig:a = beosc(440)\n"
                        "asig:a = beosc(220)\n"_s;
    const QVector<Risset::PluginUsage> orcUsages =
            risset.pluginUsagesInText(orc);
    QCOMPARE(orcUsages.size(), 1);
    QCOMPARE(orcUsages.first().plugin, u"beosc"_s);
    QCOMPARE(orcUsages.first().opcodes.size(), 1);
    QCOMPARE(orcUsages.first().opcodes.first().opcode, u"beosc"_s);
    QCOMPARE(orcUsages.first().opcodes.first().line, 3);
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // The test binary doubles as the fake risset/python executable when it is
    // copied into a temporary bin directory. It reads risset-json.txt from its
    // own directory, so each fake installation can report a different version.
    const QFileInfo self(QCoreApplication::applicationFilePath());
    const bool asPython = qEnvironmentVariableIsSet("CSQT_FAKE_PYTHON");
    bool infoCommand = false;
    bool opcodesXmlCommand = false;
    QString outfile;
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "info") == 0)
            infoCommand = true;
        if (qstrcmp(argv[i], "opcodesxml") == 0)
            opcodesXmlCommand = true;
        if (qstrcmp(argv[i], "--outfile") == 0 && i + 1 < argc)
            outfile = QString::fromLocal8Bit(argv[i + 1]);
    }

    // Generating opcodes.xml: write the requested file and remember the
    // argument order, so the test can check that the current risset 4 syntax
    // is used before the legacy fallback.
    if (opcodesXmlCommand) {
        QFile argsFile(QDir(self.absolutePath()).filePath(u"risset-args.txt"_s));
        if (argsFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            for (int i = 1; i < argc; ++i) {
                argsFile.write(argv[i]);
                argsFile.write("\n");
            }
        }
        if (!outfile.isEmpty()) {
            QFile out(outfile);
            if (out.open(QIODevice::WriteOnly | QIODevice::Truncate))
                out.write("<opcodes/>");
        }
        return 0;
    }

    if (asPython) {
        QFile marker(QDir(self.absolutePath()).filePath(u"python-called"_s));
        if (marker.open(QIODevice::WriteOnly | QIODevice::Truncate))
            marker.write("called");
    }
    if (infoCommand || asPython) {
        QFile json(QDir(self.absolutePath()).filePath(u"risset-json.txt"_s));
        if (json.open(QIODevice::ReadOnly)) {
            const QByteArray payload = json.readAll();
            fwrite(payload.constData(), 1, size_t(payload.size()), stdout);
            fflush(stdout);
        }
        return 0;
    }

    TestRisset test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_risset.moc"
