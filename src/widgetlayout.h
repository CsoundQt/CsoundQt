/*
	Copyright (C) 2010 Andres Cabrera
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

#ifndef WIDGETLAYOUT_H
#define WIDGETLAYOUT_H

#include <QtGui>
#include <QElapsedTimer>
#include <QScrollArea>
#include <atomic>

#define CSQT_MAX_EVENTS 4096
#define CSQT_CURVE_BUFFER_MAX 4096

enum class MouseChngetSupport {
	DetectAtStart = 0,
	Disabled = 1,
	Always = 2
};

#include "qutewidget.h"
#include "curve.h"
#include "embeddedfiles.h"
#include "widgetpreset.h"
#include "widgettooltipmode.h"

class QDoubleSpinBox;
class QComboBox;

// Single-producer / single-consumer lock free ring buffer.
// Used to hand values from Csound's performance thread to the GUI thread
// without blocking the audio callback and without allocating.
template <typename T, unsigned N>
class CsqtSpscQueue
{
public:
	// Only the producer (audio thread) calls this. Returns false if full.
	bool push(const T &item) {
		const unsigned tail = m_tail.load(std::memory_order_relaxed);
		const unsigned next = (tail + 1) % N;
		if (next == m_head.load(std::memory_order_acquire)) {
			return false;
		}
		m_data[tail] = item;
		m_tail.store(next, std::memory_order_release);
		return true;
	}

	// Only the consumer (GUI thread) calls this. Returns false if empty.
	bool pop(T &item) {
		const unsigned head = m_head.load(std::memory_order_relaxed);
		if (head == m_tail.load(std::memory_order_acquire)) {
			return false;
		}
		item = m_data[head];
		m_head.store((head + 1) % N, std::memory_order_release);
		return true;
	}

private:
	T m_data[N];
	std::atomic<unsigned> m_head{0};
	std::atomic<unsigned> m_tail{0};
};

class QuteConsole;
class QuteGraph;
class WidgetCreateOverlay;
class QMimeData;
class QuteScope;
class QuteSpectrogram;
class QuteSpectrograph;
class QuteButton;
class FrameWidget;
class QuteTable;
class QuteWaveform;
class QuteVUMeter;
class QuteImage;
class BaseView;

class RegisteredController {
public:
	RegisteredController(QuteWidget * _widget, int _chan,int  _cc) {
		widget = _widget;
		chan = _chan;
		cc = _cc;
	}
	int chan;
	int cc;
	QuteWidget * widget;
};

class FocusBracketOverlay;
class KeyboardPositionOverlay;

class PeekKeyWatcher;

// QScrollArea used for contained widget panels. In addition to normal
// scrollbars it supports a pixel view offset so wheel zoom can keep the
// logical point under the cursor anchored even while the content is smaller
// than the viewport and scrollbars have no range yet.
class PanelScrollArea : public QScrollArea
{
	Q_OBJECT
public:
	explicit PanelScrollArea(QWidget *parent = nullptr);
	// Logical scroll target (positive moves the panel left/up). The range is
	// extended when an anchored zoom moves the logical view outside the normal
	// scrollbar range, so the hidden part stays reachable.
	QPoint scrollTarget() const;
	void setScrollTarget(const QPoint &desiredScroll);
	void resetScrollTarget();

protected:
	bool event(QEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;
	void resizeEvent(QResizeEvent *event) override;
	void scrollContentsBy(int dx, int dy) override;

private:
	void applyViewOffset();
	void applyScrollTarget(const QPoint &desiredScroll, bool extendRange);
	void refreshScrollRanges();

	QPoint m_viewOffset;
	QPoint m_scrollTarget;
	bool m_applyingViewOffset = false;
};

class WidgetLayout : public QWidget
{
	Q_OBJECT
	Q_PROPERTY(bool openProperties READ getOpenProperties WRITE setOpenProperties) // To make sure only one properties dialog is displayed at any one time
public:
	WidgetLayout(QWidget* parent);
	~WidgetLayout();
	//    unsigned int widgetCount();
	//    void loadWidgets(QString widgets);
	void loadXmlWidgets(QString xmlWidgets);
	void loadXmlPresets(QString xmlPresets);
	// True once the document has a <bsbPanel> (loaded from XML or created when
	// the first widget is added). False for a generic .csd without widgets.
	bool hasPanel() const { return m_hasPanel; }
	// Forget any loaded panel; used when a document has no <bsbPanel> element.
	void clearPanel();
	QString getWidgetsText(); // With full tags
	QString getPresetsText();
	QString getSelectedWidgetsText();
	bool openMidiPort(int port);
	void closeMidiPort();
	QVector<QuteWidget *> getWidgets() {return m_widgets;}
	// File name of the document that owns this widget panel. It is used to
	// resolve paths stored in widget properties (e.g. button images) relative
	// to the .csd instead of the process working directory.
	void setDocumentFileName(const QString &fileName);
	QString documentFileName() const { return m_documentFileName; }
	// Instrument names and numbers found by the document scan. Widget
	// properties dialogs use this to validate instrument fields (e.g. the
	// waveform's Selection Changed Instrument) and to offer autocompletion.
	void setInstrumentIdentifiers(const QStringList &identifiers);
	QStringList instrumentIdentifiers() const { return m_instrumentIdentifiers; }
	bool hasInstrument(const QString &identifier) const;
	// Literal channel names used in the document's code (from CodeScan),
	// offered when editing a widget's channel.
	void setEditorChannelNames(const QStringList &channels) {
		m_editorChannelNames = channels;
	}
	QStringList editorChannelNames() const { return m_editorChannelNames; }
	// Canonical form of a name/number: surrounding quotes removed, numeric
	// instruments normalised (so "01" and "1" compare equal).
	static QString normalizeInstrumentIdentifier(const QString &identifier);
	// Directory of the owning document; the current directory when the
	// document has not been saved yet.
	QString documentDirectory() const;
	// Embedded <CsFileB> files of the owning document. Widgets that store a
	// picture in the document (instead of only a path) use these to read it.
	void setEmbeddedFilesView(BaseView *view) { m_embeddedFilesView = view; }
	QVector<EmbeddedFile> embeddedFiles() const;
	QStringList embeddedFileNames() const;
	QByteArray embeddedFileData(const QString &name, bool *found = nullptr) const;
	bool setEmbeddedFile(const QString &name, const QByteArray &data,
	                     QString *error = nullptr);
	bool removeEmbeddedFile(const QString &name);
	bool removeEmbeddedFileIfUnused(const QString &name,
	                                QuteWidget *except = nullptr);
	// Widgets currently selected in the editor (empty when not editing)
	QList<QuteWidget *> getSelectedWidgets();
	bool isEditMode() const { return m_editMode; }
	// True when the panel (or one of its widgets, including its scroll area)
	// owns keyboard focus.
	bool hasFocusWithin() const;
	// Replace a Label with a TextBrowser preserving its geometry, styling and
	// text (rendered as Markdown).
	void transformLabelToTextBrowser(QuteWidget *widget);
	// Transform widgets between equivalent types, preserving geometry, styling,
	// channels and values where they have a counterpart.
	void transformSpinBoxToScrollNumber(QuteWidget *widget);
	void transformScrollNumberToSpinBox(QuteWidget *widget);
	void transformControllerToSlider(QuteWidget *widget);
	// Drag and drop from the edit-mode create overlay. The MIME payload is the
	// same stable type id used for the overlay icons (see m_createWidgetIcons).
	bool canCreateWidgetFromMime(const QMimeData *mime) const;
	void createWidgetFromMime(const QMimeData *mime,
	                          const QPoint &globalDropPos);
	QString widgetTypeForAction(QAction *action) const;
	QuteWidget *getHoveredWidget() const { return m_hoveredWidget.data(); }
	// Focus indicator appearance (Settings / Widgets), shared by all panels.
	static void setFocusIndicatorAppearance(bool enabled, int size, int lineWidth,
	                                        int offset, const QColor &color,
	                                        double opacity);
	void refreshFocusIndicator();
	// Ask the document to mark editor lines for this widget (or the current
	// selection when widget is nullptr).
	void highlightWidgetChannels(QuteWidget *widget = nullptr);

	// Data to/from widgets
	void setValue(QString channelName, double value);
	void setValue(QString channelName, QString value);
	void setValue(int index, double value);
	void setValue(int index, QString value);
	void setDisplayValue(QString channelName, double value);
	QString getStringForChannel(QString channelName, bool *modified = 0);
    double getValueForChannel(QString channelName, bool *modified = 0, double notfound = 0.0);
	// Rebuild and atomically publish the lock-free channel snapshot read by the
	// realtime input callbacks. Must be called on the GUI thread after the
	// channel map / widget set changed (e.g. after setupChannels()).
	void publishChannelSnapshot();
	void getMouseValues(QVector<double> *values);
	int getMouseX();
	int getMouseY();
	int getMouseRelX();
	int getMouseRelY();
	int getMouseBut1();
	int getMouseBut2();
	void setWidgetProperty(QString widgetid, QString property, QVariant value);
	QVariant getWidgetProperty(QString widgetid, QString property);
	void flush();

	// Behavior
	void setKeyRepeatMode(bool repeat);
	void showWidgetTooltips(WidgetTooltipMode mode);
	// Draw widget names/channels on top of widgets while editing.
	void setWidgetNameOverlayVisible(bool show);
	// Draw only keyboard shortcuts on top of widgets, hiding names/channels.
	void setWidgetKeyboardShortcutsOverlayVisible(bool show);
	// The context menu uses layout-local QActions for icons and text. Map them
	// to the application's configurable shortcut actions so the menu can show
	// the currently assigned shortcuts.
	void setContextShortcutSource(QAction *contextAction, QAction *shortcutAction);
	QAction *contextShortcutSource(QAction *contextAction) const;
	bool widgetKeyboardShortcutsOverlayVisible() const {
		return m_showKeyboardShortcutsOverlay;
	}
	void setWidgetToolTip(QuteWidget *widget, WidgetTooltipMode mode);
	void setContained(bool contained);
	// Whether an editor exists for this layout. Without one (a Widget-Only
	// window) editor-specific context actions are hidden.
	void setEditorAvailable(bool available);
	// New widgets may be added from the panel except in full kiosk mode.
	// This is separate from editor availability: a Widget-Only window has no
	// editor, but the user can still enter edit mode and add widgets.
	void setNewWidgetMenuAllowed(bool allowed);
	void setCurrentPosition(QPoint pos); // To set the mouse position for new widgets
	void setWidgetsLocked(bool lock);
	// The action is owned by the application (so it can be configured in the
	// shortcuts dialog); the layout only reflects its enabled state.
	void setToggleLockedAction(QAction *action);
	// The application's widget edit mode action. Used by the panel context menu
	// to turn edit mode on before creating a widget.
	void setEditModeAction(QAction *action);
	// Action that toggles the panel between detached window and docked panel,
	// used to show its configured shortcut in the panel context menu.
	void setDockWidgetsAction(QAction *action);
	// The application's name-overlay toggle action, shown at the bottom of the
	// edit-mode widget toolbar.
	void setWidgetNameOverlayAction(QAction *action);
	// The application's configurable reset-magnification action. The layout
	// mirrors its shortcut in the toolbar tooltip and context menu.
	void setZoomResetAction(QAction *action);
	// While the configured modifier chord is held, show names/channels on top
	// of the widgets even when the panel is not in edit mode. The persistent
	// name-overlay setting is untouched. An empty chord disables the peek.
	void setPeekNameOverlayVisible(bool visible);
	bool peekNameOverlayVisible() const { return m_peekNameOverlay; }
	void setNamePeekModifiers(Qt::KeyboardModifiers modifiers);
    void setUpdateRate(int rate) { m_updateRate = rate; }

	// Experimental channel probe: outline every widget whose channel (or
	// secondary channel) matches. The outline is temporary and is removed by
	// clearChannelHighlights(), Escape, a mouse click, or moving away from it.
	void highlightChannel(const QString &channel);
	void clearChannelHighlights();

	// Properties
	bool getOpenProperties() { return m_openProperties; }
	void setOpenProperties(bool open) {m_openProperties = open; }
	// Outer geometry refers to the geometry of the parent panel if not separate window
	void setOuterGeometry(QRect r);
	QRect getOuterGeometry();
	// Panel size with the per-panel zoom factored out (global scale stays).
	QSize unzoomedSize() const;

	// Points are the canonical unit for panel/widget geometry and visual
	// dimensions. Qt works in logical pixels; this scale converts between the
	// two, including the global widget scale and the per-file panel zoom.
	qreal unitScale() const;
	qreal layoutZoom() const { return m_layoutZoom * m_panelZoom; }
	// Global scale from Settings/Widgets.
	void setLayoutZoom(qreal zoom);
	// Per-file panel zoom on top of the global scale (shortcuts only; never
	// written to the document).
	qreal panelZoom() const { return m_panelZoom; }
	void setPanelZoom(qreal zoom);

	//    void getValues(QVector<QString> *channelNames,
	//                   QVector<double> *values,
	//                   QVector<QString> *stringValues);

	bool uuidFree(QString uuid);
	bool widgetNameFree(const QString &name, QuteWidget *exclude = nullptr); // empty names are always free
	bool renameWidget(QuteWidget *widget, const QString &newName); // Sets the widget name if free, updates the name->widget map. Returns false if the name is taken by another widget.

	// Called from Csound's performance thread. These only copy the raw
	// name/value into a lock free queue; the widgets themselves are updated
	// later on the GUI thread by processCsoundUpdates() (see updateData()).
	// outvalue updates keep the full newValue() semantics (widget properties,
	// feedback for chnget); values polled from chnset are plain widget values.
	bool enqueueOutputValue(const char *channelName, double value,
	                        bool outvalue = true);
	bool enqueueOutputString(const char *channelName, const char *value);
	// fromFile: the node is part of a panel loaded from a file, so the
	// panel-wide legacy geometry flag applies to it. Pasted or restored
	// widgets carry their own marker.
	int newXmlWidget(QDomNode node, bool offset = false, bool newId = false,
	                 bool fromFile = false);
	void registerWidget(QuteWidget *widget);

	// TEST: try to get midiBingins info
	QString getMidiControllerInstrument();

	QVector<QVector<int> > midiQueue;
	int midiWriteCounter;
	int midiReadCounter;

	// Notifiations
	void engineStopped(); // To let the widgets know engine has stopped (to free unused curve buffers)

	// Preset methods. Presets are addressed by a stable internal id; the
	// user-visible index is their 0-based position in the explicit preset order.
	bool setPresetName(int id, QString name);
	bool setPresetDescription(int id, const QString &description);
	bool setPresetShortcut(int id, const QString &shortcut);
	bool isOriginalPreset(int id) const;
	bool hasOriginalPreset() const;
	bool isPresetReadonly(int id) const;
	// When enforced (Kiosk/widget-only windows), readonly presets cannot be
	// updated, renamed, reordered or removed.
	void setPresetReadonlyEnforced(bool enforced);
	bool presetReadonlyEnforced() const { return m_enforceReadonlyPresets; }
	// Changing the readonly flag is a normal-mode-only operation.
	bool setPresetReadonly(int id, bool readonly);
	bool togglePresetReadonly(int id);
	// Presets shown to the user, in their current drag-and-drop order. In
	// restricted (Kiosk/widget-only) mode the internal "Original" preset is
	// omitted; in normal editor mode it is shown and can be edited like any
	// other preset.
	QVector<WidgetPreset> explicitPresets() const;
	// Move explicit preset(s) to a new 0-based position in the visible order.
	// Multiple presets keep the order given in ids.
	bool movePreset(int id, int newIndex);
	bool movePresets(const QList<int> &ids, int newIndex);
	// Insert copies at a 0-based position in the visible preset order. Returns
	// the ids of the inserted presets.
	QList<int> insertPresets(int position, const QVector<WidgetPreset> &source);
	// Replace the shown presets with a snapshot, keeping "Original" when it is
	// protected in restricted mode. Used by the preset manager's Revert button.
	void restorePresetsSnapshot(const QVector<WidgetPreset> &snapshot,
	                            int startupId);
	// The preset id marked as startup, or -1.
	int startupPresetId() const;
	// Mark one explicit preset as the startup preset. At most one can be set.
	bool setStartupPreset(int id);
	void clearStartupPreset();
	// Apply the startup preset, if one is defined. Called while opening a file.
	void applyStartupPreset();
	// Create the "Original" preset from the current widget state.
	// It is saved in the .csd like every other preset. In restricted mode it
	// is hidden and protected; in normal mode it is editable. Does nothing if
	// it already exists.
	void createOriginalPreset();
	// Restore the widget values of the saved "Original" preset.
	void resetToOriginalState();
	QString getPresetName(int id) const;
	QString getPresetDescription(int id) const;
	QString getPresetShortcut(int id) const;
	int presetIdForShortcut(const QString &shortcut) const;
	bool presetExists(int id) const;
	QVector<WidgetPreset> getPresets() const;
	bool presetNameExists(const QString &name, int excludeId = -1) const;
	int currentPresetId() const;
	// Create a preset from the current widget values. The id and sort order are
	// assigned automatically. Returns the new id, or -1 if the name is
	// empty/taken.
	int addPreset(const QString &name, const QString &description);
	// Store the current widget values under an existing preset, keeping its
	// id, sort order, name, description and timestamps.
	bool updatePreset(int id);
	// Remove the preset and return its position in the preset vector, or -1.
	int removePreset(int id);
	// Reinsert a removed preset (used by the presets dialog's undo). Returns the
	// restored id; a conflicting name/id gets a fresh one.
	int restorePreset(int position, const WidgetPreset &preset);

	// Curves from API
	void appendCurve(WINDAT *windat);
	void killCurve(WINDAT *windat);
	void newCurve(Curve* curve);
	void setCurveData(Curve *curve);
	uintptr_t getCurveById(uintptr_t id);
	void updateCurve(WINDAT *windat);
	int killCurves(CSOUND *csound);
	void clearGraphs(); // This also frees the memory allocated by curves.
	void flushGraphBuffer();

	void refreshWidgets();
	bool isModified();
	//    void passWidgetClipboard(QString text);

	void createContextMenu(QContextMenuEvent *event);  // When done outside container widget
	// Show the same menu at a layout position and global screen position.
	void createContextMenu(const QPoint &position, const QPoint &globalPos);

	// Show (once) an informational dialog about widget fonts that are not
	// bundled and were replaced; called after a file is loaded.
	void reportUnknownWidgetFonts();

	// Edition Actions  (Local edit actions without keyboard shortcuts as the main application handles that)
	QAction *cutAct;
	QAction *copyAct;
	QAction *pasteAct;
	QAction *clearAct;
	QAction *selectAllAct;
	QAction *duplicateAct;
	QAction *propertiesAct;

	// Create new widget Actions
	QAction *createSliderAct;
	QAction *createLabelAct;
	QAction *createDisplayAct;
	QAction *createScrollNumberAct;
	QAction *createLineEditAct;
	QAction *createSpinBoxAct;
	QAction *createButtonAct;
	QAction *createKnobAct;
	QAction *createCheckBoxAct;
	QAction *createMenuAct;
	QAction *createMeterAct;
	QAction *createConsoleAct;
	QAction *createGraphAct;
	QAction *createScopeAct;
    QAction *createSpectrogramAct;
    QAction *createSpectrographAct;
    QAction *createTableDisplayAct;
	QAction *createWaveformAct;
	QAction *createVUMeterAct;
	QAction *createImageAct;
	QAction *createTextBrowserAct;
	QAction *createTabContainerAct;
	QList<QPair<QAction *, QString>> m_createWidgetIcons;

	// Alignment Actions
	QAction *alignLeftAct;
	QAction *alignRightAct;
	QAction *alignTopAct;
	QAction *alignBottomAct;
	// Panel zoom (Ctrl++ / Ctrl+- when panel focused; Ctrl+Alt+0 reset)
	QAction *zoomInAct = nullptr;
	QAction *zoomOutAct = nullptr;
	QAction *zoomResetAct = nullptr;
	QAction *sendToBackAct;
    QAction *sendBackwardAct;
    QAction *bringForwardAct;
    QAction *sendToFrontAct;
	// Directional jump (Ctrl+arrows; edit selection or focused widget)
	QAction *selectLeftAct;
	QAction *selectRightAct;
	QAction *selectUpAct;
	QAction *selectDownAct;
	// Add the widget in that direction to the selection (Ctrl+Shift+arrows)
	QList<QAction *> selectAddActs;
	// Toggle CSQT_locked on the selected widgets (edit mode, Ctrl+L)
	QAction *toggleLockedAct = nullptr;
	QAction *distributeHorizontalAct;
	QAction *distributeVerticalAct;
	QAction *alignCenterHorizontalAct;
	QAction *alignCenterVerticalAct;

    // Value changes buffer to store all value changes from widgets that
    // have been triggered from the GUI
	QHash<QString, double> newValues;
	QHash<QString, QString> newStringValues;
	QMutex valueMutex;
	QMutex stringValueMutex;
	QReadWriteLock mouseLock;
	
	

    QString getQml();

    QuteWidgetType widgetNameToType(QString widgetName);
    void addCreateWidgetActionsToMenu(QMenu &menu);
    QList<QAction *> createWidgetActionList() const;
    void updateCreateActionIcons();
    void refreshThemeIcons();
    void showNewWidgetPopup(const QPoint &globalPos);
    // Create a widget from the edit-mode overlay, centred in the visible panel.
    void createWidgetFromOverlay(QAction *action);
    // Icon for the edit-mode overlay, chosen from the panel background rather
    // than from the application theme.
    QIcon iconForPanel(QAction *action) const;
    // Show or hide the edit-mode overlay according to the current option and
    // edit-mode state.
    void updateCreateOverlayVisibility();
    // Re-apply the flat scrollbar look to the scroll area containing this panel.
    void updateScrollBarStyle();
    
    QHash<QString, QList<QuteWidget *>> channelNameToWidgets;
    

public slots:
	QString createNewLabel(int x = -1, int y = -1, QString channel = QString());
	QString createNewDisplay(int x = -1, int y = -1, QString channel = QString());
	QString createNewScrollNumber(int x = -1, int y = -1, QString channel = QString());
	QString createNewLineEdit(int x = -1, int y = -1, QString channel = QString());
	QString createNewSpinBox(int x = -1, int y = -1, QString channel = QString());
	QString createNewSlider(int x = -1, int y = -1, QString channel = QString());
	QString createNewButton(int x = -1, int y = -1, QString channel = QString());
	QString createNewKnob(int x = -1, int y = -1, QString channel = QString());
	QString createNewCheckBox(int x = -1, int y = -1, QString channel = QString());
	QString createNewMenu(int x = -1, int y = -1, QString channel = QString());
	QString createNewMeter(int x = -1, int y = -1, QString channel = QString());
	QString createNewConsole(int x = -1, int y = -1, QString channel = QString());
	QString createNewGraph(int x = -1, int y = -1, QString channel = QString());
	QString createNewScope(int x = -1, int y = -1, QString channel = QString());
    QString createNewSpectrogram(int x = -1, int y = -1, QString channel = QString());
    QString createNewSpectrograph(int x = -1, int y = -1, QString channel = QString());
    QString createNewTableDisplay(int x= -1, int y= -1, QString channel = QString());
    QString createNewWaveform(int x = -1, int y = -1, QString channel = QString());
    QString createNewVUMeter(int x = -1, int y = -1, QString channel = QString());
    QString createNewImage(int x = -1, int y = -1, QString channel = QString());
    QString createNewTextBrowser(int x = -1, int y = -1, QString channel = QString());
	QString createNewTabContainer(int x = -1, int y = -1, QString channel = QString());

	void clearWidgets();
	void clearWidgetLayout();


	QStringList getUuids();
	QStringList listProperties(QString widgetid); // widgetid can be eihter uuid (prefered) or channel
	bool destroyWidget(QString widgetid);

	void propertiesDialog();
	void applyProperties();
	void selectBgColor();
	void selectFgColor();
	void setEditEnabled(bool enabled);
	void setEditMode(bool active);
	// Offline render: keep receiving values and keep sending input values to
	// Csound, but do not update or paint the widget displays.
	void setDrawingEnabled(bool enabled);
	bool drawingEnabled() const { return m_drawingEnabled; }
	// Whether the panel's document is currently performing. Used to decide
	// whether the panel context menu is allowed during performance.
	void setPerformanceRunning(bool running) { m_performanceRunning = running; }
	bool isPerformanceRunning() const { return m_performanceRunning; }
	bool contextMenuInPerformance() const { return m_contextMenuInPerformance; }
	bool shouldSuppressContextMenu() const {
		return m_performanceRunning && !m_contextMenuInPerformance;
	}
	MouseChngetSupport mouseChngetSupport() const { return m_mouseChngetSupport; }
	void setFrameColors(const QColor &unselected, const QColor &selected);
	// Opacity of the name/channel badges in edit mode and during the name-overlay
	// peek.
	void setNameOverlayOpacity(double opacity);
	void setNameOverlayCrisp(bool crisp);
	void deselectAll();
	void selectAll();
    // Select exactly one widget (used by scripted tests).
    void selectWidget(QuteWidget *widget);
	void widgetMoved(QPair<int, int>);
	void widgetResized(QPair<int, int>);
	void widgetResizedTopLeft(QPair<int, int>);
	void mousePressEventParent(QMouseEvent *event); // To receive events from ancestors when outside the widget area
	void mouseReleaseEventParent(QMouseEvent *event);
	void mouseMoveEventParent(QMouseEvent *event);
	// Update the values exposed through _Mouse* channels. Used by the panel
	// viewport filter when the pointer is outside the (smaller) layout widget.
	void updateMousePosition(const QPointF &globalPosition,
	                         const QPointF &layoutPosition);
	void setMouseButtonState(Qt::MouseButton button, bool pressed);
	void selectionChanged(QRect selection);
	// Rubber-band selection driven by a widget frame (Shift+drag started on a
	// widget); positions are global screen coordinates.
	void beginSelection(QPoint globalPos);
	// Same as beginSelection() but keeps the current selection until the
	// rubber band actually moves, so a bare Shift+click on a widget can add it
	// to the selection.
	void beginWidgetSelection(QPoint globalPos);
	void continueSelection(QPoint globalPos);
	void endSelection();
	// Selection navigation (edit mode): next/previous in widget order, or the
	// nearest widget in a direction, or the next widget below the cursor.
	void selectNextWidget(bool forward);
	void selectInDirection(int dx, int dy, bool addToSelection = false);
	void updateSelectActionsEnabled();
	void syncKeyboardPositionFromSelection();
	void selectThroughWidgets(QPoint globalPos);
	QSize getUsedSize();
	// Tab containers derive their members from geometry and stacking order.
	void recomputeTabMembership();
	void applyTabVisibility();
	QList<QuteWidget *> tabRecursiveMembers(QuteWidget *container) const;
	void adjustLayoutSize();
	void adjustWidgetSize();
	void setModified(bool mod = true);
	void setMouseOffset(int x, int y);

	// Preset slots
	void loadPreset(int id);
	void loadPresetFromIndex(int index);
	void clearCurrentPreset();
	// Ask for a name/description and store the current state. Returns the new
	// preset id, or -1 when the dialog was cancelled or the name was taken.
	int newPreset();
	void managePresets();  // Open the presets dialog
	// Close and delete the dialog immediately. Used when the owning window is
	// going away, so no top-level preset window outlives its layout.
	void closePresetsDialog();

	// Editing
	void copy();
	void cut();
	void paste();
	//    void paste(QPoint pos);
	void duplicate();
	void deleteSelected();
    void moveSelected(int horiz, int vert, int grid=1);
    // Resize all selected widgets from their bottom-right edges by delta
    // (horiz, vert), snapping the selection's right/bottom edge to grid.
    void resizeSelected(int horiz, int vert, int grid=1);
	void toggleSelectedWidgetsLocked();
	void undo();
	void redo();

	// Alignment
	void alignLeft();
	void alignRight();
	void alignTop();
	void alignBottom();
	void sendToBack();
    void sendBackward();
    void bringForward();
    void sendToFront();
	void distributeHorizontal();
	void distributeVertical();
	void alignCenterVertical();
	void alignCenterHorizontal();

	void markHistory();
	// Create the default panel before the first widget is added to a document
	// that was loaded without a <bsbPanel>.
	void ensurePanelInitialized();
	// Like markHistory(), but records that the state was reached by changing
	// widget geometry only (move/resize). Undo/redo can then restore the
	// positions in place instead of destroying and rebuilding the whole panel.
	void markHistoryGeometry();
	void createEditFrame(QuteWidget* widget);

	void widgetChanged(QuteWidget* widget = 0);
	void widgetPropertyApplied(QuteWidget* widget, const QString &property); // Focused update for a runtime property change (no full widgetChanged)
	void deleteWidget(QuteWidget *widget);

	void newValue(QPair<QString, double> channelValue);
	void newValue(QPair<QString, QString> channelValue);
	void queueEvent(QString eventLine);

    void processUpdateCurve(Curve *curve);
	// Messages
	void appendMessage(QString message);
	void appendMessage(QString message, int role);
	


protected:
	void paintEvent(QPaintEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event);
	virtual void mouseMoveEvent(QMouseEvent *event);
	virtual void mouseReleaseEvent(QMouseEvent *event);
	virtual void mouseDoubleClickEvent(QMouseEvent *event) override;
	virtual void dragEnterEvent(QDragEnterEvent *event) override;
	virtual void dragMoveEvent(QDragMoveEvent *event) override;
	virtual void dragLeaveEvent(QDragLeaveEvent *event) override;
	virtual void dropEvent(QDropEvent *event) override;
	virtual void keyPressEvent(QKeyEvent *event);
	virtual void keyReleaseEvent(QKeyEvent *event);
	virtual void wheelEvent(QWheelEvent *event) override;
	virtual bool focusNextPrevChild(bool next) override;
	virtual void contextMenuEvent(QContextMenuEvent *event);
	virtual bool eventFilter(QObject *watched, QEvent *event) override;
	virtual void showEvent(QShowEvent *event) override;
	virtual void changeEvent(QEvent *event) override;
	void setHoveredWidget(QuteWidget *widget);
	QuteWidget *hoveredWidgetFor(QObject *watched) const;
	void setFocusedWidget(QuteWidget *widget);
	void clearFocusedWidget();
	void onAppFocusChanged(QWidget *oldWidget, QWidget *newWidget);
	// Shift+click outside edit mode focuses a widget without activating it.
	// The press is held back; a drag replays it so gestures still work.
	struct ShiftFocusState {
		QPointer<QuteWidget> widget;
		QPointer<QWidget> target;
		QMouseEvent *pressEvent = nullptr;
		QPoint globalPos;
		bool dragging = false;
	};
	ShiftFocusState m_shiftFocus;
	bool m_shiftPressReplaying = false;
	void beginShiftFocus(QuteWidget *widget, QWidget *target,
	                      const QMouseEvent &event);
	void clearShiftFocus();
    virtual void closeEvent(QCloseEvent *event);
	QRubberBand *selectionFrame;
	int startx, starty;
	QPoint m_keyboardPos; // Keyboard navigation position (layout coordinates)
	bool m_keyboardNavigationInProgress = false;
	bool m_debugKeyboardPos = false;
	KeyboardPositionOverlay *m_keyboardPosOverlay = nullptr;
	void updateKeyboardPositionOverlay();
	FocusBracketOverlay *m_focusOverlay = nullptr;
	QWidget *m_namePeekOverlay = nullptr;
	QPointer<QuteWidget> m_focusedWidget;
	// Temporary name/channel badges while the configured chord is held,
	// independent of edit mode and of the persistent name-overlay setting.
	bool m_peekNameOverlay = false;
	PeekKeyWatcher *m_peekKeyWatcher = nullptr;
	QList<QFrame *> m_channelHighlightFrames;
	QString m_channelHighlightChannel;
	bool m_channelHighlightActive = false;
	bool m_channelHighlightMouseInside = false;

private:
	void updateWindowTitle();
	// Persistent (edit mode) and peek name/channel badges share one overlay.
	// rebuild recreates the badge frames after the widget list or the visibility
	// changed; geometry-only updates come from the frame move/resize events.
	void updateNameOverlay(bool rebuild);
	void updateNameOverlayWidget(QuteWidget *widget);
	void raiseNameOverlay();
	// Keep edit frames in panel order, then raise selected frames above
	// unselected ones so clicks inside a selected widget reach it first.
	void raiseSelectedFrames();
	// Enable multi-selection actions only when enough widgets are selected.
	void updateEditSelectionActions();
	QHash<QAction *, QPointer<QAction>> m_contextShortcutSources;
	// Reflect the effective panel magnification in the widget toolbar.
	void updateZoomLabel();
	bool zoomFromWheel(QWheelEvent *event);
	bool handleWheelZoomEvent(QObject *watched, QWheelEvent *event);
	void resetWheelZoomGesture();
	// full=true bypasses the deferred label previews for the final apply.
	void applyZoom(bool full = false);
	// Panel wheel zoom: the panel really resizes on every wheel tick, but its
	// content is replayed from a vector recording instead of being re-laid out.
	// One real applyZoom() rebuilds the widgets when the gesture ends.
	void wheelZoom(qreal zoom, Qt::ScrollPhase phase,
	               const QPoint &globalAnchor);
	void applyZoomGeometry(qreal previousZoom, const QPoint &globalAnchor);
	bool beginZoomVector();
	void commitZoomVector();
	void discardZoomVector();
	// Real-time widgets (scope, spectrograph, ...) must not push new frames
	// while a zoom is in flight: their backing content is being resized.
	void suppressZoomFrames();
	// Scope and spectrograph scenes do not replay correctly as vector commands
	// once resized; freeze their last frame as a pixmap instead.
	void captureFrozenPlots();
	void clearFrozenPlots();
	void paintFrozenPlots(QPainter *painter);
	void setFrozenPlotsHidden(bool hidden);
	bool handleZoomKeyEvent(QObject *watched, QKeyEvent *event);
	QString panelZoomKey() const;
	void rememberPanelZoom();
	// Reveal a file in the file manager. Relative paths are resolved against
	// the directory of the document owning this panel.
	void locateFile(const QString &path);
	void restoreBackgroundFromProperties();
	void ensureCreateOverlay();
	void updateCreateOverlayGeometry();
	QAction *actionForWidgetType(const QString &type) const;
	QSize defaultWidgetSize(QAction *action) const;
	void createWidgetAt(QAction *action, const QPoint &dropPoint);
	bool panelBackgroundIsDark() const;
	QPointer<WidgetCreateOverlay> m_createOverlay;
	// Vector recording of the panel content, replayed scaled during a
	// panel wheel zoom gesture. Children have updates disabled meanwhile.
	QPicture m_zoomPicture;
	QSize m_zoomPictureSize;
	QTimer *m_zoomCommitTimer = nullptr;
	QTimer *m_zoomFramesTimer = nullptr;
	bool m_zoomVectorActive = false;
	bool m_zoomFramesSuppressed = false;
	// Ctrl+wheel gesture routing: the target (panel or a zoomable widget) is
	// chosen once when the gesture starts and stays locked until it ends.
	enum class WheelZoomTarget { None, Panel, Widget };
	WheelZoomTarget m_wheelZoomTarget = WheelZoomTarget::None;
	QPointer<QWidget> m_wheelZoomWidgetTarget;
	QElapsedTimer m_wheelZoomGestureTimer;
	bool m_forwardingWheelZoom = false;
	QHash<QuteWidget *, QPixmap> m_frozenPlotPixmaps;
	bool m_frozenPlotsHidden = false;
	QVector<QPointer<QuteWidget>> m_hiddenPlotWidgets;

	QMutex widgetsMutex;
	QMutex layoutMutex;
	QList<Curve *> newCurveBuffer;  // To store curves from Csound for widget panel Graph widgets
	QVector<WINDAT> curveUpdateBuffer; // FIXME move these buffers to documentpage to avoid duplication when having multiple panels
	int curveUpdateBufferCount;
	QList<Curve *> curves;
	
	
	QTimer updateTimer;

	unsigned long m_ksmpscount;  // Ksmps counter for Csound engine (Really needed here?)

	// Properties of the panel (saved to xml file)
	qreal m_posx, m_posy, m_w, m_h; // Position and size of panel (not this widget), in points
	qreal m_layoutZoom = 1.0;
	qreal m_panelZoom = 1.0;
	bool m_panelXmlLoaded = false; // XML loaded, so the saved panel zoom is known
	bool m_hasPanel = false; // A panel exists (loaded from XML or lazily created)
	bool m_zoomAppliedFromXml = false;
	bool m_panelPoints = false; // XML panel explicitly stores logical units
	// Input compatibility for files written by versions that used a panel-wide
	// slider geometry flag: it is the default for sliders without their own
	// <bodySize> marker. Never written; all files use one geometry format.
	bool m_sliderBodySize = true;
	// Set while loading when a widget's legacy geometry was converted or the
	// file still uses the old panel-wide marker; the document is then marked
	// modified so saving writes the current format.
	bool m_geometryFormatUpgraded = false;
	QString m_objectName;
	QString m_documentFileName; // File name of the document owning this panel
	// Debounce for the _Locate action channel: outvalue also runs at init and
	// on every control cycle, so repeated writes of the same path are ignored.
	QString m_lastLocatedPath;
	QElapsedTimer m_lastLocateTimer;
	BaseView *m_embeddedFilesView = nullptr; // Host document for <CsFileB> access
	QStringList m_instrumentIdentifiers; // from the document scan
	QStringList m_editorChannelNames; // channel literals used in the document code
	QString m_label; // Original <label> from the file; the window title is derived from the file name
	QString m_uuid;
	bool m_visible;

	// Configuration
	bool m_repeatKeys;
	bool m_trackMouse;
	bool m_openProperties; // Open widget properties when creating widgets
	bool m_enableEdit; // Enable editing and properties dialog
	QAction *m_editModeAction = nullptr;
	QPointer<QAction> m_dockWidgetsAction;
	QPointer<QAction> m_widgetNameOverlayAction;
	QPointer<QAction> m_zoomResetAction;
	WidgetTooltipMode m_tooltips = WidgetTooltipMode::Description;
	bool m_showWidgetNameOverlay = false; // Edit-mode widget name/channel overlay
	bool m_showKeyboardShortcutsOverlay = false; // Persistent shortcut-only overlay
	int mouseX, mouseY, mouseRelX, mouseRelY, mouseBut1, mouseBut2;
	int xOffset, yOffset;
    int m_updateRate;
	QPointer<QuteWidget> m_hoveredWidget;

	// For the properties dialog - they store the configuration data for the widget panel
	QPoint currentPosition;  //TODO use proper variables instead of storing data in the widgets...
	QPushButton *bgButton;
	QPushButton *fgButton = nullptr;
	QDoubleSpinBox *zoomSpin = nullptr;
	QCheckBox *contextMenuInPerformanceCheckBox = nullptr;
	QComboBox *mouseChngetSupportComboBox = nullptr;
	bool m_restoringBackground = false; // guards re-applying the panel palette
	int closing; // to control timer when destroying this object
    // XXXX: flag to control updateData
    bool m_updating;

	// One undo/redo state. Besides the serialized panel, each entry stores the
	// geometry of every widget at that state plus whether the transition into it
	// only changed widget geometry (move/resize). Geometry-only states are
	// restored by moving widgets in place, avoiding a destructive reload.
	struct HistoryEntry {
		QString xml;
		bool geometryOnly = false;
		QHash<QString, QRect> geometry; // widget uuid -> geometry
	};
	QVector<HistoryEntry> m_history;  // Undo/ Redo history
	int m_historyIndex; // Current point in history
	void markHistoryInternal(bool geometryOnly);
	QHash<QString, QRect> currentWidgetGeometry();
	void applyHistoryGeometry(const QHash<QString, QRect> &geometry);
	// Apply a history entry: geometry-only states move widgets in place,
	// structural changes add/remove only the affected widgets, anything else
	// falls back to a full reload.
	void applyHistoryEntry(int targetIndex, bool geometryOnly);
	bool tryApplyStructuralChange(int targetIndex);
	bool m_modified;
	bool m_editMode;
	bool m_drawingEnabled = true;
	bool m_contextMenuInPerformance = true;
	bool m_performanceRunning = false;
	MouseChngetSupport m_mouseChngetSupport = MouseChngetSupport::DetectAtStart;
	// beginWidgetSelection() defers the deselect until the drag starts.
	bool m_selectionPendingDeselect = false;
	//    QString m_clipboard;
    // Whether contained in another widget (scrollbar in widget panel or widget panel)
    bool m_contained;
    // Whether the document has an editor. False in Widget-Only windows.
    bool m_editorAvailable = true;
    // False only in full kiosk mode, which is one-way and cannot be edited.
    bool m_newWidgetMenuAllowed = true;

	QVector<WidgetPreset> presets; // kept sorted by internal sort order
	int m_currentPreset; // Index in presets; -1 if no current preset
	int m_startupPresetId = -1; // Preset id loaded at startup, or -1
	bool m_enforceReadonlyPresets = false;

	QList<RegisteredController> registeredControllers;

	// Contained Widgets
	QVector<QuteWidget *> m_widgets;
	// Per-file map of user-defined widget Name -> widget. A Name is unique within
	// the file (empty names are not stored). Unlike a channel, which can be shared
	// by several widgets, the Name identifies exactly one widget and is used only
	// to address that widget directly, via outvalue "<name>/<property>", <value>.
	QHash<QString, QuteWidget *> m_widgetNameToWidget;
    QVector<FrameWidget *> editWidgets;

	// Widget fonts found while loading that are neither bundled nor known
	// equivalents (raw -> replacement). Reported once per load, then cleared.
	QMap<QString, QString> m_unknownWidgetFonts;

	// Deferred outvalue updates (Csound performance thread -> GUI thread)
	static const unsigned CSQT_MAX_CHANNEL_NAME = 256;
	static const unsigned CSQT_MAX_STRING_VALUE = 4096;
	struct OutputValueUpdate {
		char channelName[CSQT_MAX_CHANNEL_NAME];
		double value;
		bool outvalue;
	};
	struct OutputStringUpdate {
		char channelName[CSQT_MAX_CHANNEL_NAME];
		char value[CSQT_MAX_STRING_VALUE];
	};
	// Big enough for a whole panel of widget values set in one control cycle
	// (e.g. chnset in a loop) before the GUI drains the queue.
	CsqtSpscQueue<OutputValueUpdate, 1024> m_outputValueQueue;
	CsqtSpscQueue<OutputStringUpdate, 32> m_outputStringQueue;
	void processCsoundUpdates(); // GUI thread: drain the queues into newValue()
	// These vectors must be used with care since they are not reentrant and will
	// cause problems when accessed simultaneously
	// They are pointers to widgets already in widgets vector
	// TODO check where these are accessed for problems
	QVector<QuteConsole *> consoleWidgets;
	QVector<QuteGraph *> graphWidgets;
	QVector<QuteScope *> scopeWidgets;
	QVector<QuteSpectrogram *> spectrogramWidgets;
	QVector<QuteSpectrograph *> spectrographWidgets;
	QVector<QuteWaveform *> waveformWidgets;
	int m_activeWidgets; // Keeps a number of widgets that can be currently accessed by value callbacks (e.g. set to 0 during paste). This is done to avoid locking the callbacks, which are called from a realtime thread

	// Lock-free snapshot read by the Csound performance thread's input channel
	// callbacks (getValueForChannel/getStringForChannel). Instead of touching
	// m_widgets / channelNameToWidgets directly - which the GUI thread mutates
	// and whose widgets it may delete during undo/redo/reload - the realtime
	// callbacks read this immutable snapshot. A new snapshot is published
	// whenever the widget set changes; the previous one, and the widgets it
	// points to, are kept alive in the "retired" lists until
	// pruneRetiredWidgets() runs, which only happens when no performance is
	// running. This makes widget teardown safe with respect to the realtime thread.
	struct ChannelSnapshot {
		QHash<QString, QList<QuteWidget *>> channelNameToWidgets;
		QVector<QuteWidget *> widgets;
		int activeWidgets = 0;
	};
	QAtomicPointer<ChannelSnapshot> m_channelSnapshot; // current snapshot (owned here)
	QList<ChannelSnapshot *> m_retiredSnapshots;       // superseded snapshots
	QList<QuteWidget *> m_retiredWidgets;              // widgets removed from the panel
	QList<FrameWidget *> m_retiredFrames;              // their edit frames
	bool m_loadingWidgets;                             // suppress snapshot publishing while rebuilding

	void publishChannelSnapshotLocked();               // widgetsMutex must be held
	void retireWidgetLocked(QuteWidget *widget);       // widgetsMutex must be held
	void retireFrameLocked(FrameWidget *frame);        // widgetsMutex must be held
	void pruneRetiredWidgets();                        // frees retired widgets/frames/snapshots

	// Runtime (not serialized) widget state, used to keep instruments and
	// display widgets alive across a full reload triggered by undo/redo.
	struct RuntimeState {
		double value = 0.0;
		double value2 = 0.0;
		QString stringValue;
	};
	QHash<QString, RuntimeState> captureRuntimeState();                 // uuid -> state
	void restoreRuntimeState(const QHash<QString, RuntimeState> &state);

	int parseXmlNode(QDomNode node);
	bool replaceWidgetWithXml(QuteWidget *widget, const QDomElement &object);
	QString createSlider(qreal x, qreal y, qreal width, qreal height, const QString &channel, double minimum, double maximum, double value);
	QString createText(qreal x, qreal y, qreal width, qreal height, const QString &textType, const QString &channel, const QString &alignment, const QString &font, qreal fontSize, const QColor &fgColor, const QColor &bgColor, bool bgMode, const QString &borderMode, const QString &labelText);
	QString createScrollNumber(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &alignment, const QString &font, qreal fontSize, const QColor &fgColor, const QColor &bgColor, bool bgMode, const QString &borderMode, double step, double resolution, double value);
	QString createLineEdit(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &alignment, const QString &font, qreal fontSize, const QColor &fgColor, const QColor &bgColor, bool bgMode, const QString &borderMode, const QString &labelText);
	QString createSpinBox(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &alignment, const QString &font, qreal fontSize, const QColor &fgColor, const QColor &bgColor, bool bgMode, const QString &borderMode, double resolution, double value);
	QString createButton(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &buttonType, double pressedValue, const QString &text, const QString &eventLine);
	QString createKnob(qreal x, qreal y, qreal width, qreal height, const QString &channel, double minimum, double maximum, double resolution, double value);
	QString createCheckBox(qreal x, qreal y, qreal width, qreal height, const QString &channel, bool checked);
	QString createMenu(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &items, int selectedIndex);
	QString createMeter(qreal x, qreal y, qreal width, qreal height, const QString &channel, const QString &channel2, const QColor &color, const QString &meterType, double xValue, double yValue, qreal pointSize);
	QString createConsole(qreal x, qreal y, qreal width, qreal height);
	QString createGraph(qreal x, qreal y, qreal width, qreal height);
	QString createScope(qreal x, qreal y, qreal width, qreal height, const QString &scopeType, double zoom, int channels);
    QString createSpectrogram(qreal x, qreal y, qreal width, qreal height,
                              const QString &channel = QString());
    QString createSpectrograph(qreal x, qreal y, qreal width, qreal height,
                               const QString &channel = QString());
    QString createTableDisplay(qreal x, qreal y, qreal width, qreal height);
    QString createWaveform(qreal x, qreal y, qreal width, qreal height);
    QString createVUMeter(qreal x, qreal y, qreal width, qreal height);
    QString createImage(qreal x, qreal y, qreal width, qreal height);


	void setBackground(bool bg, QColor bgColor);
	FrameWidget *getEditWidget(QuteWidget *widget);

	void registerWidgetController(QuteWidget *widget, int cc);
	void registerWidgetChannel(QuteWidget *widget, int chan);
	void unregisterWidgetController(QuteWidget *widget);
	void clearWidgetControllers();

	//Undo history
	void clearHistory();

	// Preset Methods
	int presetVectorIndexForId(int id) const;
	int nextPresetId() const;
	int nextPresetSortOrder() const;
	int currentVisiblePresetIndex() const;
	void sortPresetsByOrder();
	static bool isOriginalPresetName(const QString &name);
	bool isInternalPreset(const WidgetPreset &preset) const;
	void fillPresetFromWidgets(WidgetPreset &preset);
	void configurePresetIndexWidget(QuteWidget *widget, bool updateItems);
	void syncPresetIndexWidgets(bool updateItems);
	void syncPresetIndexValues();
	void syncPresetNameValues();
	void requestPresetIndex(double value);
	void requestPresetName(const QString &value);
	QString currentPresetChannelName() const;

	//XML helper functions
	QColor getColorFromElement(QDomElement elem);  // Converts an XML color element to a QColor structure

    QHash<QString, QuteWidgetType> m_widgetNameToType;
	// Old -> new UUIDs while a document or clipboard group is being rebuilt.
	QHash<QString, QString> m_uuidRemap;

private slots:
	void updateData();
	void tabContainerChanged();
	void widgetSelected(QuteWidget *widget);
	void widgetUnselected(QuteWidget *widget);

signals:
	void selection(QRect area);
	void keyPressed(int key);
	void keyReleased(int key);
	void changed(); // Should be triggered whenever widgets change, to let main document know
	void registerScope(QuteScope *scope);
	void registerGraph(QuteGraph *graph);
	void registerButton(QuteButton *button);
    void requestCsoundUserData(QuteWidget *widget);
    void queueEventSignal(QString eventLine);
	void widgetSelectedSignal(QuteWidget *widget);
	void widgetUnselectedSignal(QuteWidget *widget);
	void showMidiLearn(QuteWidget *);
	void logMessage(const QString &message, int role); // User facing message from a widget, forwarded to the Csound console (role: MessageRole)
    void windowStatus(bool);
	// Per-document widget panel detach/attach requests. Handled by CsoundQt.
	void detachRequested();
	void attachRequested();
	void widgetHovered(QuteWidget *widget);
	void widgetChannelsHighlightRequested(const QStringList &channels);
	void editingEscapePressed();
	void presetsChanged();
	void currentPresetChanged(int number);
	void editModeChanged(bool active);
	//    void setWidgetClipboardSignal(QString text);  // To propagate clipboard for sharing between pages
};

// The contained layout is often smaller than the scroll area viewport, so a
// double click on the empty panel background goes to the viewport rather than
// to WidgetLayout. Install this filter on the viewport to keep the panel
// background double-click the same as double-clicking the layout itself.
class WidgetLayoutViewportFilter : public QObject
{
public:
	explicit WidgetLayoutViewportFilter(WidgetLayout *layout)
		: QObject(layout), m_layout(layout)
	{}

protected:
	bool eventFilter(QObject *watched, QEvent *event) override
	{
		if (m_layout != nullptr && m_layout->isEditMode()) {
			switch (event->type()) {
			case QEvent::DragEnter:
			case QEvent::DragMove: {
				auto *dragEvent = static_cast<QDragMoveEvent *>(event);
				if (m_layout->canCreateWidgetFromMime(dragEvent->mimeData())) {
					dragEvent->setDropAction(Qt::CopyAction);
					dragEvent->accept();
				} else {
					dragEvent->ignore();
				}
				return true;
			}
			case QEvent::DragLeave:
				event->accept();
				return true;
			case QEvent::Drop: {
				auto *dropEvent = static_cast<QDropEvent *>(event);
				auto *watchedWidget = qobject_cast<QWidget *>(watched);
				if (watchedWidget != nullptr
						&& m_layout->canCreateWidgetFromMime(dropEvent->mimeData())) {
					dropEvent->setDropAction(Qt::CopyAction);
					dropEvent->accept();
					m_layout->createWidgetFromMime(
								dropEvent->mimeData(),
								watchedWidget->mapToGlobal(
									dropEvent->position().toPoint()));
				} else {
					dropEvent->ignore();
				}
				return true;
			}
			default:
				break;
			}
		}
		if (m_layout != nullptr) {
			if (event->type() == QEvent::MouseMove) {
				auto *mouseEvent = static_cast<QMouseEvent *>(event);
				const QPoint global = mouseEvent->globalPosition().toPoint();
				const QPoint local = m_layout->mapFromGlobal(global);
				m_layout->updateMousePosition(mouseEvent->globalPosition(),
				                              QPointF(local));
			}
			if (event->type() == QEvent::MouseButtonPress
					|| event->type() == QEvent::MouseButtonDblClick) {
				auto *mouseEvent = static_cast<QMouseEvent *>(event);
				m_layout->setMouseButtonState(mouseEvent->button(), true);
				if (mouseEvent->button() == Qt::LeftButton)
					m_layout->setFocus(Qt::MouseFocusReason);
			}
			if (event->type() == QEvent::MouseButtonRelease) {
				auto *mouseEvent = static_cast<QMouseEvent *>(event);
				m_layout->setMouseButtonState(mouseEvent->button(), false);
			}
			if (event->type() == QEvent::MouseButtonDblClick
					&& m_layout->isEditMode()) {
				auto *mouseEvent = static_cast<QMouseEvent *>(event);
				if (mouseEvent->button() == Qt::LeftButton) {
					m_layout->showNewWidgetPopup(mouseEvent->globalPosition().toPoint());
					return true;
				}
			}
		}
		return QObject::eventFilter(watched, event);
	}

private:
	QPointer<WidgetLayout> m_layout;
};

#endif // WIDGETLAYOUT_H
