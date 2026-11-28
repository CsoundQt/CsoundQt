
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

#include "qutecombobox.h"
#include "selectcolorbutton.h"
#include "bundledfonts.h"

#include <QAbstractItemView>
#include <QPainter>
#include <QSignalBlocker>
#include <QStyleOptionComboBox>
#include <QTimer>

using namespace Qt::StringLiterals;

// Colour properties can be QColor (file/dialog) or strings (Csound outvalue).
static QColor menuColorFromProperty(const QVariant &value)
{
	QColor color = value.value<QColor>();
	if (!color.isValid())
		color = QColor(value.toString());
	return color;
}

FlatComboBox::FlatComboBox(QWidget *parent) : QComboBox(parent)
{
}

void FlatComboBox::setFlatProperties(bool flat, const QColor &background,
                                     const QColor &foreground, int borderWidth,
                                     int borderRadius,
                                     const QColor &borderColor)
{
	m_flat = flat;
	m_background = background.isValid() ? background : QColor("#eff0f1");
	m_foreground = foreground.isValid() ? foreground : QColor("#34393a");
	m_borderColor = borderColor.isValid() ? borderColor : QColor("#adbdc2");
	m_borderWidth = qMax(0, borderWidth);
	m_borderRadius = qMax(0, borderRadius);
	if (!m_flat) {
		if (view() != nullptr)
			view()->setStyleSheet(QString());
		if (m_styledPopup != nullptr) {
			m_styledPopup->setStyleSheet(QString());
			m_styledPopup.clear();
		}
	}
	update();
}

void FlatComboBox::paintEvent(QPaintEvent *event)
{
	if (!m_flat) {
		QComboBox::paintEvent(event);
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const qreal penWidth = m_borderWidth > 0 ? m_borderWidth : 0.0;
	QRectF body = QRectF(rect()).adjusted(penWidth / 2.0, penWidth / 2.0,
	                                      -penWidth / 2.0, -penWidth / 2.0);
	if (m_borderWidth > 0)
		painter.setPen(QPen(m_borderColor, m_borderWidth));
	else
		painter.setPen(Qt::NoPen);
	painter.setBrush(m_background);
	painter.drawRoundedRect(body, m_borderRadius, m_borderRadius);

	const int arrowWidth = 8;
	const int arrowHeight = 5;
	const int rightPadding = 7;
	const int leftPadding = m_borderWidth + 6;
	QRect textRect = rect().adjusted(leftPadding, 0,
	                                 -(rightPadding + arrowWidth + 2), 0);
	QColor textColor = m_foreground;
	if (!isEnabled())
		textColor.setAlpha(130);
	painter.setPen(textColor);
	painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
	                 fontMetrics().elidedText(currentText(), Qt::ElideRight,
	                                          textRect.width()));

	const QPointF arrowCenter(width() - rightPadding - arrowWidth / 2.0,
	                          height() / 2.0);
	QPolygonF arrow;
	arrow << QPointF(arrowCenter.x() - arrowWidth / 2.0,
	                 arrowCenter.y() - arrowHeight / 2.0)
	      << QPointF(arrowCenter.x() + arrowWidth / 2.0,
	                 arrowCenter.y() - arrowHeight / 2.0)
	      << QPointF(arrowCenter.x(), arrowCenter.y() + arrowHeight / 2.0);
	painter.setPen(Qt::NoPen);
	painter.setBrush(textColor);
	painter.drawPolygon(arrow);
}

void FlatComboBox::applyPopupStyle()
{
	QAbstractItemView *itemView = view();
	if (itemView == nullptr)
		return;
	itemView->setFont(font());
	const QString sheet = QStringLiteral(
	            "QListView { background-color: %1; color: %2;"
	            " border: %3px solid %4; outline: 0; }"
	            "QListView::item { padding: 3px 6px; }"
	            "QListView::item:selected { background-color: %2; color: %1; }")
	        .arg(m_background.name(), m_foreground.name())
	        .arg(m_borderWidth)
	        .arg(m_borderColor.name());
	itemView->setStyleSheet(sheet);
	if (QWidget *popup = itemView->window(); popup != this) {
		if (m_styledPopup != nullptr && m_styledPopup != popup)
			m_styledPopup->setStyleSheet(QString());
		m_styledPopup = popup;
		popup->setProperty("csqtFlatMenuPopup", true);
		popup->setStyleSheet(QStringLiteral(
		            "QFrame[csqtFlatMenuPopup=\"true\"] {"
		            " background-color: %1; border: 0px; }")
		        .arg(m_background.name()));
	}
}

void FlatComboBox::showPopup()
{
	if (m_flat)
		applyPopupStyle();
	QComboBox::showPopup();
}

void FlatComboBox::keyPressEvent(QKeyEvent *event)
{
	if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
	        && view() != nullptr && !view()->isVisible()) {
		showPopup();
		event->accept();
		return;
	}
	QComboBox::keyPressEvent(event);
}

QuteComboBox::QuteComboBox(QWidget *parent) : QuteWidget(parent)
{
    m_widget = new FlatComboBox(this);
    m_widget->setContextMenuPolicy(Qt::NoContextMenu);
	m_widget->setMouseTracking(true); // Necessary to pass mouse tracking to widget panel for _MouseX channels
	m_widget->setFocusPolicy(Qt::StrongFocus); // Enter opens the menu when focused
	//  canFocus(false);
	//   connect((QComboBox *)m_widget, SIGNAL(released()), this, SLOT(buttonReleased()));
    connect(static_cast<QComboBox *>(m_widget), SIGNAL(currentIndexChanged(int)),
            this, SLOT(indexChanged(int)));
	setProperty("CSQT_selectedIndex", 0);
	setProperty("CSQT_menuitems", QString());
	setProperty("CSQT_getitem", QString()); // method-like, read with invalue()
	setProperty("CSQT_setitem", QString()); // method-like, written with outvalue()
	setProperty("CSQT_randomizable", false);
	setProperty("CSQT_randomizableGroup", 0);

	// Flat menu defaults. Light-panel colours are the fallback; creation
	// replaces them with dark-panel colours when needed.
	setProperty("CSQT_flatStyle", false);
	setProperty("CSQT_bgcolor", QColor("#eff0f1"));
	setProperty("CSQT_foreground", QColor("#34393a"));
	setProperty("CSQT_bordercolor", QColor("#adbdc2"));
	setProperty("CSQT_borderWidth", 2);
	setProperty("CSQT_borderRadius", 0);

	QFont comboFont = m_widget->font();
	int fontSize = comboFont.pointSize();
	if (fontSize <= 0)
		fontSize = qRound(comboFont.pointSizeF());
	if (fontSize <= 0)
		fontSize = 10;
	setProperty("CSQT_font", BundledFonts::defaultFamily());
	setProperty("CSQT_fontsize", fontSize);
}

QuteComboBox::~QuteComboBox()
{
}

QuteWidgetType QuteComboBox::getWidgetTypeID() { return QuteWidgetType::DROPDOWN; }

QString QuteComboBox::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	s.writeStartElement("bsbDropdownItemList");
	for (int i = 0; i < static_cast<QComboBox *>(m_widget)->count(); i++) {
		s.writeStartElement("bsbDropdownItem");
		s.writeTextElement("name", static_cast<QComboBox *>(m_widget)->itemText(i));
		s.writeTextElement("value", QString::number(static_cast<QComboBox *>(m_widget)->itemData(i).toInt()) );
		s.writeTextElement("stringvalue", stringValues[i]);
		s.writeEndElement();
	}
	s.writeEndElement();
	s.writeTextElement("selectedIndex", QString::number(((QComboBox *)m_widget)->currentIndex()));
	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", QString::number(property("CSQT_fontsize").toInt()));
	s.writeTextElement("flatStyle", property("CSQT_flatStyle").toBool() ? "true" : "false");
	writeColorElement(s, "bgcolor", menuColorFromProperty(property("CSQT_bgcolor")));
	writeColorElement(s, "foreground", menuColorFromProperty(property("CSQT_foreground")));
	writeColorElement(s, "bordercolor", menuColorFromProperty(property("CSQT_bordercolor")));
	s.writeTextElement("borderWidth", QString::number(property("CSQT_borderWidth").toInt()));
	s.writeTextElement("borderRadius", QString::number(property("CSQT_borderRadius").toInt()));
	s.writeStartElement("randomizable");
	s.writeAttribute("group", QString::number(property("CSQT_randomizableGroup").toInt()));
	s.writeCharacters(property("CSQT_randomizable").toBool() ? "true": "false");
	s.writeEndElement();
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteComboBox::getWidgetType()
{
	return QString("BSBDropdown");
}

QStringList QuteComboBox::transitoryProperties() const
{
	// Menu methods: invalue("<menu>/getitem") returns the current item text;
	// outvalue("<menu>/setitem", "item") selects an item by text. Neither is
	// stored in the widget file.
	return { u"getitem"_s, u"setitem"_s };
}

QHash<QString, QString> QuteComboBox::propertyDescriptions() const
{
	return {
		{ u"menuitems"_s, tr("Comma-separated item list. Readable and writable via "
		                     "invalue/outvalue.") },
		{ u"getitem"_s, tr("Method: current item text, read with invalue.") },
		{ u"setitem"_s, tr("Method: select an item by text, written with outvalue.") },
		{ u"selectedIndex"_s, tr("Zero-based index of the current item") },
	};
}

QString QuteComboBox::getQml()
{
	QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif

	// create model
	QString list = "";
	for (int i = 0; i < static_cast<QComboBox *>(m_widget)->count(); i++) {
		list += "\"" + static_cast<QComboBox *>(m_widget)->itemText(i) + "\",";
	}
	list.chop(1); //remove last comma

	qml = QString(R"(
				  ComboBox {
					  property string channel: "%1"
					  x: %2 * scaleItem.scale
					  y: %3 * scaleItem.scale
					  width: %4 * scaleItem.scale
					  height: %5 * scaleItem.scale
					  model: [ %6 ]
					  currentIndex: %7
					  onCurrentIndexChanged: if (typeof(csound)!='undefined') csound.setControlChannel(channel, currentIndex);
				  }
	)").arg(m_channel).arg(x()).arg(y()).arg(width()).arg(height()).
			arg(list).arg(((QComboBox *)m_widget)->currentIndex());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return qml;
}

void QuteComboBox::setMidiValue(int value)
{
	QComboBox * cb = static_cast<QComboBox *>(m_widget);

	int index = int (value/127.0 * (cb->count()-1));
	cb->setCurrentIndex(index);

	// not sure if this is necessary
	double newval = static_cast<double>(index);
	setValue( newval );
	QPair<QString, double> channelValue(m_channel, newval);
	emit newValue(channelValue);

}

QString QuteComboBox::itemList()
{
	// For old format
	QString list = "";
	for (int i = 0; i < static_cast<QComboBox *>(m_widget)->count(); i++) {
		list += static_cast<QComboBox *>(m_widget)->itemText(i) + ",";
	}
	list.chop(1); //remove last comma
	return list;
}

void QuteComboBox::updateMenuItemsProperty()
{
	setProperty("CSQT_menuitems", itemList());
}

void QuteComboBox::updateCurrentItemState()
{
	auto *combo = static_cast<QComboBox *>(m_widget);
	m_stringValue = combo->currentText();
	setProperty("CSQT_selectedIndex", combo->currentIndex());
}

void QuteComboBox::setText(QString text)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	clearItems();
	QStringList items = text.split(",");
	int counter = 0;
	foreach (QString item, items) {
		addItem(item, counter++, "");
	}
	updateMenuItemsProperty();
	updateCurrentItemState();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteComboBox::clearItems()
{
	m_widget->blockSignals(true);
	static_cast<QComboBox *>(m_widget)->clear();
	m_widget->blockSignals(false);
	stringValues.clear();
	updateMenuItemsProperty();
	updateCurrentItemState();
}

void QuteComboBox::addItem(QString text, double value, QString stringvalue)
{
	m_widget->blockSignals(true);
	static_cast<QComboBox *>(m_widget)->addItem(text, value);
	stringValues.append(stringvalue);
	m_widget->blockSignals(false);
	updateMenuItemsProperty();
}

void QuteComboBox::refreshWidget()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	int val = (int) m_value;
	m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	m_widget->blockSignals(true);
	static_cast<QComboBox *>(m_widget)->setCurrentIndex(val);
	m_widget->blockSignals(false);
	const int current = static_cast<QComboBox *>(m_widget)->currentIndex();
	const QString currentText = static_cast<QComboBox *>(m_widget)->currentText();
	setProperty("CSQT_selectedIndex", current);
	m_stringValue = currentText;
}

bool QuteComboBox::applyProperty(const QString &name)
{
	if (name == "CSQT_selectedIndex") {
		setValue(property("CSQT_selectedIndex").toInt());
		return true;
	}
	if (name == "CSQT_menuitems") {
		setText(property("CSQT_menuitems").toString());
		return true;
	}
	if (name == "CSQT_setitem") {
		const QString item = property("CSQT_setitem").toString();
		auto *combo = static_cast<QComboBox *>(m_widget);
		const int index = combo->findText(item, Qt::MatchExactly);
		if (index >= 0) {
			// outvalue is handled while WidgetLayout holds widgetsMutex. A
			// direct setCurrentIndex() would emit newValue() re-entrantly and
			// the numeric newValue() slot would try to lock widgetsMutex again.
			// Update the UI silently and notify Csound after this call returns.
			{
				QSignalBlocker blocker(combo);
				combo->setCurrentIndex(index);
			}
			m_value = index;
			updateCurrentItemState();
			m_valueChanged = true;
			QTimer::singleShot(0, this, [this, index]() {
				QPair<QString, double> channelValue(m_channel, index);
				emit newValue(channelValue);
			});
		} else {
			const QString widgetId = !m_widgetName.isEmpty() ? m_widgetName
			                                                 : m_channel;
			emit logMessage(tr("CsoundQt warning: menu \"%1\" has no item \"%2\".\n")
			                .arg(widgetId, item), static_cast<int>(MessageRole::Warning));
		}
		return true;
	}
	if (name == "CSQT_flatStyle" || name == "CSQT_bgcolor"
			|| name == "CSQT_foreground" || name == "CSQT_bordercolor"
			|| name == "CSQT_borderWidth" || name == "CSQT_borderRadius") {
		updateFlatStyle();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteComboBox::updateFlatStyle()
{
	auto *combo = static_cast<FlatComboBox *>(m_widget);

	QFont font = combo->font();
	const QString family = property("CSQT_font").toString().trimmed();
	if (!family.isEmpty())
		font.setFamily(BundledFonts::resolveFamily(family));
	int fontSize = property("CSQT_fontsize").toInt();
	if (fontSize <= 0)
		fontSize = 10;
	font.setPointSize(fontSize);
	combo->setFont(font);
	if (combo->view() != nullptr)
		combo->view()->setFont(font);

	combo->setFlatProperties(property("CSQT_flatStyle").toBool(),
	                         menuColorFromProperty(property("CSQT_bgcolor")),
	                         menuColorFromProperty(property("CSQT_foreground")),
	                         property("CSQT_borderWidth").toInt(),
	                         property("CSQT_borderRadius").toInt(),
	                         menuColorFromProperty(property("CSQT_bordercolor")));
}

void QuteComboBox::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
    setValue(property("CSQT_selectedIndex").toInt());
	updateFlatStyle();
}

void QuteComboBox::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle("Menu");
	// Let the Items field use the extra horizontal space when the dialog is
	// resized instead of leaving it in a trailing empty column.
	layout->setColumnStretch(5, 0);
	layout->setColumnStretch(4, 1);
	int row = 4;

	QLabel *label = nullptr;
	++row;

	label = new QLabel(dialog);
    label->setText(tr("Items"));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);

	text = new QLineEdit(dialog);
    text->setToolTip(tr("Items in the menu, separated by commas"));
    text->setMinimumWidth(300);
    text->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    layout->addWidget(text, row, 1, 1, 4);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	text->setText(itemList());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	++row;
	auto *itemsHint = new QLabel(tr("Comma-separated items"), dialog);
	itemsHint->setStyleSheet(u"color: palette(mid);"_s);
	layout->addWidget(itemsHint, row, 1, 1, 4,
	                  Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	label = new QLabel(tr("Font"), dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	fontComboBox = new QComboBox(dialog);
	fontComboBox->setMaximumWidth(200);
	fontComboBox->addItems(BundledFonts::allFamilies());
	fontComboBox->setCurrentText(
	            BundledFonts::resolveFamily(property("CSQT_font").toString()));

	fontSizeSpinBox = new QSpinBox(dialog);
	fontSizeSpinBox->setRange(1, 200);
	fontSizeSpinBox->setValue(property("CSQT_fontsize").toInt());

	// Font family and size sit together, without a "Size" label.
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(fontComboBox);
	fontRow->addWidget(fontSizeSpinBox);
	fontRow->addStretch();
	layout->addLayout(fontRow, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);

	// Flat-menu appearance. The controls are only meaningful when the flat
	// style is enabled, so they are grouped and disabled otherwise.
	++row;
	auto *flatGroup = new QGroupBox(tr("Flat"), dialog);
	auto *flatLayout = new QGridLayout(flatGroup);
	flatLayout->setHorizontalSpacing(6);

	flatStyleCheckBox = new QCheckBox(tr("Flat style"), flatGroup);
	flatStyleCheckBox->setToolTip(tr("Draw the menu with explicit colours and border "
	                                 "instead of the native widget style."));
	flatStyleCheckBox->setChecked(property("CSQT_flatStyle").toBool());
	flatLayout->addWidget(flatStyleCheckBox, 0, 0, 1, 2,
	                      Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *backgroundLabel = new QLabel(tr("Background"), flatGroup);
	flatLayout->addWidget(backgroundLabel, 1, 0,
	                      Qt::AlignRight|Qt::AlignVCenter);
	backgroundColorButton = new SelectColorButton(flatGroup);
	{
		QColor color = menuColorFromProperty(property("CSQT_bgcolor"));
		backgroundColorButton->setColor(color.isValid() ? color : QColor("#eff0f1"));
	}
	flatLayout->addWidget(backgroundColorButton, 1, 1,
	                      Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *foregroundLabel = new QLabel(tr("Text"), flatGroup);
	flatLayout->addWidget(foregroundLabel, 1, 2,
	                      Qt::AlignRight|Qt::AlignVCenter);
	foregroundColorButton = new SelectColorButton(flatGroup);
	{
		QColor color = menuColorFromProperty(property("CSQT_foreground"));
		foregroundColorButton->setColor(color.isValid() ? color : QColor("#34393a"));
	}
	flatLayout->addWidget(foregroundColorButton, 1, 3,
	                      Qt::AlignLeft|Qt::AlignVCenter);
    flatLayout->addItem(new QSpacerItem(4, 4, QSizePolicy::Expanding), 1, 4);


	QLabel *borderLabel = new QLabel(tr("Border"), flatGroup);
		borderColorLabel = borderLabel;
	flatLayout->addWidget(borderLabel, 2, 0,
	                      Qt::AlignRight|Qt::AlignVCenter);
	borderColorButton = new SelectColorButton(flatGroup);
	{
		QColor color = menuColorFromProperty(property("CSQT_bordercolor"));
		borderColorButton->setColor(color.isValid() ? color : QColor("#adbdc2"));
	}
	flatLayout->addWidget(borderColorButton, 2, 1,
	                      Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *borderWidthLabel = new QLabel(tr("Width"), flatGroup);
	flatLayout->addWidget(borderWidthLabel, 2, 2,
	                      Qt::AlignRight|Qt::AlignVCenter);
	borderWidthSpinBox = new QSpinBox(flatGroup);
	borderWidthSpinBox->setRange(0, 20);
	borderWidthSpinBox->setValue(property("CSQT_borderWidth").toInt());
	flatLayout->addWidget(borderWidthSpinBox, 2, 3,
	                      Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *borderRadiusLabel = new QLabel(tr("Border Radius"), flatGroup);
	flatLayout->addWidget(borderRadiusLabel, 3, 0,
	                      Qt::AlignRight|Qt::AlignVCenter);
	borderRadiusSpinBox = new QSpinBox(flatGroup);
	borderRadiusSpinBox->setRange(0, 50);
	borderRadiusSpinBox->setValue(property("CSQT_borderRadius").toInt());
	flatLayout->addWidget(borderRadiusSpinBox, 3, 1,
	                      Qt::AlignLeft|Qt::AlignVCenter);

	layout->addWidget(flatGroup, row, 0, 1, -1);
	++row;

	const QList<QWidget *> flatControls = {
		backgroundLabel, backgroundColorButton, foregroundLabel,
		foregroundColorButton, borderLabel, borderColorButton,
		borderWidthLabel, borderWidthSpinBox, borderRadiusLabel,
		borderRadiusSpinBox
	};
	const auto refreshFlatControls = [this, flatControls]() {
		const bool flat = flatStyleCheckBox->isChecked();
		for (QWidget *widget : flatControls)
			widget->setEnabled(flat);
	};
	connect(flatStyleCheckBox, &QCheckBox::toggled, this, refreshFlatControls);
	refreshFlatControls();
	const QString borderTip = tr("Colour of the border. A border is shown only when the width is greater than 0.");
	borderColorLabel->setToolTip(borderTip);
	borderColorButton->setToolTip(borderTip);
	auto updateBorderColorState = [this](int width) {
		const bool flat = flatStyleCheckBox == nullptr
		        || flatStyleCheckBox->isChecked();
		const bool enabled = flat && width > 0;
		borderColorButton->setEnabled(enabled);
		borderColorLabel->setEnabled(enabled);
	};
	connect(borderWidthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
	        this, updateBorderColorState);
	if (flatStyleCheckBox != nullptr) {
		connect(flatStyleCheckBox, &QCheckBox::toggled, this,
		        [this, updateBorderColorState]() { updateBorderColorState(borderWidthSpinBox->value()); });
	}
	updateBorderColorState(borderWidthSpinBox->value());
}

void QuteComboBox::applyProperties()
{
	setText(text->text()); // This line can't be locked, as itlocks itself internally

	if (fontComboBox != nullptr) {
		setProperty("CSQT_font", fontComboBox->currentText());
		setProperty("CSQT_fontsize", fontSizeSpinBox->value());
	}
	if (flatStyleCheckBox != nullptr) {
		setProperty("CSQT_flatStyle", flatStyleCheckBox->isChecked());
		setProperty("CSQT_bgcolor", backgroundColorButton->getColor());
		setProperty("CSQT_foreground", foregroundColorButton->getColor());
		setProperty("CSQT_bordercolor", borderColorButton->getColor());
		setProperty("CSQT_borderWidth", borderWidthSpinBox->value());
		setProperty("CSQT_borderRadius", borderRadiusSpinBox->value());
	}

	//#ifdef  USE_WIDGET_MUTEX
	//#endif
	//  widgetLock.lockForWrite();
	//  widgetLock.unlock();
	//  setWidgetGeometry(xSpinBox->value(), ySpinBox->value(), wSpinBox->value(), hSpinBox->value());
	QuteWidget::applyProperties();  //Must be last to make sure the widgetChanged signal is last
}


void QuteComboBox::indexChanged(int value)
{
	//  qDebug() << "QuteComboBox::indexChanged" << value;

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	m_value = value;
	m_stringValue = static_cast<QComboBox *>(m_widget)->currentText();
	setProperty("CSQT_selectedIndex", value);
	m_valueChanged = true;
	QPair<QString, double> channelValue(m_channel, m_value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	emit newValue(channelValue);
}
