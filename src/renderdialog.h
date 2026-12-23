#ifndef RENDERDIALOG_H
#define RENDERDIALOG_H

#include <QDialog>
#include <QString>

namespace Ui {
class RenderDialog;
}

class ConfigLists;
class QPushButton;

// Options for one offline render. The dialog remembers the last choices, so
// this doubles as its persistent state; CsoundQt saves and loads it with the
// other settings.
class RenderDialog : public QDialog
{
    Q_OBJECT

public:
    struct Settings
    {
        int fileType = 0;                     // Index into renderFileTypeNames (wave).
        QString sampleFormat = QStringLiteral("float");
        int sampleRate = 0;                   // 0 = the orchestra's sr.
        bool ksmpsActive = false;             // false: leave ksmps to Csound.
        int ksmps = 0;                        // Value shown when the box is checked.
        bool disableDisplays = true;
        bool ignoreCsOptions = false;         // Ignore the document's <CsOptions>.
        bool noSound = false;                 // Render with --nosound.
        // Render only this many seconds (0: use the score as it is). This is
        // a per-render choice and is not remembered.
        double duration = 0.0;
    };

    explicit RenderDialog(ConfigLists *configLists, QWidget *parent = nullptr);
    ~RenderDialog();

    // Sets the values shown in the dialog. Call before exec().
    void setSettings(const Settings &settings);
    // The values currently shown. Only meaningful after exec() returned
    // Accepted.
    Settings settings() const;

    // The duration the score asks for, shown next to "Score Duration".
    // Undefined is displayed when it cannot be known from the score.
    void setScoreDuration(bool defined, double seconds);
    double duration() const;

    // The output file, with forward slashes. Changing the file type retypes
    // its extension while the dialog is open.
    void setFileName(const QString &fileName);
    QString fileName() const;

    // The document already carries --nosound/-n in its options. The dialog
    // starts with Disable Sound Output checked and Filename disabled, but the
    // checkbox stays enabled so the user can override it.
    void setDocumentNoSound(bool noSound);
    bool overridingDocumentNoSound() const;

public slots:
    void accept() override;

private:
    void populateFileTypes();
    void populateSampleFormats(const QString &preferredFlag);
    void updateFileType(int fileType);
    void retypeFileName(int fileType);
    void browse();
    void updateKsmpsEnabled();
    void updateFileNameEnabled();
    void updateStartEnabled();

    Ui::RenderDialog *ui = nullptr;
    bool m_documentHasNoSound = false;
    ConfigLists *m_configLists = nullptr;
    QPushButton *m_startButton = nullptr;
};

#endif // RENDERDIALOG_H
