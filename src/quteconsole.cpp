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

#include "quteconsole.h"
#include "bundledfonts.h"
#include "selectcolorbutton.h"

#include <QSpacerItem>

using namespace Qt::StringLiterals;

QuteConsole::QuteConsole(QWidget *parent) : QuteWidget(parent)
{
	m_widget = new ConsoleWidget(this);
	m_widget->setAutoFillBackground(true);
	m_widget->setMouseTracking(true); // Necessary to pass mouse tracking to widget panel for _MouseX channels
	canFocus(false);

	// Follow the panel's light/dark polarity when a console is created. The
	// console's own colours are stored per widget from this point on.
	const bool darkPanel = WidgetUi::panelBackgroundIsDark(this);
	setProperty("CSQT_font", BundledFonts::resolveFamily(u"JetBrains Mono"_s));
	setProperty("CSQT_fontsize", 8.0);
	setProperty("CSQT_color", darkPanel ? QColor("#eeeeee") : QColor("#1e1e1e"));
	setProperty("CSQT_bgcolor", darkPanel ? QColor("#1e1e1e") : QColor("#eeeeee"));
	setProperty("CSQT_bgcolormode", true);
	applyConsoleStyle();
	//   connect(static_cast<ConsoleWidget *>(m_widget), SIGNAL(popUpMenu(QPoint)), this, SLOT(popUpMenu(QPoint)));
}

QuteConsole::~QuteConsole()
{
}

QuteWidgetType QuteConsole::getWidgetTypeID() { return QuteWidgetType::CONSOLE; }


QString QuteConsole::getWidgetXmlText()
{
	// Consoles are not implemented in blue
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	s.writeTextElement("font", property("CSQT_font").toString());
	s.writeTextElement("fontsize", WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));

	QColor color = WidgetUi::colorFromProperty(property("CSQT_color"));
	writeColorElement(s, "color", color);
	color = WidgetUi::colorFromProperty(property("CSQT_bgcolor"));
	writeColorElement(s, "bgcolor", color,
	                  property("CSQT_bgcolormode").toBool()? "background":"nobackground");

	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteConsole::getWidgetType()
{
	return QString("BSBConsole");
}

void QuteConsole::appendMessage(QString message)
{
	appendMessage(message, (int) MessageRole::Auto);
}

void QuteConsole::appendMessage(QString message, int role)
{
	static_cast<ConsoleWidget *>(m_widget)->appendMessage(message, role);
}

void QuteConsole::scrollToEnd()
{
	//qDebug() << "QuteConsole::refresh()";
	static_cast<ConsoleWidget *>(m_widget)->scrollToEnd();
}

void QuteConsole::setWidgetGeometry(int x,int y,int width,int height)
{
	QuteWidget::setWidgetGeometry(x,y,width, height);
	static_cast<ConsoleWidget *>(m_widget)->setWidgetGeometry(x,y,width, height);
}

void QuteConsole::applyConsoleStyle()
{
	auto *console = static_cast<ConsoleWidget *>(m_widget);
	if (console == nullptr)
		return;
	if (!(property("CSQT_fontsize").toDouble() > 0.0))
		setProperty("CSQT_fontsize", 8.0);
	const QFont font = WidgetUi::widgetFont(this);
	console->setFont(font);
	console->setDefaultFont(font);

	const bool darkPanel = WidgetUi::panelBackgroundIsDark(this);
	const QColor fallbackText = darkPanel ? QColor("#eeeeee") : QColor("#1e1e1e");
	const QColor fallbackBg = darkPanel ? QColor("#1e1e1e") : QColor("#eeeeee");
	const QColor textColor = WidgetUi::colorFromProperty(property("CSQT_color"), fallbackText);
	const QColor bgColor = WidgetUi::colorFromProperty(property("CSQT_bgcolor"), fallbackBg);
	console->setColors(textColor, bgColor, false);
}

void QuteConsole::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	applyConsoleStyle();
}

bool QuteConsole::applyProperty(const QString &name)
{
	if (name == "CSQT_font" || name == "CSQT_fontsize"
	        || name == "CSQT_color" || name == "CSQT_bgcolor"
	        || name == "CSQT_bgcolormode") {
		applyConsoleStyle();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteConsole::createPropertiesDialog()
{
	m_footerRow = 2;
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle(tr("Console"));

	auto *appearanceGroup = new QGroupBox(tr("Appearance"), dialog);
	auto *appearanceLayout = new QGridLayout(appearanceGroup);
	appearanceLayout->setHorizontalSpacing(6);
	appearanceLayout->setVerticalSpacing(6);

	QLabel *fontLabel = new QLabel(tr("Font"), appearanceGroup);
	appearanceLayout->addWidget(fontLabel, 0, 0, Qt::AlignRight|Qt::AlignVCenter);
	fontComboBox = WidgetUi::createFontFamilyComboBox(appearanceGroup);
	fontComboBox->setMinimumWidth(200);
	fontComboBox->setCurrentText(BundledFonts::resolveFamily(property("CSQT_font").toString()));
	fontComboBox->setToolTip(tr("Font family used by the console."));
	fontLabel->setToolTip(fontComboBox->toolTip());
	fontSizeSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 1.0, 999.0, 0.5);
	fontSizeSpinBox->setValue(property("CSQT_fontsize").toDouble());
	fontSizeSpinBox->setToolTip(tr("Console font size in points."));
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(fontComboBox);
	fontRow->addWidget(fontSizeSpinBox);
	fontRow->addStretch();
	appearanceLayout->addLayout(fontRow, 0, 1, 1, 3, Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *textLabel = new QLabel(tr("Text"), appearanceGroup);
	appearanceLayout->addWidget(textLabel, 1, 0, Qt::AlignRight|Qt::AlignVCenter);
	textColorButton = new SelectColorButton(appearanceGroup);
	textColorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_color")));
	textColorButton->setToolTip(tr("Colour of console messages."));
	textLabel->setToolTip(textColorButton->toolTip());
	appearanceLayout->addWidget(textColorButton, 1, 1, Qt::AlignLeft|Qt::AlignVCenter);

	QLabel *backgroundLabel = new QLabel(tr("Background"), appearanceGroup);
	appearanceLayout->addWidget(backgroundLabel, 1, 2, Qt::AlignRight|Qt::AlignVCenter);
	backgroundColorButton = new SelectColorButton(appearanceGroup);
	backgroundColorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_bgcolor")));
	backgroundColorButton->setToolTip(tr("Background colour of the console."));
	backgroundLabel->setToolTip(backgroundColorButton->toolTip());
	appearanceLayout->addWidget(backgroundColorButton, 1, 3,
	                            Qt::AlignLeft|Qt::AlignVCenter);
	appearanceLayout->addItem(
	            new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum),
	            0, 4, 2, 1);
	appearanceLayout->setColumnStretch(4, 1);
	layout->addWidget(appearanceGroup, 1, 0, 1, -1);
	dialog->resize(500, 420);
}

void QuteConsole::applyProperties()
{
	setProperty("CSQT_font", fontComboBox->currentText());
	setProperty("CSQT_fontsize", fontSizeSpinBox->value());
	setProperty("CSQT_color", textColorButton->getColor());
	setProperty("CSQT_bgcolor", backgroundColorButton->getColor());
	setProperty("CSQT_bgcolormode", true);
	QuteWidget::applyProperties();
}

