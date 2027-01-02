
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

#ifndef QUTECSOUND_H
#define QUTECSOUND_H

#include <QtWidgets>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QKeySequence>
#include <QQuickWidget>
#include <QQuickItem>


#include <QLocalServer>
#include <QLocalSocket>

class QuteWidget;

#include "types.h"
#include "configlists.h"
#include "renderdialog.h"

#include "risset.h"

#ifdef MACOSX_PRE_SNOW
// Needed to be able to grab menus back from FLTK
#include <Carbon/Carbon.h>
#endif

//#define CSQT_USE_NEW_ICON

class QAction;
class QMenu;
class QShortcut;
class QTextEdit;
class QFileSystemWatcher;
class QLockFile;

class DockHelp;
class WidgetPanel;
class Inspector;
class DockConsole;
class DebugPanel;
class OpEntryParser;
class Options;
class ConfigLists;
class DocumentPage;
class DocumentView;
class UtilitiesDialog;
class EventDispatcher;
class CsoundEngine;
class MidiHandler;
class MidiLearnDialog;
class WidgetLayout;
class ScanService;
class WidgetWindow;
class RenderFilePlayer;

#if defined(CSQT_QTHTML)
class CsoundHtmlView;
#endif

class CsoundQt:public QMainWindow
{
	Q_OBJECT

	friend class WidgetPanel; //to pass ud
	friend class FileOpenEater; //to pass curPage
	friend class WidgetWindow; // detached widget-only documents
public:
    CsoundQt(QStringList fileNames, bool noRecentFiles = false,
             bool readOnly = false, bool widgetOnly = false,
             bool fullKiosk = false, bool noRecovery = false);
	~CsoundQt();
    // Full kiosk mode: the process was started with --kiosk. The main window
    // stays hidden, only the single command-line widget window is shown, and no
    // other file can be opened.
    bool isFullKiosk() const { return m_fullKiosk; }
	static void utilitiesMessageCallback(CSOUND *csound,
										 int /*attr*/,
										 const char *fmt,
										 va_list args);

	// Editor
	QString setDocument(int index); // Returns document name
	void insertText(QString text, int index = -1, int section = -1);
	void setCsd(QString text, int index = -1);
	void setFullText(QString text, int index = -1);
	void setOrc(QString text, int index = -1);
	void setSco(QString text, int index = -1);
	void setWidgetsText(QString text, int index = -1);
	void setPresetsText(QString text, int index = -1);
	void setOptionsText(QString text, int index = -1);
	int getDocument(QString name = ""); // Returns document index. -1 if not current open
    QString getTheme();
    QString getSelectedText(int index = -1, int section = 0);
	QString getCsd(int index);
	QString getFullText(int index);
	QString getOrc(int index);
	QString getSco(int index);
	QString getWidgetsText(int index);
	QString getSelectedWidgetsText(int index);
	QString getPresetsText(int index);
	QString getOptionsText(int index);
	QString getFileName(int index);
	QString getFilePath(int index);
	// Widgets
	void setChannelValue(QString channel, double value, int index = -1);
	double getChannelValue(QString channel, int index = -1);
	void setChannelString(QString channel, QString value, int index = -1);
	QString getChannelString(QString channel, int index = -1);
	void setWidgetProperty(QString widgetid, QString property, QVariant value, int index= -1);
	QVariant getWidgetProperty(QString widgetid, QString property, int index= -1);
	QString createNewLabel(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewDisplay(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewScrollNumber(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewLineEdit(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewSpinBox(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewSlider(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewButton(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewKnob(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewCheckBox(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewMenu(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewMeter(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewConsole(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	QString createNewScope(int x = -1, int y = -1, QString channel = QString(), int index = -1);
	//    int popKeyPressEvent(); // return ASCII code of key press event for Csound or -1 if no event
	//    int popKeyReleaseEvent(); // return ASCII code of key release event for Csound -1 if no
	QStringList getWidgetUuids(int index = -1);
	QStringList listWidgetProperties(QString widgetid, int index = -1); // widgetid can be eihter uuid (prefered) or channel
	bool destroyWidget(QString widgetid, int  index = -1);
	void loadPreset(int preSetIndex, int index);

	// Engine
	CsoundEngine *getEngine(int index = -1);
	// The active document, or nullptr when no tab is open. Public mirror of
	// getCurrentDocumentPage() for scripted tests.
	DocumentPage *currentDocumentPage() const {
		if (curPage < 0 || curPage >= documentPages.size())
			return nullptr;
		return documentPages.at(curPage);
	}
	OpEntryParser *m_opcodeTree;
    Risset *risset = nullptr;
	// Detects risset (spawns external processes) and augments the opcode tree.
	// Detection runs in the background once the window is shown; idempotent.
	void initRisset();
	// GUI-thread part: applies the (background) detection result.
	void applyRisset();
	// Probe again after the Plugins window installed risset.
	// regenerateOpcodes forces risset's opcodes.xml to be rebuilt, which is
	// needed after plugins were installed or removed.
	void recheckRisset(bool regenerateOpcodes = false);
	bool rissetDetectionReady() const { return m_rissetReady; }
	bool rissetIsInstalled() const;
	QString rissetVersion() const;
	// Loads the manual start page the first time the help panel is shown.
	void loadHelpOnce();
	// Returns the Csound manual directory: the configured path when valid, else
	// the platform's usual install locations. Empty when no manual is found.
	QString findManualDirectory() const;
	// Points the help panel at the manual found by findManualDirectory(). When
	// reload is true, an already loaded (or visible) manual is refreshed too.
	void applyManualDirectory(bool reload);
	void stkCheck();
	// localServer
	bool startServer();
#if defined(CSQT_QTHTML)
	void updateHtmlView();
#endif
    void changeFontSize(int change);

public slots:
	int loadFile(QString fileName, bool runNow = false, bool activate = true,
	             int insertAt = -1, bool readOnly = false, bool widgetOnly = false);
	int loadFileFromSystem(QString fileName);
	void newFile();
	bool closeTab(bool forceCloseApp = false, int index = -1);
	// Per-document widget panel detach: only the current document's live
	// WidgetLayout is moved, never a copy. The state is session-only.
	void detachWidgetsForPage(DocumentPage *page);
	void attachWidgetsForPage(DocumentPage *page);
	// Convert the current editor document to a Widget-Only window.
	void openCurrentInWidgetOnlyMode();
	// Switch between the editor and a Widget-Only window.
	// Does nothing in full kiosk mode, which cannot be left.
	void toggleWidgetOnlyMode();
	// Move the current widgets between a separate window and the docked panel.
	void toggleWidgetsDockMode();
	bool saveFile(const QString &fileName, bool saveWidgets = true);
	void play(bool realtime = true, int index = -1);
	// Start every detached widget-only document (used by --play --widgetonly).
	void playWidgetWindows();
	// The detached widget window that currently has focus, if any.
	WidgetWindow *activeWidgetWindow() const;
    // Widget layout of the focused panel (detached widget window or the
    // current document), used by the panel-only shortcuts.
    WidgetLayout *activeWidgetLayout();
    // Document owning the focused panel: the active detached widget window,
    // otherwise the current main-window document.
    DocumentPage *activeDocumentPage();
    // Keep the shortcut-overlay action in sync with the active widget layout.
    void syncWidgetKeyboardShortcutsOverlayAction();
	// All detached widget-only documents (they are top-level windows, so they
	// are not QObject children of CsoundQt).
	QList<WidgetWindow *> widgetWindows() const { return m_widgetWindows; }
	void runInTerm(bool realtime = true);
	void pause(int index = -1);
	void stop(int index = -1);
	void stopAll();
	void stopAllOthers();
	void markStopped();
	void perfEnded();
	void render();
	// Render without the Render dialog, using the last remembered choices.
	// Used by --render on the command line.
	void renderWithoutDialog();
	bool isRendering() const;
	// Development helper: render the widget panel of csdPath to a PNG.
	// Used by --debug-render-widgets-as-png.
	bool renderWidgetsToPng(const QString &csdPath, const QString &pngPath);
	void showRenderHistory();
	void updateRenderProgress();
	void record(bool);
	void record(bool, int index);
	bool recordOnPage(DocumentPage *page, bool rec);
	bool isRecordingPage(DocumentPage *page) const;
	QString recordingElapsedTime(DocumentPage *page) const;
	void sendEvent(QString eventLine, double delay = 0);
	void sendEvent(int index, QString line, double delay = 0);
	void changePage(int index);
	void pageLeft();
	void pageRight();
	void setWidgetTooltipsVisible(bool visible);
	// Open the file a definition lives in (an included .inc or .udo) and jump
	// to the definition there.
	void openFileAtLine(const QString &path, int line, int column);
	void closeExtraPanels(); // to close help and console panels when esc is pressed in the editor

	//    void updateWidgets();
	void openExample();
	// Switch between same-named .orc and .sco files in the same folder.
	void switchOrcSco();
	// Write a .csd wrapper around the current .orc (and its companion score).
	void convertToCsd();
    void statusBarMessage(QString message);
    // Show the opcode signature as rich text (optional arguments and the
    // description use a subdued colour). QStatusBar's own temporary message
    // is painted as plain text, so this uses a label instead.
    void showOpcodeSyntax(const QString &html);
	//    void registerLiveEvent(QWidget *e);
	void evaluateCsound(QString code = QString());
	void breakpointReached();
    void openExternalBrowser(QUrl url = QUrl());

    QMenu *createPopupMenu() override;

    void increaseFontSize();
    void decreaseFontSize();
    void setWrapLines(bool enabled);
    void setToolbarVisible(bool visible);
    void setEditorScrollBarVisible(bool visible);


signals:
    void rissetDetectionFinished();
    void recordingStateChanged(DocumentPage *page, bool recording);

protected:
	virtual void closeEvent(QCloseEvent *event);
	virtual void showEvent(QShowEvent *event);
	void resizeEvent(QResizeEvent *event) override;
	bool eventFilter(QObject *obj, QEvent *event) override;
	int rightDockColumnWidth() const;
	void recordRightDockRatio();
	bool currentPageIsReadOnly() const;
	void applyCodePadAppearance();
	void updatePluginDependencyBanner();
	//    virtual void keyPressEvent(QKeyEvent *event);
private slots:
	void open();
	void reload();
	void openFromAction();
	void openFromAction(QString fileName);
    void handleDroppedFiles(QList<QUrl> urls, QPoint globalPos);
	bool save();
	bool saveAs();
	bool saveNoWidgets();
	void info();
	void showEmbeddedFiles();
	void showPlugins();
	void showOpcodeSignatures();
	void showPluginsForDependencies(const QStringList &plugins);
	// Edition
	void copy();
	void cut();
	void paste();
	void undo();
	void redo();
	void comment();
	void tabsToSpaces();
	void killLine();
	void killToEnd();
	void duplicateLine();
	void moveLineUp();
	void moveLineDown();
	void toggleFold();
	void foldAll();
	void unfoldAll();
	void scrollDown();
	void scrollUp();
	void showWordOccurrences();
	void goBack();
	void selectCurrentSection();
	void evaluate(QString code = QString());
	void evaluateString(QString evalCode);
	void setWidgetEditMode(bool);  // This is not necessary as the action is passed and connected in the widget layout
	void onFocusChanged(QWidget *old, QWidget *now);
	QuteWidget *widgetForKeyPress(QKeyEvent *event);
	int presetIdForKeyPress(QKeyEvent *event);
	void duplicate();
	void toggleLockedWidgets();
	void exportPdf();
	void findReplace();  // Direct to current Page
	void findString();  // Direct to current Page
	void findPrevious();  // Direct to current Page
	void showUtilities(bool);
	void getToIn();
	void inToGet();
	void insertMidiControlInstrument();
    void saveWidgetsToQml();
	void setCurrentAudioFile(const QString fileName);
	void setEditorFocus();
	void setHelpEntry();
    // Forward the debounced editor scope to the inspector, but only when the
    // signal comes from the page that is actually current.
    void updateInspectorScope(int scopeLine);
    // Show the same entry Opcode Entry would, but as a quick-reference card
    // next to the cursor instead of in the help panel.
    void showQuickReference();
    void helpForEntry(QString text, bool external=false, bool focusHelpPanel=true);
    void setFullScreen(bool full);
    void checkFullScreen();
    void setEditorFullScreen(bool full);
    void setHtmlFullScreen(bool full);
    void setHelpFullScreen(bool full);
    void setWidgetsFullScreen(bool full);
    void maximizePanel(bool maximize);
    void restoreMaximizedPanel();
    void focusEditor();
    void focusWidgets();
    void focusHelp();
    void focusInspector();
    void toggleWidgetsPanel();
    void toggleHelpPanel();
    void toggleInspectorPanel();
    void toggleConsolePanel();
    void showDebugger(bool show);
	void showVirtualKeyboard(bool show);
	void showTableEditor(bool show);
	void virtualKeyboardActOff(QObject *parent=0);
	void tableEditorActOff(QObject *parent=0);
	void showHtml5Gui(bool show);
	void showMidiLearn();
	void virtualMidiIn(QVariant on, QVariant note, QVariant channel, QVariant velocity);
	void virtualCCIn(int channel, int cc, int value);
	void virtualPitchBendIn(int channel, int value);
	void virtualKeyboardSettingsChanged(int layout, int channel, int velocity,
	                                    int octave, bool clickPositionVelocity);
	void handleTableSyntax(QString syntax);
	void openManualExample(QString fileName);
    //void openExternalBrowser(QUrl url = QUrl()); // moved to public slots to connect with helpPanel
	void openPdfFile(QString name);
	void openFLOSSManual();
	void openQuickRef();
	void openOnlineDocumentation();
	void showManualOnline();
	void resetPreferences();
	void reportBug();
	void downloadManual();
	void about();
	void donate();
    void documentWasModified(bool status=true);
    // Show playing / recording state of a document tab. The single tab icon
    // must be restored after playback ends.
    void updateTabIcon(int index);
    // Mark a modified document with a trailing "*" in its tab label, and
    // remove it again once the document is saved or reverted.
    void updateTabText(int index);
    void configure();
	void applySettings();
	void updatePlayRenderStatusTips();
	void applyWidgetStyle();
	void applyPaletteToChrome(); // re-assert the app palette on tool/menu bars (see setColors)
	void setCurrentOptionsForPage(DocumentPage *p);
	// Session-only font magnification for the editor/console/codepad. The
	// settings dialog stores the base point sizes; these helpers combine them
	// with the transient zoom deltas without ever writing the settings back.
	double editorDisplayFontPointSize() const;
	double codePadDisplayFontPointSize() const;
	double consoleDisplayFontPointSize() const;
	// Checks the realtime audio settings before a performance and returns a
	// user-facing description, or an empty string when they are usable.
	QString validateRealtimeAudioSettings();
	void showInvalidAudioSettings(const QString &message);
	void applyDefaultDockLayout(); // initial dock arrangement when there is no saved layout
	void ensurePanelTabOrder(); // Widgets before Help in the right-hand tab group
	// Move the widget layouts between the dock panel and their own windows
	// when the widget mode is changed in the settings dialog.
	void applyWidgetModeChange();
	void runUtility(QString flags);
	//     void widgetDockLocationChanged(Qt::DockWidgetArea area);
	void setDefaultKeyboardShortcuts();
	void toggleLineArea();
	void toggleParameterMode();
    void autocomplete();
    void insertOpcode();
    void highlightWidgetChannel();
    void highlightSelectedWidgetChannels();
//	void showParametersInEditor();
	void onNewConnection(); // when new client is connecting to localServer
	void onReadyRead(); // when message comes in
	void disableInternalRtMidi();
    void focusToTab(int tab);
    void ambiguosShortcut();
    void testAudioSetup();
    void checkSyntaxMenuAction();
    void tabMoved(int to, int from);
    void openExamplesFolder();
    void setLineAndColumn(int line, int column);
    void updateReadOnlyIndicator();
    void updatePerformanceInfo(DocumentPage *page = nullptr);

    DocumentPage *getCurrentDocumentPage() {
        if(curPage < 0 || curPage >= documentPages.size())
            return nullptr;
        return documentPages[curPage];
    }
    // The editor that currently has focus: the codepad or the current
    // document's editor. Used by editor actions so their shortcuts work in both.
    DocumentView *activeEditorView() const;
    void gotoLineDialog();
    // Jump to the definition of the name at the cursor.
    void goToSource();
    // Opcodes/instruments/<CsScore> of the current document and its includes.
    void goToAnything();

#ifdef CSQT_DEBUGGER
	void runDebugger();
	void stopDebugger();
	void pauseDebugger();
	void continueDebugger();
	void addBreakpoint(int line, int instr, int skip);
	void addInstrumentBreakpoint(double instr, int skip);
	void removeBreakpoint(int line, int instr);
	void removeInstrumentBreakpoint(double instr);
#endif
    void applyThemeFromSystem(Qt::ColorScheme scheme);
    void setColors(QString themeMode);
    void onExternalFileChanged(const QString &path);
    void showTabContextMenu(const QPoint &pos);

private:
	void createActions();
	void setKeyboardShortcutsList();
	void connectActions();
	QString getExamplePath(QString dir);
    // The entry Opcode Entry and Quick Reference look up: a long option on the
    // line of the cursor, or the word under the cursor.
    QString helpEntryWord();
    // The help page of a name for the floating card: a docstring for a UDO or
    // an instrument from the scan, or the parsed opcodes.xml data for a
    // built-in opcode. Empty when the name is not known.
    QString quickReferenceHtml(const QString &word, DocumentPage *page);
    // Show that card from the ctrl+hover lookup, anchored at the mouse.
    void showQuickReferenceAt(DocumentPage *page, const QString &word,
                              const QPoint &globalAnchor);
	void createMenus();
	void fillExampleMenu();
    void fillExampleSubmenu(QDir dir, QMenu *m, int depth);
	void fillFileMenu();
	void addToRecentFiles(const QString &fileName);
	void createToolBars();
    void createStatusBar();
	void readSettings();
	void storeSettings();
	void writeSettings(QStringList openFiles=QStringList(), int lastIndex = 0);
	void clearSettings();
    void setToolbarIconSize(int size);
    int execute(QString executable, QString options);
    int startProcess(QString executable, const QStringList &args, QString *errorString = nullptr,
                     const QString &feature = QStringLiteral("external"));
    void reportExternalLaunchFailure(const QString &tool, const QString &toolPath,
                                     const QUrl &url, const QString &errorString);
    //    bool saveCurrent();
	int makeNewPage(QString fileName, QString text, bool activate = true,
	                 int insertAt = -1, bool readOnly = false);
	bool loadCompanionFile(const QString &fileName, bool activate = true,
	                       int insertAt = -1, bool readOnly = false);
	// Detached Widget-Only documents: they live in their own top-level widget
	// window and are not part of documentPages/tabs.
	WidgetWindow *openWidgetWindow(const QString &fileName, bool readOnly = false,
	                               bool autoPlay = false);
	WidgetWindow *openWidgetWindowFromText(const QString &fileName, const QString &text,
	                                       bool readOnly = false, bool autoPlay = false,
	                                       bool canReturnToNormalMode = false,
	                                       bool editorReadOnly = false);
	// Convert a user-created Widget-Only window back into an editor tab.
	// Only allowed when the window records that the user switched to Widget-Only
	// mode from the editor.
	void switchWidgetWindowToEditor(WidgetWindow *window);
	// Keep the shared Widget Edit Mode action in sync with the panel of the
	// active window (main editor or Widget-Only window) and its edit state.
	void syncWidgetEditAction();
	// Restore and activate the main editor window after a helper top-level
	// widget window (Widget-Only or detached panel) has been dismissed.
	void bringMainWindowToFront();
	void removeWidgetWindow(WidgetWindow *window);
	bool playDetached(DocumentPage *page);
	void stopDetached(DocumentPage *page);
	void loadPendingSessionFile();
	// Enable/disable the actions that only make sense for some file types and
	// install the shortcut guards that explain why a .udo cannot be performed.
	void updateFileTypeActions();
	// In full kiosk mode keep the hidden main window from offering file
	// dialogs, editor panels, help or a second window. Only the widget window
	// and the settings dialog may be used.
	void applyFullKioskRestrictions();
	void updateEvaluateAction();
	void updateRecordAction();
	void rebuildRecordShortcutGuards(bool install);
	void showRecordingRequiresPerformance();
	void showUdoNotRunnable();
	void setCurrentFile(const QString &fileName);
	void setTabTextForPage(int index, const QString &fileName);
	// Compose the window title from the current file and the
	// "Include active file in the window title" setting.
	void updateWindowTitle();
	QString strippedName(const QString &fullFileName);
	QString generateScript(bool realtime = true, QString tempFileName = "", QString executable = "");
	void getCompanionFileName();
	void setWidgetPanelGeometry();
	int isOpen(QString fileName);  // Returns index of document if open -1 if not open
	//    void markErrorLine();
	QString getSaveFileName();
	// void createQuickRefPdf();
	void deleteTab(int index = -1);
	void setupEnvironment();
	// Enumerate audio/MIDI modules and the selected backend's devices. This
	// starts Csound, so it is deferred until after the window is shown and run
	// synchronously before the first realtime performance or settings dialog.
	void ensureAudioMidiDiscovery();
	// The include directories from CsoundQt's settings. The document's own
	// --env:INCDIR options are added by DocumentPage.
	QStringList configuredIncludePaths() const;
    void openHtmlHelp(QString fileName, QString entry, bool external,
                      bool focusHelpPanel = true);
    void showHelpPanelForAction(bool focusHelpPanel);
    // Drag & drop of non-Csound files
    void showDroppedFileMenu(const QString &fileName, const QPoint &globalPos);
    QString droppedFilePath(const QString &fileName, bool absolute) const;
    void insertDroppedFtgen(const QString &fileName);
    void insertDroppedScoreTable(const QString &fileName);
    int nextFreeTableNumber();

    // Temporary copies of documents being played. They live in a per-session
    // directory under the system temporary directory. Files that survive an
    // abnormal exit are offered for recovery on the next start.
    QString sessionTempDir();
    // Writes the document to a session file. A positive renderLimit rewrites
    // the score in that copy so that the performance stops after that many
    // seconds, without touching the file on disk.
    QString writePlaybackTempFile(DocumentPage *page, const QString &sourceFileName,
                                  double renderLimit = 0.0);
    void removePlaybackTempFile(DocumentPage *page);
    void cleanupPlaybackTempFiles();
    void checkForRecoveredFiles();
    void openRecoveredFile(const QString &path);

    ConfigLists m_configlists;
	QTabWidget *documentTabs;
	QWidget *m_documentCentralWidget = nullptr;
	QFrame *m_pluginDependencyBanner = nullptr;
	QLabel *m_pluginDependencyLabel = nullptr;
	QLabel *m_pluginDependencyUnavailableLabel = nullptr;
	QPushButton *m_installPluginsButton = nullptr;
	QToolButton *m_pluginDependencyCloseButton = nullptr;
    QStringList m_pluginDependencyInstallList;
    QString m_pluginDependencyKey;
    QString m_dismissedPluginDependencyKey;
    bool m_pluginDependenciesUnavailable = false;
	QVector<DocumentPage *> documentPages;
	struct PendingSessionFile {
		QString path;
		bool beforeAnchor = false;
	};
	QList<PendingSessionFile> m_pendingSessionFiles;
	QPointer<DocumentPage> m_sessionAnchorPage;
	Options *m_options;
	DockConsole *m_console;
	DockHelp *helpPanel;
	WidgetPanel *widgetPanel;  // Dock widget, for containing the widget layout
	QDockWidget *m_scratchPad;

	QQuickWidget *m_virtualKeyboard, *m_tableEditor;
	QPointer <QQuickWidget> m_virtualKeyboardPointer, m_tableEditorPointer; // to control, if the object is deleted
	// The most recently started real-time page receives virtual MIDI. This can
	// be a detached widget-only page (e.g. AudioMidiTest), not documentPages[curPage].
	QPointer<DocumentPage> m_virtualMidiTargetPage;
	int m_virtualKeyboardPitchBendChannel = 0;

#if defined(CSQT_QTHTML)
public: CsoundHtmlView *csoundHtmlView;
#endif
    void applyThemeToPage(DocumentPage *p);
    // Turn the editor theme choice into the theme id used by the highlighter.
    void resolveHighlightingTheme();

    // Active realtime recordings and the render-history entries they create.
    struct ActiveRecording {
        QPointer<DocumentPage> page;
        QString outputPath;
        QString csdFile;
        QString formatName;
        int sampleRate = 0;
        qint64 startMs = 0;
    };
    QList<ActiveRecording> m_activeRecordings;
    QTimer *m_recordingClockTimer = nullptr;
    void finishRecording(DocumentPage *page);
    void finalizeRecording(const ActiveRecording &recording);
    void updateRecordingClock();

    // Offline rendering. Each document can have at most one render running;
    // the status bar shows the render of the current tab. The document keeps
    // producing values while its widget display is frozen.
    struct RenderState {
        QString outputPath;
        QString csdFile;
        QString formatName;      // e.g. "32 bit float", shown in the history
        QString scoreFile;       // session copy, removed when the render ends
        double duration = 0.0;   // expected length for the progress bar
        double scoreTime = 0.0;  // highest score time seen
        qint64 fileSize = 0;     // output size as it grows
        int sampleRate = 0;
        int percent = -1;
        bool noSound = false;    // --nosound: no file is written
        bool stopped = false;    // the Stop button ended this render
    };
    QHash<DocumentPage *, RenderState> m_renderStates;
    // Result of the last render of a document. Kept in the status bar until
    // Escape, the next performance or the next render of that document.
    struct FinishedRender {
        QString text;
        QString path;
        double duration = 0.0;
        qint64 size = 0;
        bool fileExists = false;
    };
    QHash<DocumentPage *, FinishedRender> m_renderFinished;
    void startRenderStatus();
    void updateRenderStatusForCurrentPage();
    void hideRenderStatus();
    void finishRenderStatus(DocumentPage *page);
    // Forget a render without recording it (the document is being closed).
    void discardRenderStatus(DocumentPage *page);
    // Remove the finished-render message of a document (Escape or a new
    // performance).
    void dismissFinishedRender(DocumentPage *page);
    void stopRender(DocumentPage *page);
    QTimer *m_renderProgressTimer = nullptr;
    QWidget *m_renderStatusWidget = nullptr;
    QLabel *m_statusMessageLabel = nullptr;  // rich-text opcode signature
    QLabel *m_renderPercentLabel = nullptr;
    QLabel *m_renderInfoLabel = nullptr;   // elapsed time and file size
    QPushButton *m_renderFileButton = nullptr;
    QPushButton *m_renderHistoryButton = nullptr;
    QPushButton *m_renderStopButton = nullptr;
    QProgressBar *m_renderProgressBar = nullptr;
    QString m_renderFilePath;        // file the status bar refers to
    bool m_renderFileCanOpen = false;

    // Per-session list of completed render jobs shown by Render History.
    struct RenderJob {
        int id = 0;
        QString csdFile;
        QString soundFile;
        QString format;
        double duration = 0.0;
        int sampleRate = 0;
        double peakDb = 0.0;        // valid when peakComputed
        bool peakComputed = false;  // the async analysis has finished
    };
    QVector<RenderJob> m_renderHistory;
    QPointer<QDialog> m_renderHistoryDialog;
    QPointer<QDialog> m_pluginsDialog;
    QTableWidget *m_renderHistoryTable = nullptr;
    void refreshRenderHistoryTable();
    int m_nextRenderJobId = 1;
    // Inline rename of the sound file in the history table.
    QPointer<QLineEdit> m_renderRenameEdit;
    int m_renderRenameRow = -1;
    void startRenderRename(int row);
    void commitRenderRename();
    void cancelRenderRename();
    void confirmAndDeleteRenderRow(int row);
    void deleteRenderJob(int row);
    // Ad-hoc auditioning of render-history files with a standalone Csound.
    RenderFilePlayer *m_renderPlayer = nullptr;
    QTimer *m_renderPlaybackTimer = nullptr;
    QString m_playingRenderFile;
    bool startRenderPlayback(const RenderJob &job);
    void stopRenderPlayback();

    // Last choices of the Render dialog; persisted with the other settings.
    RenderDialog::Settings m_renderDialogSettings;
    // Opens the Render dialog (when showDialog) and starts the render.
    void renderDocument(bool showDialog);

private:
	DocumentPage *virtualMidiTargetPage() const;
	//    QString m_widgetClipboard;
	Inspector *m_inspector;
#ifdef CSQT_DEBUGGER
	DebugPanel *m_debugPanel;
	CsoundEngine *m_debugEngine;
#endif
	MidiHandler *midiHandler;
	MidiLearnDialog *m_midiLearn;
	QVector<QAction *> m_keyActions; //Actions which have keyboard shortcuts
	// Shortcuts the actions had before the stored assignments were applied.
	// The Shortcuts page marks deviations from them and can restore a row.
	QHash<QAction *, QKeySequence> m_defaultShortcuts;
	// Replacement shortcuts shown while a .udo is active. The run actions are
	// disabled, so their real shortcuts do not fire; these only explain why.
	// Single-chord sequences are intercepted by eventFilter() (so a sequence
	// shared with an enabled action cannot become ambiguous); the QShortcuts
	// cover multi-chord sequences.
	QList<QShortcut *> m_udoShortcutGuards;
	QList<QKeySequence> m_udoShortcutSequences;
	QList<QShortcut *> m_recordShortcutGuards;
	QList<QKeySequence> m_recordShortcutSequences;
	QMenu *fileMenu;
	QMenu *recentMenu;
	QMenu *editMenu;
	QMenu *controlMenu;
	QMenu *viewMenu;
	QMenu *helpMenu;
//	QToolBar *fileToolBar;
//	QToolBar *editToolBar;
	QToolBar *controlToolBar;
	QToolBar *configureToolBar;
	QAction *newAct;
	QAction *openAct;
	QAction *reloadAct;
	QAction *saveAct;
	QAction *saveAsAct;
	QAction *saveNoWidgetsAct;
	QAction *switchOrcScoAct = nullptr;
	QAction *convertToCsdAct = nullptr;
	QAction *closeTabAct;
	QAction *previousTabAct = nullptr;
	QAction *nextTabAct = nullptr;
	QAction *toggleWidgetOnlyAct;
	QAction *toggleWidgetsDockAct = nullptr;
	QAction *exportPdfAct;
	QAction *infoAct;
	QAction *embeddedFilesAct = nullptr;
	QAction *pluginsAct = nullptr;
	QAction *exitAct;
	QList<QAction *> openRecentAct;
	QAction *undoAct;
	QAction *redoAct;
	QAction *cutAct;
	QAction *copyAct;
	QAction *pasteAct;
	QAction *duplicateAct;
	QAction *toggleLockedWidgetAct;
    // Panel-only alignment and z-level shortcuts (configurable, edit mode).
    QAction *alignLeftAct = nullptr;
    QAction *alignRightAct = nullptr;
    QAction *alignTopAct = nullptr;
    QAction *alignBottomAct = nullptr;
    QAction *sendToBackAct = nullptr;
    QAction *sendBackwardAct = nullptr;
    QAction *bringForwardAct = nullptr;
    QAction *sendToFrontAct = nullptr;
	QAction *toggleWidgetNameOverlayAct = nullptr;
	QAction *toggleWidgetKeyboardShortcutsOverlayAct = nullptr;
	QAction *resetWidgetZoomAct = nullptr;
	QAction *toggleWidgetToolbarAct = nullptr;
	QAction *widgetPropertiesAct = nullptr;
	QAction *presetManagerAct = nullptr;
	QAction *resetWidgetsAct = nullptr;
	QAction *newWidgetAct = nullptr;
	QAction *evaluateAct;
	QAction *selectInstrOpcodeAct;
	QAction *getToInAct;
	QAction *inToGetAct;
	QAction *highlightWidgetChannelAct;
	QAction *highlightWidgetChannelsAct;
	QAction *midiControlAct;
    QAction *qmlAct;
    QAction *findAct;
	QAction *findAgainAct;
	QAction *findPreviousAct;
	QAction *configureAct;
	QAction *editAct;
	QAction *runAct;
    QAction *checkSyntaxAct;
	QAction *runTermAct;
	QAction *pauseAct;
	QAction *stopAct;
	QAction *stopAllAct;
	QAction *recAct;
	QAction *renderAct;
	QAction *renderHistoryAct;
	QAction *showHelpAct;
	QAction *showManualOnlineAct;
	QAction *showFlossManualAct;
	QAction *downloadManualAct;
	QAction *showGenAct;
	QAction *
	showOpcodeQuickRefAct;
	QAction *showConsoleAct;
    QAction *raiseConsoleAct;
    QAction *viewFullScreenAct;
    QAction *maximizePanelAct;
    QAction *focusEditorAct;
    QAction *focusWidgetsAct;
    QAction *focusHelpAct;
    QAction *focusInspectorAct;
#ifdef CSQT_DEBUGGER
	QAction *showDebugAct;
#endif
	QAction *showVirtualKeyboardAct;
	QAction *showTableEditorAct;
#if defined(CSQT_QTHTML)
	QAction *showHtml5Act;
    QAction *raiseHtml5Act;
#endif
	QAction *midiLearnAct;
	QAction *setHelpEntryAct;
	QAction *quickReferenceAct;
	QAction *browseBackAct;
	QAction *browseForwardAct;
	QAction *externalBrowserAct;
	QAction *openQuickRefAct;
	QAction *openDocumentationAct;
	QAction *showUtilitiesAct;
	QAction *showWidgetsAct;

	QAction *showInspectorAct;
	QAction *showScratchPadAct;
    QAction *raiseScratchPadAct;
	QAction *commentAct;
	//    QAction *uncommentAct;
	QAction *tabsToSpacesAct;
	QAction *killLineAct;
	QAction *killToEndAct;
	QAction *duplicateLineAct;
	QAction *moveLineUpAct;
	QAction *moveLineDownAct;
	QAction *toggleFoldAct;
	QAction *foldAllAct;
	QAction *unfoldAllAct;
	QAction *scrollDownAct;
	QAction *scrollUpAct;
    QAction *gotoLineAct;
    QAction *goBackAct = nullptr;
    QAction *goToSourceAct = nullptr;
    QAction *goToAnythingAct = nullptr;
	QAction *aboutAct;
	QAction *donateAct;
	//    QAction *aboutQtAct;
	QAction *resetPreferencesAct;
	QAction *reportBugAct;
    QAction *lineNumbersAct;
	QAction *showOccurrencesAct;
	QAction *parameterModeAct;
    QAction *autocompleteAct;
    QAction *insertOpcodeAct;
    QAction *queryOpcodeSignaturesAct;
//	QAction *showParametersAct;
    QAction *openExamplesFolderAct;
    QAction *increaseFontAction;
    QAction *decreaseFontAction;
    QAction *wrapLinesAct;
    QAction *toggleToolbarAct;
    QAction *toggleScrollBarAct;

    QSignalMapper *focusMapper;
	int curPage;
	int curCsdPage;  // To recall last csd visited
	int configureTab; // Tab in last configure dialog accepted
	QString lastUsedDir;
	QString lastFileDir;
	QString quickRefFileName;
	QStringList recentFiles;
	QStringList lastFiles;
	QStringList tempScriptFiles; //Remember temp files to delete them later
	QString m_sessionTempDir;
	QLockFile *m_sessionLock = nullptr;
	QHash<DocumentPage *, QString> m_playbackTempFiles;
	bool m_recoveryChecked = false;
	int lastTabIndex;
	bool m_resetPrefs; // Preferences were reset: do not save any settings until restart
	// Decides when the current document is scanned and hands the result to
	// the document, the inspector and the opcode completion.
	ScanService *m_scanService = nullptr;
	// The configured include path the pages currently know about, to avoid
	// rescanning every document on each Apply when the setting did not change.
	QStringList m_appliedIncludePaths;
	// The user-defined opcodes of the current document, in the form the
	// opcode completion expects. The parser keeps a pointer to this map, so
	// it is updated in place rather than replaced.
	QHash<QString, Opcode> m_udosMap;
	bool m_closing; // CsoundQt is closing (to inform timer threads)
	bool m_fullKiosk = false;      // started with --kiosk: only one widget window
	bool m_noRecovery = false;     // started with --no-recovery: skip crash recovery
	bool m_fullKioskReady = false; // startup file is loaded; block further files
    QList<WidgetWindow *> m_widgetWindows; // detached widget-only documents
    // Session-only set of editor documents whose widget layout is detached
    // from the shared docked panel.
    QSet<DocumentPage *> m_detachedWidgetPages;
    // Detached panels live in a scroll area so zoom never resizes their window.
    QHash<DocumentPage *, QPointer<QWidget>> m_detachedWidgetWrappers;
    QWidget *detachedWidgetWindow(DocumentPage *page) const;
    UtilitiesDialog *utilitiesDialog;
	QString currentAudioFile;
	QString initialDir;
	QMutex closemutex;
	QLocalServer * m_server; // for receiving 'open file' messages from other instances
#ifdef MACOSX_PRE_SNOW
	MenuBarHandle menuBarHandle;
#endif
    QByteArray m_preFullScreenState;
    QString m_fullScreenComponent;
    bool m_editorWasMaximized = false; // main window state before editor full screen
    QDir m_rissetDataPath;
    bool m_rissetInitialized = false;
    bool m_rissetDetecting = false;
    bool m_rissetReady = false;
    bool m_rissetRegenerateOpcodes = false;
    bool m_audioMidiDiscovered = false;
    bool m_realtimeAudioValidated = false;
    QString m_helpStartPage;
    QString m_appliedCsdocdir; // csdocdir value currently applied to the help panel
    bool m_helpLoaded = false;
    bool m_startupShown = false;
    bool m_hasSavedDockState = false;   // a saved dock layout was restored
    bool m_applyDefaultDockLayout = false; // arrange docks on first show (no saved layout)
    bool m_appliedWidgetsIndependent = false; // widget mode currently in use
    // Transient Ctrl++/Ctrl+- font magnification (session only). The base
    // point sizes live in Options and are only changed from the settings dialog.
    double m_editorFontZoomDelta = 0.0;
    double m_codePadFontZoomDelta = 0.0;
    double m_consoleFontZoomDelta = 0.0;
    double m_editorBaseFontPointSize = -1.0;
    double m_codePadBaseFontPointSize = -1.0;
    double m_consoleBaseFontPointSize = -1.0;
    bool m_panelTabsOrdered = false;    // Widgets/Help tab order already enforced
    qreal m_rightDockRatio = -1.0;      // right dock width / window width (<0 = unset)
    int m_lastWindowWidth = 0;          // last window width seen in resizeEvent
    QSize m_pendingWindowSize;          // size to re-apply once the window is shown
    bool m_manualDownloadInProgress = false;
    bool isDarkPalette;
    QStringList m_longOptions = {
        "--syntax-check-only", "--control-rate=", "--messagelevel=",
        "--env:", "--dither", "--sched", "--omacro:", "--smacro:",
        "--verbose", "--sample-accurate", "--realtime", "--nodisplays",
        "--nchnls=", "--nchnls_i=", "--sinesize", "--daemon",
        "--port=", "--use-system-sr", "--ksmps=",
        "--limiter", "--udp-echo", "--opcode-dir=", "-+rtmidi", "-+rtaudio",
        "--format"
    };
    QLabel *lineAndColumnLabel;
    QLabel *readonlyLabel = nullptr;
    QLabel *performanceInfoLabel = nullptr;
    QWidget *m_recordingStatusWidget = nullptr;
    QLabel *m_recordingTimeLabel = nullptr;
    QPalette makeAppPalette(bool dark);
    QFileSystemWatcher *m_fileWatcher;
    QSet<QString> m_pendingFileChanges;
    QSet<QString> m_selfSavedPaths;
};

class FileOpenEater : public QObject
{
	Q_OBJECT
public:
	FileOpenEater() {m_mw = 0;}
	void setMainWindow(CsoundQt *mainWindow) {
		m_mw = mainWindow;
		while (!fileEventQueue.isEmpty()) {
			QString fileName = fileEventQueue.takeFirst();
            qDebug() << "FileOpenEater::setMainWindow  opening file" << fileName << ENDL; // use macro for Qt version compatibility
			m_mw->loadFileFromSystem(fileName);
		}
	}
	QStringList fileEventQueue;
protected:
	bool eventFilter(QObject *obj, QEvent *event)
	{
		if (event->type() == QEvent::FileOpen) {
			QFileOpenEvent *fileEvent = static_cast<QFileOpenEvent*>(event);
			if (m_mw == 0) {
				fileEventQueue << fileEvent->file();
			}
			else {
				m_mw->loadFileFromSystem(fileEvent->file());
			}
			qDebug() << "FileOpenEater::eventFilter " << fileEvent->file();
			return true;
		} else {
			// standard event processing
			return QObject::eventFilter(obj, event);
		}
	}

	CsoundQt *m_mw;
};

#endif
