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

#ifndef QUTEWIDGET_H
#define QUTEWIDGET_H

#include <QtWidgets>
#include <QtXml>

class QPainter;
class QuteWidget;
class SelectColorButton;

// Shared helpers for widget implementations and their properties dialogs.
// Keeping these here avoids a separate copy in every qute*.cpp file.
namespace WidgetUi {

QColor colorFromProperty(const QVariant &value,
                         const QColor &fallback = QColor());
QColor colorProperty(const QuteWidget *widget, const char *name,
                     const QColor &fallback = QColor());
QColor blendColors(const QColor &background, const QColor &foreground,
                   qreal amount);

QFont widgetFont(const QuteWidget *widget);
QComboBox *createFontFamilyComboBox(QWidget *parent);
QString editorFontFamily();

// Logical units. Widget geometry, fonts and visual dimensions are stored in
// csoundqt points (pt). One point is one logical pixel at the default widget
// scale (1.0), independent of the display DPI:
//
//     pixels = points * widgetScale()
//
// Qt's own typographic points are a different unit and are only used inside
// font rendering. The scale is a user setting (Settings > Widgets) applied to
// every panel, so all distances keep their proportions.
qreal widgetScale(const QWidget *widget);
qreal unitScale(const QWidget *widget);
int pointsToPixels(const QWidget *widget, qreal points);
qreal pixelsToPoints(const QWidget *widget, qreal pixels);
// Pixel size for a font whose size is stored in points.
int fontPixelSize(const QWidget *widget, qreal points);
// Legacy button/dropdown font sizes were stored in Qt typographic points.
// Convert them once so their rendered size does not change.
qreal legacyPointFontSize(qreal qtPoints);
// Convert a font whose size came from an older hardcoded Qt point size (or a
// hardcoded pixel size) to a pixel size that follows the panel scale.
QFont scaledPaintedFont(const QWidget *widget, const QFont &base);
// Compact decimal representation for XML round-tripping.
QString formatPoints(qreal points, int decimals = 4);
// A spin box for editing a stored point value. Keeps fractional values intact.
QDoubleSpinBox *createPointSpinBox(QWidget *parent, qreal minimum,
                                   qreal maximum, qreal step = 0.25);

bool panelBackgroundIsDark(const QWidget *widget);

// Keep a derived colour (e.g. pressed colour) equal to its primary colour until
// the user explicitly edits it in the properties dialog.
void linkDerivedColorButton(SelectColorButton *primary,
                            SelectColorButton *derived, bool *explicitlySet);

} // namespace WidgetUi

#define CSQT_CURRENT_XML_VERSION "2"
#define CSQT_CURVE_BUFFER_SIZE 256
//#define USE_WIDGET_MUTEX

#include "csoundengine.h"
#include "widgetpropertyinfo.h"

enum QuteWidgetType { UNKNOWN=0, SPINBOX=1, LINEEDIT, CHECKBOX, SLIDER, KNOB, SCROLLNUMBER,
                      BUTTON, DROPDOWN, CONTROLLER, GRAPH, SCOPE, CONSOLE,
                      TABLEDISPLAY, LABEL, DISPLAY, WAVEFORM, VUMETER,
                      SPECTROGRAM, SPECTROGRAPH, IMAGE, TEXTBROWSER, TABCONTAINER };

// Special channel names that are driven by the mouse position/buttons.
// Parsed once when the channel names are applied, so the per-frame refresh
// loop can compare enums instead of strings.
enum class MouseParam { None, X, Y, RelX, RelY, But1, But2 };

class QuteWidget : public QWidget
{
	Q_OBJECT
	Q_PROPERTY(QString CSQT_uuid READ getUuid WRITE setUuid)
	Q_PROPERTY(QString CSQT_widgetName READ getWidgetName WRITE setWidgetName)
public:
	QuteWidget(QWidget* parent);
	~QuteWidget();

	virtual void setWidgetGeometry(int x, int y, int w, int h);
	// The geometry stored in CSQT_x/y/width/height. For most widgets this is
	// the whole widget. Widgets that need extra room around their content (a
	// slider's ruler) keep the stored body here and the live widget is larger.
	QRect bodyGeometry() const;
	// Extra room around the stored body geometry. The base class reserves
	// nothing; returning non-zero margins enlarges the live widget without
	// changing the saved geometry.
	virtual QMargins bodyMargins(const QSize &body) const;
	// Stored geometry and visual dimensions are in points. These helpers
	// convert them to/from the logical pixels Qt uses for layout.
	qreal unitScale() const;
	int pixelsFromPoints(qreal points) const;
	qreal pointsFromPixels(qreal pixels) const;
	int propertyPixels(const char *name) const;
	// Store an effective pixel dimension back as panel points, but only when
	// the stored value would not already render at that pixel size. This keeps
	// fractional point values stable across scale changes.
	void updatePointProperty(const char *name, int pixels);
	qreal fontSizePoints() const;
	int fontPixelSize() const;
	virtual void setValue(double);  // These should only be reimplemented if something special needs to be done with the value.
	virtual void setValue2(double);
	virtual void setValue(QString);
	// Value captured when the document was opened (or the widget created).
	// Ctrl-clicking a widget restores this value.
	void setDefaultValue(double value) { m_defaultValue = value; }
	double defaultValue() const { return m_defaultValue; }
	void resetToDefault();
	virtual void setMidiValue(int value);
	virtual void setMidiValue2(int value);
	virtual bool acceptsMidi() {return false;}
	virtual void setLocked(bool locked) {m_locked = locked;}

	virtual void widgetMessage(const QString& path, const QString& text);
	virtual void widgetMessage(const QString& path, double value);

	// Single place to set a property (static Q_PROPERTY or existing dynamic property).
	// Returns true if the property existed and was set, false otherwise.
	bool setPropertyIfExists(const QString &name, const QVariant &value);

    virtual QString getQml();
	virtual QString getWidgetXmlText() = 0;
	virtual QString getChannelName();
	virtual QString getChannel2Name();
	virtual double getValue();
	virtual double getValue2();
	virtual QString getStringValue();
    virtual QString getDescription();

	QString getUuid();
	void setUuid(const QString &uuid);
	QString getWidgetName();
	void setWidgetName(const QString &name);
	QStringList getAvailableProperties() const; // Widget attributes that can be addressed via "<channel>/<property>"
	// Name, value type and human-readable description of every addressable
	// property. Used by the properties dialog and editor autocompletion.
	QList<WidgetPropertyInfo> getPropertyInfo() const;
	QString propertyType(const QString &name) const;
	QString propertyDescription(const QString &name) const;
	// Dynamic properties that are accepted via "<channel>/<property>" but are
	// transitory: they work like methods taking a single argument. Their value is
	// applied immediately and is never saved to or restored from the widget XML.
	// Names are listed without the internal "CSQT_" prefix.
	virtual QStringList transitoryProperties() const { return QStringList(); }
	bool isTransitoryProperty(const QString &name) const;
	virtual QString getWidgetType() = 0;
	virtual QuteWidgetType getWidgetTypeID() = 0;
	// Widgets that are always square show a single "Size" field in the
	// properties dialog instead of separate width and height fields, and
	// interactive resizing keeps both sides equal.
	virtual bool hasSquareSize() const { return false; }
	// Widgets with a fixed aspect ratio (e.g. an image) can constrain a
	// requested size here. Returning a size <= 0 leaves the request unchanged.
	virtual QSize constrainedWidgetSize(int w, int h) const;
	virtual void refreshWidget() { ;}
	// Re-apply the flat scrollbar look when the style or the related setting
	// changes. Only widgets with their own scrollbars need to act.
	virtual void updateWidgetScrollBars() {}

	// The "enabled" flag (dynamic property CSQT_enabled). A disabled widget
	// ignores value/property updates from Csound and user input, and is drawn
	// greyed out. It is enabled by default.
	bool isWidgetEnabled() const { return m_enabled; }
	// The "presetinclude" flag (dynamic property CSQT_presetinclude). When
	// false, the widget is omitted when saving a preset and left untouched when
	// a preset is recalled, so its value stays independent of presets.
	bool isPresetIncluded() const
	{
		return property("CSQT_presetinclude").toBool();
	}
	virtual void setWidgetEnabled(bool enabled);
	// Desaturates a colour for the self-drawn widgets when disabled.
	static QColor disabledColor(const QColor &color);
	// Paints a translucent grey overlay (used by self-drawn widgets that fill
	// their whole area) to indicate a disabled state.
	static void paintDisabledOverlay(QPainter &painter, const QRect &rect);
	// Wheel direction for the plot widgets (Settings/Widgets). When true
	// (default), scrolling up pans the view up; when false the wheel drags the
	// canvas instead (scrolling up pans the view down).
	static void setInvertVerticalScroll(bool invert);
	static bool invertVerticalScroll();

	virtual void applyInternalProperties();
	// Called when only the panel magnification changes. Implementations can
	// update cheap visual state now and defer expensive re-rendering.
	virtual void applyZoomProperties();
	// Applies a single property to the live widget. Returns true if the property
	// was handled. Used by the "<channel>/<property>" message path so that a
	// runtime change does not have to re-read and re-apply the whole property bag.
	virtual bool applyProperty(const QString &name);

	static MouseParam parseMouseParam(const QString& name);

	void createXmlWriter(QXmlStreamWriter &s);
	// Save a colour as "#RRGGBB" text inside an element. If `mode` is given,
	// a mode="..." attribute is written on the same element (used for
	// <bgcolor>, whose old <r>/<g>/<b> form had the attribute too).
	static void writeColorElement(QXmlStreamWriter &s, const QString &name,
	                              const QColor &color);
	static void writeColorElement(QXmlStreamWriter &s, const QString &name,
	                              const QColor &color, const QString &mode);
	void markChanged();
	void canFocus(bool can);
	// Give focus to the control that accepts keyboard input for this widget.
	void setWidgetFocus();
	// The control that receives focus for this widget, or nullptr if none.
	QWidget *focusableControl() const;
	// Normalise a widget keyboard shortcut to one letter, number, function key
	// or Shift+letter. Returns an empty string for anything else.
	static QString normalizeWidgetShortcut(const QString &text);
	// Perform the widget's action for its keyboard shortcut (if it has one).
	virtual void activateShortcut() {}
	// Allow a widget to consume a click in edit mode even though the edit frame
	// covers it (used by the tab container to switch tabs).
	virtual bool editModeClick(const QPoint &) { return false; }
	void updateDialogWindow(int cc, int channel);
    virtual void setCsoundUserData(CsoundUserData *ud) { m_csoundUserData = ud; }
    static bool isDarkTheme() {
        return qApp->palette().color(QPalette::Window).lightness() < 128;
    }
    cs_float getSr(cs_float defaultSr=0.0) {
        if(m_csoundUserData == nullptr) {
            QDEBUG << "csoundUserData: null";
            return defaultSr;
        }
        auto engine = m_csoundUserData->csEngine;
        if(engine == nullptr) {
            QDEBUG << "engine null";
            return defaultSr;
        }
        if(!engine->isRunning()) {
            QDEBUG << "not running";
            return defaultSr;
        }
        return csoundGetSr(engine->getCsound());
    }

	// Whether the edit-mode selection frame for this widget is shown. Tab
	// containers clear it for widgets on inactive tabs.
	bool editFrameVisible() const { return m_editFrameVisible; }
	void setEditFrameVisible(bool visible) { m_editFrameVisible = visible; }
	// Emit a control-channel value change. An empty channel means m_channel.
	void emitNewValue(double value, const QString &channel = QString());

	bool m_valueChanged;
	bool m_value2Changed;

	MouseParam mouseParam1 = MouseParam::None;
	MouseParam mouseParam2 = MouseParam::None;


public slots:
	void popUpMenu(QPoint pos);
	void openProperties();

protected:
	QDoubleSpinBox *xSpinBox;
	QDoubleSpinBox *ySpinBox;
	QDoubleSpinBox *wSpinBox;
	QDoubleSpinBox *hSpinBox;
	QLabel *channelLabel;
	QLineEdit *nameLineEdit;
    QLineEdit *widgetNameLineEdit;
    QTextEdit *descriptionLineEdit;
    QLabel *descriptionLabel = nullptr;
    QLineEdit *keyboardShortcutLineEdit = nullptr;

	QSpinBox *midiccSpinBox;
	QSpinBox *midichanSpinBox;
	QPushButton *midiLearnButton;
	QGroupBox *geometryGroup = nullptr;
	QGroupBox *widgetGroup = nullptr;
	QLabel *widgetNameLabel = nullptr;
	QGroupBox *midiGroup = nullptr;
	QWidget *m_widget;
	QDialog *dialog;
	QGridLayout *layout;  // For preference dialog
	int m_footerRow = 15; // Row where the shared Widget/MIDI footer starts
	double m_value, m_value2;
	double m_defaultValue = 0.0;
	QString m_stringValue;
	QString m_channel, m_channel2;
	int m_midicc, m_midichan;
	bool m_locked; // Allow modification of widget (properties, alignment, etc.)
	bool m_enabled; // Property CSQT_enabled; disabled widgets ignore input and updates
	bool m_editFrameVisible = true;
    CsoundUserData *m_csoundUserData;
    QString m_description;
    QString m_uuid;
    QString m_widgetName; // Optional user defined unique name (unique within the document)


#ifdef  USE_WIDGET_MUTEX
	QReadWriteLock widgetLock;
#endif
	QString xmlText;

	// Widgets can override this to add descriptions specific to their
	// properties. The base class supplies the common ones and a readable
	// fallback derived from the property name.
	virtual QHash<QString, QString> propertyDescriptions() const { return {}; }

	virtual void contextMenuEvent(QContextMenuEvent *event);
	virtual bool eventFilter(QObject *obj, QEvent *event) override;
	virtual void moveEvent(QMoveEvent *event) override;

	virtual void createPropertiesDialog();
	virtual void applyProperties();
	// Set up channel autocompletion on the primary channel field: channel
	// names used in the document code plus any widget-specific reserved names.
	void setChannelCompleter(const QStringList &extraNames = QStringList());
	// Widgets can add their own entries to the context menu built by
	// popUpMenu(). The panel-level actions (alignment, styles, etc.) are added
	// around this hook by QuteWidget::popUpMenu().
	virtual void addContextMenuActions(QMenu &menu);

	QList<QAction *> getParentActionList();
	QList<QAction *> getParentPresetList();

protected slots:
	void apply();
	void deleteWidget();
	void openMidiDialog();

private:

	// Geometry last requested through setWidgetGeometry(), in panel pixels.
	// The live widget may be larger by bodyMargins().
	QRect m_bodyGeometry;

	static bool hasCopiedStyle(QuteWidgetType type);
	void applyStyleMap(const QVariantMap &style, bool applyGeometry);
	void applyStyleWithGeometry(bool applyGeometry);
	// Put the properties dialog's focus chain in grid order (left to right,
	// top to bottom) instead of the widget creation order.
	void setTabOrderFromGrid();

	QAction *propertiesAct;
	QAction *copyStyleAct;
	QAction *applyStyleAct;
	QAction *applyStyleGeometryAct;


	QPushButton *applyButton;
	QPushButton *cancelButton;
	QPushButton *acceptButton;

private slots:
    void showAvailableProperties(); // Opens a filterable list of the widget's addressable properties
    void copyStyle();
    void applyStyle();
    void applyStyleAndGeometry();

signals:
	void newValue(QPair<QString,double> channelValue);
	void newValue(QPair<QString,QString> channelValue);
	void widgetChanged(QuteWidget* widget);
	void deleteThisWidget(QuteWidget *thisWidget);
	void propertiesAccepted();
	void showMidiLearn(QuteWidget* widget);
	void logMessage(const QString &message, int role); // User facing message forwarded to the Csound console (role: MessageRole)
	void widgetPropertyChanged(QuteWidget *widget, const QString &property); // Focused notification for a runtime property change

};

#endif
