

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

#include "qutetext.h"
#include "bundledfonts.h"
#include <QAbstractTextDocumentLayout>
#include <QMessageBox>
#include <QPainter>
#include <QTextDocument>
#include <QTextOption>
#include <math.h>

#define USEFONTPIXELSIZE
using namespace Qt::StringLiterals;

// Qt stylesheet colour with opacity, for the label/display background.
static QString colorWithAlpha(const QColor &color)
{
	return u"rgba(%1,%2,%3,%4%)"_s.arg(color.red())
	        .arg(color.green()).arg(color.blue())
	        .arg(qRound(color.alphaF() * 100.0));
}

// Parse a printf-style format used by a Display widget. Exactly one numeric
// conversion is allowed; %% pairs are literal percent signs. The conversion
// character is returned so the value can be passed to asprintf with the
// correct C type.
static bool parseDisplayFormat(const QString &format, QChar *conversion = nullptr)
{
    if (format.isEmpty())
        return false;
    int conversions = 0;
    for (int i = 0; i < format.size(); ++i) {
        if (format.at(i) != '%')
            continue;
        if (i + 1 < format.size() && format.at(i + 1) == '%') {
            ++i;
            continue;
        }
        if (++conversions > 1)
            return false;
        int j = i + 1;
        while (j < format.size() && u"-+ #0"_s.contains(format.at(j)))
            ++j;
        while (j < format.size() && format.at(j).isDigit())
            ++j;
        if (j < format.size() && format.at(j) == '.') {
            ++j;
            while (j < format.size() && format.at(j).isDigit())
                ++j;
        }
        if (j >= format.size())
            return false;
        const QChar c = format.at(j);
        if (!u"diouxXfFeEgGaA"_s.contains(c))
            return false;
        if (conversion != nullptr)
            *conversion = c;
        i = j;
    }
    return conversions == 1;
}

static QString formatDisplayValue(double value, const QString &format,
                                  QChar conversion)
{
    const QByteArray fmt = format.toUtf8();
    switch (conversion.unicode()) {
    case u'd':
    case u'i':
        return QString::asprintf(fmt.constData(), static_cast<int>(qRound(value)));
    case u'o':
    case u'u':
    case u'x':
    case u'X':
        return QString::asprintf(fmt.constData(),
                                 static_cast<unsigned int>(qRound(value)));
    default:
        return QString::asprintf(fmt.constData(), value);
    }
}

// Resolve a border color property: an explicit QColor, else a colour string
// (as sent at runtime via outvalue). An invalid result means "follow the text
// colour".
static QColor borderColorFromVariant(const QVariant &value)
{
	QColor color = value.value<QColor>();
	if (!color.isValid() && !value.toString().isEmpty()) {
		color = QColor(value.toString());
	}
	return color;
}

// Serialize an explicitly set border color. An unset border color is simply not
// written, so it keeps following the text colour after a reload.
static void writeBorderColorElement(QXmlStreamWriter &s, const QVariant &value)
{
	const QColor color = borderColorFromVariant(value);
	if (!color.isValid())
		return;
	QuteWidget::writeColorElement(s, "bordercolor", color);
}

// QLabel with an optional rotated text layer. The widget geometry is never
// rotated: vertical text uses the fixed rectangle as its bounding box, with the
// text laid out along the height and the line stack across the width.
class QuteTextLabel : public QLabel
{
public:
	enum class Direction { Up, Down };

	explicit QuteTextLabel(QWidget *parent = nullptr) : QLabel(parent)
	{
		m_verticalFont = font();
		m_verticalColor = palette().color(QPalette::WindowText);
	}

	void setVertical(bool vertical)
	{
		if (m_vertical == vertical)
			return;
		m_vertical = vertical;
		update();
	}

	void setVerticalDirection(Direction direction)
	{
		if (m_direction == direction)
			return;
		m_direction = direction;
		update();
	}

	void setVerticalText(const QString &text, Qt::TextFormat format)
	{
		m_verticalText = text;
		m_verticalFormat = format;
		update();
	}

	void setVerticalStyle(const QFont &font, const QColor &color,
	                      int padding, int borderWidth,
	                      Qt::Alignment alignment)
	{
		m_verticalFont = font;
		m_verticalColor = color;
		m_padding = qMax(0, padding);
		m_borderWidth = qMax(0, borderWidth);
		m_verticalAlignment = alignment;
		update();
	}

protected:
	void paintEvent(QPaintEvent *event) override
	{
		// Draw the stylesheet background and border. In vertical mode the QLabel
		// text is empty, so this does not paint any horizontal text.
		QLabel::paintEvent(event);
		if (m_vertical)
			paintVerticalText();
	}

private:
	void paintVerticalText()
	{
		if (m_verticalText.isEmpty())
			return;

		// Padding applies along the reading direction. Across the text (the
		// narrow dimension of a vertical widget) only the border insets the
		// text, so narrow overlay widgets keep a usable line width.
		const int border = m_borderWidth;
		const QRect content = rect().adjusted(border, border + m_padding,
		                                      -border, -(border + m_padding));
		if (content.width() < 1 || content.height() < 1)
			return;

		QTextDocument document;
		document.setDocumentMargin(0);
		document.setDefaultFont(m_verticalFont);
		QTextOption option;
		option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
		option.setAlignment(Qt::AlignLeft);
		document.setDefaultTextOption(option);
		if (m_verticalFormat == Qt::MarkdownText)
			document.setMarkdown(m_verticalText);
		else if (m_verticalFormat == Qt::RichText)
			document.setHtml(m_verticalText);
		else
			document.setPlainText(m_verticalText);

		const qreal availableLength = content.height();
		document.setTextWidth(availableLength);
		const qreal usedLength = qMin<qreal>(document.idealWidth(),
		                                     availableLength);
		const qreal thickness = document.size().height();
		if (usedLength <= 0.0 || thickness <= 0.0)
			return;

		const bool alignTop    = m_verticalAlignment.testFlag(Qt::AlignTop);
		const bool alignBottom = m_verticalAlignment.testFlag(Qt::AlignBottom);
		const bool alignLeft   = m_verticalAlignment.testFlag(Qt::AlignLeft);
		const bool alignRight  = m_verticalAlignment.testFlag(Qt::AlignRight);

		qreal alongOffset = 0.0;
		if (alignBottom && !alignTop)
			alongOffset = availableLength - usedLength;
		else if (!alignTop && !alignBottom)
			alongOffset = (availableLength - usedLength) / 2.0;

		qreal acrossOffset = 0.0;
		if (alignRight && !alignLeft)
			acrossOffset = content.width() - thickness;
		else if (!alignLeft && !alignRight)
			acrossOffset = (content.width() - thickness) / 2.0;

		qreal originX;
		qreal originY;
		if (m_direction == Direction::Down) {
			originX = content.left() + acrossOffset + thickness;
			originY = content.top() + alongOffset;
		} else {
			originX = content.left() + acrossOffset;
			originY = content.top() + alongOffset + usedLength;
		}

		QAbstractTextDocumentLayout::PaintContext context;
		const QColor textColor = m_verticalColor.isValid()
				? m_verticalColor
				: palette().color(QPalette::WindowText);
		context.palette.setColor(QPalette::Text, textColor);

		QPainter painter(this);
		painter.setRenderHint(QPainter::TextAntialiasing, true);
		painter.setRenderHint(QPainter::Antialiasing, true);
		painter.setClipRect(content);
		painter.translate(originX, originY);
		painter.rotate(m_direction == Direction::Down ? 90.0 : -90.0);
		document.documentLayout()->draw(&painter, context);
	}

	bool m_vertical = false;
	Direction m_direction = Direction::Up;
	QString m_verticalText;
	Qt::TextFormat m_verticalFormat = Qt::PlainText;
	QFont m_verticalFont;
	QColor m_verticalColor;
	int m_padding = 0;
	int m_borderWidth = 0;
	Qt::Alignment m_verticalAlignment = Qt::AlignLeft | Qt::AlignTop;
};

QuteText::QuteText(QWidget *parent) : QuteWidget(parent)
{
	m_value = 0.0;
	m_widget = new QuteTextLabel(this);
	static_cast<QLabel*>(m_widget)->setWordWrap (true);
	// A stylesheet padding makes QLabel report a non-zero frameWidth(), which in
	// turn activates its automatic indent (half the width of "x", so proportional
	// to the font size). The old hard-coded QLabel margin did not do that, so
	// turn the auto-indent off to keep the padding as the single, predictable
	// inset. With CSQT_padding == 5 this reproduces the previous look exactly.
	static_cast<QLabel*>(m_widget)->setIndent(0);
	//  static_cast<QLabel*>(m_widget)->setTextFormat(Qt::RichText);
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
    setMouseTracking(true);

    //  canFocus(true);

	//   connect(static_cast<QLabel*>(m_widget), SIGNAL(popUpMenu(QPoint)), this, SLOT(popUpMenu(QPoint)));
	setProperty("CSQT_label", "");
	setProperty("CSQT_alignment", "left");
    setProperty("CSQT_valignment", "top");
    setProperty("CSQT_font", BundledFonts::defaultFamily());
	setProperty("CSQT_fontsize", 12.0);
	setProperty("CSQT_bgcolor", qApp->palette().color(QPalette::Window));
	setProperty("CSQT_bgcolormode", false);
	setProperty("CSQT_color", qApp->palette().color(QPalette::WindowText));
	// An invalid border color means "use the text color".
	setProperty("CSQT_bordercolor", QColor());
	setProperty("CSQT_bordermode", "noborder");
	setProperty("CSQT_borderradius", 1);
	setProperty("CSQT_borderwidth", 1);
	// Space between the (optional) border and the text, in pixels. 5 reproduces
	// the previous hard-coded QLabel margin; the property lets the user tighten
	// or loosen the gap per widget.
	setProperty("CSQT_padding", 5);
	// Display widgets can use a printf-style value format instead of Precision.
	setProperty("CSQT_format", QString());

	m_type = "display";
	m_typeid = QuteWidgetType::DISPLAY;
    m_precision = 3;
    setProperty("CSQT_precision", m_precision);

}

QuteText::~QuteText()
{
}

QuteWidgetType QuteText::getWidgetTypeID() {
    return m_typeid;
}


void QuteText::setValue(double value)
{
	// A label is static text, not a value widget: addressing it through its
	// channel must never change it. To change a label at runtime use a
	// "<name>/<property>" message (e.g. outvalue "<name>/label", "...").
	if (m_typeid == QuteWidgetType::LABEL) {
		return;
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	m_value = value;
    if (!m_displayFormat.isEmpty() && m_displayFormatValid) {
        m_stringValue = formatDisplayValue(value, m_displayFormat,
                                           m_displayFormatConversion);
    } else {
        m_stringValue = QString::number(value, 'f', m_precision);
    }
    m_valueChanged = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteText::setValue(QString value)
{
	// See the double overload: labels are addressable by name/property only.
	if (m_typeid == QuteWidgetType::LABEL) {
		return;
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	//  setText(value);
	m_stringValue = value;
	m_value = value.toDouble();
	m_valueChanged = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteText::setType(QString type)
{
	m_type = type;
	if(type == "label") {
        m_typeid = QuteWidgetType::LABEL;
        // Labels can be locked in place so dragging does not move them.
        if (!property("CSQT_locked").isValid()) {
            setProperty("CSQT_locked", false);
        }
        // "plain" is the historical rendering; Markdown is opt-in per label.
        if (!property("CSQT_textformat").isValid()) {
            setProperty("CSQT_textformat", "plain");
        }
        if (!property("CSQT_textorientation").isValid()) {
            setProperty("CSQT_textorientation", "horizontal");
        }
    }
    else if(type == "display") {
        m_typeid = QuteWidgetType::DISPLAY;
        if (!property("CSQT_bold").isValid()) {
            setProperty("CSQT_bold", false);
        }
        if (!property("CSQT_textorientation").isValid()) {
            setProperty("CSQT_textorientation", "horizontal");
        }
    }
    // The programmatic creation helpers use the short widget names. Keep
    // their real type instead of turning them into UNKNOWN: the property
    // dialogs rely on it to decide which fields to create.
    else if (type == "scroll") {
        m_typeid = QuteWidgetType::SCROLLNUMBER;
    }
    else if (type == "edit") {
        m_typeid = QuteWidgetType::LINEEDIT;
    }
    else if (type == "editnum") {
        m_typeid = QuteWidgetType::SPINBOX;
    }
    else {
        qWarning() << "Unknown text widget: " << type;
        m_typeid = QuteWidgetType::UNKNOWN;
    }

}

void QuteText::setAlignment(QString alignment)
{
    Qt::Alignment align;
	if (alignment == "left") {
		align = Qt::AlignLeft|Qt::AlignTop;
	}
	else if (alignment == "center") {
		align = Qt::AlignHCenter|Qt::AlignTop;
	}
	else if (alignment == "right") {
		align = Qt::AlignRight|Qt::AlignTop;
	}
	else {
		align = Qt::AlignLeft|Qt::AlignTop;
	}
	static_cast<QLabel* >(m_widget)->setAlignment(align);
}

void QuteText::setFont(QString font)
{
	setProperty("CSQT_font", font);
}

void QuteText::setFontSize(int fontSize)
{
	qDebug() << "QuteText::setFontSize(int fontSize) " << fontSize;
	setProperty("CSQT_fontsize", fontSize);
}


void QuteText::setTextColor(QColor color)
{
	// For old format only
    setProperty("CSQT_color", color);
	QPalette palette = m_widget->palette();
    palette.setColor(QPalette::WindowText, color);
	m_widget->setPalette(palette);
}

void QuteText::setBgColor(QColor color)
{
	// For old format only
    setProperty("CSQT_bgcolor", color);
	QPalette palette = m_widget->palette();
    palette.setColor(QPalette::Window, color);
	m_widget->setPalette(palette);
}

void QuteText::setBg(bool bg)
{
	// For old format only
	m_widget->setAutoFillBackground(bg);
}

void QuteText::setBorder(bool border)
{
	if (border)
		static_cast<QFrame*>(m_widget)->setFrameShape(QFrame::Box);
	else
		static_cast<QFrame*>(m_widget)->setFrameShape(QFrame::NoFrame);
}

Qt::TextFormat QuteText::labelTextFormat() const
{
    const QString textFormat = property("CSQT_textformat").toString().trimmed();
    // Markdown only applies to the static label widget. Displays, line edits
    // and scroll numbers keep their existing plain-text rendering.
    if (m_typeid != QuteWidgetType::LABEL
            || textFormat.compare("markdown", Qt::CaseInsensitive) != 0) {
        return Qt::PlainText;
    }
    return Qt::MarkdownText;
}

void QuteText::updateLabelText()
{
    QLabel *label = static_cast<QLabel *>(m_widget);
    auto *textLabel = (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY)
            ? static_cast<QuteTextLabel *>(m_widget) : nullptr;
    const Qt::TextFormat format = labelTextFormat();
    const bool vertical = textLabel != nullptr && textIsVertical();

    if (textLabel != nullptr) {
        if (vertical) {
            // The QLabel text stays empty; the subclass paints the rotated
            // document inside the same fixed rectangle.
            label->setTextFormat(format);
            label->setText(QString());
            textLabel->setVerticalText(m_stringValue, format);
            textLabel->setVertical(true);
        } else {
            textLabel->setVertical(false);
            textLabel->setVerticalText(QString(), Qt::PlainText);
            label->setTextFormat(format);
            label->setText(m_stringValue);
        }
        return;
    }

    label->setTextFormat(format);
    label->setText(m_stringValue);
}

bool QuteText::textIsVertical() const
{
    const QString orientation = property("CSQT_textorientation").toString()
            .trimmed().toLower();
    return orientation == "vertical" || orientation == "vertical-up"
            || orientation == "vertical-down";
}

void QuteText::updateTextOrientation()
{
    if (m_typeid != QuteWidgetType::LABEL && m_typeid != QuteWidgetType::DISPLAY)
        return;

    auto *textLabel = static_cast<QuteTextLabel *>(m_widget);
    const bool vertical = textIsVertical();
    textLabel->setVertical(vertical);
    if (!vertical)
        return;

    const QString orientation = property("CSQT_textorientation").toString()
            .trimmed().toLower();
    textLabel->setVerticalDirection(orientation == "vertical-down"
            ? QuteTextLabel::Direction::Down
            : QuteTextLabel::Direction::Up);

    QFont font(property("CSQT_font").toString());
    font.setPixelSize(qMax(1, qRound(property("CSQT_fontsize").toDouble())));
    font.setBold(property("CSQT_bold").toBool());

    QColor color = property("CSQT_color").value<QColor>();
    if (!isWidgetEnabled())
        color = QuteWidget::disabledColor(color);

    textLabel->setVerticalStyle(font, color,
            property("CSQT_padding").toInt(),
            property("CSQT_borderwidth").toInt(),
            static_cast<QLabel *>(m_widget)->alignment());
}

void QuteText::setText(QString text)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif

	setProperty("CSQT_label", text);
	m_stringValue = text;
	m_valueChanged = true;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	m_widget->blockSignals(true);
    updateLabelText();
	m_widget->blockSignals(false);
}

void QuteText::refreshWidget()
{
	setText(m_stringValue);
	m_valueChanged = false;
}

bool QuteText::applyProperty(const QString &name)
{
	if (name == "CSQT_label") {
		m_stringValue = property("CSQT_label").toString();
		updateLabelText();
		m_value = m_stringValue.toDouble();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_textformat") {
		updateLabelText();
		updateTextOrientation();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_textorientation") {
		updateLabelText();
		updateTextOrientation();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_bold") {
		if (m_type == "display") {
			QFont boldFont = m_widget->font();
			boldFont.setBold(property("CSQT_bold").toBool());
			m_widget->setFont(boldFont);
		}
		updateTextOrientation();
		return true;
	}
	if (name == "CSQT_color") {
		setTextColor(property("CSQT_color").value<QColor>());
		updateTextOrientation();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteText::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
    m_precision = property("CSQT_precision").toInt();
    m_displayFormat = property("CSQT_format").toString();
    m_displayFormatConversion = QChar();
    m_displayFormatValid = parseDisplayFormat(m_displayFormat,
                                              &m_displayFormatConversion);
    m_stringValue = property("CSQT_label").toString();
	m_value = m_stringValue.toDouble();
	m_valueChanged = true;
    updateLabelText();

    Qt::Alignment align;
    QString horizontalAlignment = property("CSQT_alignment").toString();
    QString verticalAlignment = property("CSQT_valignment").toString();

    if(verticalAlignment == "top")
        align = Qt::AlignTop;
    else if(verticalAlignment == "center")
        align = Qt::AlignVCenter;
    else
        align= Qt::AlignBottom;

    if(horizontalAlignment == "left")
        align |= Qt::AlignLeft;
    else if(horizontalAlignment == "center")
        align |= Qt::AlignHCenter;
    else {
        align |= Qt::AlignRight;
    }
	static_cast<QLabel*>(m_widget)->setAlignment(align);
	QColor textColor = property("CSQT_color").value<QColor>();
	setTextColor(textColor);
    int borderWidth = property("CSQT_borderwidth").toInt();
    QString bordermode = property("CSQT_bordermode").toString();
    if(bordermode == "noborder" && borderWidth > 0) {
        setProperty("CSQT_borderwidth", 0);
        borderWidth = 0;
    } else if(bordermode == "border" && borderWidth == 0) {
        setProperty("CSQT_bordermode", "noborder");
    }
    QString borderStyle = borderWidth > 0 ? "solid" : "none";
    // Border color falls back to the text color when not set explicitly.
    QColor borderCol = borderColorFromVariant(property("CSQT_bordercolor"));
    if (!borderCol.isValid()) {
        borderCol = textColor;
    }

    double fontSize = property("CSQT_fontsize").toDouble();

    /*
	while (totalHeight < fontSize + 1) {
        new_fontSize += 2;
        font.setPointSize(new_fontSize);
        // QFont font(property("CSQT_font").toString(), new_fontSize);
		QFontMetricsF fm(font);
        totalHeight = fm.ascent() + fm.descent();
	}
    */

    QString bgstr = property("CSQT_bgcolormode").toBool() ?
        (u"; background-color:"_s
         + colorWithAlpha(property("CSQT_bgcolor").value<QColor>())) :
        QString();

    // Padding only applies to the QLabel-based widgets.
    QString paddingStr;
    if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY
            || m_typeid == QuteWidgetType::SCROLLNUMBER) {
        paddingStr = "; padding:" + QString::number(property("CSQT_padding").toInt()) + "px";
    }

    m_widget->setStyleSheet(
        "QLabel{ font-family:\"" + property("CSQT_font").toString() + "\""
            // + "; font-size: " + QString::number(new_fontSize) + "pt"
            + "; font-size: " + QString::number(fontSize) + "px"
            + bgstr
            + paddingStr
            + "; color:" + textColor.name()
            + "; border-color:" + borderCol.name()
            + "; border-radius:" + QString::number(property("CSQT_borderradius").toInt()) + "px"
            + "; border-width: " + QString::number(borderWidth) + "px"
            + "; border-style: " + borderStyle
            // A stylesheet color would otherwise survive setEnabled(false), so
            // grey the text explicitly for the disabled state.
            + "; } QLabel:disabled { color:" + disabledColor(textColor).name() + "; }");

    // Displays can opt into a bold face. Keep it on the widget font rather than
    // in the stylesheet so a runtime "bold" toggle does not need to rebuild the
    // whole style (and the stylesheet leaves font-weight unspecified).
    if (m_type == "display") {
        QFont boldFont = m_widget->font();
        boldFont.setBold(property("CSQT_bold").toBool());
        m_widget->setFont(boldFont);
    }

    updateTextOrientation();

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

QString QuteText::getWidgetType()
{
	QString type = (m_typeid == QuteWidgetType::LABEL ? "BSBLabel" : "BSBDisplay");
	return type;
}

QString QuteText::getQml()
{
    QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
    widgetLock.lockForWrite();
#endif

    if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY) {

        // check if it has background and border
        bool hasBackground = property("CSQT_bgcolormode").toBool();
        bool hasBorder = (property("CSQT_bordermode").toString() == "border");
        QString color = property("CSQT_color").value<QColor>().name();

        qml += "\n\tRectangle {\n"; // place within rectangle
        qml += QString("\t\tx: %1 * scaleItem.scale\n").arg(x());
        qml += QString("\t\ty: %1  * scaleItem.scale\n").arg(y());
        qml += QString("\t\twidth: %1 * scaleItem.scale\n").arg(width());
        qml += QString("\t\theight: %1 * scaleItem.scale\n").arg(height());
        QColor bg = property("CSQT_bgcolor").value<QColor>();
        QString bgColor = hasBackground
                ? (bg.alpha() < 255 ? bg.name(QColor::HexArgb) : bg.name())
                : u"transparent"_s;
        qml += QString("\t\tcolor: \"%1\"\n").arg(bgColor);
        if (hasBorder) {
            qml += QString("\t\tborder.width: %1\n").arg(QString::number(property("CSQT_borderwidth").toInt()));
            qml += QString("\t\tradius: %1\n").arg(QString::number(property("CSQT_borderradius").toInt()));
            qml += QString("\t\tborder.color: \"%1\"\n").arg(color);
        } else {
            qml += "\n\tborder.width: 0";
        }

        qml += "\n\t\tLabel {\n";

        if (m_type == "display" && !m_channel.isEmpty()) {
            qml += QString("\t\t\tid: "+m_channel + "\n");    // display has a channel ad mark it as ID
        }

        qml += QString("\t\t\tanchors.centerIn: parent\n");
        const QString orientation = property("CSQT_textorientation").toString()
                .trimmed().toLower();
        const bool vertical = (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY)
                && (orientation == "vertical" || orientation == "vertical-up"
                    || orientation == "vertical-down");
        if (vertical) {
            qml += "\t\t\twidth: parent.height\n";
            qml += "\t\t\theight: parent.width\n";
            qml += "\t\t\twrapMode: Text.WordWrap\n";
            qml += QString("\t\t\trotation: %1\n")
                    .arg(orientation == "vertical-down" ? 90 : -90);
            qml += "\t\t\ttransformOrigin: Item.Center\n";
        }
        qml += QString("\t\t\tfont.pixelSize: %1 * scaleItem.scale\n").arg(property("CSQT_fontsize").toString()); // is it OK on ndroid? not pointsize?
        qml += QString("\t\t\ttext: \"%1\"\n").arg(property("CSQT_label").toString());
        qml += QString("\t\t\ttextFormat: Text.%1\n")
                .arg(labelTextFormat() == Qt::MarkdownText
                     ? "MarkdownText" : "PlainText");

        qml += QString("\t\t\tcolor: \"%1\"\n").arg(color);
        qml += QString("\t\tfont.family: \"%1\"\n").arg(property("CSQT_font").toString());
        if (m_type == "display" && property("CSQT_bold").toBool()) {
            qml += "\t\t\tfont.bold: true\n";
        }
        // TODO: alignment
        qml += "\t\t}\n"; // end label
        qml += "\t}\n"; // end rectangle
    }
#ifdef  USE_WIDGET_MUTEX
    widgetLock.unlock();
#endif

    return qml;

}


QString QuteText::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	s.writeTextElement("label", property("CSQT_label").toString());
	s.writeTextElement("alignment", property("CSQT_alignment").toString());
    s.writeTextElement("valignment", property("CSQT_valignment").toString());


	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", QString::number(property("CSQT_fontsize").toInt()));
	if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY) {
		const QString orientation = property("CSQT_textorientation").toString()
				.trimmed().toLower();
		if (!orientation.isEmpty() && orientation != "horizontal")
			s.writeTextElement("textorientation", orientation);
	}
	if (m_typeid != QuteWidgetType::LABEL) // labels have no numeric precision
		s.writeTextElement("precision", QString::number(property("CSQT_precision").toInt()));
	if (m_typeid == QuteWidgetType::DISPLAY)
		s.writeTextElement("format", property("CSQT_format").toString());
	// Displays can opt into a bold face. Omit the element when false so
	// existing files stay unchanged.
	if (m_typeid == QuteWidgetType::DISPLAY && property("CSQT_bold").toBool())
		s.writeTextElement("bold", "true");
	s.writeTextElement("padding", QString::number(property("CSQT_padding").toInt()));
	if (m_typeid == QuteWidgetType::LABEL) {
		// "plain" is the default, so only an explicit Markdown label needs the
		// extra element. This keeps existing files unchanged on save.
		const QString textFormat = property("CSQT_textformat").toString()
				.trimmed().toLower();
		if (!textFormat.isEmpty() && textFormat != "plain")
			s.writeTextElement("textformat", textFormat);
		s.writeTextElement("locked", property("CSQT_locked").toBool() ? "true" : "false");
	}

	QColor color = property("CSQT_color").value<QColor>();
	writeColorElement(s, "color", color);
	color = property("CSQT_bgcolor").value<QColor>();
	s.writeStartElement("bgcolor");
	s.writeAttribute("mode", property("CSQT_bgcolormode").toBool()
	                 ? u"background"_s : u"nobackground"_s);
	s.writeCharacters(color.alpha() < 255 ? color.name(QColor::HexArgb) : color.name());
	s.writeEndElement();

	// Only persist an explicit border color; an absent one means "text color".
	writeBorderColorElement(s, property("CSQT_bordercolor"));
	s.writeTextElement("bordermode", property("CSQT_bordermode").toString());
	s.writeTextElement("borderradius", QString::number(property("CSQT_borderradius").toInt()));
	s.writeTextElement("borderwidth", QString::number(property("CSQT_borderwidth").toInt()));
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

void QuteText::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	// The base dialog keeps its last column stretchable so the controls stay
	// left-aligned. Here whole-row items (the text editor and the property
	// group boxes) span that column, and QGridLayout then reports a much
	// larger minimum width than the controls need: the label dialog grew to
	// 612 px, while its content fits the designed 480 px. Dropping the stretch
	// keeps the cell contents together.
	if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY)
		layout->setColumnStretch(5, 0);
	if (m_typeid == QuteWidgetType::LABEL) {
		dialog->setWindowTitle("Label");
		channelLabel->hide();
		nameLineEdit->hide();
		// Labels never show tooltips, so the description has no effect.
		if (descriptionLabel != nullptr)
			descriptionLabel->hide();
		if (descriptionLineEdit != nullptr)
			descriptionLineEdit->hide();
		// Labels have no channel, so let the Name field use the left column.
		if (widgetGroup != nullptr && widgetNameLabel != nullptr
		        && widgetNameLineEdit != nullptr) {
			auto *groupLayout = qobject_cast<QGridLayout *>(widgetGroup->layout());
			if (groupLayout != nullptr) {
				groupLayout->removeWidget(widgetNameLabel);
				groupLayout->removeWidget(widgetNameLineEdit);
				groupLayout->addWidget(widgetNameLabel, 0, 0,
				                       Qt::AlignRight|Qt::AlignVCenter);
				groupLayout->addWidget(widgetNameLineEdit, 0, 1,
				                       Qt::AlignLeft|Qt::AlignVCenter);
			}
		}
	}
	else if (m_typeid == QuteWidgetType::DISPLAY) {
		dialog->setWindowTitle("Display");
	}

    labelPtrs.clear();
    // Each property group is one row; new properties are appended in order.
    int row = 5;
    precisionSpinBox = nullptr;

    if (m_typeid == QuteWidgetType::DISPLAY) {
        QLabel *formatLabel = new QLabel(tr("Format"), dialog);
        layout->addWidget(formatLabel, 4, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["format"] = formatLabel;
        formatLineEdit = new QLineEdit(dialog);
        formatLineEdit->setPlaceholderText(tr("e.g. %.2f or %.1f dB"));
        formatLineEdit->setToolTip(
                    tr("printf-style format for the displayed value. Leave empty "
                       "to use the Precision setting. Use %% for a literal "
                       "percent sign."));
        formatLineEdit->setText(property("CSQT_format").toString());
        formatLineEdit->setMinimumWidth(160);
        QLabel *precisionLabel = new QLabel(tr("Precision"), dialog);
        labelPtrs["precision"] = precisionLabel;
        precisionSpinBox = new QSpinBox(dialog);
        precisionSpinBox->unsetLocale();
        precisionSpinBox->setValue(property("CSQT_precision").toInt());
        auto *formatRow = new QHBoxLayout;
        formatRow->setContentsMargins(0, 0, 0, 0);
        formatRow->setSpacing(6);
        formatRow->addWidget(formatLineEdit);
        formatRow->addSpacing(12);
        formatRow->addWidget(precisionLabel);
        formatRow->addWidget(precisionSpinBox);
        formatRow->addStretch();
        layout->addLayout(formatRow, 4, 1, 1, 5, Qt::AlignLeft|Qt::AlignVCenter);
    }

	QLabel *label = new QLabel(dialog);
	text = new QTextEdit(dialog);
	text->setAcceptRichText(false);
	text->setText(property("CSQT_label").toString());
    text->setMinimumWidth(320);
    text->setMaximumWidth(8192);
    layout->addWidget(text, row, 0, 1, -1);

    if (m_typeid == QuteWidgetType::DISPLAY) {
        // A display shows incoming values, so it has no editable label text.
        text->hide();
    }

    // ---------------------------------
    ++row;

    // Label only: Text Format (Plain / Markdown)
    if (m_typeid == QuteWidgetType::LABEL) {
        label = new QLabel(tr("Text Format"), dialog);
        layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["textFormat"] = label;

        textFormatComboBox = new QComboBox(dialog);
        textFormatComboBox->setMinimumWidth(110);
        textFormatComboBox->addItem(tr("Plain", "Text format"));
        textFormatComboBox->addItem(tr("Markdown", "Text format"));
        textFormatComboBox->setToolTip(
                    tr("Interpret the label text as plain text or "
                       "GitHub-flavoured Markdown."));
        const QString textFormat = property("CSQT_textformat").toString()
                .trimmed().toLower();
        textFormatComboBox->setCurrentIndex(textFormat == "markdown" ? 1 : 0);
        layout->addWidget(textFormatComboBox, row, 1, 1, 2,
                          Qt::AlignLeft|Qt::AlignVCenter);
        auto updateTextFormatUi = [this](int index) {
            if (QLabel *textLabel = labelPtrs.value("text")) {
                textLabel->setText(index == 1 ? tr("Markdown:") : tr("Text:"));
            }
            if (text != nullptr) {
                text->setPlaceholderText(index == 1
                        ? tr("Markdown source, e.g. **bold**, # Heading, - item")
                        : QString());
            }
        };
        connect(textFormatComboBox, &QComboBox::currentIndexChanged,
                this, updateTextFormatUi);
        updateTextFormatUi(textFormatComboBox->currentIndex());
        row++;
    }

    // --------------------------------------------------------------

    if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY) {
        label = new QLabel(tr("Orientation"), dialog);
        layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["textOrientation"] = label;

        textOrientationComboBox = new QComboBox(dialog);
        textOrientationComboBox->setMinimumWidth(110);
        textOrientationComboBox->addItem(
                    tr("Horizontal", "Text orientation"), "horizontal");
        textOrientationComboBox->addItem(
                    tr("Vertical up", "Text orientation"),
                    "vertical-up");
        textOrientationComboBox->addItem(
                    tr("Vertical down", "Text orientation"),
                    "vertical-down");
        textOrientationComboBox->setToolTip(
                    tr("Rotate the text inside the fixed widget rectangle."));
        const QString orientation = property("CSQT_textorientation").toString().trimmed().toLower();
        int orientationIndex = textOrientationComboBox->findData(orientation);
        if (orientationIndex < 0)
            orientationIndex = 0;
        textOrientationComboBox->setCurrentIndex(orientationIndex);
        layout->addWidget(textOrientationComboBox, row, 1, 1, 4,
                          Qt::AlignLeft|Qt::AlignVCenter);
        row++;
    }

    // --------- Font row ---------------
    label = new QLabel(dialog);
	label->setText(tr("Font"));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    labelPtrs["font"] = label;

    font = new QComboBox(dialog);
    font->setMaximumWidth(200);
    // Give the dropdown enough room for the larger samples.
    font->view()->setMinimumWidth(220);
    // Only the fonts bundled with CsoundQt are offered, so a widget panel looks
    // the same on every platform. Group them by category with separators.
    auto addFamilyGroup = [this](const QStringList &families) {
        if (font->count() > 0) {
            font->insertSeparator(font->count());
        }
        // Use a larger size for the samples so the typefaces are easy to tell apart.
        const int baseSize = font->font().pointSize();
        const int previewSize = baseSize > 0 ? qMax(14, baseSize + 4) : 14;
        for (const QString &family : families) {
            font->addItem(family);
            // Render each entry in its own typeface, like QFontComboBox did.
            QFont preview(family);
            preview.setPointSize(previewSize);
            font->setItemData(font->count() - 1, preview, Qt::FontRole);
        }
    };
    addFamilyGroup(BundledFonts::sansFamilies());
    addFamilyGroup(BundledFonts::serifFamilies());
    addFamilyGroup(BundledFonts::monoFamilies());
    // Also preview the selected family in the closed combo box.
    connect(font, &QComboBox::currentTextChanged, this, [this](const QString &family) {
        if (family.isEmpty()) {
            return;
        }
        QFont preview(family);
        if (font->font().pointSize() > 0) {
            preview.setPointSize(font->font().pointSize());
        }
        font->setFont(preview);
    });
    fontSize = new QSpinBox(dialog);
    fontSize->unsetLocale();
	fontSize->setMaximum(999); // allow also very big fonts

    // Keep the size field right next to the font family, regardless of the
    // grid's label-column widths.
    auto *fontRow = new QHBoxLayout;
    fontRow->setContentsMargins(0, 0, 0, 0);
    fontRow->setSpacing(6);
    fontRow->addWidget(font);
    fontRow->addWidget(fontSize);

    if (m_typeid == QuteWidgetType::DISPLAY) {
        boldCheckBox = new QCheckBox(tr("Bold"), dialog);
        boldCheckBox->setToolTip(tr("Draw the display text with a bold face."));
        boldCheckBox->setChecked(property("CSQT_bold").toBool());
        fontRow->addWidget(boldCheckBox);
    }

    fontRow->addStretch();
    layout->addLayout(fontRow, row, 1, 1, 3, Qt::AlignLeft|Qt::AlignVCenter);

    // ---------------------
    ++row;

    label = new QLabel(dialog);
    label->setText(tr("Text"));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    labelPtrs["textColor"] = label;

    textColor = new SelectColorButton(dialog);
    bg = new QCheckBox("Background", dialog);
    bgColor = new SelectColorButton(dialog);
    bgColor->setAlphaEnabled(true);
    bgColor->setToolTip(tr("Background colour. Its alpha sets the opacity."));

    auto *foregroundRow = new QHBoxLayout;
    foregroundRow->setContentsMargins(0, 0, 0, 0);
    foregroundRow->setSpacing(6);
    foregroundRow->addWidget(textColor);
    foregroundRow->addSpacing(16);
    foregroundRow->addWidget(bg);
    foregroundRow->addWidget(bgColor);
    foregroundRow->addStretch();
    layout->addLayout(foregroundRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);

    // -------------------------------------------
    ++row;

    // Precision only makes sense for numeric widgets; displays already have
    // it next to their Format field.
    if (m_typeid != QuteWidgetType::LABEL && m_typeid != QuteWidgetType::DISPLAY) {
        label = new QLabel(tr("Precision"), dialog);
        layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["precision"] = label;
        precisionSpinBox = new QSpinBox(dialog);
        precisionSpinBox->unsetLocale();
        precisionSpinBox->setValue(property("CSQT_precision").toInt());
        layout->addWidget(precisionSpinBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
    }

    if (formatLineEdit != nullptr) {
        const auto refreshPrecision = [this]() {
            if (precisionSpinBox == nullptr)
                return;
            const QString fmt = formatLineEdit->text();
            QChar conversion;
            const bool useFormat = !fmt.trimmed().isEmpty()
                    && parseDisplayFormat(fmt, &conversion);
            precisionSpinBox->setEnabled(!useFormat);
            if (QLabel *precisionLabel = labelPtrs.value("precision"))
                precisionLabel->setEnabled(!useFormat);
        };
        connect(formatLineEdit, &QLineEdit::editingFinished, this,
                [this, refreshPrecision]() {
            const QString fmt = formatLineEdit->text();
            QChar conversion;
            const bool empty = fmt.trimmed().isEmpty();
            const bool valid = empty || parseDisplayFormat(fmt, &conversion);
            formatLineEdit->setStyleSheet(valid ? QString()
                                                : u"color: red;"_s);
            if (!valid) {
                QMessageBox::warning(
                            dialog, tr("Invalid format"),
                            tr("The format must contain exactly one numeric "
                               "conversion, for example %.2f, %d or %.1f dB. "
                               "Use %% for a literal percent sign."));
            }
            refreshPrecision();
        });
        const QString initialFormat = formatLineEdit->text();
        QChar conversion;
        if (!initialFormat.trimmed().isEmpty()
                && !parseDisplayFormat(initialFormat, &conversion)) {
            formatLineEdit->setStyleSheet(u"color: red;"_s);
        }
        refreshPrecision();
    }

    // Precision and border each occupy their own row.
    ++row;

    label = new QLabel(tr("Border"), dialog);
    label->setToolTip(tr("Colour of the border. Defaults to the foreground when not set."));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    labelPtrs["borderColor"] = label;
    borderColor = new SelectColorButton(dialog);
    {
        QColor storedBorder = property("CSQT_bordercolor").value<QColor>();
        m_borderColorSet = storedBorder.isValid();
    }
    // While the border color is unset it follows the text color.
    connect(textColor, &SelectColorButton::clicked, this, [this]() {
        if (!m_borderColorSet) {
            borderColor->setColor(textColor->getColor());
        }
    });
    connect(borderColor, &SelectColorButton::clicked, this, [this]() {
        m_borderColorSet = true;
    });

    QLabel *borderWidthLabel = new QLabel(tr("Width"), dialog);
    labelPtrs["borderWidth"] = borderWidthLabel;
    borderWidth = new QSpinBox(dialog);
    borderWidth->unsetLocale();
    borderWidth->setMinimum(0);
    borderWidth->setMaximumWidth(52);
    borderWidth->setToolTip(tr("Border width in pixels. Set to 0 to hide the border."));
    QLabel *borderRadiusLabel = new QLabel(tr("Radius"), dialog);
    labelPtrs["borderRadius"] = borderRadiusLabel;
    borderRadius = new QSpinBox(dialog);
    borderRadius->unsetLocale();
    borderRadius->setMaximumWidth(52);
    auto *borderRow = new QHBoxLayout;
    borderRow->setContentsMargins(0, 0, 0, 0);
    borderRow->setSpacing(6);
    borderRow->addWidget(borderColor);
    borderRow->addSpacing(10);
    borderRow->addWidget(borderWidthLabel);
    borderRow->addWidget(borderWidth);
    borderRow->addSpacing(10);
    borderRow->addWidget(borderRadiusLabel);
    borderRow->addWidget(borderRadius);
    borderRow->addStretch();
    layout->addLayout(borderRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);
    ++row;

    {
        QLabel *borderLabel = labelPtrs.value("borderColor");
        const QString borderTip = tr("Colour of the border. A border is shown "
                                     "only when the width is greater than 0.");
        if (borderLabel != nullptr)
            borderLabel->setToolTip(borderTip);
        borderColor->setToolTip(borderTip);
        auto updateBorderColorState = [this, borderLabel](int width) {
            borderColor->setEnabled(width > 0);
            if (borderLabel != nullptr)
                borderLabel->setEnabled(width > 0);
        };
        connect(borderWidth, QOverload<int>::of(&QSpinBox::valueChanged),
                this, updateBorderColorState);
        updateBorderColorState(borderWidth->value());
    }

    label = new QLabel(dialog);
    label->setText(tr("Align"));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    labelPtrs["alignment"] = label;

    alignment = new QComboBox(dialog);
	alignment->addItem(tr("Left", "Alignment"));
	alignment->addItem(tr("Center", "Alignment"));
	alignment->addItem(tr("Right", "Alignment"));
	alignment->setMinimumWidth(100);

    vertAlignmentComboBox = new QComboBox(dialog);
    vertAlignmentComboBox->addItem(tr("Top", "Alignment"));
    vertAlignmentComboBox->addItem(tr("Center", "Alignment"));
    vertAlignmentComboBox->addItem(tr("Bottom", "Alignment"));
    vertAlignmentComboBox->setMinimumWidth(100);

    auto *alignRow = new QHBoxLayout;
    alignRow->setContentsMargins(0, 0, 0, 0);
    alignRow->setSpacing(6);
    alignRow->addWidget(alignment);
    alignRow->addSpacing(6);
    alignRow->addWidget(vertAlignmentComboBox);
    alignRow->addStretch();
    layout->addLayout(alignRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);

    // ---------------------------------
    ++row;

    if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY
            || m_typeid == QuteWidgetType::SCROLLNUMBER) {
        label = new QLabel(dialog);
        label->setText(tr("Padding"));
        label->setToolTip(tr("Space between the border and the text, in pixels."));
        layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["padding"] = label;

        paddingSpinBox = new QSpinBox(dialog);
        paddingSpinBox->unsetLocale();
        paddingSpinBox->setRange(0, 999);
        paddingSpinBox->setValue(property("CSQT_padding").toInt());
        layout->addWidget(paddingSpinBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
        ++row;
    }

    if (m_typeid == QuteWidgetType::LABEL) {
        lockedCheckBox = new QCheckBox(tr("Locked"), dialog);
        lockedCheckBox->setToolTip(tr("Lock the label in place so it cannot be dragged."));
        lockedCheckBox->setChecked(property("CSQT_locked").toBool());
        if (auto *geometryGrid = qobject_cast<QGridLayout *>(geometryGroup->layout())) {
            geometryGrid->addWidget(lockedCheckBox, 0, 5,
                                    Qt::AlignLeft|Qt::AlignVCenter);
            geometryGrid->setColumnStretch(5, 0);
            geometryGrid->setColumnStretch(6, 1);
        } else {
            layout->addWidget(lockedCheckBox, row, 1, 1, 2,
                              Qt::AlignLeft|Qt::AlignVCenter);
            ++row;
        }
    }

    // connect(bgColor, SIGNAL(released()), this, SLOT(selectBgColor()));
    // Let subclasses caption the colour buttons before the initial colours are
    // painted: captioned buttons use an icon swatch, uncaptioned ones fill the
    // whole button.
    configureColorButtons();
    {
        const int colorWidth = bgColor->sizeHint().width();
        textColor->setFixedWidth(colorWidth);
        bgColor->setFixedWidth(colorWidth);
        borderColor->setFixedWidth(colorWidth);
    }
    textColor->setColor(property("CSQT_color").value<QColor>());
    bgColor->setColor(property("CSQT_bgcolor").value<QColor>());
    {
        QColor storedBorder = property("CSQT_bordercolor").value<QColor>();
        borderColor->setColor(m_borderColorSet ? storedBorder
                                               : textColor->getColor());
    }
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

    bg->setChecked(property("CSQT_bgcolormode").toBool());
    font->setCurrentText(BundledFonts::resolveFamily(property("CSQT_font").toString()));
	fontSize->setValue(property("CSQT_fontsize").toInt());
	borderRadius->setValue(property("CSQT_borderradius").toInt());
	borderWidth->setValue(property("CSQT_borderwidth").toInt());

    QString currentAlignment = property("CSQT_alignment").toString();
    if (currentAlignment == "left")
        alignment->setCurrentIndex(0);
    else if (currentAlignment == "center")
        alignment->setCurrentIndex(1);
    else if (currentAlignment == "right")
        alignment->setCurrentIndex(2);
    else {
        qDebug() << "QuteText. Unknown alignment, setting to left";
        alignment->setCurrentIndex(0);
    }

    currentAlignment = property("CSQT_valignment").toString();
    if (currentAlignment == "top")
        vertAlignmentComboBox->setCurrentIndex(0);
    else if (currentAlignment == "center")
        vertAlignmentComboBox->setCurrentIndex(1);
    else if(currentAlignment == "bottom")
        vertAlignmentComboBox->setCurrentIndex(2);
    else
        vertAlignmentComboBox->setCurrentIndex(0);

}

void QuteText::applyProperties()
{
	setProperty("CSQT_label", text->toPlainText());
    if (textFormatComboBox != nullptr) {
        setProperty("CSQT_textformat",
                    textFormatComboBox->currentIndex() == 1 ? "markdown" : "plain");
    }
    if (textOrientationComboBox != nullptr) {
        setProperty("CSQT_textorientation",
                    textOrientationComboBox->currentData().toString());
    }

    switch (alignment->currentIndex()) {
	case 0:
		setProperty("CSQT_alignment", "left");
		break;
	case 1:
		setProperty("CSQT_alignment", "center");
		break;
	case 2:
		setProperty("CSQT_alignment", "right");
		break;
	default:
		setProperty("CSQT_alignment", "");
	}

    switch (vertAlignmentComboBox->currentIndex()) {
    case 0:
        setProperty("CSQT_valignment", "top");
        break;
    case 1:
        setProperty("CSQT_valignment", "center");
        break;
    case 2:
        setProperty("CSQT_valignment", "bottom");
        break;
    default:
        setProperty("CSQT_valignment", "");
    }

    setProperty("CSQT_font", font->currentText());
	setProperty("CSQT_fontsize", fontSize->value());
    if (boldCheckBox != nullptr) {
        setProperty("CSQT_bold", boldCheckBox->isChecked());
    }
    setProperty("CSQT_bgcolor", bgColor->getColor());
    setProperty("CSQT_bgcolormode", bg->isChecked());
    // setProperty("CSQT_color", textColor->palette().color(QPalette::Window));
    setProperty("CSQT_color", textColor->getColor());
    // Invalid when unset, so the border follows the text color.
    setProperty("CSQT_bordercolor",
                (m_borderColorSet && borderColor) ? borderColor->getColor() : QColor());
    setProperty("CSQT_bordermode", borderWidth->value() > 0);
    setProperty("CSQT_borderradius", borderRadius->value());
	setProperty("CSQT_borderwidth", borderWidth->value());
    if (precisionSpinBox) {
        m_precision = precisionSpinBox->value();
        setProperty("CSQT_precision", m_precision);
    }
    if (formatLineEdit != nullptr) {
        const QString fmt = formatLineEdit->text();
        QChar conversion;
        const bool empty = fmt.trimmed().isEmpty();
        const bool valid = empty || parseDisplayFormat(fmt, &conversion);
        // An invalid format falls back to the Precision setting.
        setProperty("CSQT_format", valid ? fmt : QString());
    }
    if (paddingSpinBox) {
        setProperty("CSQT_padding", paddingSpinBox->value());
    }
    if (lockedCheckBox) {
        setProperty("CSQT_locked", lockedCheckBox->isChecked());
    }

	QuteWidget::applyProperties();  //Must be last to make sure the widgetChanged signal is last
}


/* -----------------------------------------------------------------*/
/*               QuteLineEdit class                                 */
/* -----------------------------------------------------------------*/

QuteLineEdit::QuteLineEdit(QWidget* parent) : QuteText(parent)
{
	delete m_widget; //delete widget created by parent constructor
	m_widget = new QLineEdit(this);
	static_cast<QLineEdit *>(m_widget)->setPlaceholderText(u"Type here"_s);
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
	connect(static_cast<QLineEdit*>(m_widget), SIGNAL(textEdited(QString)),
			this, SLOT(textEdited(QString)));
	// Apply on Enter only (used when CSQT_instant is false). Focus loss must not
	// apply, otherwise Escape-to-canvas would commit the edit.
	connect(static_cast<QLineEdit*>(m_widget), SIGNAL(returnPressed()),
			this, SLOT(applyText()));
	// Escape is intercepted to move focus to the canvas without applying.
	m_widget->installEventFilter(this);
	//   connect(static_cast<QLineEdit*>(m_widget), SIGNAL(popUpMenu(QPoint)), this, SLOT(popUpMenu(QPoint)));
	m_type = "edit";
	m_typeid = QuteWidgetType::LINEEDIT;

	// When true (default) every keystroke is reported to the channel, which was
	// the behaviour before this option existed. When false, only Enter applies.
	setProperty("CSQT_instant", true);

	// Border support. Default width/radius 0 keeps the previous borderless,
	// square look; the user can raise them in the properties dialog.
	setProperty("CSQT_bordermode", "noborder");
	setProperty("CSQT_borderradius", 0);
	setProperty("CSQT_borderwidth", 0);

    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
    setMouseTracking(true);

    m_widget->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setAttribute(Qt::WA_TransparentForMouseEvents, false);

}

QuteLineEdit::~QuteLineEdit()
{
}

QuteWidgetType QuteLineEdit::getWidgetTypeID() { return QuteWidgetType::LINEEDIT; }


void QuteLineEdit::setText(QString text)
{
	setProperty("CSQT_label", text);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	// m_stringValue is the applied value (reported to the channel and returned by
	// getValue()/getStringValue()), so keep it in sync with the displayed text.
	m_stringValue = text;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	int cursorPos = static_cast<QLineEdit*>(m_widget)->cursorPosition();
	m_widget->blockSignals(true);
	static_cast<QLineEdit*>(m_widget)->setText(text);
	m_widget->blockSignals(false);
	static_cast<QLineEdit*>(m_widget)->setCursorPosition(cursorPos);
}

QString QuteLineEdit::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	// Persist the applied value, not a live edit that has not been committed.
	s.writeTextElement("label",  m_stringValue);
	s.writeTextElement("instant", property("CSQT_instant").toBool() ? "true" : "false");
	s.writeTextElement("alignment", property("CSQT_alignment").toString());

	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", QString::number(property("CSQT_fontsize").toInt()));
	s.writeTextElement("precision", QString::number(property("CSQT_precision").toInt()));

	QColor color = m_widget->palette().color(QPalette::WindowText);
	writeColorElement(s, "color", color);
	color = m_widget->palette().color(QPalette::Window);
	writeColorElement(s, "bgcolor", color,
	                  m_widget->autoFillBackground()? "background":"nobackground");

	s.writeTextElement("background", m_widget->autoFillBackground()? "background":"nobackground");
	writeBorderColorElement(s, property("CSQT_bordercolor"));
	s.writeTextElement("bordermode", property("CSQT_borderwidth").toInt() > 0 ? "border" : "noborder");
	s.writeTextElement("borderradius", QString::number(property("CSQT_borderradius").toInt()));
	s.writeTextElement("borderwidth", QString::number(property("CSQT_borderwidth").toInt()));
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteLineEdit::getWidgetType()
{
	return QString("BSBLineEdit");
}

QString QuteLineEdit::getStringValue()
{
	// Return the applied value, not the (possibly unapplied) live edit, so that
	// every channel query sees only what the user committed.
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QString stringValue = m_stringValue;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return stringValue;
}

double QuteLineEdit::getValue()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	double value = m_stringValue.toDouble();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return value;
}

bool QuteLineEdit::applyProperty(const QString &name)
{
	if (name == "CSQT_label") {
		m_stringValue = property("CSQT_label").toString();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_color") {
		setTextColor(property("CSQT_color").value<QColor>());
		return true;
	}
	if (name == "CSQT_instant") {
		// Behaviour is read directly from the property in textEdited(), so there
		// is nothing to push to the live widget. Handling it here avoids falling
		// back to a full applyInternalProperties() for a runtime message.
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteLineEdit::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	//  qDebug() << "QuteLineEdit::applyInternalProperties()";

	//  static_cast<QLineEdit*>(m_widget)->setText(property("CSQT_label").toString());
	m_stringValue = property("CSQT_label").toString();
	m_valueChanged = true;
	Qt::Alignment align;

	QString alignText = property("CSQT_alignment").toString();
	if (alignText == "left") {
		align = Qt::AlignLeft|Qt::AlignVCenter;
	}
	else if (alignText == "center") {
		align = Qt::AlignHCenter|Qt::AlignVCenter;
	}
	else if (alignText == "right") {
		align = Qt::AlignRight|Qt::AlignVCenter;
	}
	static_cast<QLineEdit*>(m_widget)->setAlignment(align);
	QColor textColor = property("CSQT_color").value<QColor>();
	setTextColor(textColor);
	int borderWidth = property("CSQT_borderwidth").toInt();
	int borderRadius = property("CSQT_borderradius").toInt();
	QString borderStyle = borderWidth > 0 ? "solid" : "none";
	// Border color falls back to the text color when not set explicitly.
	QColor borderCol = borderColorFromVariant(property("CSQT_bordercolor"));
	if (!borderCol.isValid()) {
		borderCol = textColor;
	}

	double fontSize = property("CSQT_fontsize").toDouble();

#ifdef USEFONTPIXELSIZE
    m_widget->setStyleSheet("QLineEdit { font-family:\"" + property("CSQT_font").toString()
                            + "\"; font-size: " + QString::number(fontSize) + "px"
                            + (property("CSQT_bgcolormode").toBool() ?
                                   QString("; background-color:") + property("CSQT_bgcolor").value<QColor>().name() : QString("; "))
                            + "; color:" + textColor.name()
                            + "; border-color:" + borderCol.name()
                            + "; border-radius:" + QString::number(borderRadius) + "px"
                            + "; border-width:" + QString::number(borderWidth) + "px"
                            + "; border-style: " + borderStyle
                            + "; } QLineEdit:disabled { color:" + disabledColor(textColor).name() + "; }");
#else
    int new_fontSize = 0;
    int totalHeight = 0;
	while (totalHeight < fontSize + 1) {
		new_fontSize++;
		QFont font(property("CSQT_font").toString(), new_fontSize);
		QFontMetricsF fm(font);
		totalHeight = fm.ascent() + fm.descent();
	}

	m_widget->setStyleSheet("QLineEdit { font-family:\"" + property("CSQT_font").toString()
							+ "\"; font-size: " + QString::number(new_fontSize)  + "pt"
							+ (property("CSQT_bgcolormode").toBool() ?
								   QString("; background-color:") + property("CSQT_bgcolor").value<QColor>().name() : QString("; "))
							+ "; color:" + textColor.name()
							+ "; border-color:" + borderCol.name()
							+ "; border-radius:" + QString::number(borderRadius) + "px"
							+ "; border-width:" + QString::number(borderWidth) + "px"
							+ "; border-style: " + borderStyle
							// A stylesheet color would otherwise survive setEnabled(false).
							+ "; } QLineEdit:disabled { color:" + disabledColor(textColor).name() + "; }");
#endif
	//  qDebug() << "QuteLineEdit::applyInternalProperties() sylesheet" <<  m_widget->styleSheet();
}

void QuteLineEdit::dropEvent(QDropEvent *event)
{
	qDebug("QuteLineEdit::dropEvent");
	QWidget::dropEvent(event);
}

void QuteLineEdit::createPropertiesDialog()
{
	QuteText::createPropertiesDialog();
	dialog->setWindowTitle("Line Edit");
	//  fontSize->hide();
	//  font->hide();
	//  border->hide();
	//  bg->hide();
	//  textColor->hide();
	//  bgColor->hide();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	text->setText(property("CSQT_label").toString());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	// Two lines are enough for a single-line edit value.
	text->setFixedHeight(text->fontMetrics().lineSpacing() * 2
	                     + 2 * text->frameWidth() + 8);

	// A line edit has no numeric value; precision does not apply.
	if (precisionSpinBox != nullptr) {
		precisionSpinBox->hide();
		if (QLabel *precisionLabel = labelPtrs.value("precision"))
			precisionLabel->hide();
	}

	instantCheckBox = new QCheckBox(tr("Instant"), dialog);
	instantCheckBox->setToolTip(tr("Report every keystroke to the channel. When "
								   "unchecked, the text is reported only when Enter "
								   "is pressed; Escape leaves the edited text without "
								   "applying it."));
	instantCheckBox->setChecked(property("CSQT_instant").toBool());

	// QuteText's last row for a line edit is the vertical alignment (row 11).
	int row = 12;
	layout->addWidget(instantCheckBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	++row;
}

void QuteLineEdit::applyProperties()
{
	setProperty("CSQT_instant", instantCheckBox != nullptr && instantCheckBox->isChecked());
	QuteText::applyProperties();  //Must be last to make sure the widgetChanged signal is last
}

void QuteLineEdit::textEdited(QString text)
{
	if (!property("CSQT_instant").toBool()) {
		// Non-instant mode: the live edit stays in the QLineEdit but is not
		// stored as the applied value and is not reported to the channel. It is
		// committed later by applyText() (Enter).
		return;
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	m_stringValue = text;
	m_valueChanged = true;
	QPair<QString, QString> channelValue(m_channel, m_stringValue);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteLineEdit::applyText()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	m_stringValue = static_cast<QLineEdit *>(m_widget)->text();
	m_valueChanged = true;
	QPair<QString, QString> channelValue(m_channel, m_stringValue);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteLineEdit::escapePressed()
{
	// Leave the edited text in place (not reverted), just move focus to the
	// canvas. Since no newValue() is emitted, the change is not applied.
	parentWidget()->setFocus(Qt::OtherFocusReason);
}

bool QuteLineEdit::eventFilter(QObject *obj, QEvent *event)
{
	if (obj == m_widget && event->type() == QEvent::KeyPress) {
		QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
		if (keyEvent->key() == Qt::Key_Escape) {
			escapePressed();
			return true; // Consume: do not propagate to Csound as key 27
		}
	}
	return QuteText::eventFilter(obj, event);
}

/* -----------------------------------------------------------------*/
/*               QuteScrollNumber class                             */
/* -----------------------------------------------------------------*/

QuteScrollNumber::
QuteScrollNumber(QWidget* parent) : QuteText(parent)
{
	delete m_widget; //delete widget created by parent constructor
	m_widget = new ScrollNumberWidget(this);
    auto w = static_cast<ScrollNumberWidget*>(m_widget);
    // The padding property (from the label widget) provides the text inset;
    // no extra QLabel margin, otherwise padding would be applied twice.
    w->setMargin(0);
    // Scroll numbers take keyboard focus during performance.
    w->setFocusPolicy(Qt::StrongFocus);

	//  connect(static_cast<ScrollNumberWidget*>(m_widget), SIGNAL(popUpMenu(QPoint)), this, SLOT(popUpMenu(QPoint)));
    connect(w, SIGNAL(addValue(double)),
            this, SLOT(addValue(double)));
    connect(w, SIGNAL(setValue(double)),
            this, SLOT(setValueFromWidget(double)));
    connect(w, SIGNAL(doubleClick()),
            this, SLOT(setValueFromDialog()));

	m_type = "scroll";
	m_typeid = QuteWidgetType::SCROLLNUMBER;

	setProperty("CSQT_value", (double) 0.0);
	setProperty("CSQT_resolution", (double) 0.1);
	setProperty("CSQT_minimum",(double)  -9999999.0);
	setProperty("CSQT_maximum", (double) 9999999.0);
	setProperty("CSQT_randomizable", false);
	setProperty("CSQT_randomizableGroup", 0);
	setProperty("CSQT_mouseControl", "continuous");
	setProperty("CSQT_mouseControlAct", "jump");

	// Defaults for new scroll numbers.
	setProperty("CSQT_fontsize", 12.0);
	setProperty("CSQT_borderradius", 7);
	setProperty("CSQT_borderwidth", 2);
	setProperty("CSQT_bordermode", "border");
	setProperty("CSQT_bgcolormode", true);
	setProperty("CSQT_bgcolor", QColor("#eff0f1"));
	setProperty("CSQT_color", QColor("#34393a"));
	setProperty("CSQT_bordercolor", QColor("#aebdc2"));
	setProperty("CSQT_padding", 4);
	// Optional triangle prefix at the left edge, as a Max/MSP number box has.
	setProperty("CSQT_showTriangle", false);
	setProperty("CSQT_prefixBaseline", 0);
	setProperty("CSQT_prefixVSize", 80);
	setProperty("CSQT_prefixHSize", 68);

	setProperty("CSQT_label", QVariant()); // Remove this property which is part of parent class.
	setProperty("CSQT_precision", QVariant()); // Remove this property which is part of parent class.
	m_places = 2;
	m_min = -9999999.0;
	m_max = 9999999.0;
}

QuteScrollNumber::~QuteScrollNumber()
{
}


QuteWidgetType QuteScrollNumber::getWidgetTypeID() { return QuteWidgetType::SCROLLNUMBER; }

void ScrollNumberWidget::paintEvent(QPaintEvent *event)
{
	// Let QLabel draw the stylesheet background, border and value text, then
	// add the optional triangle prefix in the space reserved for it.
	QLabel::paintEvent(event);
	if (!m_triangleVisible)
		return;

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	QColor color = palette().color(QPalette::WindowText);
	if (!isEnabled())
		color = QuteWidget::disabledColor(color);
	painter.setPen(Qt::NoPen);
	painter.setBrush(color);

	const int usableHeight = rect().height() - 2 * (m_triangleBorder + 1);
	const int height = qMin(triangleHeight(), usableHeight);
	if (height < 2)
		return;
	const int width = qMax(2, qRound(height * 0.8660254037844386
	                                 * (m_triangleHSize / 100.0)));
	const qreal left = rect().left() + m_triangleBorder + m_trianglePadding;
	qreal top = rect().center().y() - height / 2.0 - m_triangleBaseline;
	// Keep the triangle inside the widget even for large baseline offsets.
	const qreal minTop = rect().top() + m_triangleBorder + 1;
	const qreal maxTop = rect().bottom() - m_triangleBorder - 1 - height;
	top = qBound(minTop, top, maxTop);
	QPolygonF triangle;
	triangle << QPointF(left, top)
	         << QPointF(left, top + height)
	         << QPointF(left + width, top + height / 2.0);
	painter.drawPolygon(triangle);
}

void QuteScrollNumber::applyTriangleStyle()
{
	auto *w = static_cast<ScrollNumberWidget*>(m_widget);
	const bool visible = property("CSQT_showTriangle").toBool();
	const int fontSize = qMax(1, qRound(property("CSQT_fontsize").toDouble()));
	const int borderWidth = qMax(0, property("CSQT_borderwidth").toInt());
	const int padding = qMax(0, property("CSQT_padding").toInt());
	const int baseline = property("CSQT_prefixBaseline").toInt();
	const int vSize = property("CSQT_prefixVSize").toInt();
	const int hSize = property("CSQT_prefixHSize").toInt();
	w->setTriangle(visible, fontSize, borderWidth, padding,
	               baseline, vSize, hSize);

	if (visible) {
		// The base class only emits the shorthand "padding" rule. Appending a
		// per-side rule for the same selector lets the text start after the
		// triangle without changing the other three sides.
		w->setStyleSheet(w->styleSheet()
		                 + "QLabel { padding-left: "
		                 + QString::number(padding + w->triangleExtraWidth())
		                 + "px; }");
	}
}



void QuteScrollNumber::setResolution(double resolution)
{
	//  qDebug() << "QuteScrollNumber::setResolution " << resolution;
	static_cast<ScrollNumberWidget*>(m_widget)->setResolution(resolution);
	int i;
	for (i = 0; i < 8; i++) {
		//     Check for used decimal places.
		if ((resolution * pow(10, i)) == (int) (resolution * pow(10,i)) )
			break;
	}
	m_places = i;
}

void QuteScrollNumber::setTextAlignment(int alignment)
{
	//   qDebug("QuteText::setAlignment %i", alignment);
	Qt::Alignment align;
	switch (alignment) {
	case 0:
		align = Qt::AlignLeft|Qt::AlignTop;
		break;
	case 1:
		align = Qt::AlignHCenter|Qt::AlignTop;
		break;
	case 2:
		align = Qt::AlignRight|Qt::AlignTop;
		break;
	default:
		align = Qt::AlignLeft|Qt::AlignTop;
	}
	static_cast<ScrollNumberWidget*>(m_widget)->setAlignment(align);
}

QString QuteScrollNumber::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	s.writeTextElement("alignment", property("CSQT_alignment").toString());
	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", QString::number(property("CSQT_fontsize").toInt()));

	QColor color = property("CSQT_color").value<QColor>();
	writeColorElement(s, "color", color);
	color = property("CSQT_bgcolor").value<QColor>();
	writeColorElement(s, "bgcolor", color,
	                  property("CSQT_bgcolormode").toBool()? "background":"nobackground");

	s.writeTextElement("value", QString::number(m_value, 'f', 8));
	s.writeTextElement("resolution", QString::number(property("CSQT_resolution").toDouble(), 'f', 8));
	s.writeTextElement("minimum", QString::number(property("CSQT_minimum").toDouble(), 'f', 8));
	s.writeTextElement("maximum", QString::number(property("CSQT_maximum").toDouble(), 'f', 8));
	writeBorderColorElement(s, property("CSQT_bordercolor"));
	s.writeTextElement("bordermode", property("CSQT_bordermode").toString());
	s.writeTextElement("borderradius", QString::number(property("CSQT_borderradius").toInt()));
	s.writeTextElement("borderwidth", QString::number(property("CSQT_borderwidth").toInt()));
	s.writeTextElement("padding", QString::number(property("CSQT_padding").toInt()));
	if (property("CSQT_showTriangle").toBool()) {
		// Off by default, so only write the prefix settings when enabled.
		s.writeTextElement("showTriangle", "true");
		s.writeTextElement("prefixBaseline", QString::number(property("CSQT_prefixBaseline").toInt()));
		s.writeTextElement("prefixVSize", QString::number(property("CSQT_prefixVSize").toInt()));
		s.writeTextElement("prefixHSize", QString::number(property("CSQT_prefixHSize").toInt()));
	}
	s.writeStartElement("randomizable");
	s.writeAttribute("group", QString::number(property("CSQT_randomizableGroup").toInt()));
	s.writeCharacters(property("CSQT_randomizable").toBool() ? "true": "false");
	s.writeEndElement();
	s.writeStartElement("mouseControl");
	s.writeAttribute("act", property("CSQT_mouseControl").toString());
	s.writeEndElement();

	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteScrollNumber::getWidgetType()
{
	return QString("BSBScrollNumber");
}

//QString QuteScrollNumber::getStringValue()
//{
//#ifdef  USE_WIDGET_MUTEX
//  widgetLock.lockForRead();
//#endif
//  QString string = static_cast<ScrollNumberWidget *>(m_widget)->text();
//#ifdef  USE_WIDGET_MUTEX
//  widgetLock.unlock();
//#endif
//  return string;
//}

//double QuteScrollNumber::getValue()
//{
//  return QuteText::getValue();
//}

void QuteScrollNumber::refreshWidget()
{
	//  qDebug() << "QuteScrollNumber::refreshWidget " << m_stringValue;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QString text = m_stringValue;
	m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	m_widget->blockSignals(true);
	static_cast<ScrollNumberWidget*>(m_widget)->setText(text);
	m_widget->blockSignals(false);
}

void QuteScrollNumber::configureColorButtons()
{
	// The Appearance group uses separate labels for the colour buttons.
}

void QuteScrollNumber::createPropertiesDialog()
{
	//   qDebug("QuteScrollNumber::createPropertiesDialog()");
	// openProperties() deletes the previous dialog together with all its
	// children, but the member pointers are not reset. paddingSpinBox is the
	// only control that is reused conditionally, so drop the stale pointer
	// before the base dialog can create a fresh one.
	paddingSpinBox = nullptr;
	QuteText::createPropertiesDialog();

	text->setText(QString::number(m_value, 'f', 8));
	dialog->setWindowTitle(tr("Scroll Number"));

	// The scroll number has no editable text and does not use the inherited
	// numeric precision; it formats its value according to its resolution.
	text->hide();
	if (labelPtrs.contains("text"))
		labelPtrs["text"]->hide();
	if (precisionSpinBox != nullptr) {
		precisionSpinBox->hide();
		if (QLabel *precisionLabel = labelPtrs.value("precision"))
			precisionLabel->hide();
		precisionSpinBox = nullptr;
	}
	vertAlignmentComboBox->hide();
	if (QLabel *vertLabel = labelPtrs.value("vertAlign"))
		vertLabel->hide();

	// The shared dialog lays all widgets out in one flat grid. With this many
	// scroll-number options that becomes hard to scan, so rebuild the dialog
	// with labelled groups and move the existing controls into them.
	const auto oldLabels = dialog->findChildren<QLabel *>(
				QString(), Qt::FindDirectChildrenOnly);
	for (QLabel *oldLabel : oldLabels) {
		oldLabel->hide();
	}

	// Find the button bar by the Apply button's text in the QuteWidget
	// translation context. Matching tr("Apply") here would use the
	// QuteScrollNumber context and could miss a translated button.
	QWidget *buttonBar = nullptr;
	const QString applyText =
	        QCoreApplication::translate("QuteWidget", "Apply");
	for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
		if (button->text() == applyText) {
			buttonBar = button->parentWidget();
			break;
		}
	}
	delete layout;
	layout = new QGridLayout(dialog);
	layout->setVerticalSpacing(10);

	auto addField = [](QGridLayout *grid, int row, int column,
	                   const QString &text, QWidget *field) -> QLabel * {
		QWidget *parent = grid->parentWidget();
		auto *fieldLabel = new QLabel(text, parent);
		grid->addWidget(fieldLabel, row, column,
		                Qt::AlignRight|Qt::AlignVCenter);
		grid->addWidget(field, row, column + 1,
		                Qt::AlignLeft|Qt::AlignVCenter);
		return fieldLabel;
	};

	auto prepareGroupLayout = [](QGridLayout *grid) {
		// Keep label-to-field gaps tight. The wider gap between label/field
		// pairs comes from an explicit spacer column (2), not from the grid's
		// uniform column spacing.
		grid->setHorizontalSpacing(6);
		grid->setColumnMinimumWidth(2, 12);
		grid->setColumnStretch(5, 1);
	};

	// All value spin boxes share one width so the group reads as a unit.
	const int valueFieldWidth = 140;
	minSpinBox = new QDoubleSpinBox(dialog);
	minSpinBox->setDecimals(4);
	minSpinBox->setRange(-999999999999.0, 999999999999.0);
	minSpinBox->setFixedWidth(valueFieldWidth);
	minSpinBox->setToolTip(tr("Minimum value"));
	maxSpinBox = new QDoubleSpinBox(dialog);
	maxSpinBox->setDecimals(4);
	maxSpinBox->setRange(-999999999999.0, 999999999999.0);
	maxSpinBox->setFixedWidth(valueFieldWidth);
	maxSpinBox->setToolTip(tr("Maximum value"));
	resolutionSpinBox = new QDoubleSpinBox(dialog);
	resolutionSpinBox->setDecimals(6);
	resolutionSpinBox->setFixedWidth(valueFieldWidth);
	resolutionSpinBox->setToolTip(tr("Value change per wheel/scroll step"));

	auto *valueGroup = new QGroupBox(tr("Value"), dialog);
	auto *valueLayout = new QGridLayout(valueGroup);
	valueLayout->addWidget(new QLabel(tr("Range"), valueGroup), 0, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	valueLayout->addWidget(minSpinBox, 0, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);
	valueLayout->addWidget(new QLabel(u"–"_s, valueGroup), 0, 2,
	                       Qt::AlignHCenter|Qt::AlignVCenter);
	valueLayout->addWidget(maxSpinBox, 0, 3,
	                       Qt::AlignLeft|Qt::AlignVCenter);
	addField(valueLayout, 1, 0, tr("Resolution"), resolutionSpinBox);
	prepareGroupLayout(valueLayout);

	// The scroll number always has a background, so the background checkbox is
	// dropped; the colour swatches use separate labels in the Appearance group.
	bg->setChecked(true);
	bg->hide();

	textColor->setFixedWidth(60);
	bgColor->setFixedWidth(60);
	borderColor->setFixedWidth(60);
	borderWidth->setMaximumWidth(52);
	borderRadius->setMaximumWidth(52);

	if (paddingSpinBox == nullptr) {
		paddingSpinBox = new QSpinBox(dialog);
		paddingSpinBox->unsetLocale();
		paddingSpinBox->setRange(0, 999);
		paddingSpinBox->setValue(property("CSQT_padding").toInt());
	}

	auto *appearanceGroup = new QGroupBox(tr("Appearance"), dialog);
	auto *appearanceLayout = new QGridLayout(appearanceGroup);
	appearanceLayout->setHorizontalSpacing(6);
	appearanceLayout->setVerticalSpacing(6);
	appearanceLayout->setColumnMinimumWidth(3, 74);

	appearanceLayout->addWidget(new QLabel(tr("Font"), appearanceGroup), 0, 0,
	                            Qt::AlignRight|Qt::AlignVCenter);
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(font);
	fontRow->addWidget(fontSize);
	fontRow->addStretch();
	appearanceLayout->addLayout(fontRow, 0, 1, 1, 3,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	fontSize->setToolTip(tr("Font size in pixels"));

	appearanceLayout->addWidget(new QLabel(tr("Text"), appearanceGroup), 1, 0,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(textColor, 1, 1,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	appearanceLayout->addWidget(new QLabel(tr("Fill"), appearanceGroup), 1, 2,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(bgColor, 1, 3,
	                            Qt::AlignLeft|Qt::AlignVCenter);

	appearanceLayout->addWidget(new QLabel(tr("Border"), appearanceGroup), 2, 0,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(borderColor, 2, 1,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	appearanceLayout->addWidget(new QLabel(tr("Width"), appearanceGroup), 2, 2,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(borderWidth, 2, 3,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	appearanceLayout->addWidget(new QLabel(tr("Radius"), appearanceGroup), 2, 4,
	                            Qt::AlignRight|Qt::AlignVCenter);
    appearanceLayout->addWidget(borderRadius, 2, 5,
	                            Qt::AlignLeft|Qt::AlignVCenter);

	appearanceLayout->addItem(new QSpacerItem(4, 4, QSizePolicy::Expanding), 2, 6);

	appearanceLayout->addWidget(new QLabel(tr("Padding"), appearanceGroup), 3, 0,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(paddingSpinBox, 3, 1,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	appearanceLayout->addWidget(new QLabel(tr("Align"), appearanceGroup), 3, 2,
	                            Qt::AlignRight|Qt::AlignVCenter);
	appearanceLayout->addWidget(alignment, 3, 3, 1, 3,
	                            Qt::AlignLeft|Qt::AlignVCenter);

	layout->addWidget(appearanceGroup, 4, 0, 1, -1);

	// Prefix settings are grouped together; the shape controls are only
	// enabled while the prefix is shown.
	auto *prefixGroup = new QGroupBox(tr("Prefix"), dialog);
	auto *prefixLayout = new QGridLayout(prefixGroup);
	triangleCheckBox = new QCheckBox(tr("Show"), prefixGroup);
	triangleCheckBox->setToolTip(
				tr("Draw a small triangle to the left of the value, like a "
				   "Max/MSP number box."));
	triangleCheckBox->setChecked(property("CSQT_showTriangle").toBool());
	prefixLayout->addWidget(triangleCheckBox, 0, 0, 1, 2,
	                        Qt::AlignLeft|Qt::AlignVCenter);

	prefixBaselineSpinBox = new QSpinBox(prefixGroup);
	prefixBaselineSpinBox->unsetLocale();
	prefixBaselineSpinBox->setRange(-999, 999);
	prefixBaselineSpinBox->setValue(property("CSQT_prefixBaseline").toInt());
	QLabel *prefixBaselineLabel = addField(prefixLayout, 0, 3, tr("Baseline"),
	                                       prefixBaselineSpinBox);
	prefixBaselineLabel->setToolTip(
				tr("Vertical offset of the triangle in pixels. Positive moves "
				   "it up, negative moves it down. 0 centres it."));

	prefixVSizeSpinBox = new QSpinBox(prefixGroup);
	prefixVSizeSpinBox->unsetLocale();
	prefixVSizeSpinBox->setRange(1, 500);
	prefixVSizeSpinBox->setSuffix(u" %"_s);
	prefixVSizeSpinBox->setValue(property("CSQT_prefixVSize").toInt());
	QLabel *prefixVSizeLabel = addField(prefixLayout, 1, 0, tr("Height"),
	                                    prefixVSizeSpinBox);
	prefixVSizeLabel->setToolTip(
				tr("Triangle height as a percentage of the font size."));

	prefixHSizeSpinBox = new QSpinBox(prefixGroup);
	prefixHSizeSpinBox->unsetLocale();
	prefixHSizeSpinBox->setRange(1, 500);
	prefixHSizeSpinBox->setSuffix(u" %"_s);
	prefixHSizeSpinBox->setValue(property("CSQT_prefixHSize").toInt());
	QLabel *prefixHSizeLabel = addField(prefixLayout, 1, 3, tr("Width"),
	                                    prefixHSizeSpinBox);
	prefixHSizeLabel->setToolTip(
				tr("Triangle width as a percentage of a regular triangle. "
				   "Below 100% makes it flatter."));
	prepareGroupLayout(prefixLayout);

	auto updatePrefixControls = [prefixBaselineLabel, prefixVSizeLabel,
	                             prefixHSizeLabel, this](bool enabled) {
		prefixBaselineLabel->setEnabled(enabled);
		prefixBaselineSpinBox->setEnabled(enabled);
		prefixVSizeLabel->setEnabled(enabled);
		prefixVSizeSpinBox->setEnabled(enabled);
		prefixHSizeLabel->setEnabled(enabled);
		prefixHSizeSpinBox->setEnabled(enabled);
	};
	connect(triangleCheckBox, &QCheckBox::toggled, this, updatePrefixControls);
	updatePrefixControls(triangleCheckBox->isChecked());

	int nextRow = 0;
	layout->addWidget(geometryGroup, nextRow++, 0, 1, 4);
	layout->addWidget(valueGroup, nextRow++, 0, 1, 4);
	layout->addWidget(appearanceGroup, nextRow++, 0, 1, 4);
	layout->addWidget(prefixGroup, nextRow++, 0, 1, 4);
	if (widgetGroup != nullptr)
		layout->addWidget(widgetGroup, nextRow++, 0, 1, 4);

	if (midiGroup != nullptr)
		layout->addWidget(midiGroup, nextRow++, 0, 1, 4);

	if (buttonBar != nullptr)
		layout->addWidget(buttonBar, nextRow, 0, 1, 4);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	resolutionSpinBox->setValue(property("CSQT_resolution").toDouble());
	minSpinBox->setValue(property("CSQT_minimum").toDouble());
	maxSpinBox->setValue(property("CSQT_maximum").toDouble());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteScrollNumber::applyProperties()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	setProperty("CSQT_resolution", resolutionSpinBox->value());
	setProperty("CSQT_value",text->toPlainText().toDouble());
	setProperty("CSQT_minimum",minSpinBox->value());
	setProperty("CSQT_maximum",maxSpinBox->value());
	if (triangleCheckBox != nullptr) {
		setProperty("CSQT_showTriangle", triangleCheckBox->isChecked());
	}
	if (prefixBaselineSpinBox != nullptr) {
		setProperty("CSQT_prefixBaseline", prefixBaselineSpinBox->value());
	}
	if (prefixVSizeSpinBox != nullptr) {
		setProperty("CSQT_prefixVSize", prefixVSizeSpinBox->value());
	}
	if (prefixHSizeSpinBox != nullptr) {
		setProperty("CSQT_prefixHSize", prefixHSizeSpinBox->value());
	}
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	//  setValue(m_value);
	QuteText::applyProperties();  //Must be last to make sure the widgetChanged signal is last
}

bool QuteScrollNumber::applyProperty(const QString &name)
{
	if (name == "CSQT_value") {
		setValue(property("CSQT_value").toDouble());
		return true;
	}
	if (name == "CSQT_minimum") {
		m_min = property("CSQT_minimum").toDouble();
		return true;
	}
	if (name == "CSQT_maximum") {
		m_max = property("CSQT_maximum").toDouble();
		return true;
	}
	if (name == "CSQT_color") {
		setTextColor(property("CSQT_color").value<QColor>());
		return true;
	}
	if (name == "CSQT_showTriangle" || name == "CSQT_prefixBaseline"
	        || name == "CSQT_prefixVSize" || name == "CSQT_prefixHSize") {
		// The prefix geometry is part of the generated style sheet (it reserves
		// the left padding), so rebuild the whole style.
		applyInternalProperties();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteScrollNumber::applyInternalProperties()
{
	//  qDebug() << "QuteScrollNumber::applyInternalProperties()";

	// A scroll number always has a background; only its colour is configurable.
	setProperty("CSQT_bgcolormode", true);

    // QuteWidget::applyInternalProperties();
    QuteText::applyInternalProperties();

	m_min = property("CSQT_minimum").toDouble();
	m_max = property("CSQT_maximum").toDouble();
	setResolution(property("CSQT_resolution").toDouble());
	setValue(property("CSQT_value").toDouble());
	//  m_value = property("CSQT_value").toDouble();
	//  m_value2 = property("CSQT_value2").toDouble();
	//  m_stringValue = property("CSQT_stringValue").toString();
	//  static_cast<QLabel*>(m_widget)->setText(property("CSQT_label").toString());
	Qt::Alignment align;
	QString alignText = property("CSQT_alignment").toString();
	if (alignText == "left") {
		align = Qt::AlignLeft|Qt::AlignVCenter;
	}
	else if (alignText == "center") {
		align = Qt::AlignHCenter|Qt::AlignVCenter;
	}
	else if (alignText == "right") {
		align = Qt::AlignRight|Qt::AlignVCenter;
	}
	static_cast<ScrollNumberWidget*>(m_widget)->setAlignment(align);
	setTextColor(property("CSQT_color").value<QColor>());
	applyTriangleStyle();
	m_valueChanged = true;
}

void QuteScrollNumber::addValue(double delta)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	double value = m_value + delta;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	if (value > m_max) {
		value = m_max;
	}
	if (value < m_min) {
		value = m_min;
	}
	//  m_resolution = static_cast<ScrollNumberWidget*>(m_widget)->getResolution();
	//   qDebug("QuteScrollNumber::addValue places = %i resolution = %f", places, m_resolution);
	setValue(value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QPair<QString, double> channelValue(m_channel, m_value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteScrollNumber::setValue(double value)
{
	//  qDebug() << "QuteScrollNumber::setValue " << value;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	m_value = value;
	double displayValue = m_value;
	if (displayValue < m_min) {
		displayValue = m_min;
	}
	if (displayValue > m_max) {
		displayValue = m_max;
	}
	m_stringValue = QString::number(displayValue, 'f', m_places);
	setProperty("CSQT_value", m_value);
	m_valueChanged = true;
	//   qDebug("QuteScrollNumber::setValue places = %i value = %f", m_places, m_value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	//  valueChanged(value);
	//  emit widgetChanged(this);
}

void QuteScrollNumber::setMidiValue(int value)
{
	double max = property("CSQT_maximum").toDouble();
	double min = property("CSQT_minimum").toDouble();
	// it seems better to allow it always, then user gets at least some feedback
	//if (max != 99999999999999.0 && min != -999999999999.0) {
		double newval = min + ((value / 127.0)* (max - min));
		setValue(newval);
		QPair<QString, double> channelValue(m_channel, newval);
		emit newValue(channelValue);
	//}
//	else {
//		qDebug() << "QuteScrollNumber::setMidiValue ranges not set.";
//	}
}

void QuteScrollNumber::setValueFromWidget(double value)
{
	//  qDebug() << "QuteScrollNumber::setValueFromWidget";
	if (value > m_max) {
		value = m_max;
	}
	if (value < m_min) {
		value = m_min;
	}
	setValue(value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	QPair<QString, double> channelValue(m_channel, m_value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteScrollNumber::setValueFromDialog() {
    double newvalue = QInputDialog::getDouble(
                this,
                tr("Enter New Value"),
                tr("Value"),
                m_value,
                property("CSQT_minimum").toDouble(),
                property("CSQT_maximum").toDouble(),
                3);
    setValue(newvalue);
    QPair<QString, double> channelValue(m_channel, m_value);
    emit newValue(channelValue);
}
