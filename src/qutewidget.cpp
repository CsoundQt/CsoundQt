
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

#include "qutewidget.h"
#include "widgetlayout.h"
#include "bundledfonts.h"
#include "selectcolorbutton.h"
#include "tooltiphelper.h"

#include <QColorDialog>
#include <QHeaderView>
#include <QKeyEvent>
#include <QKeySequence>
#include <QPainter>
#include <QSettings>
#include <QTreeWidget>

#include <algorithm>
using namespace Qt::StringLiterals;

namespace WidgetUi {

QString activeIconThemePrefix()
{
    const QVariant stored = qApp->property("iconTheme");
    if (stored.isValid()) {
        const QString name = stored.toString();
        if (name == u"breeze"_s || name == u"breeze-dark"_s)
            return u":/themes/%1/"_s.arg(name);
    }
    const QColor window = qApp->palette().color(QPalette::Window);
    return window.lightness() < 128 ? u":/themes/breeze-dark/"_s
                                   : u":/themes/breeze/"_s;
}

QColor colorFromProperty(const QVariant &value, const QColor &fallback)
{
	QColor color = value.value<QColor>();
	if (!color.isValid())
		color = QColor(value.toString());
	return color.isValid() ? color : fallback;
}

QColor colorProperty(const QuteWidget *widget, const char *name,
                     const QColor &fallback)
{
	if (widget == nullptr)
		return fallback;
	return colorFromProperty(widget->property(name), fallback);
}

QColor blendColors(const QColor &background, const QColor &foreground,
                   qreal amount)
{
	amount = qBound(0.0, amount, 1.0);
	return QColor(qRound(background.red() * (1.0 - amount) + foreground.red() * amount),
	              qRound(background.green() * (1.0 - amount) + foreground.green() * amount),
	              qRound(background.blue() * (1.0 - amount) + foreground.blue() * amount),
	              qRound(background.alpha() * (1.0 - amount) + foreground.alpha() * amount));
}

qreal widgetScale(const QWidget *widget)
{
	for (const QWidget *w = widget; w != nullptr; w = w->parentWidget()) {
		if (const auto *layout = qobject_cast<const WidgetLayout *>(w))
			return layout->layoutZoom();
	}
	// Widgets are created before they are reparented to their layout.
	const qreal scale = qApp->property("widgetScale").toDouble();
	return scale > 0.0 ? scale : 1.0;
}

qreal unitScale(const QWidget *widget)
{
	return widgetScale(widget);
}

int pointsToPixels(const QWidget *widget, qreal points)
{
	return qRound(points * unitScale(widget));
}

qreal pixelsToPoints(const QWidget *widget, qreal pixels)
{
	const qreal scale = unitScale(widget);
	return scale > 0.0 ? pixels / scale : pixels;
}

int fontPixelSize(const QWidget *widget, qreal points)
{
	return qMax(1, pointsToPixels(widget, points));
}

qreal legacyPointFontSize(qreal qtPoints)
{
	// A Qt point rendered as 4/3 logical pixels at 96 DPI. Panel points are
	// pixels at scale 1, so a typographic size keeps its look at 4/3 of its
	// number.
	return qtPoints * 4.0 / 3.0;
}

QFont scaledPaintedFont(const QWidget *widget, const QFont &base)
{
	QFont font = base;
	if (base.pointSizeF() > 0.0) {
		font.setPixelSize(fontPixelSize(widget,
		                                legacyPointFontSize(base.pointSizeF())));
	}
	else if (base.pixelSize() > 0) {
		font.setPixelSize(fontPixelSize(widget, base.pixelSize()));
	}
	return font;
}

QString formatPoints(qreal points, int decimals)
{
	QString text = QString::number(points, 'f', decimals);
	while (text.contains(u'.') && (text.endsWith(u'0') || text.endsWith(u'.'))) {
		text.chop(1);
	}
	return text == u"-0"_s ? u"0"_s : text;
}

QDoubleSpinBox *createPointSpinBox(QWidget *parent, qreal minimum,
                                   qreal maximum, qreal step)
{
	auto *spinBox = new QDoubleSpinBox(parent);
	spinBox->unsetLocale();
	spinBox->setDecimals(2);
	spinBox->setRange(minimum, maximum);
	spinBox->setSingleStep(step);
	return spinBox;
}

QFont widgetFont(const QuteWidget *widget)
{
	QFont font;
	if (widget != nullptr) {
		const QString family = widget->property("CSQT_font").toString();
		font.setFamily(BundledFonts::resolveFamily(family));
		font.setPixelSize(widget->fontPixelSize());
	}
	return font;
}

QComboBox *createFontFamilyComboBox(QWidget *parent)
{
	auto *combo = new QComboBox(parent);
	combo->setMaximumWidth(200);
	combo->view()->setMinimumWidth(220);
	const auto addFamilyGroup = [combo](const QStringList &families) {
		if (combo->count() > 0)
			combo->insertSeparator(combo->count());
		const int baseSize = combo->font().pointSize();
		const int previewSize = baseSize > 0 ? qMax(14, baseSize + 4) : 14;
		for (const QString &family : families) {
			combo->addItem(family);
			QFont preview(family);
			preview.setPointSize(previewSize);
			combo->setItemData(combo->count() - 1, preview, Qt::FontRole);
		}
	};
	addFamilyGroup(BundledFonts::sansFamilies());
	addFamilyGroup(BundledFonts::serifFamilies());
	addFamilyGroup(BundledFonts::monoFamilies());
	QObject::connect(combo, &QComboBox::currentTextChanged, combo,
	                 [combo](const QString &family) {
		if (family.isEmpty())
			return;
		QFont preview(family);
		if (combo->font().pointSize() > 0)
			preview.setPointSize(combo->font().pointSize());
		combo->setFont(preview);
	});
	return combo;
}

QString editorFontFamily()
{
	QSettings settings(u"csoundqt"_s, u"csoundqt"_s);
	return settings.value(u"Options/Editor/font"_s, u"JetBrains Mono"_s).toString();
}

bool panelBackgroundIsDark(const QWidget *widget)
{
	for (const QWidget *ancestor = widget != nullptr ? widget->parentWidget() : nullptr;
	     ancestor != nullptr; ancestor = ancestor->parentWidget()) {
		if (ancestor->property("CSQT_bg").toBool()) {
			const QColor color = ancestor->property("CSQT_bgcolor").value<QColor>();
			if (color.isValid())
				return color.lightness() < 128;
		}
	}
	return QuteWidget::isDarkTheme();
}

void linkDerivedColorButton(SelectColorButton *primary,
                            SelectColorButton *derived, bool *explicitlySet)
{
	if (primary == nullptr || derived == nullptr || explicitlySet == nullptr)
		return;
	QObject::connect(primary, &SelectColorButton::clicked, derived,
	                 [primary, derived, explicitlySet]() {
		if (!*explicitlySet)
			derived->setColor(primary->getColor());
	});
	QObject::connect(derived, &SelectColorButton::clicked, derived,
	                 [explicitlySet]() { *explicitlySet = true; });
}

} // namespace WidgetUi

// Copied widget styles, keyed by widget type. A copied style holds all dynamic
// "CSQT_*" properties except position, channel(s), text and identity, plus the
// size separately so Apply Style can optionally include it. Values and
// selection state are never copied.
static QHash<int, QVariantMap> widgetStyleClipboard;

// A single letter, number, function key or Shift+letter, shown as text and
// captured by pressing the key. Everything else is rejected.
class ShortcutLineEdit : public QLineEdit
{
public:
    explicit ShortcutLineEdit(QWidget *parent = nullptr) : QLineEdit(parent)
    {
        setObjectName(u"keyboardShortcutLineEdit"_s);
        setPlaceholderText(u"Press a key..."_s);
        setClearButtonEnabled(true);
    }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Backspace
                || event->key() == Qt::Key_Delete) {
            clear();
            return;
        }
        const QString text = QuteWidget::normalizeWidgetShortcut(
                    QKeySequence(event->keyCombination()).toString(QKeySequence::PortableText));
        if (!text.isEmpty())
            setText(text);
    }
};

QString QuteWidget::normalizeWidgetShortcut(const QString &text)
{
    const QKeySequence sequence(text);
    if (sequence.count() != 1)
        return QString();
    const QKeyCombination combo = sequence[0];
    const int key = combo.key();
    const bool letter = key >= Qt::Key_A && key <= Qt::Key_Z;
    const bool number = key >= Qt::Key_0 && key <= Qt::Key_9;
    const bool functionKey = key >= Qt::Key_F1 && key <= Qt::Key_F35;
    if (!(letter || number || functionKey))
        return QString();
    const Qt::KeyboardModifiers modifiers = combo.keyboardModifiers();
    if (modifiers != Qt::NoModifier && modifiers != Qt::ShiftModifier)
        return QString();
    if (modifiers == Qt::ShiftModifier && functionKey)
        return QString();
    return sequence.toString(QKeySequence::PortableText);
}

static bool isStyleValueProperty(const QString &name)
{
	// Values and selection state belong to the widget instance, never to its
	// appearance. Copy Style stores size, but never these. The string value is
	// stored as "CSQT_stringvalue" by the buttons; the mixed-case spelling is
	// kept for compatibility with files that use it.
	return name == "CSQT_value" || name == "CSQT_value2"
	        || name == "CSQT_stringvalue" || name == "CSQT_stringValue"
	        || name == "CSQT_pressedValue"
	        || name == "CSQT_selected" || name == "CSQT_selectedIndex"
	        || name == "CSQT_xValue" || name == "CSQT_yValue";
}

static bool isStylePropertyExcluded(const QString &name)
{
	// Position. Size is added explicitly after the copy loop so Apply Style
	// can decide whether to use it.
	if (name == "CSQT_x" || name == "CSQT_y"
		|| name == "CSQT_width" || name == "CSQT_height") {
		return true;
	}
	// Channel(s)
	if (name == "CSQT_objectName" || name == "CSQT_objectName2"
		|| name == "CSQT_channel2" || name == "CSQT_channels") {
		return true;
	}
	// Text content. The text format (plain/Markdown) describes how that content
	// must be interpreted, so it belongs to the text rather than to the look.
	if (name == "CSQT_text" || name == "CSQT_label"
	        || name == "CSQT_textformat") {
		return true;
	}
	// Widget identity (defensive; these are static properties, not dynamic)
	if (name == "CSQT_uuid" || name == "CSQT_widgetName") {
		return true;
	}
	// Runtime state, not appearance
	if (name == "CSQT_enabled") {
		return true;
	}
	// Value range and scaling describe what the widget controls, not how it
	// looks: copying them would retune the destination widget. This covers the
	// slider/knob/spin box/text/vumeter ranges and exponent, the graph and
	// waveform display ranges, the meter axes, and the spectrum amplitude and
	// frequency ranges.
	if (name == "CSQT_minimum" || name == "CSQT_maximum"
	        || name == "CSQT_exponent" || name == "CSQT_rulerscale"
	        || name == "CSQT_range"
	        || name == "CSQT_setminrange" || name == "CSQT_setmaxrange"
	        || name == "CSQT_xMin" || name == "CSQT_xMax"
	        || name == "CSQT_yMin" || name == "CSQT_yMax"
	        || name == "CSQT_minamp" || name == "CSQT_maxamp"
	        || name == "CSQT_minfreq" || name == "CSQT_maxfreq") {
		return true;
	}
	// Behaviour, not appearance. In particular, an event button's score line
	// belongs to the button, not to its look.
	if (name == "CSQT_locked" || name == "CSQT_eventLine") {
		return true;
	}
	return false;
}

QuteWidget::
QuteWidget(QWidget *parent):
	QWidget(parent), dialog(NULL)
{
	propertiesAct = new QAction(tr("&Properties"), this);
	propertiesAct->setStatusTip(tr("Open widget properties"));
	connect(propertiesAct, SIGNAL(triggered()), this, SLOT(openProperties()));

	copyStyleAct = new QAction(tr("Copy Style"), this);
	copyStyleAct->setStatusTip(tr("Copy the appearance of this widget (everything except "
								  "position, channel and text; size is stored for "
								  "Apply Style and Geometry)"));
	connect(copyStyleAct, SIGNAL(triggered()), this, SLOT(copyStyle()));

	applyStyleAct = new QAction(tr("Apply Style"), this);
	applyStyleAct->setStatusTip(tr("Apply the previously copied appearance of a widget "
								   "of the same type, keeping its position and size"));
	connect(applyStyleAct, SIGNAL(triggered()), this, SLOT(applyStyle()));

	applyStyleGeometryAct = new QAction(tr("Apply Style and Geometry"), this);
	applyStyleGeometryAct->setStatusTip(tr("Apply the copied appearance and the copied "
	                                       "width and height, keeping the position"));
	connect(applyStyleGeometryAct, SIGNAL(triggered()),
	        this, SLOT(applyStyleAndGeometry()));

	m_value = 0.0;
	m_value2 = 0.0;
	m_stringValue = "";
	wSpinBox = nullptr;
	hSpinBox = nullptr;
	m_valueChanged = false;
	m_value2Changed = false;
	m_locked = false;
	m_enabled = true;
    m_description = "";
    m_widgetName = "";
    // used by all widgets which need access to the api (TableDisplay)
    // TODO: adapt Scope and Graph to use this instead of implementing their own
    m_csoundUserData = nullptr;

	this->setMinimumSize(2,2);
	this->setMouseTracking(true); // Necessary to pass mouse tracking to widget panel for _MouseX channels

	setProperty("CSQT_x", 0);
	setProperty("CSQT_y", 0);
    //setProperty("width", 20);
    //setProperty("height", 20);
    setProperty("CSQT_width", 20);
    setProperty("CSQT_height", 20);
    setProperty("CSQT_uuid", QUuid::createUuid().toString());
    setProperty("CSQT_widgetName", "");
	setProperty("CSQT_visible", true);
	setProperty("CSQT_enabled", true);
	setProperty("CSQT_presetinclude", true);
	setProperty("CSQT_midichan", 0);
	setProperty("CSQT_midicc", -3);
    setProperty("CSQT_description", "");

	// Swallow input events while disabled. Disabling m_widget already blocks
	// the child controls; this also covers widgets (e.g. the graph) that handle
	// mouse events on the QuteWidget itself.
	installEventFilter(this);
}

QuteWidget::~QuteWidget()
{
}

void QuteWidget::setWidgetEnabled(bool enabled)
{
	m_enabled = enabled;
	if (m_widget) {
		// Disabling the inner widget blocks user input and gives native controls
		// their platform disabled appearance.
		m_widget->setEnabled(enabled);
	}
	if (enabled) {
		// Resume at the current value on the next refresh.
		m_valueChanged = true;
	}
	update();
}

namespace {
// Settings/Widgets: scroll up pans the view down in the plot widgets.
bool s_invertVerticalScroll = true;
}

void QuteWidget::setInvertVerticalScroll(bool invert)
{
	s_invertVerticalScroll = invert;
}

bool QuteWidget::invertVerticalScroll()
{
	return s_invertVerticalScroll;
}

QColor QuteWidget::disabledColor(const QColor &color)
{
	if (!color.isValid())
		return color;
	int h, s, l, a;
	color.getHsl(&h, &s, &l, &a);
	// Keep a hint of the hue but drain almost all of the saturation so the
	// result reads as grey while preserving the original lightness.
	s /= 8;
	QColor result;
	result.setHsl(h, s, l, a);
	return result;
}

void QuteWidget::paintDisabledOverlay(QPainter &painter, const QRect &rect)
{
	if (rect.isEmpty())
		return;
	painter.save();
	painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
	painter.fillRect(rect, QColor(140, 140, 140, 140));
	painter.restore();
}

bool QuteWidget::eventFilter(QObject *obj, QEvent *event)
{
	if (obj == this && !m_enabled) {
		switch (event->type()) {
		case QEvent::MouseButtonPress:
		case QEvent::MouseButtonRelease:
		case QEvent::MouseButtonDblClick:
		case QEvent::Wheel:
		case QEvent::KeyPress:
		case QEvent::KeyRelease:
		case QEvent::ContextMenu:
		case QEvent::DragEnter:
		case QEvent::DragMove:
		case QEvent::DragLeave:
		case QEvent::Drop:
			return true; // Disabled widgets do not react to input
		default:
			break;
		}
	}
	return QWidget::eventFilter(obj, event);
}

QSize QuteWidget::constrainedWidgetSize(int w, int h) const
{
	Q_UNUSED(w);
	Q_UNUSED(h);
	return QSize();
}

qreal QuteWidget::unitScale() const
{
	return WidgetUi::unitScale(this);
}

int QuteWidget::pixelsFromPoints(qreal points) const
{
	return WidgetUi::pointsToPixels(this, points);
}

qreal QuteWidget::pointsFromPixels(qreal pixels) const
{
	return WidgetUi::pixelsToPoints(this, pixels);
}

int QuteWidget::propertyPixels(const char *name) const
{
	return qMax(0, pixelsFromPoints(property(name).toDouble()));
}

void QuteWidget::updatePointProperty(const char *name, int pixels)
{
	if (pixelsFromPoints(property(name).toDouble()) == pixels)
		return;
	setProperty(name, pointsFromPixels(pixels));
}

qreal QuteWidget::fontSizePoints() const
{
	return property("CSQT_fontsize").toDouble();
}

int QuteWidget::fontPixelSize() const
{
	return WidgetUi::fontPixelSize(this, fontSizePoints());
}

void QuteWidget::setWidgetGeometry(int x, int y, int w, int h)
{
	//  qDebug() << "QuteWidget::setWidgetGeometry" <<x<<y<<w<<h;
	if (w <= 0 || h <= 0) {
		emit logMessage(tr("CsoundQt error: invalid widget geometry for \"%1\": width = %2, height = %3\n")
		                .arg(m_channel.isEmpty() ? tr("(no channel)") : m_channel)
		                .arg(w)
		                .arg(h),
		                (int) MessageRole::Error);
		return;
	}
	if (hasSquareSize()) {
		// Square widgets keep both sides equal through every geometry path
		// (drag resize, properties, runtime width/height messages, undo).
		const int side = qMax(w, h);
		w = h = side;
		updatePointProperty("CSQT_width", side);
		updatePointProperty("CSQT_height", side);
	}
	else {
		const QSize constrained = constrainedWidgetSize(w, h);
		if (constrained.width() > 0 && constrained.height() > 0) {
			w = constrained.width();
			h = constrained.height();
		}
	}
	// The stored geometry is the widget body. Widgets that paint beyond it
	// (a slider's ruler) get a larger live rect here, so many stored positions
	// can produce the same visible body.
	const QMargins margins = bodyMargins(QSize(w, h));
	const int actualW = w + margins.left() + margins.right();
	const int actualH = h + margins.top() + margins.bottom();
	this->setGeometry(QRect(x - margins.left(), y - margins.top(),
	                        actualW, actualH));
	m_widget->blockSignals(true);
	m_widget->setGeometry(QRect(0,0,actualW,actualH));
	m_widget->blockSignals(false);
	m_bodyGeometry = QRect(x, y, w, h);
	//  this->markChanged();  // It's better not to have geometry changes trigger markChanged as geometry changes can occur for various reasons (e.g. when calling applyInternalProperties)
}

QRect QuteWidget::bodyGeometry() const
{
	return m_bodyGeometry.isValid() ? m_bodyGeometry : geometry();
}

QMargins QuteWidget::bodyMargins(const QSize &body) const
{
	Q_UNUSED(body);
	return QMargins();
}

void QuteWidget::moveEvent(QMoveEvent *event)
{
	// Direct move() calls (dragging, alignment) do not go through
	// setWidgetGeometry(), so keep the stored body origin in step.
	const QPoint delta = event->pos() - event->oldPos();
	if (m_bodyGeometry.isValid())
		m_bodyGeometry.moveTopLeft(m_bodyGeometry.topLeft() + delta);
	QWidget::moveEvent(event);
}

void QuteWidget::setValue(double value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	m_value = value;
	setProperty("CSQT_value", value);
	m_valueChanged = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteWidget::emitNewValue(double value, const QString &channel)
{
	emit newValue(QPair<QString, double>(channel.isEmpty() ? m_channel : channel,
	                                     value));
}

void QuteWidget::setValue2(double value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	m_value2 = value;
	m_value2Changed = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteWidget::setValue(QString value)
{
	m_stringValue = value;
	m_valueChanged = true;
}

void QuteWidget::resetToDefault()
{
	setValue(m_defaultValue);
	emitNewValue(m_defaultValue);
}

void QuteWidget::setMidiValue(int /* value */)
{
    qDebug() << "Not available for this widget." << this;
}

void QuteWidget::setMidiValue2(int /* value */)
{
    qDebug() << "Not available for this widget." << this;
}

// Returns true for QVariant types that hold a number. A numeric outvalue always
// reaches us as a double, so those are the values that may need re-typing.
static bool isNumericVariant(const QVariant &value)
{
    switch (value.userType()) {
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Double:
    case QMetaType::Float:
    case QMetaType::Short:
    case QMetaType::UShort:
        return true;
    default:
        return false;
    }
}

// Converts a numeric value to the type the property currently holds, so that a
// bool or integer property is not silently turned into a double. Non numeric
// properties (QColor, QString, ...) keep the incoming value unchanged.
static QVariant convertToPropertyType(const QVariant &value, const QVariant &current)
{
    switch (current.userType()) {
    case QMetaType::Bool:      return QVariant(value.toBool());
    case QMetaType::Int:       return QVariant(value.toInt());
    case QMetaType::UInt:      return QVariant(value.toUInt());
    case QMetaType::LongLong:  return QVariant(value.toLongLong());
    case QMetaType::ULongLong: return QVariant(value.toULongLong());
    case QMetaType::Double:    return QVariant(value.toDouble());
    case QMetaType::Float:     return QVariant(value.toFloat());
    default:                   return value;
    }
}

bool QuteWidget::setPropertyIfExists(const QString &name, const QVariant &value)
{
    const QByteArray latinName = name.toLatin1();
    // Only dynamic properties are addressable. Static Q_PROPERTYs (CSQT_uuid,
    // CSQT_widgetName) must not be set through messages - a rename in particular
    // has to go through WidgetLayout::renameWidget().
    if (metaObject()->indexOfProperty(latinName.constData()) >= 0) {
        return false;
    }
    // Only set if the dynamic property already exists, so that a typo in the
    // name does not silently create a new property.
    const QVariant current = property(latinName.constData());
    if (!current.isValid()) {
        return false;
    }
    QVariant newValue = value;
    if (isNumericVariant(value)) {
        // Preserve the property's actual type (bool / int / double / ...)
        newValue = convertToPropertyType(value, current);
    }
    setProperty(latinName.constData(), newValue);
    return true;
}

// Properties are stored with a "CSQT_" prefix, but messages address them
// without it (outvalue "<channel>/<property>", e.g. "k1/color"). Prefixing is
// idempotent so a prefixed name still works.
static QString csqtPropertyKey(const QString &name)
{
    return name.startsWith("CSQT_") ? name : QString("CSQT_") + name;
}

void QuteWidget::widgetMessage(const QString& path, const QString& text)
{
    const QString propertyKey = csqtPropertyKey(path);
    // A disabled widget ignores every change coming from Csound except the one
    // that re-enables it.
    if (!m_enabled && propertyKey != "CSQT_enabled") {
        return;
    }
    if(setPropertyIfExists(propertyKey, text)) {
        if (!applyProperty(propertyKey)) {
            // Property not handled individually: fall back to re-applying the
            // whole bag. Preserve the live values, since the bag's value entries
            // (CSQT_value, CSQT_label, ...) are stale once the widget was used.
            double value = m_value, value2 = m_value2;
            QString stringValue = m_stringValue;
            applyInternalProperties();
            m_value = value;
            m_value2 = value2;
            m_stringValue = stringValue;
        }
        emit widgetPropertyChanged(this, propertyKey);
    } else {
        // Unknown property: report it to the user (Csound console) instead of
        // silently dropping it. The message contains "error" so it is colourised.
        QString widgetId = m_channel;
        if (!m_widgetName.isEmpty()) {
            widgetId += QString(" (name \"%1\")").arg(m_widgetName);
        }
        if (widgetId.isEmpty()) {
            widgetId = tr("(no channel)");
        }
        emit logMessage(tr("CsoundQt error: widget \"%1\" has no property \"%2\". Available properties: %3\n")
                        .arg(widgetId)
                        .arg(path)
                        .arg(getAvailableProperties().join(", ")),
                        (int) MessageRole::Error);
    }
}

void QuteWidget::widgetMessage(const QString& path, double value)
{
    const QString propertyKey = csqtPropertyKey(path);
    // See the string overload: only the property that re-enables the widget is
    // accepted while it is disabled.
    if (!m_enabled && propertyKey != "CSQT_enabled") {
        return;
    }
    if (setPropertyIfExists(propertyKey, value)) {
        if (!applyProperty(propertyKey)) {
            // See above: fall back to a full apply, preserving the live values
            double savedValue = m_value, savedValue2 = m_value2;
            QString savedStringValue = m_stringValue;
            applyInternalProperties();
            m_value = savedValue;
            m_value2 = savedValue2;
            m_stringValue = savedStringValue;
        }
        emit widgetPropertyChanged(this, propertyKey);
    } else {
        QString widgetId = m_channel;
        if (!m_widgetName.isEmpty()) {
            widgetId += QString(" (name \"%1\")").arg(m_widgetName);
        }
        if (widgetId.isEmpty()) {
            widgetId = tr("(no channel)");
        }
        emit logMessage(tr("CsoundQt error: widget \"%1\" has no property \"%2\". Available properties: %3\n")
                        .arg(widgetId)
                        .arg(path)
                        .arg(getAvailableProperties().join(", ")),
                        (int) MessageRole::Error);
    }
}



QString QuteWidget::getChannelName()
{
    return m_channel;
}

QString QuteWidget::getChannel2Name()
{
	return m_channel2;
}

MouseParam QuteWidget::parseMouseParam(const QString& name)
{
	if (name == "_MouseX")    return MouseParam::X;
	if (name == "_MouseY")    return MouseParam::Y;
	if (name == "_MouseRelX") return MouseParam::RelX;
	if (name == "_MouseRelY") return MouseParam::RelY;
	if (name == "_MouseBut1") return MouseParam::But1;
	if (name == "_MouseBut2") return MouseParam::But2;
	return MouseParam::None;
}

void QuteWidget::createXmlWriter(QXmlStreamWriter &s)
{
	s.setAutoFormatting(true);
	s.writeStartElement("bsbObject");
	s.writeAttribute("type", getWidgetType());

	s.writeAttribute("version", CSQT_CURRENT_XML_VERSION);  // Only for compatibility with blue (absolute values)

	s.writeTextElement("objectName", m_channel);
	s.writeTextElement("x", WidgetUi::formatPoints(property("CSQT_x").toDouble()));
	s.writeTextElement("y", WidgetUi::formatPoints(property("CSQT_y").toDouble()));
	s.writeTextElement("width", WidgetUi::formatPoints(property("CSQT_width").toDouble()));
	s.writeTextElement("height", WidgetUi::formatPoints(property("CSQT_height").toDouble()));
	s.writeTextElement("uuid", property("CSQT_uuid").toString());
	s.writeTextElement("widgetName", property("CSQT_widgetName").toString());
	s.writeTextElement("visible", property("CSQT_visible").toBool() ? "true":"false");
	s.writeTextElement("enabled", property("CSQT_enabled").toBool() ? "true":"false");
	s.writeTextElement("presetinclude", property("CSQT_presetinclude").toBool() ? "true":"false");
	s.writeTextElement("midichan", QString::number(property("CSQT_midichan").toInt()));
	s.writeTextElement("midicc", QString::number(property("CSQT_midicc").toInt()));
    s.writeTextElement("description", m_description);
}

void QuteWidget::writeColorElement(QXmlStreamWriter &s, const QString &name,
                                   const QColor &color)
{
	s.writeTextElement(name, color.name(QColor::HexRgb));
}

void QuteWidget::writeColorElement(QXmlStreamWriter &s, const QString &name,
                                   const QColor &color, const QString &mode)
{
	s.writeStartElement(name);
	s.writeAttribute("mode", mode);
	s.writeCharacters(color.name(QColor::HexRgb));
	s.writeEndElement();
}

double QuteWidget::getValue()
{
    // When reimplementing this, remember to use the widget mutex to protect data,
    // as this can be called from many different places
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	double value = m_value;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return value;
}

double QuteWidget::getValue2()
{
	// When reimplementing this, remember to use the widget mutex to protect data, as this can be called from many different places
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	double value = m_value2;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return value;
}

QString QuteWidget::getStringValue()
{
	// When reimplementing this, remember to use the widget mutex to protect data, as this can be called from many different places
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QString value = m_stringValue;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return value;
}

QString QuteWidget::getDescription()
{
    return m_description;
}

QString QuteWidget::getQml()
{
    //Widgets return empty strings when not supported
	return QString();
}

QString QuteWidget::getUuid()
{
	return m_uuid;
}

void QuteWidget::setUuid(const QString &uuid)
{
	m_uuid = uuid;
}

QString QuteWidget::getWidgetName()
{
	return m_widgetName;
}

void QuteWidget::setWidgetName(const QString &name)
{
	m_widgetName = name;
}

QStringList QuteWidget::getAvailableProperties() const
{
	// Only dynamic properties are addressable via setPropertyIfExists().
	// The "CSQT_" prefix is internal; report the names as they are addressed
	// from Csound, i.e. without it.
	QStringList properties;
	const QList<QByteArray> dynamicProperties = dynamicPropertyNames();
	for (const QByteArray &name : dynamicProperties) {
		QString property = QString::fromLatin1(name);
		if (property.startsWith("CSQT_")) {
			property.remove(0, 5);
		}
		properties << property;
	}
	properties.sort(Qt::CaseInsensitive);
	return properties;
}

static QString humanizePropertyName(const QString &name)
{
    QString text;
    for (int i = 0; i < name.size(); ++i) {
        const QChar c = name.at(i);
        if (i > 0 && c.isUpper() && !name.at(i - 1).isUpper())
            text += ' '_L1;
        text += c;
    }
    if (!text.isEmpty())
        text[0] = text.at(0).toUpper();
    return text;
}

QString QuteWidget::propertyType(const QString &name) const
{
    // A few properties are stored as strings even though their value is
    // boolean or numeric; present the type the user should supply.
    static const QHash<QString, QString> knownTypes = {
        {u"x"_s, u"integer"_s},
        {u"y"_s, u"integer"_s},
        {u"width"_s, u"integer"_s},
        {u"height"_s, u"integer"_s},
        {u"fontsize"_s, u"number"_s},
        {u"precision"_s, u"integer"_s},
        {u"borderWidth"_s, u"integer"_s},
        {u"borderRadius"_s, u"integer"_s},
        {u"thumbWidth"_s, u"integer"_s},
        {u"thumbPadding"_s, u"integer"_s},
        {u"thumbRadius"_s, u"integer"_s},
        {u"linewidth"_s, u"integer"_s},
        {u"pointradius"_s, u"integer"_s},
        {u"midichan"_s, u"integer"_s},
        {u"midicc"_s, u"integer"_s},
        {u"selectedIndex"_s, u"integer"_s},
        {u"pressedValue"_s, u"number"_s},
        {u"visible"_s, u"boolean"_s},
        {u"enabled"_s, u"boolean"_s},
        {u"locked"_s, u"boolean"_s},
        {u"bold"_s, u"boolean"_s},
        {u"selected"_s, u"boolean"_s},
        {u"latch"_s, u"boolean"_s},
        {u"momentaryMidiButton"_s, u"boolean"_s},
        {u"flatStyle"_s, u"boolean"_s},
        {u"usebackground"_s, u"boolean"_s},
        {u"circle"_s, u"boolean"_s},
        {u"fillMode"_s, u"string"_s},
        {u"backgroundMode"_s, u"string"_s},
        {u"rulermode"_s, u"string"_s},
        {u"rulerscale"_s, u"string"_s},
        {u"textformat"_s, u"string"_s},
        {u"textorientation"_s, u"string"_s},
        {u"plottype"_s, u"string"_s},
        {u"checkstyle"_s, u"string"_s},
        {u"color"_s, u"color"_s},
        {u"pressedColor"_s, u"color"_s},
        {u"borderColor"_s, u"color"_s},
        {u"backgroundColor"_s, u"color"_s},
        {u"textColor"_s, u"color"_s},
        {u"pressedTextColor"_s, u"color"_s},
        {u"bgcolor"_s, u"color"_s},
        {u"bordercolor"_s, u"color"_s},
        {u"foreground"_s, u"color"_s},
        {u"fillcolor"_s, u"color"_s},
        {u"cursorcolor"_s, u"color"_s},
        {u"rulercolor"_s, u"color"_s}
    };
    if (knownTypes.contains(name))
        return knownTypes.value(name);

    const QByteArray key = u"CSQT_%1"_s.arg(name).toLatin1();
    QVariant value = property(key.constData());
    if (!value.isValid()) {
        const int index = metaObject()->indexOfProperty(name.toLatin1());
        if (index >= 0)
            value = metaObject()->property(index).read(this);
    }
    const QString type = QString::fromLatin1(value.typeName());
    if (type == "QColor"_L1) return u"color"_s;
    if (type == "QString"_L1) return u"string"_s;
    if (type == "bool"_L1) return u"boolean"_s;
    if (type == "int"_L1) return u"integer"_s;
    if (type == "double"_L1 || type == "float"_L1)
        return u"number"_s;
    if (type.isEmpty()) return u"value"_s;
    return type;
}

QString QuteWidget::propertyDescription(const QString &name) const
{
    const QHash<QString, QString> specific = propertyDescriptions();
    if (specific.contains(name))
        return specific.value(name);

    static const QHash<QString, QString> common = {
        {u"x"_s,                u"Horizontal position in points"_s},
        {u"y"_s,                u"Vertical position in points"_s},
        {u"width"_s,            u"Width in points"_s},
        {u"height"_s,           u"Height in points"_s},
        {u"visible"_s,          u"Whether the widget is shown"_s},
        {u"enabled"_s,          u"Does the widget accept input/value updates?"_s},
        {u"presetinclude"_s,    u"Widget is saved/restored from presets"_s},
        {u"locked"_s,           u"Prevent moving/resizing"_s},
        {u"bold"_s,             u"Draw the text in bold"_s},
        {u"color"_s,            u"Main colour of the widget"_s},
        {u"bgcolor"_s,          u"Background colour"_s},
        {u"pressedColor"_s,     u"Colour while a button is pressed"_s},
        {u"borderColor"_s,      u"Border colour"_s},
        {u"textColor"_s,        u"Text colour"_s},
        {u"pressedTextColor"_s, u"Text colour while pressed"_s},
        {u"font"_s,             u"Font family"_s},
        {u"fontsize"_s,         u"Font size in points"_s},
        {u"text"_s,             u"Text displayed by the widget"_s},
        {u"label"_s,            u"Label displayed by the widget"_s},
        {u"value"_s,            u"Current numeric value"_s},
        {u"description"_s,      u"Description shown as a tooltip"_s},
        {u"eventLine"_s,        u"Score event triggered"_s},
        {u"mode"_s,             u"Display or behaviour mode"_s},
        {u"minimum"_s,          u"Minimum value"_s},
        {u"maximum"_s,          u"Maximum value"_s},
        {u"borderWidth"_s,      u"Border width in points"_s},
        {u"borderRadius"_s,     u"Corner radius in points"_s},
        {u"bordercolor"_s,      u"Border colour"_s},
        {u"foreground"_s,       u"Main/foreground colour"_s},
        {u"fillcolor"_s,        u"Fill colour (defaults to foreground)"_s},
        {u"thumbWidth"_s,       u"Length of the slider thumb along track"_s},
        {u"thumbPadding"_s,     u"Gap between thumb and the sides of the track"_s},
        {u"thumbRadius"_s,      u"Corner radius of the thumb"_s},
        {u"fillMode"_s,         u"Slider mode: thumb only or fill up to thumb"_s},
        {u"backgroundMode"_s,   u"Behaviour when background is clicked"_s},
        {u"rulermode"_s,        u"Value ruler: hide, full or compact"_s},
        {u"ledsize"_s,          u"LED segment size in points (VU meter LED mode)"_s},
        {u"rulerscale"_s,       u"Ruler scale: linear or db (VU-meter style)"_s},
        {u"rulercolor"_s,       u"Ruler tick and label colour"_s},
        {u"textformat"_s,       u"Label text format: plain or markdown"_s},
        {u"textorientation"_s,  u"Orientation: horizontal, vertical-up, vertical-down"_s},
        {u"exponent"_s,         u"Skew of the value curve (1 = linear)"_s},
        {u"flatStyle"_s,        u"Use a flat, platform-independent style"_s},
        {u"backgroundColor"_s,  u"Background colour when usebackground is enabled"_s},
        {u"usebackground"_s,    u"Customized background color"_s},
        {u"circle"_s,           u"Draw a flat checkbox as a circle"_s},
        {u"checkstyle"_s,       u"Check mark style: \"x\" or \"full\""_s},
        {u"latch"_s,            u"Stays pressed until clicked again"_s},
        {u"latched"_s,          u"Current latched state"_s},
        {u"momentaryMidiButton"_s, u"Latching behaviour for MIDI notes/buttons"_s},
        {u"pressedValue"_s,     u"Value reported while pressed"_s},
        {u"stringvalue"_s,      u"Current string value"_s},
        {u"type"_s,             u"Widget or button variant"_s},
        {u"alignment"_s,        u"Horizontal text alignment"_s},
        {u"valignment"_s,       u"Vertical text alignment"_s},
        {u"padding"_s,          u"Inner padding in points"_s},
        {u"showPrefix"_s,       u"Draw a triangle prefix at the left edge"_s},
        {u"prefixBaseline"_s,   u"Prefix baseline in points (positive=up)"_s},
        {u"prefixVSize"_s,      u"Prefix height as percentage of font size"_s},
        {u"prefixHSize"_s,      u"Prefix width as percentage of regular triangle"_s},
        {u"midicc"_s,           u"MIDI controller number"_s},
        {u"midichan"_s,         u"MIDI channel"_s},
        {u"findfft"_s,          u"Variable name given to dispfft"_s},
        {u"findaudio"_s,        u"Variable name given to display opcode"_s},
        {u"findtable"_s,        u"Number of the function table to display"_s}
    };
    if (common.contains(name))
        return common.value(name);
    return humanizePropertyName(name);
}

QList<WidgetPropertyInfo> QuteWidget::getPropertyInfo() const
{
    QList<WidgetPropertyInfo> info;
    for (const QString &name : getAvailableProperties()) {
        // A transitory property is an action ("method") rather than a value
        // that can be stored in the widget file.
        const WidgetPropertyKind kind = isTransitoryProperty(name)
                ? WidgetPropertyKind::Method : WidgetPropertyKind::Property;
        info.append({name, propertyType(name), propertyDescription(name), kind});
    }
    return info;
}

bool QuteWidget::isTransitoryProperty(const QString &name) const
{
	// Accept both the internal ("CSQT_...") and the addressed ("...") spelling.
	const QString plain = name.startsWith("CSQT_") ? name.mid(5) : name;
	return transitoryProperties().contains(plain, Qt::CaseInsensitive);
}

static QString abbreviatedPropertyType(QString type)
{
	if (type == u"integer"_s)
		return u"int"_s;
	if (type == u"string"_s)
		return u"str"_s;
	if (type == u"boolean"_s)
		return u"bool"_s;
	return type;
}

static QString formattedPropertyValue(const QVariant &value)
{
	if (!value.isValid())
		return QString();
	const int type = value.metaType().id();
	if (type == QMetaType::QColor) {
		const QColor color = value.value<QColor>();
		if (!color.isValid())
			return QString();
		return color.alpha() == 255 ? color.name(QColor::HexRgb)
		                            : color.name(QColor::HexArgb);
	}
	if (type == QMetaType::Bool)
		return value.toBool() ? u"true"_s : u"false"_s;
	if (type == QMetaType::Double || type == QMetaType::Float)
		return QString::number(value.toDouble(), 'g', 12);
	return value.toString();
}

void QuteWidget::showAvailableProperties()
{
	QDialog propertiesDialog(this);
	propertiesDialog.setWindowTitle(tr("Properties of %1").arg(
		m_widgetName.isEmpty() ? (m_channel.isEmpty() ? getWidgetType() : m_channel) : m_widgetName));
	QVBoxLayout *dialogLayout = new QVBoxLayout(&propertiesDialog);

	QLineEdit *searchLineEdit = new QLineEdit(&propertiesDialog);
	searchLineEdit->setPlaceholderText(tr("Filter properties..."));
	searchLineEdit->setClearButtonEnabled(true);
	dialogLayout->addWidget(searchLineEdit);

	constexpr int colorPropertyRole = Qt::UserRole + 1;
	QTreeWidget *propertiesList = new QTreeWidget(&propertiesDialog);
	propertiesList->setColumnCount(5);
	propertiesList->setHeaderLabels({tr("Name"), tr("Kind"), tr("Type"),
	                                 tr("Value"), tr("Description")});
	propertiesList->setRootIsDecorated(false);
	propertiesList->setAlternatingRowColors(true);
	propertiesList->setSelectionMode(QAbstractItemView::SingleSelection);
	for (const WidgetPropertyInfo &info : getPropertyInfo()) {
		auto *item = new QTreeWidgetItem(propertiesList);
		item->setText(0, info.name);
		item->setData(0, Qt::UserRole, info.name);
		item->setText(1, info.kind == WidgetPropertyKind::Method
		                 ? tr("method") : QString());
		item->setText(2, abbreviatedPropertyType(info.type));
		const QByteArray key = u"CSQT_%1"_s.arg(info.name).toLatin1();
		QVariant value = property(key.constData());
		if (!value.isValid()) {
			const int index = metaObject()->indexOfProperty(info.name.toLatin1());
			if (index >= 0)
				value = metaObject()->property(index).read(this);
		}
		const QString lowerName = info.name.toLower();
		const bool looksLikeColor = lowerName == u"foreground"_s
				|| lowerName == u"background"_s
				|| lowerName.endsWith(u"color"_s)
				|| lowerName.endsWith(u"foreground"_s)
				|| lowerName.endsWith(u"background"_s);
		const bool isColorProperty = info.type == u"color"_s
				|| value.metaType().id() == QMetaType::QColor
				|| looksLikeColor;
		if (info.type == u"boolean"_s) {
			const bool checked = value.toBool();
			item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
			item->setCheckState(3, checked ? Qt::Checked : Qt::Unchecked);
			item->setToolTip(3, checked ? tr("true") : tr("false"));
		} else {
			const QString valueText = formattedPropertyValue(value);
			item->setText(3, valueText);
			if (!valueText.isEmpty())
				item->setToolTip(3, valueText);
			if (isColorProperty) {
				item->setData(0, colorPropertyRole, true);
				const QColor color = WidgetUi::colorFromProperty(value);
				if (color.isValid()) {
					item->setBackground(3, QBrush(color));
					item->setForeground(3, QBrush(color.lightness() < 128
					                              ? Qt::white : Qt::black));
				}
			}
		}
		item->setText(4, info.description);
		item->setToolTip(4, info.description);
	}
	// Debug aid: the UUID is not an addressable dynamic property, but it is
	// useful when inspecting why a widget belongs to a particular tab.
	auto *uuidItem = new QTreeWidgetItem(propertiesList);
	uuidItem->setText(0, u"uuid"_s);
	uuidItem->setText(1, tr("internal"));
	uuidItem->setText(2, abbreviatedPropertyType(u"string"_s));
	uuidItem->setText(3, getUuid());
	uuidItem->setText(4, tr("Internal widget identifier used for tab assignments."));
	uuidItem->setToolTip(4, tr("Internal widget identifier used for tab assignments."));
	QHeaderView *header = propertiesList->header();
	for (int column = 0; column < propertiesList->columnCount(); ++column)
		header->setSectionResizeMode(column, QHeaderView::Interactive);
	const QFontMetrics metrics = propertiesList->fontMetrics();
	int longestNameWidth = 0;
	for (int i = 0; i < propertiesList->topLevelItemCount(); ++i) {
		longestNameWidth = std::max(
					longestNameWidth,
					metrics.horizontalAdvance(
						propertiesList->topLevelItem(i)->text(0)));
	}
	const int nameWidth = std::min(200, longestNameWidth + 12);
	const int descriptionWidth = std::max(
				180, 760 - nameWidth - 70 - 60 - 140);
	propertiesList->setColumnWidth(0, nameWidth);
	propertiesList->setColumnWidth(1, 70);
	propertiesList->setColumnWidth(2, 60);
	propertiesList->setColumnWidth(3, 140);
	propertiesList->setColumnWidth(4, descriptionWidth);
	dialogLayout->addWidget(propertiesList);

	QPushButton *closeButton = new QPushButton(tr("Close"), &propertiesDialog);
	closeButton->setDefault(true);
	closeButton->setFixedWidth(120);
	dialogLayout->addWidget(closeButton, 0, Qt::AlignRight);

	// Incremental filter: hide entries that do not contain the typed text
	auto filterList = [propertiesList](const QString &filter) {
		for (int i = 0; i < propertiesList->topLevelItemCount(); i++) {
			QTreeWidgetItem *item = propertiesList->topLevelItem(i);
			const bool match = item->text(0).contains(filter, Qt::CaseInsensitive)
					|| item->text(1).contains(filter, Qt::CaseInsensitive)
					|| item->text(2).contains(filter, Qt::CaseInsensitive)
					|| item->text(3).contains(filter, Qt::CaseInsensitive)
					|| item->text(4).contains(filter, Qt::CaseInsensitive);
			item->setHidden(!match);
		}
	};
	connect(searchLineEdit, &QLineEdit::textChanged, &propertiesDialog, filterList);

	// Boolean values are edited directly with the checkbox in the Value column.
	connect(propertiesList, &QTreeWidget::itemChanged, this,
	        [this](QTreeWidgetItem *item, int column) {
		if (item == nullptr || column != 3
		        || !(item->flags() & Qt::ItemIsUserCheckable))
			return;
		const QString name = item->data(0, Qt::UserRole).toString();
		if (name.isEmpty())
			return;
		const bool checked = item->checkState(3) == Qt::Checked;
		const QString propertyKey = u"CSQT_%1"_s.arg(name);
		if (!setPropertyIfExists(propertyKey, checked))
			return;
		if (!applyProperty(propertyKey)) {
			// Same fallback as widgetMessage(): re-apply the property bag while
			// preserving live values that are not part of the stored properties.
			const double savedValue = m_value;
			const double savedValue2 = m_value2;
			const QString savedStringValue = m_stringValue;
			applyInternalProperties();
			m_value = savedValue;
			m_value2 = savedValue2;
			m_stringValue = savedStringValue;
		}
		item->setToolTip(3, checked ? tr("true") : tr("false"));
		emit widgetPropertyChanged(this, propertyKey);
		emit widgetChanged(this);
	});
	connect(propertiesList, &QTreeWidget::itemClicked, this,
	        [this, &propertiesDialog, colorPropertyRole](
	                QTreeWidgetItem *item, int column) {
		if (item == nullptr || column != 3
		        || !item->data(0, colorPropertyRole).toBool())
			return;
		const QString name = item->data(0, Qt::UserRole).toString();
		if (name.isEmpty())
			return;
		const QString propertyKey = u"CSQT_%1"_s.arg(name);
		const QByteArray keyBytes = propertyKey.toLatin1();
		const QVariant current = property(keyBytes.constData());
		QColor initial = WidgetUi::colorFromProperty(current);
		if (!initial.isValid())
			initial = QColor(Qt::black);
		const QColor chosen = QColorDialog::getColor(
					initial, &propertiesDialog, tr("Select Color"),
					QColorDialog::ShowAlphaChannel);
		if (!chosen.isValid())
			return;
		QVariant newValue = chosen;
		if (current.metaType().id() == QMetaType::QString) {
			newValue = chosen.name(chosen.alpha() == 255
			                       ? QColor::HexRgb : QColor::HexArgb);
		}
		if (!setPropertyIfExists(propertyKey, newValue))
			return;
		if (!applyProperty(propertyKey)) {
			const double savedValue = m_value;
			const double savedValue2 = m_value2;
			const QString savedStringValue = m_stringValue;
			applyInternalProperties();
			m_value = savedValue;
			m_value2 = savedValue2;
			m_stringValue = savedStringValue;
		}
		const QString valueText = formattedPropertyValue(newValue);
		item->setText(3, valueText);
		item->setToolTip(3, valueText);
		item->setBackground(3, QBrush(chosen));
		item->setForeground(3, QBrush(chosen.lightness() < 128
		                              ? Qt::white : Qt::black));
		emit widgetPropertyChanged(this, propertyKey);
		emit widgetChanged(this);
	});
	connect(closeButton, SIGNAL(released()), &propertiesDialog, SLOT(accept()));

	propertiesDialog.resize(800, 420);
	propertiesDialog.exec();
}

void QuteWidget::applyInternalProperties()
{
	//  qDebug() << "QuteWidget::applyInternalProperties()";
	// Normalize the font family to a bundled one (widgets only). This keeps a
	// panel deterministic across platforms regardless of what the file (or a
	// runtime message) specified, and makes the resolved name persist on save.
	if (property("CSQT_font").isValid()) {
		const QString requested = property("CSQT_font").toString();
		if (!requested.isEmpty()) {
			const QString resolved = BundledFonts::resolveFamily(requested);
			if (resolved != requested) {
				setProperty("CSQT_font", resolved);
			}
		}
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	int x,y,width, height;
	x = propertyPixels("CSQT_x");
	y = propertyPixels("CSQT_y");
	width = qMax(1, propertyPixels("CSQT_width"));
	height = qMax(1, propertyPixels("CSQT_height"));
	setWidgetGeometry(x,y,width, height);
	m_channel = property("CSQT_objectName").toString();
    m_channel2 = property("CSQT_objectName2").toString();
	mouseParam1 = parseMouseParam(m_channel);
	mouseParam2 = parseMouseParam(m_channel2);
	m_midicc = property("CSQT_midicc").toInt();
	m_midichan = property("CSQT_midichan").toInt();
	setVisible(property("CSQT_visible").toBool());
	setWidgetEnabled(property("CSQT_enabled").toBool());
	m_valueChanged = true;
    m_description = property("CSQT_description").toString();
    m_widgetName = property("CSQT_widgetName").toString();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteWidget::applyZoomProperties()
{
	applyInternalProperties();
}

bool QuteWidget::applyProperty(const QString &name)
{
	// Handles the properties common to every widget. Subclasses extend this for
	// their own properties and fall back to QuteWidget::applyProperty().
	const QByteArray key = name.toLatin1();
	const char *cname = key.constData();
	if (name == "CSQT_x" || name == "CSQT_y"
		|| name == "CSQT_width" || name == "CSQT_height") {
		const QRect body = bodyGeometry();
		int x = (name == "CSQT_x") ? pixelsFromPoints(property(cname).toDouble()) : body.x();
		int y = (name == "CSQT_y") ? pixelsFromPoints(property(cname).toDouble()) : body.y();
		int w = (name == "CSQT_width") ? pixelsFromPoints(property(cname).toDouble()) : body.width();
		int h = (name == "CSQT_height") ? pixelsFromPoints(property(cname).toDouble()) : body.height();
		// A width/height message can transiently carry 0, e.g. the initial
		// value Csound sends for a k-rate variable passed to outvalue before
		// its first k-cycle. A zero-sized widget cannot be represented, so fall
		// back to the widget's current size and keep the property in sync.
		if (w <= 0 && body.width() > 0) {
			w = body.width();
			updatePointProperty("CSQT_width", w);
		}
		if (h <= 0 && body.height() > 0) {
			h = body.height();
			updatePointProperty("CSQT_height", h);
		}
		if (w <= 0 || h <= 0)
			return true; // Widget not laid out yet; nothing sensible to apply
		setWidgetGeometry(x, y, w, h);
		return true;
	}
	if (name == "CSQT_visible") {
		// In edit mode only the editing frame is shown for a hidden widget, so
		// leave the widget itself hidden.
		setVisible(property(cname).toBool());
		if (WidgetLayout *layout = qobject_cast<WidgetLayout *>(parentWidget()))
			layout->adjustLayoutSize();
		return true;
	}
	if (name == "CSQT_enabled") {
		setWidgetEnabled(property(cname).toBool());
		return true;
	}
	if (name == "CSQT_presetinclude") {
		return true;
	}
	if (name == "CSQT_objectName") {
		m_channel = property(cname).toString();
		mouseParam1 = parseMouseParam(m_channel);
		return true;
	}
	if (name == "CSQT_objectName2") {
		m_channel2 = property(cname).toString();
		mouseParam2 = parseMouseParam(m_channel2);
		return true;
	}
	if (name == "CSQT_midicc") {
		m_midicc = property(cname).toInt();
		return true;
	}
	if (name == "CSQT_midichan") {
		m_midichan = property(cname).toInt();
		return true;
	}
	if (name == "CSQT_description") {
		m_description = property(cname).toString();
		return true;
	}
	return false;
}

void QuteWidget::markChanged()
{
	emit widgetChanged(this);
}

void QuteWidget::canFocus(bool can)
{
	if (can) {
		this->setFocusPolicy(Qt::StrongFocus);
		m_widget->setFocusPolicy(Qt::StrongFocus);
	}
	else {
		this->setFocusPolicy(Qt::NoFocus);
		m_widget->setFocusPolicy(Qt::NoFocus);
	}
}

QWidget *QuteWidget::focusableControl() const
{
	if (m_widget != nullptr && m_widget->focusPolicy() != Qt::NoFocus)
		return m_widget;
	if (focusPolicy() != Qt::NoFocus)
		return const_cast<QuteWidget *>(this);
	return nullptr;
}

void QuteWidget::setWidgetFocus()
{
	if (QWidget *control = focusableControl())
		control->setFocus(Qt::MouseFocusReason);
}

void QuteWidget::updateDialogWindow(int cc, int channel) // to update values from midi Learn window to widget properties' dialog
{

	if (!dialog) {
		qDebug() << "Dialog window not careated";
		return;
	}

	if (dialog->isVisible() && acceptsMidi()) {
		midiccSpinBox->setValue(cc);
		midichanSpinBox->setValue(channel);
	}
}

void QuteWidget::contextMenuEvent(QContextMenuEvent *event)
{
	WidgetLayout *layout = qobject_cast<WidgetLayout *>(parentWidget());
	if (layout != nullptr && layout->shouldSuppressContextMenu()) {
		event->accept();
		return;
	}
	popUpMenu(event->globalPos());
}

void QuteWidget::addContextMenuActions(QMenu &menu)
{
	Q_UNUSED(menu);
}

void QuteWidget::popUpMenu(QPoint pos)
{
    if (m_locked) {
		return;
	}
	QMenu menu(this);

    WidgetLayout *layout = static_cast<WidgetLayout *>(this->parentWidget());
	QList<QuteWidget *> selection = layout ? layout->getSelectedWidgets()
										   : QList<QuteWidget *>();
	// Right-clicking inside an already selected widget must not change the
	// selection. This also covers a selected widget that is partly covered by
	// another one: the frame on top receives the event, so route the menu to
	// the selected widget whose rectangle contains the pointer.
	if (layout != nullptr && layout->isEditMode()) {
		const QPoint layoutPos = layout->mapFromGlobal(pos);
		QuteWidget *selectedUnderCursor = nullptr;
		for (int i = selection.size() - 1; i >= 0; --i) {
			QuteWidget *candidate = selection.at(i);
			if (candidate->geometry().contains(layoutPos)) {
				selectedUnderCursor = candidate;
				break;
			}
		}
		if (selectedUnderCursor != nullptr && selectedUnderCursor != this) {
			selectedUnderCursor->popUpMenu(pos);
			return;
		}
		// On an unselected widget, make it the selection so per-widget
		// stacking, locking and style actions are available directly.
		if (selectedUnderCursor == nullptr && !selection.contains(this)) {
			layout->selectWidget(this);
			selection = layout->getSelectedWidgets();
		}
	}
	const bool multipleSelected = selection.size() > 1;
	// Apply Style only makes sense when every selected widget has this type.
	bool sameTypeSelection = true;
	for (QuteWidget *w : selection) {
		if (w->getWidgetTypeID() != getWidgetTypeID()) {
			sameTypeSelection = false;
			break;
		}
	}

	const QString iconPrefix = WidgetUi::activeIconThemePrefix();
	propertiesAct->setIcon(QIcon(iconPrefix + u"settings.svg"_s));
	menu.addAction(propertiesAct);
	addContextMenuActions(menu);
	QAction *highlightChannelsAct = menu.addAction(
	            QIcon(iconPrefix + u"twinkle.svg"_s),
	            tr("Highlight Widget Channels"));
	connect(highlightChannelsAct, &QAction::triggered, layout,
	        [layout, this]() { layout->highlightWidgetChannels(this); });
	if (!multipleSelected) {
		copyStyleAct->setIcon(QIcon(iconPrefix + u"format-border-style.svg"_s));
		menu.addAction(copyStyleAct);
	}
	if (hasCopiedStyle(getWidgetTypeID())
			&& (selection.isEmpty() || sameTypeSelection)) {
		menu.addAction(applyStyleAct);
		menu.addAction(applyStyleGeometryAct);
	}
	menu.addSeparator();

	if (acceptsMidi()) {
        menu.addAction(tr("MIDI learn"), this, SLOT(openMidiDialog()) );
		menu.addSeparator();
	}

	QList<QAction *> actionList = getParentActionList();

	for (int i = 0; i < actionList.size(); i++) {
        QAction *action = actionList[i];
        if (action == nullptr) {
            menu.addSeparator();
            continue;
        }
        QAction *shortcutSource = layout != nullptr
                ? layout->contextShortcutSource(action) : nullptr;
        const QKeySequence shortcut = shortcutSource != nullptr
                ? shortcutSource->shortcut() : action->shortcut();
        if (shortcut.isEmpty()) {
            menu.addAction(action);
            continue;
        }
        // The layout-local action supplies icon/text/state; the menu action is
        // a proxy so it can display the configured shortcut without
        // duplicating the active shortcut registration.
        QAction *proxy = menu.addAction(action->icon(), action->text());
        proxy->setEnabled(action->isEnabled());
        proxy->setCheckable(action->isCheckable());
        proxy->setChecked(action->isChecked());
        proxy->setShortcut(shortcut);
        proxy->setShortcutVisibleInContextMenu(true);
        connect(proxy, &QAction::triggered, action, &QAction::trigger);
	}

    layout->setCurrentPosition(layout->mapFromGlobal(pos));

	menu.exec(pos);
}

bool QuteWidget::hasCopiedStyle(QuteWidgetType type)
{
	auto it = widgetStyleClipboard.constFind(static_cast<int>(type));
	return it != widgetStyleClipboard.constEnd() && !it->isEmpty();
}

void QuteWidget::copyStyle()
{
	QVariantMap style;
	const QList<QByteArray> names = dynamicPropertyNames();
	for (const QByteArray &name : names) {
		const QString propertyName = QString::fromLatin1(name);
		if (isStylePropertyExcluded(propertyName)
				|| isStyleValueProperty(propertyName)) {
			continue;
		}
		style.insert(propertyName, property(name.constData()));
	}
	// Size is copied too, but Apply Style ignores it; Apply Style and Geometry
	// uses it. Position and channel remain with the destination widget.
	style.insert("CSQT_width", property("CSQT_width"));
	style.insert("CSQT_height", property("CSQT_height"));
	widgetStyleClipboard.insert(static_cast<int>(getWidgetTypeID()), style);
	emit logMessage(tr("CsoundQt: copied style of \"%1\".\n").arg(m_channel),
					static_cast<int>(MessageRole::Info));
}

void QuteWidget::applyStyleMap(const QVariantMap &style, bool applyGeometry)
{
	// Style application must not change the destination widget's value. Keep
	// the live values and put them back into the value properties before
	// applyInternalProperties() reads them.
	const double liveValue = getValue();
	const double liveValue2 = getValue2();
	const QString liveString = getStringValue();

	for (auto p = style.constBegin(); p != style.constEnd(); ++p) {
		if (isStyleValueProperty(p.key()))
			continue;
		if (!applyGeometry
				&& (p.key() == "CSQT_width" || p.key() == "CSQT_height")) {
			continue;
		}
		setPropertyIfExists(p.key(), p.value());
	}

	setPropertyIfExists("CSQT_value", liveValue);
	setPropertyIfExists("CSQT_value2", liveValue2);
	setPropertyIfExists("CSQT_stringValue", liveString);
	setPropertyIfExists("CSQT_xValue", liveValue);
	setPropertyIfExists("CSQT_yValue", liveValue2);
	setPropertyIfExists("CSQT_selectedIndex", static_cast<int>(liveValue));
	setPropertyIfExists("CSQT_selected", liveValue != 0.0);

	applyInternalProperties();
	emit widgetChanged(this);
	m_valueChanged = true;
}

void QuteWidget::applyStyleWithGeometry(bool applyGeometry)
{
	auto it = widgetStyleClipboard.constFind(static_cast<int>(getWidgetTypeID()));
	if (it == widgetStyleClipboard.constEnd() || it->isEmpty()) {
		return;
	}
	WidgetLayout *layout = static_cast<WidgetLayout *>(this->parentWidget());
	QList<QuteWidget *> targets;
	if (layout) {
		targets = layout->getSelectedWidgets();
	}
	if (targets.isEmpty()) {
		targets << this;
	}
	for (QuteWidget *w : targets) {
		if (w->getWidgetTypeID() != getWidgetTypeID()) {
			continue;
		}
		w->applyStyleMap(*it, applyGeometry);
	}
	// One undo entry / history update for the whole operation.
	emit propertiesAccepted();
}

void QuteWidget::applyStyle()
{
	applyStyleWithGeometry(false);
}

void QuteWidget::applyStyleAndGeometry()
{
	applyStyleWithGeometry(true);
}

// QGridLayout does not define the focus chain: by default it follows the
// creation order, which is not necessarily the visual order. Sort the
// focusable widgets by grid position and chain them, so Tab moves left to
// right and top to bottom through the dialog.
void QuteWidget::setTabOrderFromGrid()
{
	if (dialog == nullptr || layout == nullptr)
		return;

	struct Cell
	{
		int row;
		int column;
		QWidget *widget;
	};
	QList<Cell> cells;
	cells.reserve(layout->count());
	for (int i = 0; i < layout->count(); ++i) {
		QLayoutItem *item = layout->itemAt(i);
		QWidget *widget = item != nullptr ? item->widget() : nullptr;
		if (widget == nullptr || widget->isHidden()
			|| widget->focusPolicy() == Qt::NoFocus) {
			continue;
		}
		int row = 0;
		int column = 0;
		int rowSpan = 0;
		int columnSpan = 0;
		layout->getItemPosition(i, &row, &column, &rowSpan, &columnSpan);
		cells.append(Cell{row, column, widget});
	}

	std::sort(cells.begin(), cells.end(), [](const Cell &a, const Cell &b) {
		if (a.row != b.row)
			return a.row < b.row;
		return a.column < b.column;
	});

	QWidget *previous = nullptr;
	for (const Cell &cell : cells) {
		if (previous != nullptr)
			QWidget::setTabOrder(previous, cell.widget);
		previous = cell.widget;
	}
}

// Keep the generated property dialogs tidy: integer spin boxes get a width
// based on the number of digits needed by their maximum, and all combo boxes
// share a usable minimum width.
static void tidyPropertyDialog(QDialog *dialog)
{
	for (QLabel *label : dialog->findChildren<QLabel *>()) {
		QString text = label->text().trimmed();
		if (text.endsWith(u'=')) {
			label->setText(text.chopped(1).trimmed());
		}
	}
	for (QSpinBox *spinBox : dialog->findChildren<QSpinBox *>()) {
		// Respect widths that a widget dialog has set deliberately (e.g. the
		// slider's flat-style controls all use the same width).
		if (spinBox->minimumWidth() == spinBox->maximumWidth())
			continue;
		int digits = 1;
		for (int value = qAbs(spinBox->maximum()); value >= 10; value /= 10)
			++digits;
		if (digits <= 3)
			spinBox->setFixedWidth(60);
		else if (digits == 4)
			spinBox->setFixedWidth(80);
		else if (digits <= 6)
			spinBox->setFixedWidth(100);
	}
	for (QComboBox *comboBox : dialog->findChildren<QComboBox *>()) {
		// A widget dialog may cap a combo deliberately (e.g. the compact
		// Checkbox Style menu). Never raise the minimum over that cap: a
		// minimum larger than the maximum wins and makes the combo wider
		// than the dialog asked for.
		const int minimumWidth = qMax(90, comboBox->minimumWidth());
		comboBox->setMinimumWidth(qMin(minimumWidth, comboBox->maximumWidth()));
	}
}

void QuteWidget::openProperties()
{
	createPropertiesDialog();
	tidyPropertyDialog(dialog);

	// Qt shows plain tooltips as a single line until they exceed the screen
	// width. Wrap the long property help texts before the dialog is shown.
	ToolTipHelper::wrapToolTips(dialog);

	// Put the focus chain in visual order. The default chain follows the
	// creation order, which does not always match the grid.
	setTabOrderFromGrid();

	connect(acceptButton, SIGNAL(released()), dialog, SLOT(accept()));
	connect(dialog, SIGNAL(accepted()), this, SLOT(apply()));
	connect(applyButton, SIGNAL(released()), this, SLOT(apply()));
	connect(cancelButton, SIGNAL(released()), dialog, SLOT(close()));
	if (acceptsMidi()) {
		connect(midiLearnButton, SIGNAL(released()),this, SLOT(openMidiDialog()));
	}
	dialog->exec();
	if (dialog->result() != QDialog::Accepted) {
		qDebug() << "QuteWidget::openProperties() dialog not accepted";
	}
	// The dialog was parented to the widget and previously left alive after
	// closing. Those hidden dialogs accumulated and were destroyed much later
	// together with the widget, which can disturb Qt's posted-event teardown.
	delete dialog;
	dialog = nullptr;
	if (QWidget *parent = parentWidget())
		parent->setFocus(Qt::OtherFocusReason); // For some reason focus is grabbed away from the layout, but this doesn't solve the problem...
}


void QuteWidget::deleteWidget()
{
	//   qDebug("QuteWidget::deleteWidget()");
	emit(deleteThisWidget(this));
}

void QuteWidget::openMidiDialog()
{
	//createPropertiesDialog(); <- tryout for midi learn from context menu
	emit showMidiLearn(this);
}

void QuteWidget::createPropertiesDialog()
{
//    qDebug() << "QuteWidget::createPropertiesDialog()---Dynamic Properties:\n"
//             << dynamicPropertyNames ();
	// Rows 2 and 4-14 are reserved for the property rows that widget
	// subclasses add to this layout. The common rows start below that area.
	const int firstFooterRow = m_footerRow;
	int row = 0;
	keyboardShortcutLineEdit = nullptr;
	dialog = new QDialog(this);
    dialog->resize(480, 360);
	//  dialog->setModal(true);
	layout = new QGridLayout(dialog);
	layout->setColumnStretch(0, 0);
	layout->setColumnStretch(1, 0);
	layout->setColumnStretch(2, 0);
	layout->setColumnStretch(5, 1);
	layout->setVerticalSpacing(10);
	
    QLabel *label;

    const bool squareSize = hasSquareSize();
    const auto setTip = [](QWidget *labelWidget, QWidget *control,
                           const QString &text) {
        if (labelWidget != nullptr)
            labelWidget->setToolTip(text);
        if (control != nullptr)
            control->setToolTip(text);
    };
    geometryGroup = new QGroupBox(tr("Geometry"), dialog);
    auto *geometryLayout = new QGridLayout(geometryGroup);
    geometryLayout->setHorizontalSpacing(6);

    label = new QLabel(tr("X"), geometryGroup);
    geometryLayout->addWidget(label, 0, 0, Qt::AlignRight|Qt::AlignVCenter);

    xSpinBox = new QDoubleSpinBox(geometryGroup);
    xSpinBox->unsetLocale();
	xSpinBox->setDecimals(2);
	xSpinBox->setRange(0.0, 9999.0);
		geometryLayout->addWidget(xSpinBox, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);
    setTip(label, xSpinBox, tr("Horizontal position of the widget in points."));

    geometryLayout->setColumnMinimumWidth(2, 12);

    label = new QLabel(tr("Y"), geometryGroup);
    geometryLayout->addWidget(label, 0, 3, Qt::AlignRight|Qt::AlignVCenter);

    ySpinBox = new QDoubleSpinBox(geometryGroup);
    ySpinBox->unsetLocale();
	ySpinBox->setDecimals(2);
	ySpinBox->setRange(0.0, 9999.0);
		geometryLayout->addWidget(ySpinBox, 0, 4, Qt::AlignLeft|Qt::AlignVCenter);
    setTip(label, ySpinBox, tr("Vertical position of the widget in points."));

    label = new QLabel(squareSize ? tr("Size") : tr("Width"), geometryGroup);
    geometryLayout->addWidget(label, 1, 0, Qt::AlignRight|Qt::AlignVCenter);

    wSpinBox = new QDoubleSpinBox(geometryGroup);
    wSpinBox->unsetLocale();
	wSpinBox->setDecimals(2);
	wSpinBox->setRange(0.0, 9999.0);
		geometryLayout->addWidget(wSpinBox, 1, 1, Qt::AlignLeft|Qt::AlignVCenter);
	setTip(label, wSpinBox, squareSize
	       ? tr("Width and height of the widget in points (it is always square)")
	       : tr("Width of the widget in points."));

	if (!squareSize) {
		label = new QLabel(tr("Height"), geometryGroup);
		geometryLayout->addWidget(label, 1, 3, Qt::AlignRight|Qt::AlignVCenter);

		hSpinBox = new QDoubleSpinBox(geometryGroup);
		hSpinBox->unsetLocale();
		hSpinBox->setDecimals(2);
		hSpinBox->setRange(0.0, 9999.0);
				geometryLayout->addWidget(hSpinBox, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);
		setTip(label, hSpinBox, tr("Height of the widget in points."));
	} else {
		hSpinBox = nullptr;
	}
    geometryLayout->setColumnStretch(5, 1);
    layout->addWidget(geometryGroup, 0, 0, 1, -1);

    // Subclasses add their own property rows here, up to row 14.
    row = firstFooterRow;

    // Group the primary channel and the widget's identity together.
    widgetGroup = new QGroupBox(tr("Widget"), dialog);
    auto *identityLayout = new QGridLayout(widgetGroup);
    identityLayout->setHorizontalSpacing(6);

    channelLabel = new QLabel(tr("Channel"), widgetGroup);
    identityLayout->addWidget(channelLabel, 0, 0, Qt::AlignRight|Qt::AlignVCenter);

    nameLineEdit = new QLineEdit(widgetGroup);
	nameLineEdit->setFocus(Qt::OtherFocusReason);
	nameLineEdit->selectAll();
	nameLineEdit->setMaximumWidth(180);
    identityLayout->addWidget(nameLineEdit, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);
    setTip(channelLabel, nameLineEdit,
           tr("Channel used to address this widget from Csound."));
    setChannelCompleter();

    identityLayout->setColumnMinimumWidth(2, 12);

    label = new QLabel(tr("Name"), widgetGroup);
    identityLayout->addWidget(label, 0, 3, Qt::AlignRight|Qt::AlignVCenter);
    widgetNameLabel = label;

    widgetNameLineEdit = new QLineEdit(widgetGroup);
    widgetNameLineEdit->setToolTip(tr("Optional unique name to address this widget (must be unique within the file)"));
    widgetNameLineEdit->setMaximumWidth(120);
    identityLayout->addWidget(widgetNameLineEdit, 0, 4, Qt::AlignLeft|Qt::AlignVCenter);
    widgetNameLabel->setToolTip(widgetNameLineEdit->toolTip());

    label = new QLabel(tr("Description"), widgetGroup);
    identityLayout->addWidget(label, 1, 0, Qt::AlignRight|Qt::AlignVCenter);
    descriptionLabel = label;

    descriptionLineEdit = new QTextEdit(widgetGroup);
    descriptionLineEdit->setFixedHeight(descriptionLineEdit->fontMetrics().lineSpacing() * 2
                                        + 2 * descriptionLineEdit->frameWidth() + 8);
    identityLayout->addWidget(descriptionLineEdit, 1, 1, 1, 4, Qt::AlignVCenter);
    setTip(descriptionLabel, descriptionLineEdit,
           tr("Optional description shown as a tooltip for this widget."));

    const QuteWidgetType type = getWidgetTypeID();
    if (type == BUTTON || type == CHECKBOX) {
        label = new QLabel(tr("Shortcut"), widgetGroup);
        identityLayout->addWidget(label, 2, 0, Qt::AlignRight|Qt::AlignVCenter);

        keyboardShortcutLineEdit = new ShortcutLineEdit(widgetGroup);
        keyboardShortcutLineEdit->setMinimumWidth(120);
        keyboardShortcutLineEdit->setText(
                    normalizeWidgetShortcut(property("CSQT_keyboardShortcut").toString()));
        identityLayout->addWidget(keyboardShortcutLineEdit, 2, 1, 1, 4,
                                  Qt::AlignLeft|Qt::AlignVCenter);
        setTip(label, keyboardShortcutLineEdit,
               tr("Press a letter, number, function key or Shift+letter to "
                  "press the button / toggle the checkbox during performance. "
                  "Escape or Backspace clears it."));
    }

    identityLayout->setColumnStretch(5, 1);

    layout->addWidget(widgetGroup, row, 0, 1, -1);
    ++row;


    if (acceptsMidi()) { // only when MIDI-enabled widgets
        // Keep the MIDI controls together, like in the ScrollNumber dialog.
        midiGroup = new QGroupBox(tr("MIDI"), dialog);
        auto *midiLayout = new QGridLayout(midiGroup);
        midiLayout->setHorizontalSpacing(6);

        label = new QLabel(tr("CC"), midiGroup);
        midiLayout->addWidget(label, 0, 0, Qt::AlignRight|Qt::AlignVCenter);

        midiccSpinBox = new QSpinBox(midiGroup);
        midiccSpinBox->unsetLocale();
		midiccSpinBox->setRange(0,119);
        midiLayout->addWidget(midiccSpinBox, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);

        midiLayout->setColumnMinimumWidth(2, 12);

        label = new QLabel(tr("Channel"), midiGroup);
        midiLayout->addWidget(label, 0, 3, Qt::AlignRight|Qt::AlignVCenter);

        midichanSpinBox = new QSpinBox(midiGroup);
        midichanSpinBox->unsetLocale();
		midichanSpinBox->setRange(0,127);
        midiLayout->addWidget(midichanSpinBox, 0, 4, Qt::AlignLeft|Qt::AlignVCenter);

        midiLearnButton = new QPushButton(tr("MIDI learn"), midiGroup);
		midiLayout->addWidget(midiLearnButton, 0, 5, Qt::AlignLeft|Qt::AlignVCenter);
		midiLayout->setColumnStretch(6, 1);

        layout->addWidget(midiGroup, row, 0, 1, -1);
	}
    ++row;
	
    QPushButton *showPropertiesButton = new QPushButton(tr("Show Properties"), dialog);
    showPropertiesButton->setToolTip(tr("List the properties that can be addressed via \"channel/property\""));
    connect(showPropertiesButton, SIGNAL(released()), this, SLOT(showAvailableProperties()));

    QWidget *buttonBar = new QWidget(dialog);
    auto *buttonLayout = new QHBoxLayout(buttonBar);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(12);
    buttonLayout->addStretch();
    buttonLayout->addWidget(showPropertiesButton);

    applyButton = new QPushButton(tr("Apply"));
    buttonLayout->addWidget(applyButton);

    cancelButton = new QPushButton(tr("Cancel"));
    buttonLayout->addWidget(cancelButton);

    acceptButton = new QPushButton(tr("Ok"));
    acceptButton->setDefault(true);
    buttonLayout->addWidget(acceptButton);

    buttonLayout->addStretch();
    layout->addWidget(buttonBar, row, 0, 1, -1);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	xSpinBox->setValue(property("CSQT_x").toDouble());
	ySpinBox->setValue(property("CSQT_y").toDouble());
	// Existing rectangular checkboxes (e.g. from older files) are normalised
	// to the smaller side, which is the size of the square indicator they draw.
	wSpinBox->setValue(squareSize
	                   ? qMin(property("CSQT_width").toDouble(),
	                          property("CSQT_height").toDouble())
	                   : property("CSQT_width").toDouble());
	if (hSpinBox)
		hSpinBox->setValue(property("CSQT_height").toDouble());
	nameLineEdit->setText(getChannelName());
    widgetNameLineEdit->setText(getWidgetName());
    descriptionLineEdit->setPlainText(getDescription());
	if (acceptsMidi()) {
        midiccSpinBox->setValue(this->m_midicc);
        midichanSpinBox->setValue(this->m_midichan);
    }
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteWidget::setChannelCompleter(const QStringList &extraNames)
{
	if (nameLineEdit == nullptr)
		return;
	QStringList names;
	if (WidgetLayout *layout = qobject_cast<WidgetLayout *>(parentWidget()))
		names = layout->editorChannelNames();
	for (const QString &name : extraNames) {
		if (!name.isEmpty() && !names.contains(name))
			names.append(name);
	}
	if (names.isEmpty())
		return;
	auto *completer = new QCompleter(names, nameLineEdit);
	completer->setCaseSensitivity(Qt::CaseInsensitive);
	completer->setFilterMode(Qt::MatchContains);
	nameLineEdit->setCompleter(completer);
}

void QuteWidget::applyProperties()
{
//	qDebug();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QString widgetName = widgetNameLineEdit->text().trimmed();
	WidgetLayout *widgetLayout = static_cast<WidgetLayout *>(parentWidget());
	if (widgetLayout) {
		if (!widgetLayout->renameWidget(this, widgetName)) { // Also updates the name->widget map
			QMessageBox::warning(dialog, tr("Duplicate widget name"),
								 tr("Another widget already uses the name \"%1\".\n"
									"Widget names must be unique within a file. "
									"The previous name has been kept.").arg(widgetName));
			widgetNameLineEdit->setText(m_widgetName);
		}
	}
	else {
		setProperty("CSQT_widgetName", widgetName);
	}
	setProperty("CSQT_objectName", nameLineEdit->text());
	if (keyboardShortcutLineEdit != nullptr) {
		setProperty("CSQT_keyboardShortcut",
		            normalizeWidgetShortcut(keyboardShortcutLineEdit->text()));
	}
	setProperty("CSQT_x", xSpinBox->value());
	setProperty("CSQT_y", ySpinBox->value());
	const qreal widgetWidth = wSpinBox->value();
	setProperty("CSQT_width", widgetWidth);
	setProperty("CSQT_height", hSpinBox ? hSpinBox->value() : widgetWidth);
	if (acceptsMidi()) {
		setProperty("CSQT_midicc", midiccSpinBox->value());
		setProperty("CSQT_midichan", midichanSpinBox->value());
	}
    setProperty("CSQT_description", descriptionLineEdit->toPlainText());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	applyInternalProperties();
	//  setChannelName(nameLineEdit->text());
	//  setWidgetGeometry(xSpinBox->value(), ySpinBox->value(), wSpinBox->value(), hSpinBox->value());

	//  this->setMouseTracking(true); // Necessary to pass mouse tracking to widget panel for _MouseX channels
	emit(widgetChanged(this));
	emit propertiesAccepted();
	parentWidget()->setFocus(Qt::PopupFocusReason); // For some reason focus is grabbed away from the layout
	m_valueChanged = true;
}

QList<QAction *> QuteWidget::getParentActionList()
{
	QList<QAction *> actionList;
	// A bit of a kludge... Must get the Widget Panel, which is the parent to the widget which
	// holds the actual QuteWidgets
	WidgetLayout *layout = static_cast<WidgetLayout *>(this->parentWidget());
	if (layout == nullptr) {
		return actionList;
	}
	if (!layout->isEditMode() || layout->getSelectedWidgets().isEmpty()) {
		// Alignment, stacking, distribution and clipboard actions only make
		// sense for an active edit-mode selection. Hide them outside edit
		// mode rather than leaving a menu full of no-ops.
		return actionList;
	}
    actionList.append(layout->alignLeftAct);
	actionList.append(layout->alignRightAct);
	actionList.append(layout->alignTopAct);
	actionList.append(layout->alignBottomAct);
    actionList.append(nullptr);
    actionList.append(layout->alignCenterHorizontalAct);
	actionList.append(layout->alignCenterVerticalAct);
    actionList.append(nullptr);
    actionList.append(layout->sendToBackAct);
    actionList.append(layout->sendBackwardAct);
    actionList.append(layout->bringForwardAct);
    actionList.append(layout->sendToFrontAct);
    actionList.append(nullptr);
    actionList.append(layout->distributeHorizontalAct);
    actionList.append(layout->distributeVerticalAct);
    actionList.append(nullptr);

    // Locking only exists for widgets that carry the CSQT_locked property.
    // Show the action when the clicked widget or any selected widget supports it.
    bool anyLockable = this->property("CSQT_locked").isValid();
    for (QuteWidget *w : layout->getSelectedWidgets()) {
        if (w->property("CSQT_locked").isValid()) {
            anyLockable = true;
            break;
        }
    }
    if (layout->toggleLockedAct != nullptr && anyLockable) {
        actionList.append(layout->toggleLockedAct);
        actionList.append(nullptr);
    }

    actionList.append(layout->duplicateAct);

    // FIXME put edit action in menu
	//  actionList.append(layout->editAct);
	return actionList;
}

void QuteWidget::apply()
{
	applyProperties();
}
