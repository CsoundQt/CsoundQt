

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
#include "widgetlayout.h"
#include <QAbstractTextDocumentLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPicture>
#include <QTextDocument>
#include <QTextOption>
#include <QTimer>
#include <math.h>
#include "spinbox.h"

using namespace Qt::StringLiterals;

// Wait this long after the last zoom step before rebuilding the label's text
// layout at the final scale. The zoom burst itself paints a recorded appearance
// scaled into the new geometry, so the text never re-wraps while zooming.
static constexpr int ZoomPreviewSettleMs = 100;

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

// Serialize an explicitly set border color. An unset border color is simply not
// written, so it keeps following the text colour after a reload.
static void writeBorderColorElement(QXmlStreamWriter &s, const QVariant &value)
{
	const QColor color = WidgetUi::colorFromProperty(value);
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

	// Record the current appearance once at the start of a zoom burst. While the
	// preview is active paintEvent() replays the recording scaled into the new
	// geometry instead of letting QLabel lay out its text again.
	void beginZoomPreview()
	{
		if (m_previewActive || size().isEmpty())
			return;
		m_previewPicture = QPicture();
		QPainter painter(&m_previewPicture);
		if (!painter.isActive())
			return;
		// Record the content without the window background, so labels that are
		// meant to be transparent stay transparent. The stylesheet background
		// is recorded by render() itself, exactly once.
		render(&painter, QPoint(), QRegion(), QWidget::DrawChildren);
		painter.end();
		m_previewRecordedSize = size();
		// While the recording is replayed scaled, keep the widget from painting
		// its stylesheet background a second time behind it. Translucent
		// backgrounds would otherwise be blended twice and look darker.
		m_previewHadStyledBackground = testAttribute(Qt::WA_StyledBackground);
		setAttribute(Qt::WA_StyledBackground, false);
		m_previewActive = true;
		update();
	}

	void endZoomPreview()
	{
		if (!m_previewActive)
			return;
		m_previewActive = false;
		m_previewPicture = QPicture();
		setAttribute(Qt::WA_StyledBackground, m_previewHadStyledBackground);
		update();
	}

protected:
	void paintEvent(QPaintEvent *event) override
	{
		if (m_previewActive) {
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing, true);
			painter.setRenderHint(QPainter::TextAntialiasing, true);
			if (!m_previewPicture.isNull() && !m_previewRecordedSize.isEmpty()) {
				painter.scale(qreal(width()) / m_previewRecordedSize.width(),
				              qreal(height()) / m_previewRecordedSize.height());
				m_previewPicture.play(&painter);
			}
			return;
		}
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

	QPicture m_previewPicture;
	QSize m_previewRecordedSize;
	bool m_previewActive = false;
	bool m_previewHadStyledBackground = false;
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
        if (!property("CSQT_bold").isValid()) {
            setProperty("CSQT_bold", false);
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

bool QuteText::effectiveBold() const
{
    if (!property("CSQT_bold").toBool())
        return false;
    if (m_typeid == QuteWidgetType::DISPLAY)
        return true;
    // Markdown controls emphasis in the text itself, so the label's bold flag
    // only applies to plain text.
    return m_typeid == QuteWidgetType::LABEL
            && labelTextFormat() == Qt::PlainText;
}

void QuteText::applyBoldStyle()
{
    if (m_typeid != QuteWidgetType::DISPLAY && m_typeid != QuteWidgetType::LABEL)
        return;
    QFont font = m_widget->font();
    font.setBold(effectiveBold());
    m_widget->setFont(font);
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
            // QLabel caches the parsed Markdown when the text string is
            // unchanged, so a font change alone leaves inline code spans at
            // their old size. Clear the text to force a re-import.
            if (format == Qt::MarkdownText)
                label->setText(QString());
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

    QFont font = WidgetUi::widgetFont(this);
    font.setBold(effectiveBold());

    QColor color = property("CSQT_color").value<QColor>();
    if (!isWidgetEnabled())
        color = QuteWidget::disabledColor(color);

    textLabel->setVerticalStyle(font, color,
            propertyPixels("CSQT_padding"),
            propertyPixels("CSQT_borderwidth"),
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
	m_value2Changed = false;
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
		applyBoldStyle();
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
		applyBoldStyle();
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
	// A full apply supersedes any in-flight zoom preview: drop the recording
	// and stop the settle timer, then build the real appearance below.
	if (m_zoomSettleTimer != nullptr)
		m_zoomSettleTimer->stop();
	if (m_widget != nullptr
	        && (m_typeid == QuteWidgetType::LABEL
	            || m_typeid == QuteWidgetType::DISPLAY)) {
		static_cast<QuteTextLabel *>(m_widget)->endZoomPreview();
	}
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
    // The stylesheet carries the magnified font. Apply it before importing the
    // text: the Markdown importer captures the current font for inline code, so
    // updating the stylesheet afterwards would leave code spans at the old size.
    // (updateLabelText() is called below, after setStyleSheet().)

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
    int borderWidth = propertyPixels("CSQT_borderwidth");
    QString bordermode = property("CSQT_bordermode").toString();
    if(bordermode == "noborder" && borderWidth > 0) {
        setProperty("CSQT_borderwidth", 0);
        borderWidth = 0;
    } else if(bordermode == "border" && borderWidth == 0) {
        setProperty("CSQT_bordermode", "noborder");
    }
    QString borderStyle = borderWidth > 0 ? "solid" : "none";
    // Border color falls back to the text color when not set explicitly.
    QColor borderCol = WidgetUi::colorFromProperty(property("CSQT_bordercolor"));
    if (!borderCol.isValid()) {
        borderCol = textColor;
    }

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

    // Padding only applies to the QLabel-based widgets. A ScrollNumber is
    // always vertically centred (its vertical gap follows from the widget
    // height and font), so its padding only insets the value horizontally.
    QString paddingStr;
    if (m_typeid == QuteWidgetType::SCROLLNUMBER) {
        const QString paddingPx = QString::number(propertyPixels("CSQT_padding"));
        paddingStr = "; padding-left:" + paddingPx + "px"
                + "; padding-right:" + paddingPx + "px"
                + "; padding-top:0px; padding-bottom:0px";
    } else if (m_typeid == QuteWidgetType::LABEL
               || m_typeid == QuteWidgetType::DISPLAY) {
        paddingStr = "; padding:" + QString::number(propertyPixels("CSQT_padding")) + "px";
    }

    m_widget->setStyleSheet(
        "QLabel{ font-family:\"" + property("CSQT_font").toString() + "\""
            + "; font-size: " + QString::number(fontPixelSize()) + "px"
            + bgstr
            + paddingStr
            + "; color:" + textColor.name()
            + "; border-color:" + borderCol.name()
            + "; border-radius:" + QString::number(propertyPixels("CSQT_borderradius")) + "px"
            + "; border-width: " + QString::number(borderWidth) + "px"
            + "; border-style: " + borderStyle
            // A stylesheet color would otherwise survive setEnabled(false), so
            // grey the text explicitly for the disabled state.
            + "; } QLabel:disabled { color:" + disabledColor(textColor).name() + "; }");

    // Displays and plain-text labels can opt into a bold face. Keep it on the
    // widget font rather than in the stylesheet so a runtime "bold" toggle does
    // not need to rebuild the whole style (and the stylesheet leaves font-weight
    // unspecified). Apply it before importing text so Markdown inline styles
    // pick up the right base font.
    applyBoldStyle();
    updateLabelText();
    updateTextOrientation();

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

QString QuteText::liveEditorText() const
{
	if (m_typeid == QuteWidgetType::LINEEDIT && m_widget != nullptr)
		return static_cast<QLineEdit *>(m_widget)->text();
	return QString();
}

void QuteText::restoreZoomedEditorText(const QString &text)
{
	if (m_typeid != QuteWidgetType::LINEEDIT || m_widget == nullptr)
		return;
	auto *edit = static_cast<QLineEdit *>(m_widget);
	if (edit->text() != text) {
		edit->blockSignals(true);
		edit->setText(text);
		edit->blockSignals(false);
	}
	// applyInternalProperties() resets this from the static label property.
	m_stringValue = text;
	m_valueChanged = false;
}

void QuteText::applyZoomProperties()
{
	if (m_typeid == QuteWidgetType::LINEEDIT) {
		const QString liveText = liveEditorText();
		QuteWidget::applyZoomProperties();
		restoreZoomedEditorText(liveText);
		return;
	}
	if (m_typeid != QuteWidgetType::LABEL && m_typeid != QuteWidgetType::DISPLAY) {
		// Scroll numbers have no wrappable static text; keep their normal
		// zoom path.
		QuteWidget::applyZoomProperties();
		return;
	}

	auto *textLabel = static_cast<QuteTextLabel *>(m_widget);
	textLabel->beginZoomPreview();
	// During the burst only the geometry changes. The label keeps painting its
	// recorded appearance, scaled, so QLabel does not re-wrap the text for every
	// intermediate font size and width.
	QuteWidget::applyInternalProperties();

	if (m_zoomSettleTimer == nullptr) {
		m_zoomSettleTimer = new QTimer(this);
		m_zoomSettleTimer->setSingleShot(true);
		m_zoomSettleTimer->setInterval(ZoomPreviewSettleMs);
		connect(m_zoomSettleTimer, &QTimer::timeout, this, [this]() {
			// applyInternalProperties() resets m_stringValue from the static
			// label property. A display shows a live value, so keep that value
			// across the deferred apply instead of flashing the label text.
			const bool isDisplay = m_typeid == QuteWidgetType::DISPLAY;
			const QString runtimeText = isDisplay ? m_stringValue : QString();
			const double runtimeValue = m_value;
			static_cast<QuteTextLabel *>(m_widget)->endZoomPreview();
			QuteText::applyInternalProperties();
			if (isDisplay) {
				m_stringValue = runtimeText;
				m_value = runtimeValue;
				updateLabelText();
				m_valueChanged = true;
			}
		});
	}
	m_zoomSettleTimer->start();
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
        if (effectiveBold()) {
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
	s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));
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
	// Displays and plain-text labels can opt into a bold face. Omit the
	// element when false so existing files stay unchanged.
	if ((m_typeid == QuteWidgetType::DISPLAY || m_typeid == QuteWidgetType::LABEL)
	        && property("CSQT_bold").toBool())
		s.writeTextElement("bold", "true");
	s.writeTextElement("padding", WidgetUi::formatPoints(property("CSQT_padding").toDouble()));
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
	s.writeTextElement("borderradius", WidgetUi::formatPoints(property("CSQT_borderradius").toDouble()));
	s.writeTextElement("borderwidth", WidgetUi::formatPoints(property("CSQT_borderwidth").toDouble()));
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

void QuteText::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	if (m_typeid == QuteWidgetType::DISPLAY || m_typeid == QuteWidgetType::LINEEDIT)
		setChannelCompleter({u"_PresetName"_s});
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
    boldCheckBox = nullptr;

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
        precisionSpinBox = new CSpinBox(dialog);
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

    font = WidgetUi::createFontFamilyComboBox(dialog);
    fontSize = WidgetUi::createPointSpinBox(dialog, 1.0, 999.0, 0.5); // allow also very big fonts

    // Keep the size field right next to the font family, regardless of the
    // grid's label-column widths.
    auto *fontRow = new QHBoxLayout;
    fontRow->setContentsMargins(0, 0, 0, 0);
    fontRow->setSpacing(6);
    fontRow->addWidget(font);
    fontRow->addWidget(fontSize);

    if (m_typeid == QuteWidgetType::LABEL || m_typeid == QuteWidgetType::DISPLAY) {
        boldCheckBox = new QCheckBox(tr("Bold"), dialog);
        boldCheckBox->setToolTip(m_typeid == QuteWidgetType::LABEL
                ? tr("Draw the label text with a bold face. Markdown uses **text** instead.")
                : tr("Draw the display text with a bold face."));
        boldCheckBox->setChecked(property("CSQT_bold").toBool());
        if (m_typeid == QuteWidgetType::LABEL && textFormatComboBox != nullptr) {
            const auto updateBoldEnabled = [this](int index) {
                if (boldCheckBox != nullptr)
                    boldCheckBox->setEnabled(index != 1);
            };
            connect(textFormatComboBox, &QComboBox::currentIndexChanged,
                    this, updateBoldEnabled);
            updateBoldEnabled(textFormatComboBox->currentIndex());
        }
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
        precisionSpinBox = new CSpinBox(dialog);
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
    WidgetUi::linkDerivedColorButton(textColor, borderColor, &m_borderColorSet);

    QLabel *borderWidthLabel = new QLabel(tr("Width"), dialog);
    labelPtrs["borderWidth"] = borderWidthLabel;
    borderWidth = WidgetUi::createPointSpinBox(dialog, 0.0, 999.0);
    borderWidth->setMaximumWidth(72);
    borderWidth->setToolTip(tr("Border width in points. Set to 0 to hide the border."));
    QLabel *borderRadiusLabel = new QLabel(tr("Radius"), dialog);
    labelPtrs["borderRadius"] = borderRadiusLabel;
    borderRadius = WidgetUi::createPointSpinBox(dialog, 0.0, 999.0);
    borderRadius->setMaximumWidth(72);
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
        auto updateBorderColorState = [this, borderLabel](qreal width) {
            borderColor->setEnabled(width > 0);
            if (borderLabel != nullptr)
                borderLabel->setEnabled(width > 0);
        };
        connect(borderWidth, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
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
        label->setToolTip(tr("Space between the border and the text, in points."));
        layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
        labelPtrs["padding"] = label;

        paddingSpinBox = WidgetUi::createPointSpinBox(dialog, 0.0, 999.0);
        paddingSpinBox->setValue(property("CSQT_padding").toDouble());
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
	fontSize->setValue(property("CSQT_fontsize").toDouble());
	borderRadius->setValue(property("CSQT_borderradius").toDouble());
	borderWidth->setValue(property("CSQT_borderwidth").toDouble());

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

void QuteText::addContextMenuActions(QMenu &menu)
{
	QuteWidget::addContextMenuActions(menu);
	if (m_typeid != QuteWidgetType::LABEL)
		return;
	WidgetLayout *layout = static_cast<WidgetLayout *>(parentWidget());
	if (layout == nullptr)
		return;
	QAction *transformAct = menu.addAction(tr("Transform to TextBrowser"));
	connect(transformAct, &QAction::triggered, layout,
	        [layout, this]() { layout->transformLabelToTextBrowser(this); });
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
	s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));
	s.writeTextElement("precision", QString::number(property("CSQT_precision").toInt()));

	QColor color = m_widget->palette().color(QPalette::WindowText);
	writeColorElement(s, "color", color);
	color = m_widget->palette().color(QPalette::Window);
	writeColorElement(s, "bgcolor", color,
	                  m_widget->autoFillBackground()? "background":"nobackground");

	s.writeTextElement("background", m_widget->autoFillBackground()? "background":"nobackground");
	writeBorderColorElement(s, property("CSQT_bordercolor"));
	s.writeTextElement("bordermode", property("CSQT_borderwidth").toDouble() > 0.0 ? "border" : "noborder");
	s.writeTextElement("borderradius", WidgetUi::formatPoints(property("CSQT_borderradius").toDouble()));
	s.writeTextElement("borderwidth", WidgetUi::formatPoints(property("CSQT_borderwidth").toDouble()));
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
	int borderWidth = propertyPixels("CSQT_borderwidth");
	int borderRadius = propertyPixels("CSQT_borderradius");
	QString borderStyle = borderWidth > 0 ? "solid" : "none";
	// Border color falls back to the text color when not set explicitly.
	QColor borderCol = WidgetUi::colorFromProperty(property("CSQT_bordercolor"));
	if (!borderCol.isValid()) {
		borderCol = textColor;
	}
	m_widget->setStyleSheet("QLineEdit { font-family:\"" + property("CSQT_font").toString()
							+ "\"; font-size: " + QString::number(fontPixelSize()) + "px"
							+ (property("CSQT_bgcolormode").toBool() ?
								   QString("; background-color:") + property("CSQT_bgcolor").value<QColor>().name() : QString("; "))
							+ "; color:" + textColor.name()
							+ "; border-color:" + borderCol.name()
							+ "; border-radius:" + QString::number(borderRadius) + "px"
							+ "; border-width:" + QString::number(borderWidth) + "px"
							+ "; border-style: " + borderStyle
							// A stylesheet color would otherwise survive setEnabled(false).
							+ "; } QLineEdit:disabled { color:" + disabledColor(textColor).name() + "; }");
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
	text->setText(property("CSQT_label").toString());
	// Two lines are enough for a single-line edit value.
	text->setFixedHeight(text->fontMetrics().lineSpacing() * 2 + 2 * text->frameWidth() + 8);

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
    connect(w, SIGNAL(addSteps(double)),
            this, SLOT(addSteps(double)));
    connect(w, SIGNAL(setValue(double)),
            this, SLOT(setValueFromWidget(double)));
    connect(w, SIGNAL(doubleClick()),
            this, SLOT(setValueFromDialog()));

	m_type = "scroll";
	m_typeid = QuteWidgetType::SCROLLNUMBER;

	setProperty("CSQT_value", (double) 0.0);
	setProperty("CSQT_step", (double) 0.1);
	setProperty("CSQT_resolution", (double) 1.0);
	setProperty("CSQT_minimum",(double)  -9999999.0);
	setProperty("CSQT_maximum", (double) 9999999.0);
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
	setProperty("CSQT_showPrefix", false);
	setProperty("CSQT_prefixBaseline", 0);
	setProperty("CSQT_prefixVSize", 80);
	setProperty("CSQT_prefixHSize", 68);

	setProperty("CSQT_label", QVariant()); // Remove this property which is part of parent class.
	setProperty("CSQT_precision", QVariant()); // Remove this property which is part of parent class.
	m_places = 1;
	m_min = -9999999.0;
	m_max = 9999999.0;
	m_step = 0.1;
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
	const bool visible = property("CSQT_showPrefix").toBool();
	const int fontSize = qMax(1, propertyPixels("CSQT_fontsize"));
	const int borderWidth = propertyPixels("CSQT_borderwidth");
	const int padding = propertyPixels("CSQT_padding");
	const int baseline = propertyPixels("CSQT_prefixBaseline");
	const int vSize = property("CSQT_prefixVSize").toInt();
	const int hSize = property("CSQT_prefixHSize").toInt();
	w->setTriangle(visible, fontSize, borderWidth, padding,
	               baseline, vSize, hSize);

	if (visible) {
		// Scroll numbers only use horizontal padding. Appending a per-side rule
		// lets the text start after the triangle while keeping the right inset
		// and the zero vertical padding from the base stylesheet.
		w->setStyleSheet(w->styleSheet()
		                 + "QLabel { padding-left: "
		                 + QString::number(padding + w->triangleExtraWidth())
		                 + "px; }");
	}
}



static int decimalPlacesForValue(double value)
{
	if (!(value > 0.0))
		return 3;
	for (int i = 0; i <= 8; ++i) {
		const double scaled = value * std::pow(10.0, i);
		if (std::abs(scaled - std::round(scaled)) < 1e-6)
			return i;
	}
	return 8;
}

void QuteScrollNumber::setResolution(double resolution)
{
	static_cast<ScrollNumberWidget*>(m_widget)->setResolution(resolution);
}

void QuteScrollNumber::setStep(double step)
{
	m_step = qMax(0.0, step);
	static_cast<ScrollNumberWidget*>(m_widget)->setStep(m_step);
	updatePlaces();
}

void QuteScrollNumber::updatePlaces()
{
	// A step defines both the snapping grid and the displayed precision. In
	// continuous mode (step 0) fall back to the resolution value so older
	// resolution-only widgets keep their decimal places.
	double precisionBasis = m_step;
	if (!(precisionBasis > 0.0))
		precisionBasis = property("CSQT_resolution").toDouble();
	m_places = decimalPlacesForValue(precisionBasis);
}

double QuteScrollNumber::snappedValue(double value) const
{
	if (!(m_step > 0.0))
		return value;
	double snapped = std::round(value / m_step) * m_step;
	if (snapped == 0.0)
		snapped = 0.0;
	return snapped;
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
	s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));

	QColor color = property("CSQT_color").value<QColor>();
	writeColorElement(s, "color", color);
	color = property("CSQT_bgcolor").value<QColor>();
	writeColorElement(s, "bgcolor", color,
	                  property("CSQT_bgcolormode").toBool()? "background":"nobackground");

	s.writeTextElement("value", QString::number(m_value, 'f', 8));
	s.writeTextElement("step", QString::number(property("CSQT_step").toDouble(), 'f', 8));
	s.writeTextElement("resolution", QString::number(property("CSQT_resolution").toDouble(), 'f', 8));
	s.writeTextElement("minimum", QString::number(property("CSQT_minimum").toDouble(), 'f', 8));
	s.writeTextElement("maximum", QString::number(property("CSQT_maximum").toDouble(), 'f', 8));
	writeBorderColorElement(s, property("CSQT_bordercolor"));
	s.writeTextElement("bordermode", property("CSQT_bordermode").toString());
	s.writeTextElement("borderradius", WidgetUi::formatPoints(property("CSQT_borderradius").toDouble()));
	s.writeTextElement("borderwidth", WidgetUi::formatPoints(property("CSQT_borderwidth").toDouble()));
	s.writeTextElement("padding", WidgetUi::formatPoints(property("CSQT_padding").toDouble()));
	if (property("CSQT_showPrefix").toBool()) {
		// Off by default, so only write the prefix settings when enabled.
		s.writeTextElement("showPrefix", "true");
		s.writeTextElement("prefixBaseline", WidgetUi::formatPoints(property("CSQT_prefixBaseline").toDouble()));
		s.writeTextElement("prefixVSize", QString::number(property("CSQT_prefixVSize").toInt()));
		s.writeTextElement("prefixHSize", QString::number(property("CSQT_prefixHSize").toInt()));
	}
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

void QuteScrollNumber::addContextMenuActions(QMenu &menu)
{
	QuteText::addContextMenuActions(menu);
	WidgetLayout *layout = static_cast<WidgetLayout *>(parentWidget());
	if (layout == nullptr)
		return;
	QAction *transformAct = menu.addAction(tr("Transform to Spinbox"));
	connect(transformAct, &QAction::triggered, layout,
	        [layout, this]() { layout->transformScrollNumberToSpinBox(this); });
}

void QuteScrollNumber::createPropertiesDialog()
{
	// openProperties() deletes the previous dialog together with all its
	// children, but the member pointers are not reset. paddingSpinBox is the
	// only control that is reused conditionally, so drop the stale pointer
	// before the base dialog can create a fresh one.
	paddingSpinBox = nullptr;
	QuteText::createPropertiesDialog();
	setChannelCompleter({u"_PresetIndex"_s});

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
	minSpinBox = new CompactDoubleSpinBox(dialog);
	minSpinBox->setDecimals(4);
	minSpinBox->setRange(-999999999999.0, 999999999999.0);
	minSpinBox->setFixedWidth(valueFieldWidth);
	minSpinBox->setToolTip(tr("Minimum value"));
	maxSpinBox = new CompactDoubleSpinBox(dialog);
	maxSpinBox->setDecimals(4);
	maxSpinBox->setRange(-999999999999.0, 999999999999.0);
	maxSpinBox->setFixedWidth(valueFieldWidth);
	maxSpinBox->setToolTip(tr("Maximum value"));
	stepSpinBox = new CompactDoubleSpinBox(dialog);
	stepSpinBox->setDecimals(6);
	stepSpinBox->setRange(0.0, 99999.0);
	stepSpinBox->setFixedWidth(valueFieldWidth);
	stepSpinBox->setToolTip(tr("Value change per step. Values snap to multiples of "
	                           "this step; 0 keeps the value continuous and uses "
	                           "Resolution as the value change per pixel."));
	resolutionSpinBox = new CompactDoubleSpinBox(dialog);
	resolutionSpinBox->setDecimals(6);
	resolutionSpinBox->setRange(0.000001, 99999.0);
	resolutionSpinBox->setFixedWidth(valueFieldWidth);
	resolutionSpinBox->setToolTip(tr("How many steps the mouse moves per pixel of "
	                                 "drag (1 = one step per pixel). Lower values "
	                                 "make dragging finer; Alt+drag is 4× finer."));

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
	addField(valueLayout, 1, 0, tr("Step"), stepSpinBox);
	addField(valueLayout, 2, 0, tr("Resolution"), resolutionSpinBox);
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
		paddingSpinBox = WidgetUi::createPointSpinBox(dialog, 0.0, 999.0);
		paddingSpinBox->setValue(property("CSQT_padding").toDouble());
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
	fontSize->setToolTip(tr("Font size in points"));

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

	// Prefix settings are grouped together; the shape controls are only
	// enabled while the prefix is shown.
	auto *prefixGroup = new QGroupBox(tr("Prefix"), dialog);
	auto *prefixLayout = new QGridLayout(prefixGroup);
	triangleCheckBox = new QCheckBox(tr("Show"), prefixGroup);
	triangleCheckBox->setToolTip(
				tr("Draw a small triangle to the left of the value, like a "
				   "Max/MSP number box."));
	triangleCheckBox->setChecked(property("CSQT_showPrefix").toBool());
	prefixLayout->addWidget(triangleCheckBox, 0, 0, 1, 2,
	                        Qt::AlignLeft|Qt::AlignVCenter);

	prefixBaselineSpinBox = WidgetUi::createPointSpinBox(prefixGroup, -999.0, 999.0);
	prefixBaselineSpinBox->setValue(property("CSQT_prefixBaseline").toDouble());
	QLabel *prefixBaselineLabel = addField(prefixLayout, 0, 3, tr("Baseline"),
	                                       prefixBaselineSpinBox);
	prefixBaselineLabel->setToolTip(
				tr("Vertical offset of the triangle in points. Positive moves "
				   "it up, negative moves it down. 0 centres it."));

	prefixVSizeSpinBox = new CSpinBox(prefixGroup);
	prefixVSizeSpinBox->setRange(1, 500);
	prefixVSizeSpinBox->setSuffix(u" %"_s);
	prefixVSizeSpinBox->setValue(property("CSQT_prefixVSize").toInt());
	QLabel *prefixVSizeLabel = addField(prefixLayout, 1, 0, tr("Height"),
	                                    prefixVSizeSpinBox);
	prefixVSizeLabel->setToolTip(
				tr("Triangle height as a percentage of the font size."));

	prefixHSizeSpinBox = new CSpinBox(prefixGroup);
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
	                       prefixGroup, widgetGroup, midiGroup};
	for (QGroupBox *group : groups)
		addBottomSpacer(group);

	// Arrange the groups in two columns:
	//   Geometry   | Value
	//   Appearance | Prefix
	//   Widget     | MIDI
	auto *columnsWidget = new QWidget(dialog);
	auto *columnsLayout = new QGridLayout(columnsWidget);
	columnsLayout->setContentsMargins(0, 0, 0, 0);
	columnsLayout->setHorizontalSpacing(10);
	columnsLayout->setVerticalSpacing(10);
	columnsLayout->addWidget(geometryGroup, 0, 0);
	columnsLayout->addWidget(valueGroup, 0, 1);
	columnsLayout->addWidget(appearanceGroup, 1, 0);
	columnsLayout->addWidget(prefixGroup, 1, 1);
	if (widgetGroup != nullptr)
		columnsLayout->addWidget(widgetGroup, 2, 0);
	if (midiGroup != nullptr)
		columnsLayout->addWidget(midiGroup, 2, 1);
	columnsLayout->setColumnStretch(0, 1);
	columnsLayout->setColumnStretch(1, 1);
	layout->addWidget(columnsWidget, 0, 0, 1, -1);
	if (buttonBar != nullptr)
		layout->addWidget(buttonBar, 1, 0, 1, -1);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	stepSpinBox->setValue(property("CSQT_step").toDouble());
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
	setProperty("CSQT_step", stepSpinBox->value());
	setProperty("CSQT_resolution", resolutionSpinBox->value());
	setProperty("CSQT_value",text->toPlainText().toDouble());
	setProperty("CSQT_minimum",minSpinBox->value());
	setProperty("CSQT_maximum",maxSpinBox->value());
	if (triangleCheckBox != nullptr) {
		setProperty("CSQT_showPrefix", triangleCheckBox->isChecked());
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
	if (name == "CSQT_step") {
		setStep(property("CSQT_step").toDouble());
		setValue(m_value);
		return true;
	}
	if (name == "CSQT_resolution") {
		setResolution(property("CSQT_resolution").toDouble());
		updatePlaces();
		setValue(m_value);
		return true;
	}
	if (name == "CSQT_color") {
		setTextColor(property("CSQT_color").value<QColor>());
		return true;
	}
	if (name == "CSQT_showPrefix" || name == "CSQT_prefixBaseline"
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
	setStep(property("CSQT_step").toDouble());
	setValue(property("CSQT_value").toDouble());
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
	const double value = m_value + delta;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	// setValue() clamps to the configured range.
	setValue(value);
	emitNewValue(m_value);
}

void QuteScrollNumber::addSteps(double steps)
{
	// With a positive step each mouse step advances by that value. In continuous
	// mode the step acts as a unit so resolution remains the value per pixel.
	const double unit = m_step > 0.0 ? m_step : 1.0;
	addValue(steps * unit);
}

void QuteScrollNumber::setValue(double value)
{
	// Clamp once here; all callers (mouse, MIDI, dialog, Csound) go through it.
	m_value = qBound(m_min, snappedValue(value), m_max);
	m_stringValue = QString::number(m_value, 'f', m_places);
	setProperty("CSQT_value", m_value);
	m_valueChanged = true;
}

void QuteScrollNumber::setMidiValue(int value)
{
	double max = property("CSQT_maximum").toDouble();
	double min = property("CSQT_minimum").toDouble();
	const double newval = min + ((value / 127.0) * (max - min));
	setValue(newval);
	emitNewValue(m_value);
}

void QuteScrollNumber::setValueFromWidget(double value)
{
	setValue(value);
	emitNewValue(m_value);
}

void QuteScrollNumber::setValueFromDialog() {
    double newvalue = QInputDialog::getDouble(this, tr("Enter New Value"), tr("Value"),
                m_value, property("CSQT_minimum").toDouble(), property("CSQT_maximum").toDouble(), 3);
    setValue(newvalue);
    emitNewValue(m_value);
}
