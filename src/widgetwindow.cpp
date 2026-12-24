/*
    Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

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

#include "widgetwindow.h"

#include "console.h"
#include "csoundengine.h"
#include "csoundqt.h"
#include "documentpage.h"
#include "documentview.h"
#include "midihandler.h"
#include "notification.h"
#include "options.h"
#include "themedicons.h"
#include "widgetlayout.h"

#include <algorithm>

#include <QAction>
#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QScopedValueRollback>
#include <QScrollArea>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>
#include <QFontDatabase>

WidgetWindow::WidgetWindow(CsoundQt *mainWindow, const QString &fileName,
                           const QString &text, bool readOnly,
                           bool canReturnToNormalMode, bool editorReadOnly)
    : QMainWindow(nullptr), m_mainWindow(mainWindow), m_fileName(fileName),
      m_canReturnToNormalMode(canReturnToNormalMode)
{
    setAttribute(Qt::WA_QuitOnClose, false);

    m_page = new DocumentPage(this, mainWindow->m_opcodeTree,
                              &mainWindow->m_configlists,
                              mainWindow->m_midiLearn);
    m_page->setFileName(fileName);
    // `readOnly` is the document's save-protection flag (examples/manuals must
    // not be overwritten directly), while `editorReadOnly` is the actual
    // read-only state of the editor/layout. Keep the two separate: promoting
    // the save-protection flag to a real read-only state disabled panel
    // editing/context menus in Widget-Only mode and made the restored editor
    // read-only after switching back.
    m_page->setReadOnly(editorReadOnly);
    m_page->readOnly = readOnly;
    // The editor is not used in a widget-only document, but its view is still a
    // child of this window; hide it so showing the window does not show it.
    m_page->getView()->hide();

    // Csound messages go to the document's own console. Put it in a proper
    // bottom dock (hidden initially) instead of leaving it as an unmanaged child
    // that would overlap the toolbar, as happened on macOS.
    m_consoleDock = new QDockWidget(tr("Console"), this);
    m_consoleDock->setObjectName("widgetWindowConsole");
    m_page->getConsole()->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_consoleDock->setWidget(m_page->getConsole());
    // No title bar while docked (the toolbar already has the toggle button).
    // The console's own context menu offers Float/Dock Panel; when floating,
    // restore the native title bar so the window can be moved.
    auto *emptyTitleBar = new QWidget(m_consoleDock);
    emptyTitleBar->setFixedHeight(0);
    m_consoleDock->setTitleBarWidget(emptyTitleBar);
    connect(m_consoleDock, &QDockWidget::topLevelChanged, this,
            [this, emptyTitleBar](bool floating) {
        m_consoleDock->setTitleBarWidget(floating ? nullptr : emptyTitleBar);
        if (floating) {
            if (m_consoleExtraHeight > 0) {
                resize(width(), qMax(minimumHeight(),
                                     height() - m_consoleExtraHeight));
                m_consoleExtraHeight = 0;
            }
            m_consoleDock->resize(m_consoleDock->width(), 140);
        } else if (m_consoleDock->isVisible() && m_consoleExtraHeight == 0) {
            m_consoleExtraHeight = 140;
            resize(width(), height() + m_consoleExtraHeight);
            QTimer::singleShot(0, this, [this]() {
                resizeDocks({m_consoleDock}, {m_consoleExtraHeight}, Qt::Vertical);
            });
        }
    });
    addDockWidget(Qt::BottomDockWidgetArea, m_consoleDock);
    connect(m_consoleDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (visible) {
            if (m_consoleDock->isFloating()) {
                m_consoleDock->resize(m_consoleDock->width(), 140);
                return;
            }
            // The window is normally sized exactly to the widget panel. Grow
            // it by the console height so showing the console does not shrink
            // the panel or introduce scroll bars.
            if (m_consoleExtraHeight == 0) {
                m_consoleExtraHeight = 140;
                resize(width(), height() + m_consoleExtraHeight);
            }
            QTimer::singleShot(0, this, [this]() {
                resizeDocks({m_consoleDock}, {m_consoleExtraHeight}, Qt::Vertical);
            });
        } else if (m_consoleExtraHeight > 0) {
            // Give the space back when the console is hidden again.
            resize(width(), qMax(minimumHeight(),
                                 height() - m_consoleExtraHeight));
            m_consoleExtraHeight = 0;
        }
    });
    m_consoleDock->hide();
    mainWindow->setCurrentOptionsForPage(m_page);
    QString textCopy = text;
    m_page->loadTextString(textCopy);
    // A kiosk file always has an internal Original preset. Capture the state
    // it opens with once; leave an existing one untouched.
    if (m_mainWindow->isFullKiosk() && !readOnly && !fileName.isEmpty()
            && !fileName.startsWith(':'_L1)) {
        WidgetLayout *layout = m_page->getWidgetLayout();
        if (layout != nullptr && !layout->hasOriginalPreset()) {
            layout->createOriginalPreset();
            QString error;
            if (!writeDocumentToFile(&error)) {
                qWarning() << "Could not save Original preset:" << error;
            }
        }
    }
    m_page->setModified(false);

    mainWindow->midiHandler->addListener(m_page);
    m_page->getEngine()->setMidiHandler(mainWindow->midiHandler);

    connect(m_page, &DocumentPage::playRequested, this, &WidgetWindow::play);
    connect(m_page, &DocumentPage::renderRequested, this, &WidgetWindow::render);
    connect(m_page, &DocumentPage::pauseRequested, this, &WidgetWindow::pause);
    connect(m_page, &DocumentPage::stopRequested, this, &WidgetWindow::stop);

    WidgetLayout *layout = m_page->getWidgetLayout();
    m_scrollArea = new PanelScrollArea(this);
    m_scrollArea->setWidgetResizable(false);
    // No frame: the scroll area is the whole central widget, and Fusion draws
    // a bright 1px frame line directly below the toolbar otherwise.
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setAutoFillBackground(true);
    m_scrollArea->setBackgroundRole(QPalette::Window);
    if (layout != nullptr) {
        m_scrollArea->setWidget(layout);
        m_scrollArea->viewport()->installEventFilter(
                    new WidgetLayoutViewportFilter(layout));
        m_scrollArea->viewport()->setAcceptDrops(true);
        m_scrollArea->viewport()->setMouseTracking(true);
        layout->setContained(true);
        layout->setEditorAvailable(false);
        // A Widget-Only window is a performance surface: panel editing and
        // edit mode are intentionally unavailable here. Only full kiosk is
        // completely one-way.
        layout->setNewWidgetMenuAllowed(false);
        layout->setPresetReadonlyEnforced(true);
        layout->adjustLayoutSize();
        connect(layout, &WidgetLayout::windowStatus,
                this, &WidgetWindow::widgetWindowStatus);
        // Preset changes in a widget-only document have no editor save later,
        // so persist the preset list immediately without changing the widget
        // XML that defines the state the file opens with.
        connect(layout, &WidgetLayout::presetsChanged, this, [this]() {
            if (m_suppressPresetAutosave || m_page == nullptr
                    || m_page->readOnly) {
                return;
            }
            QString error;
            if (!writePresetsToFile(&error)) {
                Notification::showTransient(
                            this, tr("Could not save presets: %1").arg(error),
                            5000);
            }
        });
        setWindowTitle(layout->windowTitle());
    } else {
        setWindowTitle(tr("Widgets"));
    }
    if (m_mainWindow->isFullKiosk() && !fileName.isEmpty())
        setWindowTitle(QFileInfo(fileName).completeBaseName());
    setCentralWidget(m_scrollArea);

    const QString theme = m_mainWindow->m_options->theme;
    auto themedIcon = [&theme](const QString &name) {
        return ThemedIcons::forMenu(
                    QString(":/themes/%1/%2").arg(theme, name));
    };
    m_runAction = new QAction(themedIcon("media-play.svg"),
                              tr("Run Csound"), this);
    m_runAction->setCheckable(true);
    m_pauseAction = new QAction(themedIcon("media-pause.svg"),
                                tr("Pause"), this);
    m_stopAction = new QAction(themedIcon("media-stop.svg"),
                               tr("Stop"), this);
    m_recordAction = new QAction(themedIcon("media-record.svg"),
                                 tr("Record"), this);
    m_recordAction->setCheckable(true);
    m_recordAction->setEnabled(false);
    m_recordAction->setStatusTip(tr("Record audio during a performance"));
    connect(m_page, &DocumentPage::stopSignal, this, [this]() {
        if (m_page != nullptr && m_mainWindow != nullptr
                && m_mainWindow->isRecordingPage(m_page)) {
            m_mainWindow->recordOnPage(m_page, false);
        }
        setPlaying(false);
    });
    connect(m_runAction, &QAction::triggered, this, &WidgetWindow::play);
    connect(m_pauseAction, &QAction::triggered, this, &WidgetWindow::pause);
    connect(m_stopAction, &QAction::triggered, this, &WidgetWindow::stop);
    connect(m_recordAction, &QAction::toggled, this, [this](bool checked) {
        if (m_mainWindow == nullptr || m_page == nullptr)
            return;
        if (!m_mainWindow->recordOnPage(m_page, checked)) {
            QSignalBlocker blocker(m_recordAction);
            m_recordAction->setChecked(false);
        }
        updateRecordingUi();
    });
    connect(m_mainWindow, &CsoundQt::recordingStateChanged, this,
            [this](DocumentPage *page, bool recording) {
        if (page != m_page)
            return;
        if (m_recordAction != nullptr) {
            QSignalBlocker blocker(m_recordAction);
            m_recordAction->setChecked(recording);
        }
        updateRecordingUi();
    });

    const bool fullKiosk = m_mainWindow->isFullKiosk();
    if (fullKiosk) {
        // Application shortcuts of the hidden main window are not active, so
        // the widget window carries them itself. Copy the configured bindings
        // from the corresponding main-window actions.
        const auto copyShortcut = [](QAction *target, QAction *source) {
            if (target != nullptr && source != nullptr)
                target->setShortcut(source->shortcut());
        };
        copyShortcut(m_runAction, m_mainWindow->runAct);
        copyShortcut(m_pauseAction, m_mainWindow->pauseAct);
        copyShortcut(m_stopAction, m_mainWindow->stopAct);
        copyShortcut(m_recordAction, m_mainWindow->recAct);
    }

    QMenu *fileMenu = menuBar()->addMenu(tr("File"));
    if (!m_page->readOnly) {
        QAction *saveFileAction = fileMenu->addAction(tr("Save"));
        saveFileAction->setStatusTip(
                    tr("Save the current widget state as the state this file opens with"));
        connect(saveFileAction, &QAction::triggered, this, [this]() {
            QString error;
            // Save only the current widget state. Original is untouched so it
            // remains a factory-reset state.
            const bool saved = writeDocumentToFile(&error);
            if (saved) {
                Notification::showTransient(this, tr("Widget state saved"), 3000);
            } else {
                QMessageBox::warning(this, tr("Save"),
                                     tr("Could not save the widget state:\n%1")
                                     .arg(error));
            }
        });
        if (m_mainWindow->saveAct != nullptr)
            saveFileAction->setShortcut(m_mainWindow->saveAct->shortcut());
    }
    if (m_canReturnToNormalMode) {
        QAction *normalModeAction = fileMenu->addAction(tr("Switch to Normal Mode"));
        connect(normalModeAction, &QAction::triggered, this, [this]() {
            m_mainWindow->switchWidgetWindowToEditor(this);
        });
    }
    // The main window is hidden in full kiosk mode, so the widget window must
    // offer the way to the settings and carry the shortcut itself.
    QAction *configureAction = fileMenu->addAction(tr("Configuration..."));
    connect(configureAction, &QAction::triggered, this, [this]() {
        m_mainWindow->configure();
    });
    QAction *resetWidgetsAction =
            fileMenu->addAction(tr("Reset Widgets to Original State"));
    resetWidgetsAction->setStatusTip(
                tr("Restore the saved Original widget state"));
    connect(resetWidgetsAction, &QAction::triggered, this, [layout]() {
        if (layout != nullptr)
            layout->resetToOriginalState();
    });
    QAction *closeAction = fileMenu->addAction(tr("Close"));
    connect(closeAction, &QAction::triggered, this, &QWidget::close);
    if (fullKiosk) {
        if (m_mainWindow->configureAct != nullptr)
            configureAction->setShortcut(m_mainWindow->configureAct->shortcut());
        if (m_mainWindow->exitAct != nullptr)
            closeAction->setShortcut(m_mainWindow->exitAct->shortcut());
    }

    QMenu *presetsMenu = menuBar()->addMenu(tr("Presets"));
    QAction *savePresetAction = presetsMenu->addAction(tr("Save Current State"));
    savePresetAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_U));
    savePresetAction->setStatusTip(
                tr("Update the current preset, or create one, with the current widget values"));
    connect(savePresetAction, &QAction::triggered, this, [this]() {
        saveStateAsPreset(false);
    });
    QAction *saveNewPresetAction =
            presetsMenu->addAction(tr("Save Current State as New Preset..."));
    saveNewPresetAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U));
    saveNewPresetAction->setStatusTip(
                tr("Store the current widget values as a new preset in the .csd file"));
    connect(saveNewPresetAction, &QAction::triggered, this, [this]() {
        saveStateAsPreset(true);
    });
    QAction *managePresetsAction = presetsMenu->addAction(tr("Manage Presets..."));
    connect(managePresetsAction, &QAction::triggered, this, [layout]() {
        if (layout != nullptr)
            layout->managePresets();
    });

    QMenu *controlMenu = menuBar()->addMenu(tr("Control"));
    controlMenu->addAction(m_runAction);
    controlMenu->addAction(m_pauseAction);
    controlMenu->addAction(m_stopAction);
    controlMenu->addAction(m_recordAction);
    controlMenu->addSeparator();
    QAction *renderHistoryAction = controlMenu->addAction(tr("Render History"));
    connect(renderHistoryAction, &QAction::triggered, m_mainWindow,
            &CsoundQt::showRenderHistory);

    m_consoleAction = m_consoleDock->toggleViewAction();
    m_consoleAction->setIcon(themedIcon("terminal.svg"));
    m_consoleAction->setIconText(tr("Console"));
    QMenu *viewMenu = menuBar()->addMenu(tr("View"));
    viewMenu->addAction(m_consoleAction);
    if (m_mainWindow->toggleWidgetKeyboardShortcutsOverlayAct != nullptr)
        viewMenu->addAction(m_mainWindow->toggleWidgetKeyboardShortcutsOverlayAct);

    m_toolBar = addToolBar(tr("Performance"));
    m_toolBar->setObjectName("widgetWindowToolBar");
    // Fusion (and some other styles) draw a bright 1px border along the bottom
    // edge of a tool bar. In the main window it is hidden by the adjacent
    // chrome, but here it would run across the top of the widget panel.
    m_toolBar->setStyleSheet("QToolBar { border: none; }");
    m_toolBar->setFloatable(false);
    m_toolBar->setMovable(false);
    m_toolBar->addAction(m_runAction);
    m_toolBar->addAction(m_pauseAction);
    m_toolBar->addAction(m_stopAction);
    m_toolBar->addAction(m_recordAction);
    m_recordingIndicator = new QWidget(this);
    auto *recordingLayout = new QHBoxLayout(m_recordingIndicator);
    recordingLayout->setContentsMargins(4, 0, 4, 0);
    m_recordingTimeLabel = new QLabel(u"00:00"_s, m_recordingIndicator);
    m_recordingTimeLabel->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_recordingTimeLabel->setAlignment(Qt::AlignVCenter);
    recordingLayout->addWidget(m_recordingTimeLabel, 0, Qt::AlignVCenter);
    m_recordingIndicatorAction = m_toolBar->addWidget(m_recordingIndicator);
    m_recordingIndicatorAction->setVisible(false);
    m_recordingUiTimer = new QTimer(this);
    m_recordingUiTimer->setInterval(250);
    connect(m_recordingUiTimer, &QTimer::timeout,
            this, &WidgetWindow::updateRecordingUi);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_consoleAction);
    m_presetsAction = new QAction(themedIcon("presets.svg"), tr("Presets"), this);
    m_presetsAction->setStatusTip(tr("Open the preset manager"));
    connect(m_presetsAction, &QAction::triggered, this, [layout]() {
        if (layout != nullptr)
            layout->managePresets();
    });
    m_toolBar->addAction(m_presetsAction);
    // Quick preset selector at the far right of the toolbar. The internal
    // "Original" preset is deliberately not listed.
    auto *toolbarSpacer = new QWidget(this);
    toolbarSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(toolbarSpacer);
    auto *presetSelector = new QWidget(this);
    auto *presetSelectorLayout = new QHBoxLayout(presetSelector);
    presetSelectorLayout->setContentsMargins(0, 0, 0, 0);
    presetSelectorLayout->setSpacing(4);
    m_presetsLabel = new QLabel(tr("Preset"), presetSelector);
    m_presetsLabel->setContentsMargins(0, 0, 0, 0);
    presetSelectorLayout->addWidget(m_presetsLabel);
    m_presetsCombo = new QComboBox(presetSelector);
    m_presetsCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_presetsCombo->setMaximumWidth(260);
    m_presetsCombo->setToolTip(tr("Select a preset"));
    presetSelectorLayout->addWidget(m_presetsCombo);
    // QToolBar manages the visibility of widgets added this way through the
    // returned action. Hiding the child widgets alone is not enough.
    m_presetsSelectorAction = m_toolBar->addWidget(presetSelector);
    connect(m_presetsCombo, QOverload<int>::of(&QComboBox::activated),
            this, [this, layout](int index) {
        if (layout == nullptr || index < 0)
            return;
        const int presetId = m_presetsCombo->itemData(index).toInt();
        if (presetId >= 0)
            layout->loadPreset(presetId);
        else
            layout->clearCurrentPreset();
    });
    if (layout != nullptr) {
        connect(layout, &WidgetLayout::presetsChanged, this,
                &WidgetWindow::updatePresetsCombo);
        connect(layout, &WidgetLayout::currentPresetChanged, this,
                [this](int presetId) {
            if (m_presetsCombo == nullptr)
                return;
            const int index = m_presetsCombo->findData(presetId);
            m_presetsCombo->setCurrentIndex(index >= 0 ? index : 0);
        });
    }
    updatePresetsCombo();
    setToolbarIconSize(m_mainWindow->m_options->toolbarIconSize);
    applyPaletteToChrome();

    m_toggleToolbarAction = new QAction(tr("Show Toolbar"), this);
    m_toggleToolbarAction->setCheckable(true);
    m_toggleToolbarAction->setChecked(true);
    connect(m_toggleToolbarAction, &QAction::toggled,
            m_toolBar, &QToolBar::setVisible);
    viewMenu->addAction(m_toggleToolbarAction);
    if (fullKiosk) {
        // The main window's matching shortcuts are inactive while it is hidden.
        if (m_mainWindow->showConsoleAct != nullptr)
            m_consoleAction->setShortcut(m_mainWindow->showConsoleAct->shortcut());
        if (m_mainWindow->toggleToolbarAct != nullptr)
            m_toggleToolbarAction->setShortcut(
                        m_mainWindow->toggleToolbarAct->shortcut());
    }

    if (layout != nullptr) {
        // The window is sized to the authored 100 % panel, never to the
        // magnified content: zooming only changes the view inside the scroll
        // area, which then shows scrollbars when the content outgrows it.
        QSize content = layout->unzoomedSize();
        if (content.width() <= 0 || content.height() <= 0)
            content = layout->sizeHint();
        const int chrome = menuBar()->sizeHint().height()
                + m_toolBar->sizeHint().height();
        // A little breathing room: the widget layout's own size is exact, but
        // the window needs a few pixels for its frame/edges.
        resize(content.expandedTo(QSize(220, 140))
               + QSize(10, chrome + 10));
        const QRect outer = layout->getOuterGeometry();
        if (outer.x() >= 0 && outer.y() >= 0)
            move(outer.x(), outer.y());
    }
}

WidgetWindow::~WidgetWindow()
{
    if (m_page == nullptr)
        return;
    if (WidgetLayout *layout = m_page->getWidgetLayout()) {
        layout->closePresetsDialog();
        layout->blockSignals(true);
    }
    m_mainWindow->midiHandler->removeListener(m_page);
    if (m_page->isRunning())
        m_page->stop();
    m_mainWindow->removePlaybackTempFile(m_page);
    m_page->hideWidgets();
    const QList<WidgetLayout *> layouts = m_page->takeWidgetLayouts();
    // Detach the layout from the scroll area, which would otherwise delete it
    // as a child. Delete it explicitly after the page so no deleteLater() or
    // parent/child double deletion can survive into application teardown.
    if (m_scrollArea != nullptr) {
        QWidget *contained = m_scrollArea->widget();
        for (WidgetLayout *layout : layouts) {
            if (contained == layout)
                m_scrollArea->takeWidget();
        }
    }
    delete m_page;
    m_page = nullptr;
    for (WidgetLayout *layout : layouts) {
        layout->hide();
        delete layout;
    }
}

void WidgetWindow::showWidgets()
{
    if (m_page == nullptr)
        return;
    if (WidgetLayout *layout = m_page->getWidgetLayout()) {
        layout->setContained(true);
        layout->adjustLayoutSize();
        layout->show();
    }
    show();
    raise();
    activateWindow();
    QTimer::singleShot(0, this, [this]() {
        if (m_mainWindow != nullptr)
            m_mainWindow->syncWidgetKeyboardShortcutsOverlayAction();
    });
}

void WidgetWindow::setPlaying(bool playing)
{
    if (m_runAction != nullptr)
        m_runAction->setChecked(playing);
    if (m_recordAction != nullptr)
        m_recordAction->setEnabled(playing);
    updateRecordingUi();
}

void WidgetWindow::updateRecordingUi()
{
    const bool recording = m_mainWindow != nullptr && m_page != nullptr
            && m_mainWindow->isRecordingPage(m_page);
    if (m_recordingIndicatorAction != nullptr)
        m_recordingIndicatorAction->setVisible(recording);
    if (recording && m_recordingTimeLabel != nullptr) {
        const QString elapsed = m_mainWindow->recordingElapsedTime(m_page);
        if (!elapsed.isEmpty())
            m_recordingTimeLabel->setText(elapsed);
    }
    if (m_recordingUiTimer != nullptr) {
        if (recording && !m_recordingUiTimer->isActive())
            m_recordingUiTimer->start();
        else if (!recording && m_recordingUiTimer->isActive())
            m_recordingUiTimer->stop();
    }
}

void WidgetWindow::play()
{
    setPlaying(m_mainWindow->playDetached(m_page));
}

void WidgetWindow::pause()
{
    m_page->pause();
}

void WidgetWindow::stop()
{
    m_mainWindow->stopDetached(m_page);
    setPlaying(false);
}

void WidgetWindow::render()
{
    QMessageBox::information(m_page->getWidgetLayout(),
                             tr("Render"),
                             tr("Rendering is not available for a widget-only document."));
}

void WidgetWindow::saveStateAsPreset(bool asNew)
{
    if (m_page == nullptr)
        return;
    WidgetLayout *layout = m_page->getWidgetLayout();
    if (layout == nullptr)
        return;
    if (m_page->readOnly) {
        QMessageBox::warning(this, tr("Save Preset"),
                             tr("This document is read-only."));
        return;
    }

    int presetId = -1;
    bool updated = false;
    {
        // The explicit write below reports errors and rolls a new preset back,
        // so keep the automatic preset-change writer out of this operation.
        QScopedValueRollback<bool> guard(m_suppressPresetAutosave, true);
        if (!asNew) {
            const int current = layout->currentPresetId();
            if (current >= 0 && layout->presetExists(current)) {
                updated = layout->updatePreset(current);
                if (updated)
                    presetId = current;
            }
        }
        if (presetId < 0) {
            presetId = layout->newPreset();
            if (presetId < 0)
                return; // cancelled or the name is already used
        }
    }

    QString error;
    if (!writePresetsToFile(&error)) {
        // Do not leave a new preset behind that only exists in this session.
        if (!updated) {
            QScopedValueRollback<bool> guard(m_suppressPresetAutosave, true);
            layout->removePreset(presetId);
        }
        QMessageBox::warning(this, tr("Save Preset"),
                             tr("Could not save the preset to:\n%1\n\n%2")
                             .arg(m_fileName, error));
        return;
    }
    Notification::showTransient(
                this, updated
                ? tr("Updated preset \"%1\"").arg(layout->getPresetName(presetId))
                : tr("Saved preset \"%1\"").arg(layout->getPresetName(presetId)),
                4000);
}

bool WidgetWindow::writeDocumentToFile(QString *errorString)
{
    const auto fail = [errorString](const QString &message) {
        if (errorString != nullptr)
            *errorString = message;
        return false;
    };

    if (m_page == nullptr)
        return fail(tr("No document."));
    if (m_fileName.isEmpty() || m_fileName.startsWith(':'_L1))
        return fail(tr("This document has no file on disk."));

    QFile file(m_fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return fail(file.errorString());

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << m_page->getFullText();
    out.flush();
    if (out.status() != QTextStream::Ok)
        return fail(file.errorString());
    if (!file.flush())
        return fail(file.errorString());
    file.close();

    m_page->setModified(false);
    return true;
}

bool WidgetWindow::writePresetsToFile(QString *errorString)
{
    const auto fail = [errorString](const QString &message) {
        if (errorString != nullptr)
            *errorString = message;
        return false;
    };

    if (m_page == nullptr)
        return fail(tr("No document."));
    WidgetLayout *layout = m_page->getWidgetLayout();
    if (layout == nullptr)
        return fail(tr("No widget layout."));
    if (m_fileName.isEmpty() || m_fileName.startsWith(':'_L1))
        return fail(tr("This document has no file on disk."));

    QFile file(m_fileName);
    if (!file.open(QIODevice::ReadOnly))
        return fail(file.errorString());
    QByteArray bytes = file.readAll();
    const bool readError = file.error() != QFile::NoError;
    file.close();
    if (readError)
        return fail(tr("Could not read the document."));

    QString text = QString::fromUtf8(bytes);
    const QString presetsOpen = QStringLiteral("<bsbPresets>");
    const QString presetsClose = QStringLiteral("</bsbPresets>");
    const QString presetsText = layout->getPresetsText();
    const int start = text.indexOf(presetsOpen, Qt::CaseInsensitive);
    if (start >= 0) {
        const int close = text.indexOf(presetsClose, start,
                                       Qt::CaseInsensitive);
        if (close < 0)
            return fail(tr("Malformed <bsbPresets> section."));
        const int end = close + presetsClose.size();
        text.replace(start, end - start, presetsText);
    } else if (!presetsText.isEmpty()) {
        const QString panelClose = QStringLiteral("</bsbPanel>");
        int insertAt = text.lastIndexOf(panelClose, Qt::CaseInsensitive);
        if (insertAt >= 0)
            insertAt += panelClose.size();
        else
            insertAt = text.size();
        text.insert(insertAt, QStringLiteral("\n") + presetsText
                    + QStringLiteral("\n"));
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return fail(file.errorString());
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << text;
    out.flush();
    if (out.status() != QTextStream::Ok)
        return fail(file.errorString());
    if (!file.flush())
        return fail(file.errorString());
    file.close();

    // Only the preset list was saved; leave the document's modified state,
    // including any runtime widget changes, untouched.
    layout->setModified(false);
    return true;
}

void WidgetWindow::updatePresetsCombo()
{
    if (m_presetsCombo == nullptr || m_page == nullptr)
        return;
    WidgetLayout *layout = m_page->getWidgetLayout();
    if (layout == nullptr) {
        if (m_presetsSelectorAction != nullptr)
            m_presetsSelectorAction->setVisible(false);
        return;
    }

    const QVector<WidgetPreset> presets = layout->explicitPresets();

    m_presetsCombo->clear();
    if (presets.isEmpty()) {
        if (m_presetsSelectorAction != nullptr)
            m_presetsSelectorAction->setVisible(false);
        return;
    }

    m_presetsCombo->addItem(tr("Unset"), QVariant(-1));
    for (const WidgetPreset &preset : presets)
        m_presetsCombo->addItem(preset.getName(), preset.getId());
    if (m_presetsSelectorAction != nullptr)
        m_presetsSelectorAction->setVisible(true);
    const int current = layout->currentPresetId();
    const int currentIndex = m_presetsCombo->findData(current);
    // No explicit preset active: the combo starts at "Unset".
    m_presetsCombo->setCurrentIndex(currentIndex >= 0 ? currentIndex : 0);
}

void WidgetWindow::setToolbarIconSize(int size)
{
    if (m_toolBar != nullptr)
        m_toolBar->setIconSize(QSize(size, size));
}

void WidgetWindow::applyTheme()
{
    const QString theme = m_mainWindow->m_options->theme;
    auto themedIcon = [&theme](const QString &name) {
        return ThemedIcons::forMenu(
                    QString(":/themes/%1/%2").arg(theme, name));
    };
    if (m_runAction != nullptr)
        m_runAction->setIcon(themedIcon("media-play.svg"));
    if (m_pauseAction != nullptr)
        m_pauseAction->setIcon(themedIcon("media-pause.svg"));
    if (m_stopAction != nullptr)
        m_stopAction->setIcon(themedIcon("media-stop.svg"));
    if (m_recordAction != nullptr)
        m_recordAction->setIcon(themedIcon("media-record.svg"));
    if (m_consoleAction != nullptr)
        m_consoleAction->setIcon(themedIcon("terminal.svg"));
    if (m_presetsAction != nullptr)
        m_presetsAction->setIcon(themedIcon("presets.svg"));
    if (m_toolBar != nullptr)
        m_toolBar->update();
}

void WidgetWindow::applyPaletteToChrome()
{
    // Mirror CsoundQt::applyPaletteToChrome(): Breeze and similar styles give
    // tool/menu bars their own palette, so a forced application colour theme
    // has to be re-asserted on them explicitly.
#ifdef Q_OS_LINUX
    if (m_mainWindow->m_options->themeMode == "auto")
        return;
    const QPalette pal = qApp->palette();
    if (m_toolBar != nullptr) {
        m_toolBar->setPalette(pal);
        m_toolBar->setAutoFillBackground(true);
        // The tool bar carries its own stylesheet (to remove Fusion's border).
        // Qt then keeps a private palette for the tool button children, so a
        // later setPalette() on the tool bar alone does not reach them. This
        // matters in kiosk mode: the window is built before the colour theme is
        // applied, so its checkable buttons would keep a light checked
        // background and the light dark-theme icons would be invisible (white
        // on white). Re-assert the application palette on every child.
        for (QWidget *child : m_toolBar->findChildren<QWidget *>())
            child->setPalette(pal);
    }
    if (QMenuBar *bar = menuBar()) {
        bar->setPalette(pal);
        bar->setAutoFillBackground(true);
    }
#endif
}

void WidgetWindow::closeEvent(QCloseEvent *event)
{
    m_closing = true;
    const bool quitApplication = m_mainWindow->isFullKiosk();
    // The preset manager is a separate top-level window owned by the layout.
    // Close it before the window/page teardown so it cannot outlive its data.
    if (m_page != nullptr) {
        if (WidgetLayout *layout = m_page->getWidgetLayout())
            layout->closePresetsDialog();
    }
    if (quitApplication) {
        // In full kiosk this is the only application window. Leave it in the
        // main window's list and let CsoundQt::closeEvent delete it
        // synchronously: a deleteLater() here could be processed after the
        // event loop has already quit, during QApplication teardown.
        QTimer::singleShot(0, m_mainWindow, [main = m_mainWindow]() {
            main->close();
            QCoreApplication::quit();
        });
    } else {
        emit closed(this);
    }
    QMainWindow::closeEvent(event);
}

void WidgetWindow::widgetWindowStatus(bool visible)
{
    // Closing/hiding the layout during window teardown must not schedule
    // another deleteLater(): in full kiosk the window is deleted synchronously
    // by CsoundQt::closeEvent.
    if (!visible && !m_closing)
        emit closed(this);
}
