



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

#include "qutebutton.h"
#include "bundledfonts.h"
#include "selectcolorbutton.h"

#include <QApplication>
#include <QPainter>
#include <QSignalBlocker>
#include <QSpacerItem>
#include <QTimer>
#include <QVariantAnimation>
#include <cmath>
using namespace Qt::StringLiterals;

namespace {
// Soft shadow sizes in points (pixels at scale 1). The live button widget is
// expanded by the shadow margins around the stored button body when shadow is
// enabled, and both margins and painted layers follow panel magnification.
//   Small: spread 1, offset 1
//   Medium: spread 2, offset 2
//   Large: spread 3, offset 2
//   XL: spread 3, offset 3
QString normalizedButtonShadow(const QString &value)
{
    const QString mode = value.trimmed().toLower();
    if (mode == "small"_L1 || mode == "medium"_L1 || mode == "large"_L1
            || mode == "none"_L1 || mode == "xl"_L1) {
        return mode;
    }
    // Backward compatibility with the old boolean shadow property.
    if (mode == "true"_L1 || mode == "1"_L1 || mode == "on"_L1)
        return u"medium"_s;
    return u"none"_s;
}

void buttonShadowMetrics(const QString &mode, int &spread, int &offsetY)
{
    spread = 0;
    offsetY = 0;
    if (mode == "small"_L1) {
        spread = 1;
        offsetY = 1;
    } else if (mode == "medium"_L1) {
        spread = 2;
        offsetY = 2;
    } else if (mode == "large"_L1) {
        spread = 3;
        offsetY = 2;
    } else if (mode == "xl"_L1) {
        spread = 3;
        offsetY = 3;
    }
}

int buttonShadowSpread(int layer, qreal scale)
{
    return qMax(1, qRound(layer * scale));
}

QMargins buttonShadowMargins(qreal scale, int spread, int offsetY)
{
    if (spread <= 0 && offsetY <= 0)
        return QMargins();
    const int scaledSpread = buttonShadowSpread(spread, scale);
    const int scaledOffset = qRound(offsetY * scale);
    return QMargins(scaledSpread, qMax(0, scaledSpread - scaledOffset),
                    scaledSpread, scaledSpread + scaledOffset);
}

// Channels that open a native file dialog and carry the chosen path as a
// string value back to Csound.
bool isFileBrowseChannel(const QString &name)
{
    return name.startsWith(u"_Browse"_s) || name.startsWith(u"_MBrowse"_s)
            || name.startsWith(u"_SaveBrowse"_s);
}
} // namespace

// ---------------------------------------------------------------------------
//  QutePushButton
// ---------------------------------------------------------------------------

QutePushButton::QutePushButton(QWidget *parent) : QPushButton(parent)
{
	connect(this, &QAbstractButton::pressed, this,
	        [this]() { animatePress(true); });
	connect(this, &QAbstractButton::released, this,
	        [this]() { animatePress(isChecked()); });
	connect(this, &QAbstractButton::toggled, this, [this](bool checked) {
		if (!isDown())
			animatePress(checked);
	});
}

void QutePushButton::setFlatStyle(bool enable)
{
	m_flat = enable;
	if (!enable)
		resetPressAnimation();
	update();
}

void QutePushButton::setShadow(const QString &mode)
{
	buttonShadowMetrics(normalizedButtonShadow(mode),
	                    m_shadowSpread, m_shadowOffsetY);
	if (m_shadowSpread <= 0)
		resetPressAnimation();
	update();
}

void QutePushButton::resetPressAnimation()
{
	if (m_pressAnimation != nullptr)
		m_pressAnimation->stop();
	if (m_pressProgress != 0.0) {
		m_pressProgress = 0.0;
		update();
	}
}

void QutePushButton::syncPressState(bool pressed)
{
	if (m_pressAnimation != nullptr)
		m_pressAnimation->stop();
	const qreal target = (m_flat && m_shadowSpread > 0 && pressed) ? 1.0 : 0.0;
	if (!qFuzzyCompare(1.0 + m_pressProgress, 1.0 + target)) {
		m_pressProgress = target;
		update();
	}
}

void QutePushButton::animatePress(bool pressed)
{
	if (!m_flat || m_shadowSpread <= 0) {
		resetPressAnimation();
		return;
	}
	const qreal target = pressed ? 1.0 : 0.0;
	if (m_pressAnimation == nullptr) {
		m_pressAnimation = new QVariantAnimation(this);
		m_pressAnimation->setEasingCurve(QEasingCurve::OutCubic);
		connect(m_pressAnimation, &QVariantAnimation::valueChanged, this,
		        [this](const QVariant &value) {
			m_pressProgress = value.toReal();
			update();
		});
	}
	if (m_pressAnimation->state() == QAbstractAnimation::Running
	        && qFuzzyCompare(1.0 + m_pressAnimation->endValue().toReal(),
	                         1.0 + target)) {
		return;
	}
	if (qFuzzyCompare(1.0 + m_pressProgress, 1.0 + target)) {
		if (m_pressAnimation->state() == QAbstractAnimation::Running)
			m_pressAnimation->stop();
		return;
	}
	m_pressAnimation->stop();
	m_pressAnimation->setStartValue(m_pressProgress);
	m_pressAnimation->setEndValue(target);
	m_pressAnimation->setDuration(pressed ? 70 : 130);
	m_pressAnimation->start();
}

void QutePushButton::paintEvent(QPaintEvent *event)
{
	if (!m_flat) {
		// The native style centres text itself. Take over the caption whenever
		// an offset or a non-centred alignment was requested.
		if (m_baseline == 0 && m_align == Qt::AlignHCenter) {
			QPushButton::paintEvent(event);
			return;
		}
		// Draw the native button without its caption, then paint the caption
		// ourselves at the requested vertical offset.
		QPainter painter(this);
		QStyleOptionButton option;
		initStyleOption(&option);
		option.text.clear();
		style()->drawControl(QStyle::CE_PushButton, &option, &painter, this);
		QColor textColor = option.palette.color(QPalette::ButtonText);
		if (!isEnabled())
			textColor = QuteWidget::disabledColor(textColor);
		painter.setPen(textColor);
		const bool pushed = isChecked() || isDown();
		const QString caption = (pushed && !m_pressedText.isEmpty())
		        ? m_pressedText : text();
		QRect textRect = rect();
		textRect.translate(0, -m_baseline);
		painter.drawText(textRect, m_align | Qt::AlignVCenter | Qt::TextWordWrap,
		                 caption);
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	const bool pushed = isChecked() || isDown();
	QColor bg = (pushed && m_pressed.isValid()) ? m_pressed : m_background;
	if (!bg.isValid()) {
		bg = palette().color(QPalette::Button);
	}
	QColor textColor = (pushed && m_pressedtextcolor.isValid()) ? m_pressedtextcolor : m_textcolor;
	if (!textColor.isValid()) {
		textColor = palette().color(QPalette::ButtonText);
	}
	QColor borderColor = m_bordercolor;
	if (!isEnabled()) {
		// Self-drawn flat buttons grey themselves out instead of relying on the
		// native disabled look.
		bg = QuteWidget::disabledColor(bg);
		textColor = QuteWidget::disabledColor(textColor);
		borderColor = QuteWidget::disabledColor(borderColor);
	}

	const double half = m_borderwidth / 2.0;
	const qreal scale = WidgetUi::unitScale(this);
	const bool hasShadow = m_shadowSpread > 0;
	const qreal press = (m_flat && hasShadow)
	        ? qBound(0.0, m_pressProgress, 1.0) : 0.0;
	const QMargins margins = hasShadow
	        ? buttonShadowMargins(scale, m_shadowSpread, m_shadowOffsetY)
	        : QMargins();
	QRectF body = QRectF(rect()).adjusted(
	            margins.left(), margins.top(),
	            -margins.right(), -margins.bottom());
	// Pressing moves the button body down into its shadow.
	body.translate(0.0, qRound(m_shadowOffsetY * scale) * press);
	QRectF r = body.adjusted(half, half, -half, -half);

	if (hasShadow) {
		painter.setPen(Qt::NoPen);
		const int alpha = isEnabled() ? 16 : 8;
		const int offsetY = qRound(m_shadowOffsetY * scale * (1.0 - press));
		// A few translucent offset layers make a soft, theme-independent edge
		// without needing a graphics effect on every button.
		for (int layer = m_shadowSpread; layer >= 1; --layer) {
			const qreal spread = buttonShadowSpread(layer, scale);
			const QColor shadow(0, 0, 0, alpha);
			painter.setBrush(shadow);
			painter.drawRoundedRect(
			            r.adjusted(-spread, -spread + offsetY,
			                       spread, spread + offsetY),
			            m_borderradius + spread, m_borderradius + spread);
		}
	}

	painter.setBrush(bg);
	if (m_borderwidth > 0 && borderColor.isValid()) {
		QPen pen(borderColor, m_borderwidth);
		if (m_borderwidth == 1) {
			// Cosmetic pen so a 1px border is not thinned by scaling.
			pen.setWidth(0);
			pen.setCosmetic(true);
		}
		painter.setPen(pen);
	} else {
		painter.setPen(Qt::NoPen);
	}
	painter.drawRoundedRect(r, m_borderradius, m_borderradius);

	painter.setPen(textColor);
	const QString caption = (pushed && !m_pressedText.isEmpty())
	        ? m_pressedText : text();
	QRect textRect = body.toRect();
	textRect.translate(0, -m_baseline);
	painter.drawText(textRect, m_align | Qt::AlignVCenter | Qt::TextWordWrap,
	                 caption);
}

// Older files may still contain pictorial button types. Images are no longer
// supported, so keep them working by treating them as their text equivalents.
static QString normalizedButtonType(const QString &type)
{
	if (type == "pictevent")
		return "event";
	if (type == "pictvalue" || type == "pict")
		return "value";
	return type;
}

static Qt::Alignment buttonAlignment(const QuteWidget *widget)
{
	const QString value = widget->property("CSQT_halign").toString().trimmed().toLower();
	if (value == "left")
		return Qt::AlignLeft;
	if (value == "right")
		return Qt::AlignRight;
	return Qt::AlignHCenter;
}

// ---------------------------------------------------------------------------
//  QuteButton
// ---------------------------------------------------------------------------

QuteButton::QuteButton(QWidget *parent) : QuteWidget(parent)
{
    m_widget = new QutePushButton(this);
    m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    m_currentValue = 0;
    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
	setMouseTracking(true);
	// Buttons take keyboard focus during performance so the focus indicator
	// can show which button is active.
	m_widget->setFocusPolicy(Qt::StrongFocus);
	//  m_imageFilename = "/";
    connect(static_cast<QPushButton *>(m_widget), SIGNAL(pressed()),
            this, SLOT(buttonPressed()));
    connect(static_cast<QPushButton *>(m_widget), SIGNAL(released()),
            this, SLOT(buttonReleased()));

	setProperty("CSQT_type", "event");
	setProperty("CSQT_pressedValue", 1.0);
	setProperty("CSQT_stringvalue", "");
	// "<widgetname>/<property>" for the Property button type. Boolean
	// properties only (visible, enabled, latch, ...).
	setProperty("CSQT_property", QString());
	setProperty("CSQT_halign", "center");
	setProperty("CSQT_text", "");
	setProperty("CSQT_pressedText", QString()); // empty = normal text
	setProperty("CSQT_eventLine", "");
	setProperty("CSQT_latch", false);
	setProperty("CSQT_momentaryMidiButton", false); // used for latched button if bound to MIDI controller
	setProperty("CSQT_latched", false);
    m_latched = false;
    // Buttons historically used Qt typographic points for their font.
    setProperty("CSQT_fontsize", WidgetUi::legacyPointFontSize(10.0));

	// Flat style. Disabled by default, so existing buttons keep the native
	// look. When enabled the button paints itself (see QutePushButton).
	// The default colours follow the widget panel background (light/dark): a
	// light panel gets a light grey button with dark text, a dark panel gets the
	// inverted colours. So a flat button looks right without manual tweaking.
	setProperty("CSQT_flatStyle", false);
	setProperty("CSQT_shadow", u"none"_s);
	const bool darkPanel = isDarkTheme();
	auto shade = [darkPanel](int r, int g, int b) {
		return darkPanel ? QColor(255 - r, 255 - g, 255 - b) : QColor(r, g, b);
	};
	setProperty("CSQT_color", shade(0xf3, 0xf3, 0xf3));            // background
	setProperty("CSQT_pressedColor", shade(0xc3, 0xc3, 0xc3).name()); // pressed background
	setProperty("CSQT_borderColor", shade(0xad, 0xad, 0xad).name());
	setProperty("CSQT_textColor", shade(0x20, 0x20, 0x20).name());
	setProperty("CSQT_pressedTextColor", QString()); // empty = same as text
	setProperty("CSQT_borderWidth", 1);
	setProperty("CSQT_borderRadius", 3);
	setProperty("CSQT_baseline", 0);
	setProperty("CSQT_keyboardShortcut", QString());
	setProperty("CSQT_pressTime", 50);

	QPixmap p = QPixmap(8, 8);
	p.fill(QColor(Qt::green));
	onIcon.addPixmap(p, QIcon::Normal, QIcon::On);
	p.fill(QColor(Qt::black));
	onIcon.addPixmap(p, QIcon::Normal, QIcon::Off);

	m_isPlaying = false; // used for non-latched eventButton to turn the instrument off on second press
}

QuteButton::~QuteButton()
{
}

QuteWidgetType QuteButton::getWidgetTypeID() { return QuteWidgetType::BUTTON; }


void QuteButton::setValue(double value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	if (value < 0) {
		m_currentValue = -value;
		m_value = -value;
	} else {
		m_currentValue = value != 0 ? m_value : 0.0;
	}
	updateLatchedProperty();
	m_valueChanged = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteButton::updateLatchedProperty()
{
	m_latched = m_currentValue != 0.0;
	setProperty("CSQT_latched", m_latched);
}

void QuteButton::setValue(QString text)
{
//	qDebug() << "QuteButton::setValue" << text;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	if (isFileBrowseChannel(m_channel)) {
		m_stringValue = text;
		m_valueChanged = true;
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

double QuteButton::getValue()
{
	// Returns the value for any button type.
	double value = 0.0;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	if (m_currentValue != 0) {
		value = m_value;
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return value;
}

QString QuteButton::getStringValue()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QString stringValue;
	QString name = m_channel;
	if (isFileBrowseChannel(name)) {
		stringValue = m_stringValue;
#ifdef  USE_WIDGET_MUTEX
		widgetLock.unlock();
#endif
	}
	else {
#ifdef  USE_WIDGET_MUTEX
		widgetLock.unlock();
#endif
		stringValue =  QString::number(getValue());
	}
	return stringValue;
}

QString QuteButton::getQml()
{
	QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	qml = "\tButton { \n";
    //qml += QString("\t\tid: %1Button\n").arg(m_channel);
	qml += QString("\t\tx: %1 * scaleItem.scale\n").arg(x());
	qml += QString("\t\ty: %1 * scaleItem.scale\n").arg(y());
	qml += QString("\t\twidth: %1 * scaleItem.scale\n").arg(width());
	qml += QString("\t\theight: %1 * scaleItem.scale\n").arg(height());
	qml += QString("\t\ttext: \"%1\"\n").arg( property("CSQT_text").toString());
	bool checkable = property("CSQT_latch").toBool();
	if (checkable) {
		qml += "\t\tcheckable: true\n";
	}

	qml += QString("\t\tproperty double pressedValue: %1\n").arg(property("CSQT_pressedValue").toDouble()); // to be used for pressing the button.

	QString type = property("CSQT_type").toString();
	qml += QString("\t\tproperty bool isEnventButton: %1\n").arg( (type=="value" ? "false" : "true" )  );
	if (type == "value") {
		qml += QString(R"(
		onPressedChanged: {
            if (pressed) {
				csound.setControlChannel("%1", pressedValue );
			} else {
				csound.setControlChannel("%1", 0 );
			}
		}
				 )").arg(m_channel);
	}


	if (type == "event" || type == "value") {
		QString eventLine = property("CSQT_eventLine").toString();
        QString turnOffLine = QString();
		if (property("CSQT_latch").toBool() && eventLine.size() > 0) {
            QStringList lineElements = eventLine.split(QRegularExpression(uR"(\s)"_s),Qt::SkipEmptyParts);
			if (lineElements.size() > 0 && lineElements[0] == "i") {
				lineElements.removeAt(0); // Remove first element if it is "i"
			}
			else if (lineElements.size() > 0 && lineElements[0][0] == 'i') {
				lineElements[0] = lineElements[0].mid(1); // Remove "i" character
			}

			// this code is necessary to let instruments with line like "i 1 0 -1" to be switched on and off by latched button
			if (lineElements.size() > 2 && lineElements[2].toDouble() < 0) { // If duration is negative, use button to turn note on and off
                if ( lineElements[0].startsWith("\"") || lineElements[0].startsWith("\'")  ) {
                    //qDebug()<<"Stopping named instrument: " << lineElements[0];
                    lineElements[0].insert(1,"-");
                } else {
                    lineElements[0].prepend("-");
                }
                lineElements.prepend("i");

                turnOffLine = lineElements.join(" ");

				qml +=  QString("onCheckedChanged: (checked) ? csound.readScore(\'%1\') : csound.readScore(\'%2\')")
                        .arg(eventLine, turnOffLine); // if unchecked, turnOffLine should consist line to turn off the instrument
			}
		} else { // if not latched, use onClicked event
			qml += QString("\t\tonClicked: csound.readScore(\'%1\') \n").arg(eventLine);
		}
	}


	qml += "\t}\n";
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	return qml;

}

QString QuteButton::getWidgetXmlText()
{
	// Buttons are not implemented in blue
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	s.writeTextElement("type", property("CSQT_type").toString());
	s.writeTextElement("pressedValue", QString::number(m_value,'f', 8));
	s.writeTextElement("stringvalue", m_stringValue);
	s.writeTextElement("text", property("CSQT_text").toString());
	const QString pressedText = property("CSQT_pressedText").toString();
	if (!pressedText.isEmpty())
		s.writeTextElement("pressedText", pressedText);
	s.writeTextElement("eventLine", property("CSQT_eventLine").toString());
	const QString propertyAddress = property("CSQT_property").toString();
	if (!propertyAddress.isEmpty())
		s.writeTextElement("property", propertyAddress);
	s.writeTextElement("latch", property("CSQT_latch").toString());
	s.writeTextElement("momentaryMidiButton", property("CSQT_momentaryMidiButton").toString());
	// s.writeTextElement("latched", property("CSQT_latched").toString());
	s.writeTextElement("latched", QVariant(m_currentValue != 0.0).toString());
    s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));
	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("flatStyle", property("CSQT_flatStyle").toBool() ? "true" : "false");
	s.writeTextElement("shadow", normalizedButtonShadow(property("CSQT_shadow").toString()));
	writeColorElement(s, "color", property("CSQT_color").value<QColor>());
	s.writeTextElement("pressedColor", property("CSQT_pressedColor").toString());
	s.writeTextElement("borderColor", property("CSQT_borderColor").toString());
	s.writeTextElement("textColor", property("CSQT_textColor").toString());
	s.writeTextElement("pressedTextColor", property("CSQT_pressedTextColor").toString());
	s.writeTextElement("borderWidth", WidgetUi::formatPoints(property("CSQT_borderWidth").toDouble()));
	s.writeTextElement("borderRadius", WidgetUi::formatPoints(property("CSQT_borderRadius").toDouble()));
	s.writeTextElement("baseline", WidgetUi::formatPoints(property("CSQT_baseline").toDouble()));
	s.writeTextElement("halign", property("CSQT_halign").toString());
	s.writeTextElement("keyboardShortcut",
	                   property("CSQT_keyboardShortcut").toString());
	s.writeTextElement("pressTime", QString::number(property("CSQT_pressTime").toInt()));
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QHash<QString, QString> QuteButton::propertyDescriptions() const
{
	return {
		{u"pressedText"_s, tr("Caption while the button is pressed or latched. "
		                     "Empty uses the normal text.")},
		{u"baseline"_s, tr("Vertical offset of the button text in points. "
		                 "Positive values move it up, negative values down.")},
		{u"halign"_s, tr("Horizontal alignment of the caption: left, center or right.")},
		{u"shadow"_s, tr("Drop shadow size for the flat button: "
		                 "none, small, medium or large.")},
		{u"property"_s, tr("For Property buttons: <widgetname>/<property> to set "
		                   "while the button is pressed. Boolean properties only.")},
		{u"keyboardShortcut"_s, tr("Letter, number, function key or Shift+letter "
		                          "that presses this button during performance.")}
	};
}

QString QuteButton::getWidgetType()
{
	return QString("BSBButton");
}

QMargins QuteButton::bodyMargins(const QSize &body) const
{
	const QString shadowMode = normalizedButtonShadow(
	            property("CSQT_shadow").toString());
	int spread = 0;
	int offsetY = 0;
	buttonShadowMetrics(shadowMode, spread, offsetY);
	if (body.isEmpty() || spread <= 0
	        || !property("CSQT_flatStyle").toBool()) {
		return QMargins();
	}
	return buttonShadowMargins(unitScale(), spread, offsetY);
}

void QuteButton::applyGeometryFromProperties()
{
	setWidgetGeometry(propertyPixels("CSQT_x"), propertyPixels("CSQT_y"),
	                  propertyPixels("CSQT_width"),
	                  propertyPixels("CSQT_height"));
}

void QuteButton::applyProperties()
{
    QString channel = property("CSQT_objectName").toString();
	QString eventLine = line->text();
    while (eventLine.size() > 0 && eventLine[0] == ' ') {
        // remove all spaces at the beginning. This is needed for event queue lines
        eventLine.remove(0,1);
	}
	setProperty("CSQT_eventLine", eventLine);
    setProperty("CSQT_text", text->toPlainText());
	setProperty("CSQT_pressedText", pressedTextEdit && !pressedTextEdit->text().isEmpty()
	            ? pressedTextEdit->text() : QString());
	setProperty("CSQT_type", typeComboBox->currentData().toString());
	setProperty("CSQT_pressedValue", valueBox->value());
	if (propertyEdit != nullptr)
		setProperty("CSQT_property", propertyEdit->text().trimmed());
	if (hAlignComboBox != nullptr)
		setProperty("CSQT_halign", hAlignComboBox->currentData().toString());
	setProperty("CSQT_latch", latchCheckBox->isChecked());
	setProperty("CSQT_momentaryMidiButton", useMomentaryMidiButtonCheckBox->isChecked());
	setProperty("CSQT_pressTime", pressTimeSpinBox ? pressTimeSpinBox->value() : m_pressTime);
    setProperty("CSQT_fontsize", fontSizeSpinBox->value());
    setProperty("CSQT_font", fontComboBox->currentText());

	// Flat style
	setProperty("CSQT_flatStyle", flatStyleCheckBox->isChecked());
	setProperty("CSQT_shadow", shadowComboBox->currentData().toString());
	QColor flatBg = backgroundColorButton->getColor();
	if (!flatBg.isValid()) {
		flatBg = m_widget->palette().color(QPalette::Button);
	}
	setProperty("CSQT_color", flatBg);
	QColor flatPressed = pressedColorButton->getColor();
	setProperty("CSQT_pressedColor",
				(flatPressed.isValid() && flatPressed != flatBg) ? flatPressed.name() : QString());
	QColor flatBorder = borderColorButton->getColor();
	setProperty("CSQT_borderColor", flatBorder.isValid() ? flatBorder.name() : QString());
	QColor flatText = textColorButton->getColor();
	if (!flatText.isValid()) {
		flatText = m_widget->palette().color(QPalette::ButtonText);
	}
	setProperty("CSQT_textColor", flatText.name());
	QColor flatPressedText = pressedTextColorButton->getColor();
	setProperty("CSQT_pressedTextColor",
				(flatPressedText.isValid() && flatPressedText != flatText) ? flatPressedText.name() : QString());
	setProperty("CSQT_borderWidth", borderWidthSpinBox->value());
	setProperty("CSQT_borderRadius", borderRadiusSpinBox->value());
	setProperty("CSQT_baseline", baselineSpinBox->value());
    QuteWidget::applyProperties();
}


void QuteButton::createPropertiesDialog()
{
	// The shared Widget/MIDI footer follows the three groups added below.
	m_footerRow = 7;
	QuteWidget::createPropertiesDialog();
	setChannelCompleter({
		u"_Browse"_s, u"_Browse1"_s, u"_Browse2"_s, u"_SaveBrowse"_s,
		u"_Locate"_s, u"_Play"_s, u"_Pause"_s, u"_Stop"_s, u"_Render"_s,
		u"_MBrowse"_s, u"_PresetManager"_s, u"_PresetIndex"_s
	});
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	dialog->setWindowTitle("Button");

	// ------------------------------------------------------------------
	// Behaviour: what the button does when pressed.
	// ------------------------------------------------------------------
	auto *behaviourGroup = new QGroupBox(tr("Behaviour"), dialog);
	auto *behaviour = new QGridLayout(behaviourGroup);
	behaviour->setHorizontalSpacing(6);
	behaviour->setColumnMinimumWidth(0, 64);
	behaviour->setColumnStretch(2, 1);

	QLabel *label = new QLabel(tr("Type"), behaviourGroup);
	behaviour->addWidget(label, 0, 0, Qt::AlignRight|Qt::AlignVCenter);
	typeComboBox = new QComboBox(behaviourGroup);
	typeComboBox->addItem(tr("Event"), "event");
	typeComboBox->addItem(tr("Value"), "value");
	typeComboBox->addItem(tr("Property"), "property");
	const int currentType = typeComboBox->findData(
	            normalizedButtonType(property("CSQT_type").toString()));
	typeComboBox->setCurrentIndex(currentType >= 0 ? currentType : 0);
	typeComboBox->setMaximumWidth(90);
	valueBox = new QDoubleSpinBox(behaviourGroup);
	valueBox->setRange(-9999999.0, 9999999.0);
	valueBox->setValue(m_value);
	valueBox->setMaximumWidth(90);
	valueBox->setDecimals(4);

	line = new QLineEdit(behaviourGroup);
	line->setMinimumWidth(200);
	line->setText(property("CSQT_eventLine").toString());
	line->setPlaceholderText(tr("i 1 0 10"));
	{
		// Score events are code, so use the same monospaced family as the editor.
		const QString editorFamily = WidgetUi::editorFontFamily();
		QFont eventFont(editorFamily);
		eventFont.setStyleHint(QFont::Monospace);
		eventFont.setFixedPitch(true);
		line->setFont(eventFont);
	}
	propertyEdit = new QLineEdit(behaviourGroup);
	propertyEdit->setMinimumWidth(200);
	propertyEdit->setText(property("CSQT_property").toString());
	propertyEdit->setPlaceholderText(tr("<name>/<boolproperty>"));
	propertyEdit->setToolTip(tr("Widget name and boolean property to set, e.g. "
	                            "'docs/visible'. True while the button is pressed "
	                            "(or while a latch is on), false otherwise. Works "
	                            "also when csound is not running."));


	// The type-dependent field sits directly right of the Type selector,
	// without a separate label. Only one of the three is visible at a time.
	auto *typeRow = new QHBoxLayout;
	typeRow->setContentsMargins(0, 0, 0, 0);
	typeRow->setSpacing(6);
	typeRow->addWidget(typeComboBox);
	typeRow->addWidget(valueBox);
	typeRow->addWidget(propertyEdit);
	typeRow->addWidget(line);

	typeRow->addStretch();
	behaviour->addLayout(typeRow, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);

	latchCheckBox = new QCheckBox(tr("Latch"), behaviourGroup);
	latchCheckBox->setChecked(property("CSQT_latch").toBool());
	pressTimeSpinBox = new QSpinBox(behaviourGroup);
	pressTimeSpinBox->unsetLocale();
	pressTimeSpinBox->setRange(1, 2000);
	pressTimeSpinBox->setSuffix(u" ms"_s);
	pressTimeSpinBox->setFixedWidth(80);
	pressTimeSpinBox->setToolTip(tr("How long an external click (keyboard shortcut "
	                                "or MIDI) keeps the button visibly pressed."));
	{
		bool ok = false;
		const int pressTime = property("CSQT_pressTime").toInt(&ok);
		pressTimeSpinBox->setValue(ok ? qBound(1, pressTime, 2000) : 50);
	}
	auto *pressTimeLabel = new QLabel(tr("Press Time"), behaviourGroup);
	auto *latchRow = new QHBoxLayout;
	latchRow->setContentsMargins(0, 0, 0, 0);
	latchRow->setSpacing(6);
	latchRow->addWidget(latchCheckBox);
	latchRow->addSpacing(16);
	latchRow->addWidget(pressTimeLabel);
	latchRow->addWidget(pressTimeSpinBox);
	latchRow->addStretch();
	behaviour->addLayout(latchRow, 1, 1, 1, 2, Qt::AlignLeft|Qt::AlignVCenter);
	const auto updatePressTimeEnabled = [this, pressTimeLabel]() {
		const bool enabled = !latchCheckBox->isChecked();
		pressTimeSpinBox->setEnabled(enabled);
		pressTimeLabel->setEnabled(enabled);
	};
	connect(latchCheckBox, &QCheckBox::toggled, this,
	        [updatePressTimeEnabled](bool) { updatePressTimeEnabled(); });
	updatePressTimeEnabled();

	auto updateTypeControls = [this]() {
		const QString type = typeComboBox->currentData().toString();
		propertyEdit->setVisible(type == "property");
		line->setVisible(type == "event");
		valueBox->setVisible(type == "value");
	};
	connect(typeComboBox, &QComboBox::currentIndexChanged, this, updateTypeControls);
	updateTypeControls();
	auto updatePresetIndexValueBox = [this]() {
		const bool presetIndex = nameLineEdit != nullptr
				&& nameLineEdit->text().trimmed() == u"_PresetIndex"_s
				&& typeComboBox->currentData().toString() == u"value"_s;
		valueBox->setDecimals(presetIndex ? 0 : 4);
		valueBox->setSingleStep(1.0);
		valueBox->setMinimum(presetIndex ? 0.0 : -9999999.0);
	};
	connect(nameLineEdit, &QLineEdit::textChanged, this,
	        [updatePresetIndexValueBox](const QString &) {
		updatePresetIndexValueBox();
	});
	connect(typeComboBox, &QComboBox::currentIndexChanged, this,
	        [updatePresetIndexValueBox](int) {
		updatePresetIndexValueBox();
	});
	updatePresetIndexValueBox();

	// ------------------------------------------------------------------
	// Text: caption and the self-painted button's text style.
	// ------------------------------------------------------------------
	auto *textGroup = new QGroupBox(tr("Text"), dialog);
	auto *textLayout = new QGridLayout(textGroup);
	textLayout->setHorizontalSpacing(6);
	textLayout->setColumnMinimumWidth(0, 64);
	textLayout->setColumnMinimumWidth(1, 220);
	textLayout->setColumnStretch(2, 1);

	label = new QLabel(tr("Text"), textGroup);
	textLayout->addWidget(label, 0, 0, Qt::AlignRight|Qt::AlignTop);
	text = new QTextEdit(textGroup);
	text->setMinimumWidth(200);
	text->setText(property("CSQT_text").toString());
	// Keep the text editor compact: two lines are enough for a button caption.
	text->setFixedHeight(text->fontMetrics().lineSpacing() * 2
	                     + 2 * text->frameWidth() + 8);
	textLayout->addWidget(text, 0, 1, Qt::AlignLeft|Qt::AlignVCenter);

	auto *pressedLabel = new QLabel(tr("Pressed Text"), textGroup);
	pressedLabel->setToolTip(tr("Caption while the button is pressed or latched. "
	                            "Leave empty to use the normal text."));
	textLayout->addWidget(pressedLabel, 1, 0, Qt::AlignRight|Qt::AlignVCenter);
	pressedTextEdit = new QLineEdit(textGroup);
	pressedTextEdit->setPlaceholderText(tr("Same as text"));
	pressedTextEdit->setText(property("CSQT_pressedText").toString());
	pressedTextEdit->setToolTip(pressedLabel->toolTip());
	textLayout->addWidget(pressedTextEdit, 1, 1, Qt::AlignLeft|Qt::AlignVCenter);

	m_flatControls.clear();

	fontSizeSpinBox = WidgetUi::createPointSpinBox(textGroup, 1.0, 999.0, 0.5);
	fontSizeSpinBox->setValue(property("CSQT_fontsize").toDouble());

	QLabel *fontFamilyLabel = new QLabel(tr("Font"), textGroup);
	fontFamilyLabel->setToolTip(tr("Font family used by the flat button."));
	textLayout->addWidget(fontFamilyLabel, 2, 0, Qt::AlignRight|Qt::AlignVCenter);

	fontComboBox = WidgetUi::createFontFamilyComboBox(textGroup);
	// Widen the closed combo so the full font family name is readable.
	fontComboBox->setMinimumWidth(200);
	fontComboBox->setCurrentText(BundledFonts::resolveFamily(property("CSQT_font").toString()));
	fontComboBox->setToolTip(fontFamilyLabel->toolTip());

	// Font family and size share one row; the size has no separate label.
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(fontComboBox);
	fontRow->addWidget(fontSizeSpinBox);
	fontRow->addStretch();
	textLayout->addLayout(fontRow, 2, 1, Qt::AlignLeft|Qt::AlignVCenter);
	// The font family only applies to the self-painted (flat) button.
	m_flatControls << fontFamilyLabel << fontComboBox;

	auto *hAlignLabel = new QLabel(tr("Horizontal Align"), textGroup);
	const QString alignTip = tr("Horizontal alignment of the button caption.");
	hAlignLabel->setToolTip(alignTip);
	textLayout->addWidget(hAlignLabel, 3, 0, Qt::AlignRight|Qt::AlignVCenter);
	hAlignComboBox = new QComboBox(textGroup);
	hAlignComboBox->addItem(tr("Left", "Button alignment"), "left");
	hAlignComboBox->addItem(tr("Center", "Button alignment"), "center");
	hAlignComboBox->addItem(tr("Right", "Button alignment"), "right");
	const QString hAlign = property("CSQT_halign").toString().trimmed().toLower();
	hAlignComboBox->setCurrentIndex(qMax(0, hAlignComboBox->findData(
	            hAlign.isEmpty() ? "center" : hAlign)));
	hAlignComboBox->setToolTip(alignTip);
	auto *baselineLabel = new QLabel(tr("Baseline"), textGroup);
	const QString baselineTip = tr("Vertical offset of the button text in points. "
	                               "Positive values move it up, negative values down.");
	baselineLabel->setToolTip(baselineTip);
	baselineSpinBox = WidgetUi::createPointSpinBox(textGroup, -24.0, 24.0);
	baselineSpinBox->setFixedWidth(72);
	baselineSpinBox->setValue(property("CSQT_baseline").toDouble());
	baselineSpinBox->setToolTip(baselineTip);

	auto *alignRow = new QHBoxLayout;
	alignRow->setContentsMargins(0, 0, 0, 0);
	alignRow->setSpacing(6);
	alignRow->addWidget(hAlignComboBox);
	alignRow->addSpacing(10);
	alignRow->addWidget(baselineLabel);
	alignRow->addWidget(baselineSpinBox);
	alignRow->addStretch();
	textLayout->addLayout(alignRow, 3, 1, Qt::AlignLeft|Qt::AlignVCenter);

	// ------------------------------------------------------------------
	// Appearance: the self-painted button's colours and border.
	// ------------------------------------------------------------------
	auto *appearanceGroup = new QGroupBox(tr("Appearance"), dialog);
	auto *appearance = new QVBoxLayout(appearanceGroup);
	appearance->setContentsMargins(9, 6, 9, 6);
	appearance->setSpacing(6);

	const int labelWidth = 74;
	const int swatchWidth = 52;

	flatStyleCheckBox = new QCheckBox(tr("Flat"), appearanceGroup);
	flatStyleCheckBox->setToolTip(tr("Draw the button with a flat, platform-independent "
	                                 "appearance instead of the native style."));
	flatStyleCheckBox->setChecked(property("CSQT_flatStyle").toBool());
	flatStyleCheckBox->setFixedWidth(labelWidth);

	QLabel *shadowLabel = new QLabel(tr("Shadow"), appearanceGroup);
	const QString shadowTip = tr("Drop shadow size for the flat button.");
	shadowLabel->setToolTip(shadowTip);
	shadowComboBox = new QComboBox(appearanceGroup);
	shadowComboBox->setToolTip(shadowTip);
	shadowComboBox->addItem(tr("No Shadow"), u"none"_s);
	shadowComboBox->addItem(tr("Small"), u"small"_s);
	shadowComboBox->addItem(tr("Medium"), u"medium"_s);
	shadowComboBox->addItem(tr("Large"), u"large"_s);
	shadowComboBox->addItem(tr("XL"), u"xl"_s);
	{
		const QString shadowMode = normalizedButtonShadow(
		            property("CSQT_shadow").toString());
		const int shadowIndex = shadowComboBox->findData(shadowMode);
		shadowComboBox->setCurrentIndex(shadowIndex >= 0 ? shadowIndex : 0);
	}
	m_flatControls << shadowLabel << shadowComboBox;

	QLabel *normalHeader = new QLabel(tr("Normal"), appearanceGroup);
	normalHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	normalHeader->setFixedWidth(swatchWidth);
	QLabel *pressedHeader = new QLabel(tr("Pressed"), appearanceGroup);
	pressedHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	pressedHeader->setFixedWidth(swatchWidth);

	auto *styleRow = new QHBoxLayout;
	styleRow->setContentsMargins(0, 0, 0, 0);
	styleRow->setSpacing(6);
	styleRow->addWidget(flatStyleCheckBox);
	styleRow->addSpacing(12);
	styleRow->addWidget(shadowLabel);
	styleRow->addWidget(shadowComboBox);
	styleRow->addStretch();
	appearance->addLayout(styleRow);

	auto *headerRow = new QHBoxLayout;
	headerRow->setContentsMargins(0, 0, 0, 0);
	headerRow->setSpacing(6);
	headerRow->addSpacing(labelWidth);
	headerRow->addWidget(normalHeader);
	headerRow->addWidget(pressedHeader);
	headerRow->addStretch();
	appearance->addLayout(headerRow);

	m_pressedColorSet = !property("CSQT_pressedColor").toString().isEmpty();
	m_pressedTextColorSet = !property("CSQT_pressedTextColor").toString().isEmpty();

	QColor flatBg = property("CSQT_color").value<QColor>();
	if (!flatBg.isValid()) {
		flatBg = m_widget->palette().color(QPalette::Button);
	}
	QColor flatText(property("CSQT_textColor").toString());
	if (!flatText.isValid()) {
		flatText = m_widget->palette().color(QPalette::ButtonText);
	}
	QColor flatBorder(property("CSQT_borderColor").toString());
	if (!flatBorder.isValid()) {
		flatBorder = m_widget->palette().color(QPalette::Mid);
	}

	textColorButton = new SelectColorButton(appearanceGroup);
	textColorButton->setFixedWidth(swatchWidth);
	textColorButton->setColor(flatText);
	m_flatControls << textColorButton;
	pressedTextColorButton = new SelectColorButton(appearanceGroup);
	pressedTextColorButton->setFixedWidth(swatchWidth);
	pressedTextColorButton->setColor(m_pressedTextColorSet
	                                 ? QColor(property("CSQT_pressedTextColor").toString()) : flatText);
	pressedTextColorButton->setToolTip(tr("Text colour while the button is pressed or latched. "
	                                      "Defaults to the foreground colour."));
	m_flatControls << pressedTextColorButton;

	backgroundColorButton = new SelectColorButton(appearanceGroup);
	backgroundColorButton->setFixedWidth(swatchWidth);
	backgroundColorButton->setColor(flatBg);
	m_flatControls << backgroundColorButton;
	pressedColorButton = new SelectColorButton(appearanceGroup);
	pressedColorButton->setFixedWidth(swatchWidth);
	pressedColorButton->setColor(m_pressedColorSet
	                             ? QColor(property("CSQT_pressedColor").toString()) : flatBg);
	pressedColorButton->setToolTip(tr("Background colour while the button is pressed or latched. "
	                                  "Defaults to the background colour."));
	m_flatControls << pressedColorButton;

	borderColorButton = new SelectColorButton(appearanceGroup);
	borderColorButton->setFixedWidth(swatchWidth);
	borderColorButton->setColor(flatBorder);
	m_flatControls << borderColorButton;

	QLabel *widthLabel = new QLabel(tr("Width"), appearanceGroup);
	m_flatControls << widthLabel;
	borderWidthSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 64.0);
	borderWidthSpinBox->setFixedWidth(72);
	borderWidthSpinBox->setValue(property("CSQT_borderWidth").toDouble());
	m_flatControls << borderWidthSpinBox;

	QLabel *radiusLabel = new QLabel(tr("Radius"), appearanceGroup);
	m_flatControls << radiusLabel;
	borderRadiusSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 1000.0);
	borderRadiusSpinBox->setFixedWidth(72);
	borderRadiusSpinBox->setValue(property("CSQT_borderRadius").toDouble());
	m_flatControls << borderRadiusSpinBox;

	auto addAppearanceRow = [this, appearance, labelWidth, swatchWidth](
	        const QString &text, QWidget *normal, QWidget *pressed,
	        QLayout *extra = nullptr, bool reservePressedColumn = true) -> QLabel * {
		auto *row = new QHBoxLayout;
		row->setContentsMargins(0, 0, 0, 0);
		row->setSpacing(6);
		auto *rowLabel = new QLabel(text, appearance->parentWidget());
		rowLabel->setFixedWidth(labelWidth);
		rowLabel->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
		m_flatControls << rowLabel;
		row->addWidget(rowLabel);
		row->addWidget(normal);
		if (pressed != nullptr)
			row->addWidget(pressed);
		else if (reservePressedColumn)
			row->addSpacing(swatchWidth);
		if (extra != nullptr) {
			row->addSpacing(10);
			row->addLayout(extra);
		}
		row->addStretch();
		appearance->addLayout(row);
		return rowLabel;
	};

	addAppearanceRow(tr("Text"), textColorButton, pressedTextColorButton);
	addAppearanceRow(tr("Background"), backgroundColorButton, pressedColorButton);

	auto *borderExtras = new QHBoxLayout;
	borderExtras->setContentsMargins(0, 0, 0, 0);
	borderExtras->setSpacing(6);
	borderExtras->addWidget(widthLabel);
	borderExtras->addWidget(borderWidthSpinBox);
	borderExtras->addSpacing(10);
	borderExtras->addWidget(radiusLabel);
	borderExtras->addWidget(borderRadiusSpinBox);
	borderExtras->addStretch();
	borderColorLabel = addAppearanceRow(tr("Border"), borderColorButton,
	                                    nullptr, borderExtras, false);

	auto refreshFlatControls = [this]() {
		const bool flat = flatStyleCheckBox->isChecked();
		for (QWidget *w : m_flatControls) {
			w->setEnabled(flat);
		}
	};
	connect(flatStyleCheckBox, &QCheckBox::toggled, this, refreshFlatControls);
	refreshFlatControls();
	const QString borderTip = tr("Colour of the border. A border is shown only when the width is greater than 0.");
	borderColorLabel->setToolTip(borderTip);
	borderColorButton->setToolTip(borderTip);
	auto updateBorderColorState = [this](qreal width) {
		const bool flat = flatStyleCheckBox == nullptr
		        || flatStyleCheckBox->isChecked();
		const bool enabled = flat && width > 0;
		borderColorButton->setEnabled(enabled);
		borderColorLabel->setEnabled(enabled);
	};
	connect(borderWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
	        this, updateBorderColorState);
	connect(flatStyleCheckBox, &QCheckBox::toggled, this,
	        [this, updateBorderColorState]() { updateBorderColorState(borderWidthSpinBox->value()); });
	updateBorderColorState(borderWidthSpinBox->value());

	// While a pressed colour is unset it follows the base colour.
	WidgetUi::linkDerivedColorButton(backgroundColorButton, pressedColorButton,
	                                 &m_pressedColorSet);
	WidgetUi::linkDerivedColorButton(textColorButton, pressedTextColorButton,
	                                 &m_pressedTextColorSet);

	useMomentaryMidiButtonCheckBox = new QCheckBox(dialog);
	useMomentaryMidiButtonCheckBox->setText(tr("Momentary"));
	const QString momentaryHelp = tr("Only active when Latch is enabled. Each MIDI press "
	                                 "toggles the latch; the MIDI release is ignored.");
	useMomentaryMidiButtonCheckBox->setToolTip(momentaryHelp);
	useMomentaryMidiButtonCheckBox->setWhatsThis(momentaryHelp);
	useMomentaryMidiButtonCheckBox->setChecked(property("CSQT_momentaryMidiButton").toBool());
	useMomentaryMidiButtonCheckBox->setEnabled(latchCheckBox->isChecked());
	connect(latchCheckBox, &QCheckBox::toggled,
	        useMomentaryMidiButtonCheckBox, &QWidget::setEnabled);

	auto *midiLayout = midiGroup != nullptr
	        ? qobject_cast<QGridLayout *>(midiGroup->layout()) : nullptr;
	if (midiLayout != nullptr) {
		// Keep the extra button option inside the MIDI group, before MIDI learn.
		midiLayout->removeWidget(midiLearnButton);
		midiLayout->addWidget(useMomentaryMidiButtonCheckBox, 0, 5,
		                      Qt::AlignLeft|Qt::AlignVCenter);
		midiLayout->addWidget(midiLearnButton, 0, 6,
		                      Qt::AlignLeft|Qt::AlignVCenter);
		midiLayout->setColumnStretch(6, 0);
		midiLayout->setColumnStretch(7, 1);
	}

	// The base dialog created Geometry, Widget, MIDI and the button bar in a
	// single column. Rearrange all groups into two columns so the button dialog
	// stays short enough for smaller screens:
	//   Geometry | Behaviour
	//   Text     | Appearance
	//   Widget   | MIDI
	QWidget *buttonBar = nullptr;
	for (int i = 0; layout != nullptr && i < layout->count(); ++i) {
		QLayoutItem *item = layout->itemAt(i);
		QWidget *candidate = item != nullptr ? item->widget() : nullptr;
		if (candidate != nullptr && candidate != geometryGroup
		        && candidate != widgetGroup && candidate != midiGroup) {
			buttonBar = candidate;
			break;
		}
	}
	layout->removeWidget(geometryGroup);
	layout->removeWidget(widgetGroup);
	if (midiGroup != nullptr)
		layout->removeWidget(midiGroup);
	if (buttonBar != nullptr)
		layout->removeWidget(buttonBar);

	auto *columnsWidget = new QWidget(dialog);
	auto *columnsLayout = new QGridLayout(columnsWidget);
	columnsLayout->setContentsMargins(0, 0, 0, 0);
	columnsLayout->setHorizontalSpacing(10);
	columnsLayout->setVerticalSpacing(10);
	columnsLayout->addWidget(geometryGroup, 0, 0);
	columnsLayout->addWidget(behaviourGroup, 0, 1);
	columnsLayout->addWidget(textGroup, 1, 0);
	columnsLayout->addWidget(appearanceGroup, 1, 1);
	columnsLayout->addWidget(widgetGroup, 2, 0);
	if (midiGroup != nullptr)
		columnsLayout->addWidget(midiGroup, 2, 1);
	columnsLayout->setColumnStretch(0, 1);
	columnsLayout->setColumnStretch(1, 1);
	// The groups in a row share the height of the tallest one. Add a trailing
	// expanding spacer to each group so its controls stay top-aligned instead
	// of being vertically distributed (noticeable in e.g. the MIDI group).
	auto addBottomSpacer = [](QGroupBox *group) {
		if (group == nullptr)
			return;
		QLayout *groupLayout = group->layout();
		if (groupLayout == nullptr)
			return;
		auto *spacer = new QSpacerItem(0, 0, QSizePolicy::Minimum,
		                               QSizePolicy::Expanding);
		if (auto *grid = qobject_cast<QGridLayout *>(groupLayout)) {
			grid->addItem(spacer, grid->rowCount(), 0, 1,
			              qMax(1, grid->columnCount()));
		} else if (auto *box = qobject_cast<QBoxLayout *>(groupLayout)) {
			box->addItem(spacer);
		} else {
			delete spacer;
		}
	};
	QGroupBox *groups[] = {geometryGroup, behaviourGroup, textGroup,
	                       appearanceGroup, widgetGroup, midiGroup};
	for (QGroupBox *group : groups)
		addBottomSpacer(group);
	layout->addWidget(columnsWidget, 0, 0, 1, -1);
	if (buttonBar != nullptr)
		layout->addWidget(buttonBar, 1, 0, 1, -1);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteButton::setText(QString text)
{
	// For old widget format conversion of line endings
	setProperty("CSQT_text", text);
    static_cast<QPushButton *>(m_widget)->setText(text);
}

void QuteButton::popUpMenu(QPoint pos)
{
	QuteWidget::popUpMenu(pos);
}

void QuteButton::setMidiValue(int value)
{
	double pressedValue = property("CSQT_pressedValue").toDouble();
	double newValue = 0;

	bool isLatch = property("CSQT_latch").toBool();
	bool useMomentaryMidiButton = property("CSQT_momentaryMidiButton").toBool();
    QString type = property("CSQT_type").toString();

    qDebug () << "Playing: " << m_isPlaying << type;

	if (isLatch && useMomentaryMidiButton) {
			if (value >0 ) {
                if ( (type == "event" && m_isPlaying) || (type == "value" && m_currentValue > 0)
                     || (type == "property" && m_currentValue > 0) ) {
                    qDebug() << "Toggle value to 0 / playing off from MIDI";
					newValue = 0;
				} else {
					newValue = pressedValue;
                    qDebug() << "Toggle value 1 / playing on from MIDI";
				}
			} else {
				qDebug() << "Ignore button release of momentary button";
				return;
			}

	} else {
		newValue = (value > 0) ? pressedValue : 0;
	}

	setValue(newValue);
	performAction();
	if (value > 0)
		flashPress();

}

void QuteButton::refreshWidget()
{
	// setValue sets the value the widget outputs while it is pressed
	//  static_cast<QPushButton *>(m_widget)->setChecked(m_value);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	//  setProperty("CSQT_value", m_value);
	//  setProperty("CSQT_stringvalue", m_stringValue);

	updateLatchedProperty();
	// Reflect a value pushed from Csound (chnset) or MIDI on the button. This
	// runs on the GUI thread (the widget update timer), unlike setValue() which
	// can be called from the Csound performance thread. Works for both native
	// and flat buttons: QutePushButton::paintEvent() paints from isChecked().
	// While the button is held down, leave the checked state alone: QAbstractButton
	// toggles it relatively on release (nextCheckState() -> setChecked(!isChecked())),
	// so forcing it here during the press would make the release toggle it back,
	// producing a visible flicker.
	if (property("CSQT_latch").toBool()) {
		auto w = static_cast<QPushButton *>(m_widget);
		if (!w->isDown()) {
			w->blockSignals(true);
			w->setChecked(m_currentValue != 0);
			w->blockSignals(false);
			button()->animatePress(w->isChecked());
		}
	}
	m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}


bool QuteButton::applyProperty(const QString &name)
{
	if (name == "CSQT_pressedValue") {
		m_value = property("CSQT_pressedValue").toDouble();
		return true;
	}
	if (name == "CSQT_stringvalue") {
		m_stringValue = property("CSQT_stringvalue").toString();
		return true;
	}
	if (name == "CSQT_text") {
		static_cast<QPushButton*>(m_widget)->setText(property("CSQT_text").toString());
		return true;
	}
	if (name == "CSQT_latch") {
		auto w = static_cast<QPushButton*>(m_widget);
		bool latch = property("CSQT_latch").toBool();
		w->setCheckable(latch);
		w->setIcon(latch ? onIcon : QIcon());
		return true;
	}
	if (name == "CSQT_flatStyle") {
		const bool flat = property("CSQT_flatStyle").toBool();
		button()->setFlatStyle(flat);
		QFont f = button()->font();
		f.setFamily(flat ? BundledFonts::resolveFamily(property("CSQT_font").toString())
						 : QApplication::font().family());
		button()->setFont(f);
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_font") {
		if (property("CSQT_flatStyle").toBool()) {
			QFont f = button()->font();
			f.setFamily(BundledFonts::resolveFamily(property("CSQT_font").toString()));
			button()->setFont(f);
		}
		return true;
	}
	if (name == "CSQT_color") {
		QColor bg = property("CSQT_color").value<QColor>();
		if (!bg.isValid()) {
			bg = QColor(property("CSQT_color").toString());
		}
		button()->setBackgroundColor(bg);
		return true;
	}
	if (name == "CSQT_pressedColor") {
		button()->setPressedColor(QColor(property("CSQT_pressedColor").toString()));
		return true;
	}
	if (name == "CSQT_borderColor") {
		button()->setBorderColor(QColor(property("CSQT_borderColor").toString()));
		return true;
	}
	if (name == "CSQT_textColor") {
		button()->setTextColor(QColor(property("CSQT_textColor").toString()));
		return true;
	}
	if (name == "CSQT_pressedTextColor") {
		button()->setPressedTextColor(QColor(property("CSQT_pressedTextColor").toString()));
		return true;
	}
	if (name == "CSQT_borderWidth") {
		button()->setBorderWidth(propertyPixels("CSQT_borderWidth"));
		return true;
	}
	if (name == "CSQT_borderRadius") {
		button()->setBorderRadius(propertyPixels("CSQT_borderRadius"));
		return true;
	}
	if (name == "CSQT_shadow") {
		const QString shadowMode = normalizedButtonShadow(
		            property("CSQT_shadow").toString());
		setProperty("CSQT_shadow", shadowMode);
		button()->setShadow(shadowMode);
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_pressedText") {
		button()->setPressedText(property("CSQT_pressedText").toString());
		return true;
	}
	if (name == "CSQT_baseline") {
		button()->setBaseline(propertyPixels("CSQT_baseline"));
		return true;
	}
	if (name == "CSQT_halign") {
		button()->setHorizontalAlignment(buttonAlignment(this));
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteButton::applyInternalProperties()
{
	const QString shadowMode = normalizedButtonShadow(
	            property("CSQT_shadow").toString());
	setProperty("CSQT_shadow", shadowMode);
	QuteWidget::applyInternalProperties();
    //qDebug() << "QuteButton::applyInternalProperties";
    m_value = property("CSQT_pressedValue").toDouble();
	//  m_value2 = property("CSQT_value2").toDouble();
	m_stringValue = property("CSQT_stringvalue").toString();
	// <latched> is the saved runtime state of a latched button. Restore it so
	// the button reopens in the same state and publishes its channel value.
	const bool latched = property("CSQT_latched").toBool();
	m_currentValue = latched ? m_value : 0.0;
	updateLatchedProperty();
	QString type = normalizedButtonType(property("CSQT_type").toString());
	if (type != property("CSQT_type").toString())
		setProperty("CSQT_type", type);
    auto w = static_cast<QPushButton*>(m_widget);
    QutePushButton *b = button();
    const bool latch = property("CSQT_latch").toBool();
    w->setCheckable(latch);
	if (latch) {
		const QSignalBlocker blocker(w);
		w->setChecked(m_currentValue != 0.0);
	}

	const bool flat = property("CSQT_flatStyle").toBool();
	QColor bg = property("CSQT_color").value<QColor>();
	if (!bg.isValid()) {
		bg = QColor(property("CSQT_color").toString());
	}
	b->setBackgroundColor(bg);
	b->setPressedColor(QColor(property("CSQT_pressedColor").toString()));
	b->setBorderColor(QColor(property("CSQT_borderColor").toString()));
	b->setTextColor(QColor(property("CSQT_textColor").toString()));
	b->setPressedTextColor(QColor(property("CSQT_pressedTextColor").toString()));
	b->setPressedText(property("CSQT_pressedText").toString());
	b->setBorderWidth(propertyPixels("CSQT_borderWidth"));
	b->setBorderRadius(propertyPixels("CSQT_borderRadius"));
	b->setShadow(shadowMode);
	b->setBaseline(propertyPixels("CSQT_baseline"));
	b->setHorizontalAlignment(buttonAlignment(this));
	b->setFlatStyle(flat);
	b->syncPressState(m_currentValue != 0.0 || w->isDown());

    if (type == "event" || type == "value" || type == "property") {
		w->setIcon(QIcon());
        QFont f = w->font();
        // A custom family belongs to the self-painted flat style. Native buttons
        // keep the application font.
        f.setFamily(flat ? BundledFonts::resolveFamily(property("CSQT_font").toString())
                         : QApplication::font().family());
        if (!property("CSQT_fontsize").isValid()) {
            qDebug() << "Button: fontsize invalid / not present. Setting to default";
        } else {
            f.setPixelSize(fontPixelSize());
        }
        w->setFont(f);
        w->setText(property("CSQT_text").toString());

    } else {
        qDebug() << "Warning! QuteButton::applyInternalProperties() unrecognized type:"
                 << type;
	}

    bool pressTimeOk = false;
    const int pressTime = property("CSQT_pressTime").toInt(&pressTimeOk);
    m_pressTime = pressTimeOk ? qBound(1, pressTime, 2000) : 50;
}


void QuteButton::performAction() {
    QString type = property("CSQT_type").toString();
    QString eventLine = property("CSQT_eventLine").toString();
    QString name = m_channel;
    //bool isLatch = property("CSQT_latch").toBool();
    //bool useMomentaryMidiButton = property("CSQT_momentaryMidiButton").toBool();

    // Reserved channels are actions, not values, so they work regardless of
    // whether the button is configured as Event or Value.
    if (name.startsWith("_")) {
        if (name == "_Play")
            emit play();
        else if (name == "_Stop")
            emit stop();
        else if (name == "_Pause")
            emit pause();
        else if (name == "_Render")
            emit render();
        else if (name == "_PresetManager")
            emit presetManager();
        else if (name.startsWith("_Browse")) {
            QString fileName = QFileDialog::getOpenFileName(this, tr("Select File"));
            if (fileName != "") {
                setProperty("CSQT_stringvalue", fileName);
                emit newValue(QPair<QString, QString>(name, fileName));
            }
        }
        else if (name.startsWith("_SaveBrowse")) {
            QString fileName = QFileDialog::getSaveFileName(this,
                        tr("Select File to Save"));
            if (!fileName.isEmpty()) {
                setProperty("CSQT_stringvalue", fileName);
                emit newValue(QPair<QString, QString>(name, fileName));
            }
        }
        else if (name.startsWith("_MBrowse")) {
            QStringList fileNames = QFileDialog::getOpenFileNames(this, tr("Select File(s)"));
            if (!fileNames.isEmpty()) {
                QString joinedNames = fileNames.join("|");
                setProperty("CSQT_stringvalue", joinedNames);
                emit newValue(QPair<QString, QString>(name, joinedNames));
            }
        }
        else if (name == u"_PresetIndex"_s) {
            if (type == u"value"_s) {
                const double value = m_value;
                if (std::isfinite(value) && value >= 0.0
                        && std::floor(value) == value) {
                    emit newValue(QPair<QString, double>(name, value));
                }
            }
        }
        else {
            qDebug() << "Warning: Channel names starting with _ are reserved. This will "
                        "be an error in a next release";
        }
        return;
    }

	if (type == "event" && !eventLine.isEmpty()) {
        if ( hasIndefiniteDuration() ) {
            if ( m_currentValue == 0 ) { // turn off
                QStringList lineElements = eventLine.split(QRegularExpression(uR"(\s)"_s),SKIP_EMPTY_PARTS);
				if (lineElements.size() > 0 && lineElements[0] == "i") {
					lineElements.removeAt(0); // Remove first element if it is "i"
				}
				else if (lineElements.size() > 0 && lineElements[0][0] == 'i') {
					lineElements[0] = lineElements[0].mid(1); // Remove "i" character
				}
				if ( lineElements[0].startsWith("\"") || lineElements[0].startsWith("\'")  ) {
					//qDebug()<<"Stopping named instrument: " << lineElements[0];
					lineElements[0].insert(1,"-");
				}
				else {
					lineElements[0].prepend("-");
				}
				lineElements.prepend("i");
				setValue(0);
				m_isPlaying = false;
                emit queueEventSignal(lineElements.join(" "));
			} else {
				setValue( property("CSQT_pressedValue").toDouble()  ); // was 1
				m_isPlaying = true;
                emit queueEventSignal(eventLine);
			}
		} else { // if not negative p3 then just fire the event
            if ( /*!isLatch && */ m_currentValue>0) { //do fire the event also if latched && is positive p3
                emit queueEventSignal(eventLine);
			}
		}
    }
    else if (type == "value") {
        emit newValue(QPair<QString, double>(name, m_currentValue));
    }
    else if (type == "property") {
        // A Property button is a hardwired `outvalue "<name>/<property>", 1|0`.
        // newValue() is connected to WidgetLayout when the widget is registered,
        // so this works even when Csound is not running.
        const QString address = property("CSQT_property").toString().trimmed();
        if (!address.isEmpty()) {
            emit newValue(QPair<QString, double>(address,
                                                 m_currentValue != 0 ? 1.0 : 0.0));
        }
    }
}

bool QuteButton::hasIndefiniteDuration()
{
	QString eventLine = property("CSQT_eventLine").toString();
	if ( !eventLine.isEmpty()) {
        QStringList lineElements = eventLine.split(QRegularExpression(uR"(\s)"_s),Qt::SkipEmptyParts);
		if (lineElements.size() > 0 && lineElements[0] == "i") {
			lineElements.removeAt(0); // Remove first element if it is "i"
		}
		else if (lineElements.size() > 0 && lineElements[0][0] == 'i') {
			lineElements[0] = lineElements[0].mid(1); // Remove "i" character
		}
		// If duration is negative, use button to turn note on and off
		if (lineElements.size() > 2 && lineElements[2].toDouble() < 0) {
			return true;
		}
	}
	return false;
}

void QuteButton::flashPress()
{
	if (m_pressTime <= 0)
		return;
	QutePushButton *pushButton = button();
	if (pushButton == nullptr)
		return;
	pushButton->setDown(true);
	pushButton->animatePress(true);
	pushButton->update();
	QTimer::singleShot(m_pressTime, this, [this]() {
		QutePushButton *pushButton = button();
		if (pushButton == nullptr)
			return;
		// Do not cut a real mouse press short.
		if (!(QApplication::mouseButtons() & Qt::LeftButton))
			pushButton->setDown(false);
		pushButton->animatePress(pushButton->isDown()
		                         || pushButton->isChecked());
		pushButton->update();
	});
}

void QuteButton::activateShortcut()
{
	if (!isWidgetEnabled())
		return;
	auto *button = qobject_cast<QAbstractButton *>(m_widget);
	if (button != nullptr) {
		button->click();
		flashPress();
	}
}

void QuteButton::buttonPressed()
{
    // open file browser on release
    if (isFileBrowseChannel(m_channel)) {
        return;
    }
    auto w = static_cast<QPushButton *>(m_widget);
    if (property("CSQT_latch").toBool()) {
        m_currentValue = !w->isChecked() ? m_value : 0;
    } else {
		m_currentValue = m_value;
    }
    updateLatchedProperty();
    performAction();
}

void QuteButton::buttonReleased()
{
	// Only produce events for event types
    if (isFileBrowseChannel(m_channel)) {
        performAction();
        return;
    }
	bool isLatch = property("CSQT_latch").toBool();
	const QString type = property("CSQT_type").toString();
	if (!isLatch ) {
        m_currentValue = 0;
        updateLatchedProperty();
		if (type == "event" && hasIndefiniteDuration() ) {
			performAction(); // to stop the playing instrument
		}
		else if (type == "property") {
			performAction(); // release sets the property back to false
		}
	}
	// A Property button addresses another widget; its own channel carries no
	// value, so do not feed a value back to Csound. A Value button addressing
	// _PresetIndex has already loaded the preset on press; do not follow it
	// with an implicit 0 on release.
	if (type != "property"
	        && !(type == u"value"_s && m_channel == u"_PresetIndex"_s))
		emit newValue(QPair<QString, double>(m_channel, m_currentValue));
}
