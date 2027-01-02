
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

#include "quteknob.h"

#include <algorithm>
#include <cmath>
#include "spinbox.h"

using namespace Qt::StringLiterals;

static QString canonicalKnobFormat(const QString &value)
{
    QString format = value.trimmed().toLower();
    // Older files stored the QString::number() formats.
    if (format == ".4g")
        format = u"4digits"_s;
    else if (format == ".5g")
        format = u"5digits"_s;
    if (format == "int" || format == "1decimal" || format == "3digits"
            || format == "4digits" || format == "5digits" || format == "auto") {
        return format;
    }
    return "auto";
}

static QString knobFormatSignificant(double value, int digits)
{
    if (value == 0.0)
        return QString::number(0.0, 'f', digits - 1);
    // Keep the requested number of significant digits, but never show more
    // than digits-1 decimals and never use exponent notation. Small values
    // therefore collapse to 0.00, 0.000, ... instead of "1.23e-05".
    const int exponent = int(std::floor(std::log10(std::fabs(value))));
    int decimals = digits - 1 - exponent;
    decimals = std::clamp(decimals, 0, digits - 1);
    // Truncate rather than round, so the displayed digits never claim a
    // precision the value does not have (e.g. 1.235 -> 1.23).
    const double scale = std::pow(10.0, decimals);
    const double truncated = std::trunc(value * scale) / scale;
    return QString::number(truncated, 'f', decimals);
}

static QVdial::ValueFormat knobFormatValue(const QString &format)
{
    if (format == "int")
        return QVdial::IntegerFormat;
    if (format == "1decimal")
        return QVdial::OneDecimalFormat;
    if (format == "3digits")
        return QVdial::General3Format;
    if (format == "4digits")
        return QVdial::General4Format;
    if (format == "5digits")
        return QVdial::General5Format;
    return QVdial::AutoFormat;
}

QVdial::~QVdial() {}


void QVdial::mousePressEvent (QMouseEvent *event) {
    if(!(event->button() & Qt::LeftButton)) {
        return;
    }
    m_mouse_press_point = event->pos();
    m_dragging = true;
    m_base_value = value();
    m_temp_scale_factor = event->modifiers() & Qt::AltModifier ? 0.25 : 1.0;
}

void QVdial::mouseReleaseEvent (QMouseEvent *event) {
    Q_UNUSED(event);
    m_dragging = false;
}

void QVdial::mouseMoveEvent (QMouseEvent *event) {
    if (!m_dragging)
        return;
    int mouse_distance = m_mouse_press_point.y() - event->y();
    double delta = mouse_distance / (double)this->height() * (double)this->maximum();
    double fvalue = m_base_value + delta * m_temp_scale_factor * m_scale_factor;
    const int span = maximum() - minimum();
    if (span <= 0)
        return;
    setPosition((fvalue - minimum()) / (double)span);
}

void QVdial::mouseDoubleClickEvent (QMouseEvent *event) {
    if(!event->modifiers())
        emit doubleClick();
    else
        this->QDial::mouseDoubleClickEvent(event);
}

void QVdial::wheelEvent(QWheelEvent *event)
{
    if (m_step > 0.0) {
        const int delta = event->angleDelta().y();
        if (delta == 0) {
            event->ignore();
            return;
        }
        const double current = snappedDisplayValue(displayValue());
        setValueFromDisplayValue(current + (delta > 0 ? m_step : -m_step));
        event->accept();
        return;
    }
    QDial::wheelEvent(event);
}

void QVdial::keyPressEvent(QKeyEvent *event)
{
    if (m_step > 0.0) {
        const int key = event->key();
        if (key == Qt::Key_Up || key == Qt::Key_Right
                || key == Qt::Key_Down || key == Qt::Key_Left
                || key == Qt::Key_PageUp || key == Qt::Key_PageDown) {
            const bool increase = key == Qt::Key_Up || key == Qt::Key_Right
                    || key == Qt::Key_PageUp;
            const double step = increase ? m_step : -m_step;
            const double target = snappedDisplayValue(displayValue() + step);
            setValueFromDisplayValue(target);
            event->accept();
            return;
        }
        if (key == Qt::Key_Home || key == Qt::Key_End) {
            setValueFromDisplayValue(key == Qt::Key_Home
                                     ? m_display_min : m_display_max);
            event->accept();
            return;
        }
    }
    QDial::keyPressEvent(event);
}

QPointF find_ellipse_coords(const QRectF &r, qreal angle) {
  QPainterPath path;
  path.arcMoveTo(r, angle);
  return path.currentPosition();
}


void QVdial::drawKnob(QPainter &painter, int border,
                      QColor fg, QColor bg, QColor borderColor)
{
    const int totaldegrees = getDegreeRange();
    double relvalue = static_cast<double>(value() - minimum())
            / double(qMax(1, maximum() - minimum()));
    if (m_step > 0.0)
        relvalue = mapping().toPosition(snappedDisplayValue(displayValue()));
    const int steps        = static_cast<int>(relvalue * totaldegrees);
    const int startAngle   = 90 + (360 - totaldegrees) / 2;

    const QRect knobRect = rect();
    const QPoint center  = knobRect.center();

    double r = qMin(knobRect.height(), knobRect.width()) / 2.0;
    r = r * 0.97 - border;
    const double inner_r = r * 0.67;

    const QRectF outer_rect(center.x() - r,       center.y() - r,       r * 2,       r * 2);
    const QRectF inner_rect(center.x() - inner_r, center.y() - inner_r, inner_r * 2, inner_r * 2);

    if (!m_bgPathValid) {
        m_bgPath = QPainterPath();
        m_bgPath.arcMoveTo(outer_rect, -startAngle);
        m_bgPath.arcTo    (outer_rect, -startAngle, -totaldegrees);
        m_bgPath.lineTo   (find_ellipse_coords(inner_rect, -startAngle - totaldegrees));
        m_bgPath.arcTo    (inner_rect, -startAngle - totaldegrees, totaldegrees);
        m_bgPath.closeSubpath();
        m_bgPathValid = true;
    }

    painter.fillPath(m_bgPath, bg);

    QPainterPath path;
    path.arcMoveTo(outer_rect, -startAngle);
    path.arcTo    (outer_rect, -startAngle, -steps);
    path.lineTo   (find_ellipse_coords(inner_rect, -startAngle - steps));
    path.arcTo    (inner_rect, -startAngle - steps, steps);
    path.closeSubpath();
    painter.fillPath(path, fg);

    if (border) {
        QPen borderPen(borderColor, border, Qt::SolidLine, Qt::FlatCap);
        if (border == 1) {
            borderPen.setWidth(0);
            borderPen.setCosmetic(true);
        }
        painter.setPen(borderPen);
        painter.drawPath(m_bgPath);
    }
}


void QVdial::paintEvent(QPaintEvent *event) {
    if(!m_flat)
        return this->QDial::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const bool enabled = isEnabled();
    const QColor fg = enabled ? m_color : QuteWidget::disabledColor(m_color);
    const QColor bgcolor = m_usebackground
            ? (enabled ? m_backgroundcolor
                       : QuteWidget::disabledColor(m_backgroundcolor))
            : (enabled ? m_color.darker(330)
                       : QuteWidget::disabledColor(m_color.darker(330)));
    const QColor border = enabled ? m_bordercolor : QuteWidget::disabledColor(m_bordercolor);
    double r = qMin(this->rect().height(), this->rect().width()) / 2.0;
    drawKnob(painter, m_border, fg, bgcolor, border);

    if(m_draw_value && r >= 8 + m_valuePadding) {
        double display_value = snappedDisplayValue(displayValue());
        QString strValue;
        switch (m_valueFormat) {
        case IntegerFormat:
            strValue = QString::number(display_value, 'f', 0);
            break;
        case OneDecimalFormat:
            strValue = QString::number(display_value, 'f', 1);
            break;
        case General3Format:
            strValue = knobFormatSignificant(display_value, 3);
            break;
        case General4Format:
            strValue = knobFormatSignificant(display_value, 4);
            break;
        case General5Format:
            strValue = knobFormatSignificant(display_value, 5);
            break;
        case AutoFormat:
        default:
            strValue = QString::number(display_value, 'f', m_decimals);
            break;
        }
        double numChars = static_cast<double>( strValue.size() );
        if(strValue.contains(u'.')) {
            // do not account for decimal .
            numChars -= 0.4;
        }
        if(display_value < 0) {
            numChars -= 0.5;
        }
        numChars = numChars > 4 ? numChars : 4;
        double fontScale = 0.40 * 4/numChars;
        int fontSize = (int) ((r - m_border - m_valuePadding) * fontScale);
        if(fontSize >= 6) {
            painter.setFont({"Helvetica", fontSize});
            painter.setPen(enabled ? m_textcolor : QuteWidget::disabledColor(m_textcolor));
            const QRect textRect = this->rect().adjusted(
                        m_valuePadding, m_valuePadding,
                        -m_valuePadding, -m_valuePadding);
            painter.drawText(textRect, Qt::AlignCenter, strValue);
        }
    }
}


// ------------------------------------------------------


QuteKnob::QuteKnob(QWidget *parent) : QuteWidget(parent)
{
	//TODO add resolution to config dialog and set these values accordingly
    m_widget = new QVdial(this);
    int const maximum = 10000;
    auto w = static_cast<QVdial *>(m_widget);
    w->setMinimum(0);
    w->setMaximum(maximum);
    w->setNotchTarget(maximum / 10);
    w->setNotchesVisible(true);
    w->setDrawValue(true);

    m_widget->setPalette(QPalette(Qt::gray));
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
    setProperty("CSQT_minimum", 0.0);
    setProperty("CSQT_maximum", 1.0);
	setProperty("CSQT_value", 0.0);
	setProperty("CSQT_mode", "lin");
	setProperty("CSQT_mouseControl", "continuous");
    // setProperty("CSQT_mouseControlAct", "jump");
	setProperty("CSQT_resolution", 0.01);
    setColor(QColor(245, 124, 0));
    QColor textColor =  isDarkTheme() ?  QColor(245, 124, 0) : qApp->palette().color(QPalette::WindowText); // yellowish color for dark theme
    setTextColor(textColor);
    const QColor defaultBackground = QColor(245, 124, 0).darker(330);
    setProperty("CSQT_backgroundColor", defaultBackground);
    setProperty("CSQT_usebackground", false);
    w->setBackgroundColor(defaultBackground);
    w->setUseBackground(false);
    auto borderColor = QColor(81, 41, 0);
    setProperty("CSQT_borderColor", borderColor.name());
    setProperty("CSQT_border", 0);
    w->setBorder(0, borderColor);

    setProperty("CSQT_step", 0.0);
    setProperty("CSQT_padding", 0.0);
    setProperty("CSQT_showvalue", true);
    setProperty("CSQT_flatstyle", false);
    setProperty("CSQT_integerMode", false);
    setProperty("CSQT_format", QString());
    setProperty("CSQT_exponent", 1.0);
    connect(w, SIGNAL(valueChanged(int)),
            this, SLOT(knobChanged(int)));
    connect(w, SIGNAL(doubleClick()),
            this, SLOT(setValueFromDialog()));
}

QuteKnob::~QuteKnob() {}

QuteWidgetType QuteKnob::getWidgetTypeID() { return QuteWidgetType::KNOB; } 


void QuteKnob::setRange(double min, double max)
{
	if (max < min) {
		double temp = max;
		max = min;
		min = temp;
	}
	if (m_value > max)
		m_value =  max;
	else if (m_value < min)
		m_value = min;
    setProperty("CSQT_maximum", max);
	setProperty("CSQT_minimum", min);
	m_valueChanged = true;
    static_cast<QVdial *>(m_widget)->setDisplayRange(min, max);

}

void QuteKnob::setMidiValue(int value)
{
	auto w = static_cast<QVdial *>(m_widget);
	// MIDI maps linearly onto the GUI position, then the exponent curve maps
	// that position to the real value.
	double newval = w->mapping().toValue(value / 127.0);
	setValue(newval);
	emitNewValue(w->snappedDisplayValue(newval));
}

void QuteKnob::refreshWidget()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
    auto w = static_cast<QVdial *>(m_widget);
    const double display = w->snappedDisplayValue(m_value);
    const int span = w->maximum() - w->minimum();
    int val = w->minimum()
            + qRound((double)span * w->mapping().toPosition(display));
    m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
    w->blockSignals(true);
    w->setValue(val);
    w->blockSignals(false);
}

bool QuteKnob::applyProperty(const QString &name)
{
	auto w = static_cast<QVdial*>(m_widget);
	if (name == "CSQT_value") {
		setValue(property("CSQT_value").toDouble());
		return true;
	}
	if (name == "CSQT_color") {
		w->setColor(property("CSQT_color").value<QColor>());
		return true;
	}
	if (name == "CSQT_textcolor") {
		w->setTextColor(QColor(property("CSQT_textcolor").toString()));
		return true;
	}
	if (name == "CSQT_backgroundColor") {
		w->setBackgroundColor(property("CSQT_backgroundColor").value<QColor>());
		return true;
	}
	if (name == "CSQT_usebackground") {
		w->setUseBackground(property("CSQT_usebackground").toBool());
		return true;
	}
	if (name == "CSQT_showvalue") {
		w->setDrawValue(property("CSQT_showvalue").toBool());
		return true;
	}
	if (name == "CSQT_flatstyle") {
		w->setFlatStyle(property("CSQT_flatstyle").toBool());
		return true;
	}
	if (name == "CSQT_format") {
		const QString format = canonicalKnobFormat(property("CSQT_format").toString());
		setProperty("CSQT_format", format);
		w->setValueFormat(knobFormatValue(format));
		return true;
	}
	if (name == "CSQT_integerMode") {
		const bool integer = property("CSQT_integerMode").toBool();
		setProperty("CSQT_format", integer ? u"int"_s : u"auto"_s);
		w->setValueFormat(integer ? QVdial::IntegerFormat : QVdial::AutoFormat);
		return true;
	}
	if (name == "CSQT_minimum" || name == "CSQT_maximum") {
		w->setDisplayRange(property("CSQT_minimum").toDouble(),
		                   property("CSQT_maximum").toDouble());
		return true;
	}
	if (name == "CSQT_border" || name == "CSQT_borderColor") {
		w->setBorder(propertyPixels("CSQT_border"),
		             property("CSQT_borderColor").toString());
		return true;
	}
	if (name == "CSQT_exponent") {
		w->setExponent(property("CSQT_exponent").toDouble());
		return true;
	}
	if (name == "CSQT_step") {
		w->setStep(property("CSQT_step").toDouble());
		return true;
	}
	if (name == "CSQT_padding") {
		w->setValuePadding(propertyPixels("CSQT_padding"));
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteKnob::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
    setValue(property("CSQT_value").toDouble());
    auto w = static_cast<QVdial*>(m_widget);


    w->setColor(property("CSQT_color").value<QColor>());
    w->setTextColor(QColor(property("CSQT_textcolor").toString()));
    w->setBackgroundColor(property("CSQT_backgroundColor").value<QColor>());
    w->setUseBackground(property("CSQT_usebackground").toBool());
    w->setDrawValue(property("CSQT_showvalue").toBool());
    w->setFlatStyle(property("CSQT_flatstyle").toBool());
    QString format = property("CSQT_format").toString().trimmed().toLower();
    if (format.isEmpty()) {
        // Older knobs only stored the Integer checkbox.
        format = property("CSQT_integerMode").toBool() ? u"int"_s : u"auto"_s;
    }
    format = canonicalKnobFormat(format);
    setProperty("CSQT_format", format);
    w->setValueFormat(knobFormatValue(format));
    w->setDisplayRange(property("CSQT_minimum").toDouble(),
                       property("CSQT_maximum").toDouble());
    w->setExponent(property("CSQT_exponent").toDouble());
    w->setStep(property("CSQT_step").toDouble());
    w->setValuePadding(propertyPixels("CSQT_padding"));
    w->setBorder(propertyPixels("CSQT_border"), property("CSQT_borderColor").toString());
}

void QuteKnob::setWidgetGeometry(int x, int y, int width, int height)
{
    // Knobs used to be saved with independent width and height. The old
    // drawing code centred the knob in that rectangle and used its smaller
    // side as the diameter. When such a file is loaded (or pasted), convert
    // the geometry to a square and shift x/y so the knob stays exactly where
    // it was drawn.
    if (width > 0 && height > 0 && width != height) {
        const int side = qMin(width, height);
        x += (width - side) / 2;
        y += (height - side) / 2;
        width = height = side;
        updatePointProperty("CSQT_x", x);
        updatePointProperty("CSQT_y", y);
        updatePointProperty("CSQT_width", side);
        updatePointProperty("CSQT_height", side);
    }

	QuteWidget::setWidgetGeometry(x,y,width,height);
	m_widget->blockSignals(true);
	m_widget->setFixedSize(width, height);
	m_widget->blockSignals(false);
}

QString QuteKnob::getQml()
{
    QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
    widgetLock.lockForWrite();
#endif
    qml = "\n\tDial {\n";
    //qml += QString("\t\tid: %1Dial\n").arg(m_channel);
	qml += QString("\t\tx: %1 * scaleItem.scale\n").arg(x());
	qml += QString("\t\ty: %1  * scaleItem.scale\n").arg(y());
	qml += QString("\t\twidth: %1 * scaleItem.scale\n").arg(width());
	qml += QString("\t\theight: %1 * scaleItem.scale\n").arg(height());
    qml += QString("\t\tfrom: %1\n").arg(property("CSQT_minimum").toString());
    qml += QString("\t\tto: %1\n").arg(property("CSQT_maximum").toString());
    qml += QString("\t\tvalue: %1\n").arg(getValue());
    qml += QString("\t\tonPositionChanged: csound.setControlChannel(\"%1\", from + position*(to-from))\n").arg(m_channel); // NB! this is for QtQuick.Controls 2! since onValueChanged works onlu on drag end

    qml += "\t}";
#ifdef  USE_WIDGET_MUTEX
    widgetLock.unlock();
#endif

    return qml;

}

QString QuteKnob::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

    s.writeTextElement("minimum", QString::number(property("CSQT_minimum").toDouble(), 'f', 8));
    s.writeTextElement("maximum", QString::number(property("CSQT_maximum").toDouble(), 'f', 8));
    s.writeTextElement("exponent", QString::number(property("CSQT_exponent").toDouble(), 'f', 8));
    s.writeTextElement("step", QString::number(property("CSQT_step").toDouble(), 'f', 8));
    s.writeTextElement("value", QString::number(m_value, 'f', 8));
	s.writeTextElement("mode", property("CSQT_mode").toString());
	s.writeStartElement("mouseControl");
	s.writeAttribute("act", property("CSQT_mouseControlAct").toString());
	s.writeCharacters(property("CSQT_mouseControl").toString());
	s.writeEndElement();
    s.writeTextElement("resolution",
                       QString::number(property("CSQT_resolution").toDouble(), 'f', 8));

    QColor color = property("CSQT_color").value<QColor>();
    writeColorElement(s, "color", color);

    QColor textcolor = static_cast<QVdial*>(m_widget)->getTextColor();
    writeColorElement(s, "textcolor", textcolor);
    writeColorElement(s, "backgroundColor",
                      property("CSQT_backgroundColor").value<QColor>());
    s.writeTextElement("usebackground",
                       property("CSQT_usebackground").toBool() ? "true" : "false");
    s.writeTextElement("border", WidgetUi::formatPoints(property("CSQT_border").toDouble()));
    s.writeTextElement("padding", WidgetUi::formatPoints(property("CSQT_padding").toDouble()));
    s.writeTextElement("borderColor", property("CSQT_borderColor").toString());
    s.writeTextElement("showvalue",
                       property("CSQT_showvalue").toBool() ? "true" : "false");
    s.writeTextElement("flatstyle",
                       property("CSQT_flatstyle").toBool() ? "true" : "false");
    QString format = property("CSQT_format").toString().trimmed().toLower();
    if (format.isEmpty())
        format = property("CSQT_integerMode").toBool() ? u"int"_s : u"auto"_s;
    format = canonicalKnobFormat(format);
    s.writeTextElement("format", format);
    s.writeTextElement("integerMode", format == "int" ? "true" : "false");
    s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteKnob::getWidgetType()
{
	return QString("BSBKnob");
}

void buttonSetColorIcon(QPushButton *button, QColor color, int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(color);
    button->setPalette(QPalette(color));
    button->setIcon(pixmap);
}

void QuteKnob::selectKnobColor() {
    auto currentColor = m_widget->palette().color(QPalette::WindowText);
    QColor color = QColorDialog::getColor(currentColor, this);
    setColor(color);
    if(knobColorButton != nullptr) {
        buttonSetColorIcon(knobColorButton, color, 64);
    }
}

void QuteKnob::selectKnobTextColor() {
    auto currentColor = m_widget->palette().color(QPalette::WindowText);
    QColor c = QColorDialog::getColor(currentColor, this);
    setTextColor(c);
    if(knobColorButton != nullptr)
        buttonSetColorIcon(knobTextColorButton, c, 64);
}

void QuteKnob::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	dialog->setWindowTitle("Knob");

    QLabel *label;
    const int spinBoxWidth = 80;

    auto *valueGroup = new QGroupBox(tr("Value"), dialog);
    auto *valueLayout = new QGridLayout(valueGroup);
    valueLayout->setHorizontalSpacing(6);
    valueLayout->addWidget(new QLabel(tr("Range"), valueGroup), 0, 0,
                           Qt::AlignRight|Qt::AlignVCenter);

    minSpinBox = new CompactDoubleSpinBox(valueGroup);
    minSpinBox->setDecimals(4);
	minSpinBox->setRange(-99999.0, 99999.0);
	minSpinBox->setFixedWidth(spinBoxWidth);
	minSpinBox->setValue(property("CSQT_minimum").toDouble());

    maxSpinBox = new CompactDoubleSpinBox(valueGroup);
    maxSpinBox->setDecimals(4);
	maxSpinBox->setRange(-99999.0, 99999.0);
	maxSpinBox->setFixedWidth(spinBoxWidth);
	maxSpinBox->setValue(property("CSQT_maximum").toDouble());

    auto *rangeRow = new QHBoxLayout;
    rangeRow->setContentsMargins(0, 0, 0, 0);
    rangeRow->setSpacing(6);
    rangeRow->addWidget(minSpinBox);
    rangeRow->addWidget(new QLabel(tr("–"), valueGroup));
    rangeRow->addWidget(maxSpinBox);
    rangeRow->addStretch();
    valueLayout->addLayout(rangeRow, 0, 1, 1, 3,
                           Qt::AlignLeft|Qt::AlignVCenter);

    valueLayout->addWidget(new QLabel(tr("Exponent"), valueGroup), 1, 0,
                           Qt::AlignRight|Qt::AlignVCenter);
    exponentSpinBox = new CompactDoubleSpinBox(valueGroup);
    exponentSpinBox->setDecimals(3);
    exponentSpinBox->setRange(0.001, 100.0);
    exponentSpinBox->setSingleStep(0.1);
    exponentSpinBox->setFixedWidth(spinBoxWidth);
    exponentSpinBox->setValue(property("CSQT_exponent").toDouble());
    exponentSpinBox->setToolTip("Skew of the value curve: 1 is linear, "
                                "values > 1 give finer control near the minimum, "
                                "values < 1 finer control near the maximum");
    valueLayout->addWidget(exponentSpinBox, 1, 1,
                           Qt::AlignLeft|Qt::AlignVCenter);

    valueLayout->addWidget(new QLabel(tr("Step"), valueGroup), 2, 0,
                           Qt::AlignRight|Qt::AlignVCenter);
    stepSpinBox = new CompactDoubleSpinBox(valueGroup);
    stepSpinBox->setDecimals(4);
    stepSpinBox->setRange(0.0, 99999.0);
    stepSpinBox->setFixedWidth(spinBoxWidth);
    stepSpinBox->setValue(property("CSQT_step").toDouble());
    stepSpinBox->setToolTip(tr("0 keeps the knob continuous; a value above 0 "
                               "snaps to steps and makes arrow keys move one step."));
    valueLayout->addWidget(stepSpinBox, 2, 1,
                           Qt::AlignLeft|Qt::AlignVCenter);

    auto *appearanceGroup = new QGroupBox(tr("Appearance"), dialog);
    auto *appearanceLayout = new QGridLayout(appearanceGroup);
    appearanceLayout->setHorizontalSpacing(6);
    appearanceLayout->setVerticalSpacing(6);
    int row = 0;

    flatStyleCheckBox = new QCheckBox("Flat style", appearanceGroup);
    flatStyleCheckBox->setToolTip("If checked, knob is drawn in a flat style. "
                                  "Otherwise, the native Qt look is used");
    flatStyleCheckBox->setCheckState(
                property("CSQT_flatstyle").toBool()?Qt::Checked:Qt::Unchecked);
    appearanceLayout->addWidget(flatStyleCheckBox, row, 0, 1, 3,
                               Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    displayValueCheckBox = new QCheckBox("Show value", appearanceGroup);
    displayValueCheckBox->setToolTip("Show value as text inside the knob");
    displayValueCheckBox->setCheckState(
                property("CSQT_showvalue").toBool()?Qt::Checked:Qt::Unchecked);
    appearanceLayout->addWidget(displayValueCheckBox, row, 0,
                                Qt::AlignLeft|Qt::AlignVCenter);

    QString format = property("CSQT_format").toString().trimmed().toLower();
    if (format.isEmpty())
        format = property("CSQT_integerMode").toBool() ? u"int"_s : u"auto"_s;
    format = canonicalKnobFormat(format);
    label = new QLabel(tr("Format"), appearanceGroup);
    appearanceLayout->addWidget(label, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
    QLabel *formatLabel = label;
    formatComboBox = new QComboBox(appearanceGroup);
    formatComboBox->setObjectName(u"formatComboBox"_s);
    formatComboBox->addItem(tr("Auto"), u"auto"_s);
    formatComboBox->addItem(tr("Int"), u"int"_s);
    formatComboBox->addItem(tr("1 Decimal"), u"1decimal"_s);
    formatComboBox->addItem(tr("3 Digits"), u"3digits"_s);
    formatComboBox->addItem(tr("4 Digits"), u"4digits"_s);
    formatComboBox->addItem(tr("5 Digits"), u"5digits"_s);
    formatComboBox->setToolTip(tr("How the knob's value is formatted. Auto uses "
                                  "the resolution-based decimals, Int rounds to an "
                                  "integer, 1 Decimal always shows one decimal, "
                                  "3/4/5 Digits keep that many significant digits "
                                  "with trailing zeros."));
    const int formatIndex = formatComboBox->findData(format);
    formatComboBox->setCurrentIndex(formatIndex >= 0 ? formatIndex : 0);
    appearanceLayout->addWidget(formatComboBox, row, 2,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    label = new QLabel(tr("Padding"), appearanceGroup);
    QLabel *paddingLabel = label;
    const QString paddingTip = tr("Space between the value text and the knob ring. "
                                  "0 keeps the original look.");
    label->setToolTip(paddingTip);
    appearanceLayout->addWidget(label, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
    valuePaddingSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 40.0);
    valuePaddingSpinBox->setFixedWidth(spinBoxWidth);
    valuePaddingSpinBox->setValue(property("CSQT_padding").toDouble());
    valuePaddingSpinBox->setToolTip(paddingTip);
    appearanceLayout->addWidget(valuePaddingSpinBox, row, 2,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    // Text colour (aligned with the Color and Background rows below).
    label = new QLabel(tr("Text"), appearanceGroup);
    QLabel *textLabel = label;
    appearanceLayout->addWidget(label, row, 0, Qt::AlignLeft|Qt::AlignVCenter);
    knobTextColorButton = new SelectColorButton(appearanceGroup);
    knobTextColorButton->setColor(QColor(property("CSQT_textcolor").toString()));
    appearanceLayout->addWidget(knobTextColorButton, row, 1,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    // Extra breathing room between the value options and the colour rows.
    appearanceLayout->addItem(
                new QSpacerItem(0, 8, QSizePolicy::Minimum, QSizePolicy::Fixed),
                row, 0, 1, 3);
    ++row;

    // Color
    label = new QLabel("Color", appearanceGroup);
    appearanceLayout->addWidget(label, row, 0, Qt::AlignLeft|Qt::AlignVCenter);
    knobColorButton = new SelectColorButton(appearanceGroup);
    knobColorButton->setColor(property("CSQT_color").value<QColor>());
    appearanceLayout->addWidget(knobColorButton, row, 1,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    // Background fill
    useBackgroundCheckBox = new QCheckBox(tr("Background"), appearanceGroup);
    useBackgroundCheckBox->setToolTip(
                tr("Fill the knob background with the selected colour instead "
                   "of deriving it from the foreground colour"));
    useBackgroundCheckBox->setChecked(property("CSQT_usebackground").toBool());
    appearanceLayout->addWidget(useBackgroundCheckBox, row, 0,
                                Qt::AlignLeft|Qt::AlignVCenter);
    backgroundColorButton = new SelectColorButton(appearanceGroup);
    backgroundColorButton->setColor(property("CSQT_backgroundColor").value<QColor>());
    appearanceLayout->addWidget(backgroundColorButton, row, 1,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    // Border
    label = new QLabel("Border", appearanceGroup);
    appearanceLayout->addWidget(label, row, 0, Qt::AlignLeft|Qt::AlignVCenter);
    borderWidthSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 8.0);
    borderWidthSpinBox->setFixedWidth(spinBoxWidth);
    borderWidthSpinBox->setValue(property("CSQT_border").toDouble());
    borderWidthSpinBox->setToolTip("Set to a value above 0 to draw a border around the knob in flat mode");
    appearanceLayout->addWidget(borderWidthSpinBox, row, 1,
                                Qt::AlignLeft|Qt::AlignVCenter);
    borderColorButton = new SelectColorButton(appearanceGroup);
    borderColorButton->setColor(property("CSQT_borderColor").value<QColor>());
    appearanceLayout->addWidget(borderColorButton, row, 2,
                                Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    // Keep the controls packed to the left; the vertical stretch is added
    // by the shared group arrangement below.
    appearanceLayout->addItem(
                new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum),
                0, 3, row, 1);
    appearanceLayout->setColumnStretch(3, 1);

    connect(flatStyleCheckBox, SIGNAL(toggled(bool)),
            knobColorButton, SLOT(setEnabled(bool)));

    // Format, padding and text colour only apply when the value is shown.
    auto updateValueControls = [this, formatLabel, paddingLabel, textLabel]() {
        const bool flat = flatStyleCheckBox->isChecked();
        const bool showValue = displayValueCheckBox->isChecked();
        displayValueCheckBox->setEnabled(flat);
        formatLabel->setEnabled(flat && showValue);
        formatComboBox->setEnabled(flat && showValue);
        paddingLabel->setEnabled(flat && showValue);
        valuePaddingSpinBox->setEnabled(flat && showValue);
        textLabel->setEnabled(flat && showValue);
        knobTextColorButton->setEnabled(flat && showValue);
    };
    connect(flatStyleCheckBox, &QCheckBox::toggled,
            this, [updateValueControls](bool) { updateValueControls(); });
    connect(displayValueCheckBox, &QCheckBox::toggled,
            this, [updateValueControls](bool) { updateValueControls(); });
    updateValueControls();

    auto updateBackgroundControls = [this]() {
        const bool flat = flatStyleCheckBox->isChecked();
        useBackgroundCheckBox->setEnabled(flat);
        backgroundColorButton->setEnabled(
                    flat && useBackgroundCheckBox->isChecked());
    };
    connect(flatStyleCheckBox, &QCheckBox::toggled,
            this, [updateBackgroundControls](bool) { updateBackgroundControls(); });
    connect(useBackgroundCheckBox, &QCheckBox::toggled,
            this, [updateBackgroundControls](bool) { updateBackgroundControls(); });
    updateBackgroundControls();
    const QString borderTip = tr("Colour of the border. A border is shown only when the width is greater than 0.");
    borderColorButton->setToolTip(borderTip);
    auto updateBorderColorState = [this](qreal width) {
        const bool flat = flatStyleCheckBox == nullptr
                || flatStyleCheckBox->isChecked();
        const bool enabled = flat && width > 0;
        borderColorButton->setEnabled(enabled);
    };
    connect(borderWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, updateBorderColorState);
    if (flatStyleCheckBox != nullptr) {
        connect(flatStyleCheckBox, &QCheckBox::toggled, this,
                [this, updateBorderColorState]() { updateBorderColorState(borderWidthSpinBox->value()); });
    }
    updateBorderColorState(borderWidthSpinBox->value());

    // Arrange the groups compactly:
    //   Geometry   | Value
    //   Appearance | Widget
    //   MIDI (full width)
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

    // Keep controls top-aligned when a group in the same row is taller.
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
    QGroupBox *groups[] = {geometryGroup, valueGroup, appearanceGroup,
                           widgetGroup, midiGroup};
    for (QGroupBox *group : groups)
        addBottomSpacer(group);

    auto *columnsWidget = new QWidget(dialog);
    auto *columnsLayout = new QGridLayout(columnsWidget);
    columnsLayout->setContentsMargins(0, 0, 0, 0);
    columnsLayout->setHorizontalSpacing(10);
    columnsLayout->setVerticalSpacing(10);
    columnsLayout->addWidget(geometryGroup, 0, 0);
    columnsLayout->addWidget(valueGroup, 0, 1);
    columnsLayout->addWidget(appearanceGroup, 1, 0);
    columnsLayout->addWidget(widgetGroup, 1, 1);
    if (midiGroup != nullptr)
        columnsLayout->addWidget(midiGroup, 2, 0, 1, 2);
    columnsLayout->setColumnStretch(0, 1);
    columnsLayout->setColumnStretch(1, 1);
    layout->addWidget(columnsWidget, 0, 0, 1, -1);
    if (buttonBar != nullptr)
        layout->addWidget(buttonBar, 1, 0, 1, -1);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteKnob::applyProperties()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
    auto w = static_cast<QVdial*>(m_widget);

    setProperty("CSQT_maximum", maxSpinBox->value());
    setProperty("CSQT_minimum", minSpinBox->value());

    // QColor color = knobColorButton->palette().color(QPalette::Window);
    QColor color = knobColorButton->getColor();
    setProperty("CSQT_color", color);
    w->setColor(color);

    QColor textcolor = knobTextColorButton->getColor();
    setProperty("CSQT_textcolor", textcolor.name());
    qDebug() << "knob textcolor" << textcolor;
    w->setTextColor(textcolor);

    QColor backgroundColor = backgroundColorButton->getColor();
    setProperty("CSQT_backgroundColor", backgroundColor);
    w->setBackgroundColor(backgroundColor);
    const bool useBackground = useBackgroundCheckBox->isChecked();
    setProperty("CSQT_usebackground", useBackground);
    w->setUseBackground(useBackground);

    w->setDisplayRange(minSpinBox->value(), maxSpinBox->value());

    double exponent = exponentSpinBox->value();
    setProperty("CSQT_exponent", exponent);
    w->setExponent(exponent);

    double step = stepSpinBox->value();
    setProperty("CSQT_step", step);
    w->setStep(step);

    double padding = valuePaddingSpinBox->value();
    setProperty("CSQT_padding", padding);
    w->setValuePadding(pixelsFromPoints(padding));

    bool showvalue = displayValueCheckBox->checkState();
    setProperty("CSQT_showvalue", showvalue);
    w->setDrawValue(showvalue);

    bool flatstyle = flatStyleCheckBox->checkState();
    setProperty("CSQT_flatstyle", flatstyle);
    w->setFlatStyle(flatstyle);

    const QString format = canonicalKnobFormat(
                formatComboBox->currentData().toString());
    setProperty("CSQT_format", format);
    setProperty("CSQT_integerMode", format == "int");
    w->setValueFormat(knobFormatValue(format));

    QColor bordercolor = borderColorButton->getColor();
    setProperty("CSQT_borderColor", bordercolor.name());
    const qreal borderwidth = borderWidthSpinBox->value();
    setProperty("CSQT_border", borderwidth);
    w->setBorder(pixelsFromPoints(borderwidth), bordercolor);

#ifdef  USE_WIDGET_MUTEX
    widgetLock.unlock();
#endif
    //Must be last to make sure the widgetChanged signal is last
    QuteWidget::applyProperties();
}

void QuteKnob::knobChanged(int value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	auto w = static_cast<QVdial *>(m_widget);
	double normalized = (double) (value - w->minimum())
            / (double) (w->maximum() - w->minimum());
	const double scaledValue = w->mapping().toValue(normalized);
	const double snapped = w->snappedDisplayValue(scaledValue);
	if (snapped != scaledValue) {
		// Native QDial paths (for example its built-in wheel handling) can
		// write a position between steps; put the dial back on the rest step
		// before Qt paints it.
		const double position = w->mapping().toPosition(snapped);
		const int span = w->maximum() - w->minimum();
		const int snappedValue = w->minimum() + qRound(position * span);
		if (snappedValue != value) {
			w->blockSignals(true);
			w->setValue(snappedValue);
			w->blockSignals(false);
		}
	}
	m_value = snapped;
    // setInternalValue(scaledValue);
	setProperty("CSQT_value", m_value);
    m_valueChanged = true;
	QPair<QString, double> channelValue(m_channel, m_value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteKnob::setColor(QColor c) {
    setProperty("CSQT_color", c);
    static_cast<QVdial*>(m_widget)->setColor(c);
}

void QuteKnob::setTextColor(QColor c) {
    setProperty("CSQT_textcolor", c.name());
    static_cast<QVdial*>(m_widget)->setTextColor(c);
}

void QuteKnob::setValueFromDialog() {
    qDebug() << "knob value dialog"
             << m_value
             << property("CSQT_minimum").toDouble()
             << property("CSQT_maximum").toDouble();
    double newvalue = QInputDialog::getDouble(this, tr("Enter New Value"), tr("Value"),
                                              m_value, property("CSQT_minimum").toDouble(),
                                              property("CSQT_maximum").toDouble(), 3);
    setValue(static_cast<QVdial *>(m_widget)->snappedDisplayValue(newvalue));
    emitNewValue(m_value);
}

