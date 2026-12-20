#ifndef UISCRIPTRUNNER_H
#define UISCRIPTRUNNER_H

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class CsoundQt;
class DocumentPage;
class QPixmap;
class QTimer;
class QuteWidget;
class QWidget;

// Small JSON-driven UI harness for development screenshots and scripted UI
// tests. See --debug-ui-script in main.cpp.
class UiScriptRunner : public QObject
{
public:
    UiScriptRunner(CsoundQt *application, QString scriptPath,
                   QString outputDir, int timeoutMs = 0,
                   QObject *parent = nullptr);

    void start();

private:
    DocumentPage *targetPage() const;
    QuteWidget *findWidget(const QString &id) const;
    QObject *findNamedObject(const QJsonObject &step) const;
    QWidget *resolveTarget(const QJsonObject &step) const;
    void savePixmap(const QPixmap &pixmap, const QString &file);
    void screenshotStep(const QJsonObject &step, int attempts = 30);
    void clickStep(const QJsonObject &step);
    void runNext();
    void finish(int code);

    CsoundQt *m_application = nullptr;
    QString m_outputDir;
    QJsonArray m_steps;
    int m_timeoutMs = 0;
    QTimer *m_timeoutTimer = nullptr;
    int m_index = 0;
    bool m_finished = false;
};

#endif // UISCRIPTRUNNER_H
