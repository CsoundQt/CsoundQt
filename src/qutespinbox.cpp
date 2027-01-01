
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

#include "qutespinbox.h"
#include "widgetlayout.h"
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QStringBuilder>
#include <cmath>
#include "spinbox.h"

// QAbstractSpinBox selects the whole value after each step (including clicks on
// the arrow buttons), which hides the value while the arrows are used. Drop that
// selection as soon as the step has been applied, but keep the next typed edit
// replacing the whole value so entering a new number still works naturally.
class SpinBoxControl : public QDoubleSpinBox
{
public:
	explicit SpinBoxControl(QWidget *parent = nullptr)
	    : QDoubleSpinBox(parent)
	{
		setSpinBoxLocale(this);
		if (QLineEdit *edit = lineEdit())
			edit->installEventFilter(this);
	}

	void stepBy(int steps) override
	{
		QDoubleSpinBox::stepBy(steps);
		if (QLineEdit *edit = lineEdit()) {
			edit->deselect();
			m_replaceOnNextEdit = true;
		}
	}

protected:
	bool eventFilter(QObject *obj, QEvent *event) override
	{
		if (obj == lineEdit() && event->type() == QEvent::MouseButtonPress)
			m_replaceOnNextEdit = false;
		return QDoubleSpinBox::eventFilter(obj, event);
	}

	void keyPressEvent(QKeyEvent *event) override
	{
		if (m_replaceOnNextEdit) {
			const Qt::KeyboardModifiers mods =
			        event->modifiers() & ~Qt::KeypadModifier;
			const bool plain = !(mods & (Qt::ControlModifier
			                             | Qt::AltModifier
			                             | Qt::MetaModifier));
			const int key = event->key();
			const bool editKey = key == Qt::Key_Backspace
			        || key == Qt::Key_Delete
			        || (plain && !event->text().isEmpty()
			            && event->text().at(0).isPrint());
			m_replaceOnNextEdit = false;
			if (editKey) {
				// Select all only for the duration of this key event so the
				// typed character replaces the value instead of failing
				// validation against the fixed decimals or range.
				if (QLineEdit *edit = lineEdit())
					edit->selectAll();
				QDoubleSpinBox::keyPressEvent(event);
				if (QLineEdit *edit = lineEdit(); edit && edit->hasSelectedText()) {
					// The input was rejected. Leave the value visible and try
					// again on the next key.
					edit->deselect();
					m_replaceOnNextEdit = true;
				}
				return;
			}
		}
		QDoubleSpinBox::keyPressEvent(event);
	}

	void focusOutEvent(QFocusEvent *event) override
	{
		m_replaceOnNextEdit = false;
		QDoubleSpinBox::focusOutEvent(event);
	}

private:
	bool m_replaceOnNextEdit = false;
};


QuteSpinBox::QuteSpinBox(QWidget* parent) : QuteText(parent)
{
	delete m_widget; //delete widget created by parent constructor
	m_widget = new SpinBoxControl(this);
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    // Escape leaves the spin box for the widget panel/canvas like a line edit.
    m_widget->installEventFilter(this);
    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
	static_cast<QDoubleSpinBox*>(m_widget)->setAccelerated(true);
	static_cast<QDoubleSpinBox*>(m_widget)->setRange(-999999999999.0, 999999999999.0);
	static_cast<QDoubleSpinBox*>(m_widget)->setKeyboardTracking (false);
	connect(static_cast<QDoubleSpinBox *>(m_widget), SIGNAL(valueChanged(double)),
			this, SLOT(valueChanged(double)));

    m_type = "editnum";
	m_typeid = QuteWidgetType::SPINBOX;

	setProperty("CSQT_value", (double) 0.0);
	setProperty("CSQT_resolution", (double) 0.01);
	setProperty("CSQT_minimum",(double)  -99999999999.0);
	setProperty("CSQT_maximum", (double) 999999999999.0);
	setProperty("CSQT_showArrows", true);
    // For numbers with fixed resolution it makes more sense to align to the right
    setProperty("CSQT_alignment", "right");

    // Remove these properties, which are part of parent class but
    // have no meaning here
    setProperty("CSQT_label", QVariant());
    setProperty("CSQT_color", QVariant());
    setProperty("CSQT_borderradius", QVariant());
    setProperty("CSQT_borderwidth", QVariant());
    // The spin box always has a background. An unset colour means "use the
    // panel background"; applyInternalProperties() resolves that.
    setProperty("CSQT_bgcolor", QVariant());
    setProperty("CSQT_bgcolormode", true);
}

QuteSpinBox::~QuteSpinBox() {}

QuteWidgetType QuteSpinBox::getWidgetTypeID() { return QuteWidgetType::SPINBOX; }

void QuteSpinBox::setText(QString text)
{
	setValue(text.toDouble());
}

void QuteSpinBox::setMidiValue(int value)
{
	double max = property("CSQT_maximum").toDouble();
	double min = property("CSQT_minimum").toDouble();
	if (max != 999999999999.0 && min != -999999999999.0) {
		double newval = min + ((value / 127.0)* (max - min));
		setValue(newval);
		emitNewValue(newval);
	}
	else {
		qDebug() << "QuteSpinBox::setMidiValue ranges not set.";
	}
}

//void QuteSpinBox::setResolution(double resolution)
//{
//  setProperty("CSQT_resolution", resolution);
//}

QString QuteSpinBox::getQml()
{
    QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
    widgetLock.lockForWrite();
#endif
    // currently QtQuick.Controls 2 SpindBox can be programmes to handle floating point
    // see https://doc.qt.io/qt-5.9/qml-qtquick-controls2-spinbox.html accepting floating point numbers
    // but this is not supported here yet. Use integer stepSize for your spingbox for now
    float resolution = property("CSQT_resolution").toFloat();
    if (floorf(resolution) != resolution ) { // check if integer
        qDebug() << "stepsize not integer";
		return QString();

//        QMessageBox::warning(nullptr, tr("SpinBox conversion"),
//            tr("Currently only integer resolution (stepsize) is supported for QML spinbox.\nPlease change your spinbox to use it in QML"));

        // messagebox freezes here...
        //return "";
    }

    qml = "\n\tSpinBox {\n"; // NB! Does not accept floating point numbers...

    //qml += QString("\t\tid: %1SpinBox\n").arg(m_channel);
	qml += QString("\t\tx: %1 * scaleItem.scale\n").arg(x());
	qml += QString("\t\ty: %1  * scaleItem.scale\n").arg(y());
	qml += QString("\t\twidth: (%1 + up.indicator.width + down.indicator.width)  * scaleItem.scale\n").arg(width());
	qml += QString("\t\theight: %1  * scaleItem.scale\n").arg(height());
    qml += QString("\t\tfrom: %1\n").arg(property("CSQT_minimum").toString());
    qml += QString("\t\tto: %1\n").arg(property("CSQT_maximum").toString());
    qml += QString("\t\tstepSize: %1\n").arg(property("CSQT_resolution").toInt()); // Int for now...
    qml += QString("\t\tvalue: %1\n").arg(int(getValue())); // TODO: use double
    qml += "\t\teditable: true\n";
    qml += QString("\t\tonValueChanged: csound.setControlChannel(\"%1\", value)\n").arg(m_channel);
    //color, font and other outlook properties ignored by now
    qml += "\t}";
#ifdef  USE_WIDGET_MUTEX
    widgetLock.unlock();
#endif

    return qml;

}

QString QuteSpinBox::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	//  s.writeTextElement("type", m_type);

	//These are not implemented in blue
	s.writeTextElement("alignment", property("CSQT_alignment").toString());

	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));

	QColor color = property("CSQT_color").value<QColor>();
	writeColorElement(s, "color", color);
	color = property("CSQT_bgcolor").value<QColor>();
	writeColorElement(s, "bgcolor", color,
	                  property("CSQT_bgcolormode").toBool()? "background":"nobackground");
	s.writeTextElement("resolution", QString::number(property("CSQT_resolution").toDouble(), 'f', 8));

	s.writeTextElement("minimum", QString::number(property("CSQT_minimum").toDouble()));
	s.writeTextElement("maximum", QString::number(property("CSQT_maximum").toDouble()));
	s.writeTextElement("showArrows", property("CSQT_showArrows").toBool() ? "true" : "false");
	//  s.writeTextElement("bordermode", property("CSQT_bordermode").toString());
	//  s.writeTextElement("borderradius", WidgetUi::formatPoints(property("CSQT_borderradius").toDouble()));
	//  s.writeTextElement("borderwidth", WidgetUi::formatPoints(property("CSQT_borderwidth").toDouble()));
	s.writeTextElement("value", QString::number(m_value));
	s.writeEndElement();

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteSpinBox::getWidgetType()
{
	return QString("BSBSpinBox");
}

void QuteSpinBox::refreshWidget()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	//  double resolution = property("CSQT_resolution").toDouble();
	//  double val = resolution * (int(m_value /resolution) + 1.0); // ceil or int won't work here...
	double val = m_value;
	//  qDebug()<< "QuteSpinBox::refreshWidget()" << val << m_value << resolution;
	m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	//  int cursorPos = static_cast<QLineEdit*>(m_widget)->cursorPosition();
	m_widget->blockSignals(true);
	static_cast<QDoubleSpinBox*>(m_widget)->setValue(val);
	//  static_cast<QDoubleSpinBox*>(m_widget)->setCursorPosition(cursorPos);
	m_widget->blockSignals(false);
}

bool QuteSpinBox::applyProperty(const QString &name)
{
	auto w = static_cast<QDoubleSpinBox*>(m_widget);
	if (name == "CSQT_minimum" || name == "CSQT_maximum") {
		w->setRange(property("CSQT_minimum").toDouble(), property("CSQT_maximum").toDouble());
		return true;
	}
	if (name == "CSQT_value") {
		m_value = property("CSQT_value").toDouble();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_showArrows") {
		w->setButtonSymbols(property("CSQT_showArrows").toBool()
		                    ? QAbstractSpinBox::UpDownArrows
		                    : QAbstractSpinBox::NoButtons);
		return true;
	}
	if (name == "CSQT_color" || name == "CSQT_bgcolor"
			|| name == "CSQT_bordercolor") {
		applyInternalProperties();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteSpinBox::applyInternalProperties()
{
    QuteWidget::applyInternalProperties();

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
    auto w = static_cast<QDoubleSpinBox*>(m_widget);
    // Read the saved value before setRange() can clamp the widget's current
    // value (0 by default) into [minimum, maximum]. The clamp emits
    // valueChanged(), whose slot writes the clamped value back into
    // CSQT_value. Without this, any saved value above a positive minimum
    // (e.g. an OSC port of 47120) was replaced by the minimum on load.
    const double storedValue = property("CSQT_value").toDouble();
    const bool signalsWereBlocked = w->signalsBlocked();
    w->blockSignals(true);
    w->setRange(property("CSQT_minimum").toDouble(),property("CSQT_maximum").toDouble());
	m_value = storedValue;
	double resolution = property("CSQT_resolution").toDouble();
	// A zero step would make the arrow buttons and the wheel do nothing.
	// Older files (and the default dialog value) can contain it, so fall
	// back to an integer step instead of creating a read-only-looking box.
	if (resolution <= 0.0) {
		resolution = 1.0;
		setProperty("CSQT_resolution", resolution);
	}
	m_valueChanged = true;
	int i;
    for (i=0; i < 8; i++) {//     Check for used decimal places.
		double fractpart, intpart;
		fractpart = modf (resolution * pow(10, i), &intpart);
		if (fractpart < 1e-200) {
			break;
		}
	}

    w->setDecimals(i);
    w->setSingleStep(resolution);
    w->setValue(storedValue);
    w->blockSignals(signalsWereBlocked);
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
    w->setAlignment(align);
    w->setButtonSymbols(property("CSQT_showArrows").toBool()
                        ? QAbstractSpinBox::UpDownArrows
                        : QAbstractSpinBox::NoButtons);

    // Resolve colours. The spin box always has a background; when the file did
    // not provide one, use the panel surface behind it.
    QWidget *surface = nullptr;
    for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
         ancestor = ancestor->parentWidget()) {
        if (ancestor->autoFillBackground()) {
            surface = ancestor;
            break;
        }
    }
    if (surface == nullptr)
        surface = parentWidget();
    const QColor fallbackBg = surface != nullptr
            ? surface->palette().color(QPalette::Window)
            : palette().color(QPalette::Window);
    const QColor fallbackFg = surface != nullptr
            ? surface->palette().color(QPalette::WindowText)
            : palette().color(QPalette::WindowText);

    QColor textColor = property("CSQT_color").value<QColor>();
    if (!textColor.isValid())
        textColor = fallbackFg;
    setTextColor(textColor);

    QColor bgColor = property("CSQT_bgcolor").value<QColor>();
    if (!bgColor.isValid())
        bgColor = fallbackBg;
    QColor borderColor = property("CSQT_bordercolor").value<QColor>();
    if (!borderColor.isValid())
        borderColor = textColor;
    setProperty("CSQT_bgcolor", bgColor);
    setProperty("CSQT_bgcolormode", true);
    setProperty("CSQT_bordercolor", borderColor);

    auto sheet = QString(
        "QDoubleSpinBox {"
        "font-family: \"%1\";"
        "font-size: %2px;"
        "color: %3;"
        "background-color: %4; }")
        .arg(property("CSQT_font").toString())
        .arg(QString::number(fontPixelSize()))
        .arg(textColor.name())
        .arg(bgColor.name());
    // A stylesheet color would otherwise survive setEnabled(false).
    sheet += QString(" QDoubleSpinBox:disabled { color:%1; }")
                 .arg(disabledColor(textColor).name());
    m_widget->setStyleSheet(sheet);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

}

void QuteSpinBox::createPropertiesDialog()
{
	QuteText::createPropertiesDialog();
	setChannelCompleter({QStringLiteral("_PresetIndex")});
	dialog->setWindowTitle("SpinBox");

	auto *valueGroup = new QGroupBox(tr("Value"), dialog);
	auto *valueLayout = new QGridLayout(valueGroup);
	valueLayout->setHorizontalSpacing(6);
	valueLayout->addWidget(new QLabel(tr("Range"), valueGroup), 0, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);

	minSpinBox = new CompactDoubleSpinBox(valueGroup);
	minSpinBox->setDecimals(4);
	minSpinBox->setRange(-9999999999.0, 9999999999.0);
	minSpinBox->setFixedWidth(100);
	minSpinBox->setValue(property("CSQT_minimum").toDouble());

	maxSpinBox = new CompactDoubleSpinBox(valueGroup);
	maxSpinBox->setDecimals(4);
	maxSpinBox->setRange(-999999999999.0, 999999999999.0);
	maxSpinBox->setFixedWidth(100);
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

	valueLayout->addWidget(new QLabel(tr("Resolution"), valueGroup), 1, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	resolutionSpinBox = new CompactDoubleSpinBox(valueGroup);
	resolutionSpinBox->setDecimals(6);
	resolutionSpinBox->setRange(0,999999999999.0);
	resolutionSpinBox->setMaximumWidth(100);
	resolutionSpinBox->setValue(property("CSQT_resolution").toDouble());
	valueLayout->addWidget(resolutionSpinBox, 1, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	layout->addWidget(valueGroup, 2, 0, 1, -1);

	// The generic text dialog has rows that do not fit a spin box. Move the
	// controls that do apply into a dedicated Style group and hide the rest.
	text->hide();
	if (labelPtrs.contains("text"))
		labelPtrs["text"]->hide();
	bg->hide();
	// Hide every label belonging to a base row whose control moved into the
	// Style group; otherwise they remain as stray captions.
	for (const char *key : {"font", "textColor", "borderColor", "horizAlign",
	                        "vertAlign", "borderWidth", "borderRadius",
	                        "precision"}) {
		if (QLabel *label = labelPtrs.value(QString::fromLatin1(key)))
			label->hide();
	}
	if (precisionSpinBox != nullptr) {
		precisionSpinBox->hide();
		if (QLabel *precisionLabel = labelPtrs.value("precision"))
			precisionLabel->hide();
	}
	borderWidth->hide();
	borderRadius->hide();
	if (QLabel *label = labelPtrs.value("borderWidth"))
		label->hide();
	if (QLabel *label = labelPtrs.value("borderRadius"))
		label->hide();
	vertAlignmentComboBox->hide();
	if (QLabel *label = labelPtrs.value("vertAlign"))
		label->hide();

	auto *styleGroup = new QGroupBox(tr("Style"), dialog);
	auto *styleLayout = new QGridLayout(styleGroup);
	styleLayout->setHorizontalSpacing(6);
	int styleRow = 0;

	showArrowsCheckBox = new QCheckBox(tr("Show Arrows"), styleGroup);
	showArrowsCheckBox->setChecked(property("CSQT_showArrows").toBool());
	styleLayout->addWidget(showArrowsCheckBox, styleRow++, 0, 1, 2,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	styleLayout->addWidget(new QLabel(tr("Font"), styleGroup), styleRow, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(font);
	fontRow->addWidget(fontSize);
	fontRow->addStretch();
	styleLayout->addLayout(fontRow, styleRow++, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);

	styleLayout->addWidget(new QLabel(tr("Text"), styleGroup), styleRow, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);

	styleLayout->addWidget(textColor, styleRow, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	styleLayout->addWidget(new QLabel(tr("Fill"), styleGroup), styleRow, 2,
	                       Qt::AlignRight|Qt::AlignVCenter);
	styleLayout->addWidget(bgColor, styleRow, 3,
	                       Qt::AlignLeft|Qt::AlignVCenter);

    styleLayout->addItem(new QSpacerItem(4, 4, QSizePolicy::Expanding), styleRow, 4);

    styleRow++;

	styleLayout->addWidget(new QLabel(tr("Border"), styleGroup), styleRow, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	styleLayout->addWidget(borderColor, styleRow, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	styleLayout->addWidget(new QLabel(tr("Align"), styleGroup), styleRow, 2,
	                       Qt::AlignRight|Qt::AlignVCenter);
	styleLayout->addWidget(alignment, styleRow, 3,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	styleLayout->addItem(new QSpacerItem(4, 4, QSizePolicy::Expanding), styleRow, 4);


	layout->addWidget(styleGroup, 4, 0, 1, -1);

	text->setText(static_cast<QDoubleSpinBox *>(m_widget)->text());
}

void QuteSpinBox::applyProperties()
{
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
	setProperty("CSQT_font", font->currentText());
	setProperty("CSQT_fontsize", fontSize->value());
	QColor selectedBg = bgColor->getColor();
	if (!selectedBg.isValid())
		selectedBg = m_widget->palette().color(QPalette::Window);
	setProperty("CSQT_bgcolor", selectedBg);
	setProperty("CSQT_bgcolormode", true);
	setProperty("CSQT_color", textColor->getColor());
	setProperty("CSQT_bordercolor", borderColor->getColor());
	setProperty("CSQT_showArrows", showArrowsCheckBox->isChecked());
    setProperty("CSQT_resolution", resolutionSpinBox->value());
	setProperty("CSQT_value", text->toPlainText().toDouble());
	setProperty("CSQT_maximum", maxSpinBox->value());
	setProperty("CSQT_minimum", minSpinBox->value());
    // setProperty("CSQT_bordermode", border->isChecked() ? "border" : "noborder");
    QuteWidget::applyProperties();  // Must be last so that the widgetChanged signal is last
}

void QuteSpinBox::valueChanged(double value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	setInternalValue(value);
	QPair<QString, double> channelValue(m_channel, value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteSpinBox::editingFinishedSlot()
{
	double value = static_cast<QDoubleSpinBox*>(m_widget)->value();

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	setInternalValue(value);
	QPair<QString, double> channelValue(m_channel, value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteSpinBox::setInternalValue(double value)
{
	m_value = value;
	setProperty("CSQT_value", value);
    m_valueChanged = true;
}

void QuteSpinBox::addContextMenuActions(QMenu &menu)
{
	QuteWidget::addContextMenuActions(menu);
	WidgetLayout *layout = static_cast<WidgetLayout *>(parentWidget());
	if (layout == nullptr)
		return;
	QAction *transformAct = menu.addAction(tr("Transform to ScrollNumber"));
	connect(transformAct, &QAction::triggered, layout,
	        [layout, this]() { layout->transformSpinBoxToScrollNumber(this); });
}

bool QuteSpinBox::eventFilter(QObject *obj, QEvent *event)
{
	if (obj == m_widget && event->type() == QEvent::KeyPress) {
		auto *keyEvent = static_cast<QKeyEvent *>(event);
		if (keyEvent->key() == Qt::Key_Escape) {
			// Move focus back to the panel so the spin box stops consuming
			// keys (and shortcuts such as the edit-mode toggle keep working).
			parentWidget()->setFocus(Qt::OtherFocusReason);
			return true;
		}
	}
	return QuteText::eventFilter(obj, event);
}
