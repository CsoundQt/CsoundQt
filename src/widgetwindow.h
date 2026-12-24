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

#ifndef WIDGETWINDOW_H
#define WIDGETWINDOW_H

#include <QMainWindow>

class CsoundQt;
class DocumentPage;
class QAction;
class QComboBox;
class QDockWidget;
class QLabel;
class QScrollArea;
class QToolBar;
class WidgetLayout;

// Owns a document that has no editor attached: its WidgetLayout is shown as a
// top-level window and this object only keeps the page, engine and MIDI
// listener alive. Closing the widget window closes the whole document.
class WidgetWindow : public QMainWindow
{
    Q_OBJECT

public:
    WidgetWindow(CsoundQt *mainWindow, const QString &fileName,
                 const QString &text, bool readOnly = false,
                 bool canReturnToNormalMode = false, bool editorReadOnly = false);
    ~WidgetWindow();

    DocumentPage *page() const { return m_page; }
    QString fileName() const { return m_fileName; }
    bool canReturnToNormalMode() const { return m_canReturnToNormalMode; }
    void showWidgets();
    // Store the current widget values as a preset and write the complete
    // document back to its file, so the state survives the session. Without
    // `asNew`, the currently recalled preset is updated when there is one.
    void saveStateAsPreset(bool asNew = false);
    void setPlaying(bool playing);
    void updateRecordingUi();
    // Keep the detached window's toolbar in sync with the application settings.
    void setToolbarIconSize(int size);
    void applyTheme();
    void applyPaletteToChrome();

signals:
    void closed(WidgetWindow *window);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void play();
    void pause();
    void stop();
    void render();
    void widgetWindowStatus(bool visible);

private:
    // Write the complete document (widgets and presets) back to its file.
    // Used by File/Save: this changes the state the file opens with.
    bool writeDocumentToFile(QString *errorString = nullptr);
    // Update only the <bsbPresets> block in the file. Preset edits must not
    // touch the widget XML that defines the opening state.
    bool writePresetsToFile(QString *errorString = nullptr);
    void updatePresetsCombo();
    CsoundQt *m_mainWindow;
    DocumentPage *m_page = nullptr;
    QString m_fileName;
    bool m_canReturnToNormalMode = false;
    bool m_closing = false;
    bool m_suppressPresetAutosave = false;
    QScrollArea *m_scrollArea = nullptr;
    QDockWidget *m_consoleDock = nullptr;
    int m_consoleExtraHeight = 0; // window height added while the console is docked
    QToolBar *m_toolBar = nullptr;
    QAction *m_consoleAction = nullptr;
    QAction *m_presetsAction = nullptr;
    QLabel *m_presetsLabel = nullptr;
    QComboBox *m_presetsCombo = nullptr;
    QAction *m_presetsSelectorAction = nullptr;
    QAction *m_toggleToolbarAction = nullptr;
    QAction *m_runAction = nullptr;
    QAction *m_pauseAction = nullptr;
    QAction *m_stopAction = nullptr;
    QAction *m_recordAction = nullptr;
    QWidget *m_recordingIndicator = nullptr;
    QAction *m_recordingIndicatorAction = nullptr;
    QLabel *m_recordingTimeLabel = nullptr;
    QTimer *m_recordingUiTimer = nullptr;
};

#endif // WIDGETWINDOW_H
