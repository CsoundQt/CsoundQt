#include "uiscriptrunner.h"

#include "csoundengine.h"
#include "csoundqt.h"
#include "documentpage.h"
#include "documentview.h"
#include "framewidget.h"
#include "qutewidget.h"
#include "texteditor.h"
#include "widgetlayout.h"
#include "widgetwindow.h"

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCursor>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QTabWidget>
#include <QTimer>
#include <QWheelEvent>
#include <QWidget>

#include <cstdlib>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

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

} // namespace

UiScriptRunner::UiScriptRunner(CsoundQt *application, QString scriptPath,
                               QString outputDir, int timeoutMs,
                               QObject *parent)
    : QObject(parent), m_application(application),
      m_outputDir(std::move(outputDir)), m_timeoutMs(timeoutMs)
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

void UiScriptRunner::start()
{
    if (m_timeoutMs > 0) {
        m_timeoutTimer = new QTimer(this);
        m_timeoutTimer->setSingleShot(true);
        connect(m_timeoutTimer, &QTimer::timeout, this, [this]() {
            qWarning().noquote() << "UI script: timed out after"
                                 << m_timeoutMs << "ms";
            finish(124);
        });
        m_timeoutTimer->start(m_timeoutMs);
    }
    // Let the application and any widget-only window settle first.
    QTimer::singleShot(300, this, &UiScriptRunner::runNext);
}

DocumentPage *UiScriptRunner::targetPage() const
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

QuteWidget *UiScriptRunner::findWidget(const QString &id) const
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
QObject *UiScriptRunner::findNamedObject(const QJsonObject &step) const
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

QWidget *UiScriptRunner::resolveTarget(const QJsonObject &step) const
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

void UiScriptRunner::savePixmap(const QPixmap &pixmap, const QString &file)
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

void UiScriptRunner::screenshotStep(const QJsonObject &step, int attempts)
{
    const QString target = step.value(u"target"_s).toString(u"activeDialog"_s);
    const QString file = step.value(u"file"_s).toString();
    if (target == u"screen"_s) {
        QScreen *screen = QGuiApplication::primaryScreen();
        if (screen != nullptr)
            savePixmap(screen->grabWindow(0), file);
    } else if (target == u"windowFrame"_s || target == u"mainWindowFrame"_s
               || target == u"windowPopups"_s) {
        // QWidget::grab() of the main window does not include popups: the
        // completion list is a separate top-level Qt::Popup window. Compose
        // the visible popups over the main window so scripted screenshots
        // show what the user sees without depending on desktop capture.
        QWidget *window = m_application->window();
        if (window != nullptr) {
            QPixmap shot = window->grab();
            QPainter painter(&shot);
            const QPoint origin = window->mapToGlobal(QPoint(0, 0));
            for (QWidget *top : QApplication::topLevelWidgets()) {
                if (top == window || !top->isVisible())
                    continue;
                const Qt::WindowFlags flags = top->windowFlags();
                if ((flags & Qt::Popup) == 0 && (flags & Qt::ToolTip) == 0)
                    continue;
                const QPoint pos = top->mapToGlobal(QPoint(0, 0)) - origin;
                painter.drawPixmap(pos, top->grab());
            }
            painter.end();
            savePixmap(shot, file);
        } else {
            qWarning().noquote() << "UI script: windowFrame target not found";
        }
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

void UiScriptRunner::clickStep(const QJsonObject &step)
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

void UiScriptRunner::runNext()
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
        else if (name == u"opcodeSignatures"_s)
            method = u"showOpcodeSignatures"_s;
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
    if (action == u"raiseWidgets"_s) {
        if (auto *dock = m_application->findChild<QDockWidget *>(
                    u"widgetPanel"_s)) {
            dock->show();
            dock->raise();
        }
        QTimer::singleShot(50, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"closePopups"_s) {
        const QList<QWidget *> tops = QApplication::topLevelWidgets();
        for (QWidget *top : tops) {
            if (top->isVisible() && top->windowType() == Qt::Popup)
                top->hide();
        }
        QTimer::singleShot(100, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"clearModified"_s) {
        if (DocumentPage *page = m_application->currentDocumentPage())
            page->setModified(false);
        QTimer::singleShot(0, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"closeTab"_s) {
        m_application->closeTab(false, step.value(u"index"_s).toInt(0));
        QTimer::singleShot(0, this, &UiScriptRunner::runNext);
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
            if (target == nullptr && step.contains(u"objectName"_s))
                target = qobject_cast<QWidget *>(findNamedObject(step));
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
    if (action == u"resizeWindow"_s) {
        QWidget *window = m_application->window();
        if (window != nullptr) {
            if (window->isMaximized() || window->isFullScreen())
                window->showNormal();
            if (step.contains(u"x"_s) || step.contains(u"y"_s)) {
                window->move(step.value(u"x"_s).toInt(window->x()),
                             step.value(u"y"_s).toInt(window->y()));
            }
            if (step.contains(u"width"_s) || step.contains(u"height"_s)) {
                window->resize(step.value(u"width"_s).toInt(window->width()),
                               step.value(u"height"_s).toInt(window->height()));
            }
        }
        QTimer::singleShot(50, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"editorCursor"_s) {
        DocumentView *view = m_application->currentDocumentPage() != nullptr
                ? m_application->currentDocumentPage()->getView() : nullptr;
        TextEditor *editor = view != nullptr
                ? view->findChild<TextEditor *>() : nullptr;
        if (editor != nullptr) {
            const int line = qMax(1, step.value(u"line"_s).toInt(1));
            const QTextBlock block =
                    editor->document()->findBlockByNumber(line - 1);
            if (block.isValid()) {
                const int column = qBound(0, step.value(u"column"_s).toInt(0),
                                          block.text().length());
                QTextCursor cursor(editor->document());
                cursor.setPosition(block.position() + column);
                if (step.contains(u"selectLength"_s)) {
                    const int length =
                            step.value(u"selectLength"_s).toInt(0);
                    cursor.setPosition(qMin(
                        editor->document()->characterCount() - 1,
                        cursor.position() + qMax(0, length)),
                        QTextCursor::KeepAnchor);
                } else if (step.value(u"selectWord"_s).toBool()) {
                    cursor.select(QTextCursor::WordUnderCursor);
                }
                editor->setTextCursor(cursor);
                editor->ensureCursorVisible();
            }
            editor->setFocus(Qt::ActiveWindowFocusReason);
        } else {
            qWarning().noquote() << "UI script: editor not found";
        }
        QTimer::singleShot(0, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"editorInsertText"_s || action == u"editorSetText"_s) {
        DocumentView *view = m_application->currentDocumentPage() != nullptr
                ? m_application->currentDocumentPage()->getView() : nullptr;
        TextEditor *editor = view != nullptr
                ? view->findChild<TextEditor *>() : nullptr;
        if (editor != nullptr) {
            const QString text = step.value(u"text"_s).toString();
            if (action == u"editorSetText"_s) {
                editor->selectAll();
            }
            editor->insertPlainText(text);
            editor->setFocus(Qt::ActiveWindowFocusReason);
        } else {
            qWarning().noquote() << "UI script: editor not found";
        }
        QTimer::singleShot(0, this, &UiScriptRunner::runNext);
        return;
    }
    if (action == u"inputText"_s) {
        QLineEdit *edit = nullptr;
        const QString objectName = step.value(u"objectName"_s).toString();
        if (!objectName.isEmpty()) {
            QObject *root = findNamedObject(step);
            if (auto *lineEdit = qobject_cast<QLineEdit *>(root))
                edit = lineEdit;
            else if (root != nullptr)
                edit = root->findChild<QLineEdit *>();
        }
        if (edit == nullptr)
            edit = qobject_cast<QLineEdit *>(QApplication::focusWidget());
        if (edit == nullptr && QApplication::activePopupWidget() != nullptr)
            edit = QApplication::activePopupWidget()->findChild<QLineEdit *>();
        if (edit != nullptr) {
            edit->setFocus(Qt::ActiveWindowFocusReason);
            edit->setText(step.value(u"text"_s).toString());
        } else {
            qWarning().noquote() << "UI script: inputText target not found:"
                                 << objectName;
        }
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
    if (action == u"render"_s) {
        m_application->renderWithoutDialog();
        runNext();
        return;
    }
    if (action == u"waitForRender"_s) {
        if (!m_application->isRendering()) {
            runNext();
            return;
        }
        QTimer::singleShot(100, this, [this]() {
            if (m_finished)
                return;
            --m_index;
            runNext();
        });
        return;
    }
    if (action == u"waitForFile"_s) {
        const QString path = step.value(u"file"_s).toString();
        if (path.isEmpty()) {
            qWarning().noquote() << "UI script: waitForFile needs a file";
            finish(1);
            return;
        }
        const QFileInfo info(path);
        if (info.isFile() && info.size() > 0) {
            runNext();
            return;
        }
        QTimer::singleShot(100, this, [this]() {
            if (m_finished)
                return;
            --m_index;
            runNext();
        });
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

void UiScriptRunner::finish(int code)
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_timeoutTimer != nullptr)
        m_timeoutTimer->stop();
    qInfo().noquote() << "UI script finished with" << code;
    if (code != 0) {
        if (QWidget *modal = QApplication::activeModalWidget())
            modal->close();
        if (QWidget *popup = QApplication::activePopupWidget())
            popup->close();
        // Ensure a nested dialog event loop cannot keep the process alive
        // after the script timeout.
        QTimer::singleShot(1000, qApp, [code]() { std::_Exit(code); });
    }
    QCoreApplication::exit(code);
}
