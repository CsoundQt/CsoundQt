/*
	Copyright (C) 2026 CsoundQt contributors

	This file is part of CsoundQt.

	CsoundQt is free software; you can redistribute it
	and/or modify it under the terms of the GNU Lesser General Public
	License as published by the Free Software Foundation; either
	version 2.1 of the License, or (at your option) any later version.
*/

#include "qutetabcontainer.h"

#include "bundledfonts.h"
#include "selectcolorbutton.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QXmlStreamWriter>

using namespace Qt::StringLiterals;

namespace {

QString tabStyleOf(const QuteWidget *widget)
{
	const QString style = widget->property("CSQT_tabStyle").toString().trimmed().toLower();
	if (style == u"left"_s || style == u"join"_s)
		return style;
	return u"extend"_s;
}

} // namespace

// The inner widget is the painted surface and receives mouse events in
// performance mode. In edit mode the FrameWidget overlay receives them instead.
class TabContainerWidget : public QWidget
{
public:
	explicit TabContainerWidget(QuteTabContainer *owner, QWidget *parent)
		: QWidget(parent), m_owner(owner)
	{
		setMouseTracking(true);
	}

protected:
	void paintEvent(QPaintEvent *event) override
	{
		Q_UNUSED(event);
		QPainter painter(this);
		// All borders are square, so rasterise them on whole pixels. Antialiasing
		// would spread a 1 or 2 px stroke over an extra pixel.
		painter.setRenderHint(QPainter::Antialiasing, false);
		painter.setRenderHint(QPainter::TextAntialiasing, true);

		QColor background = WidgetUi::colorProperty(m_owner, "CSQT_color");
		if (!background.isValid())
			background = palette().color(QPalette::Window);
		const QColor containerBorder = WidgetUi::colorProperty(m_owner, "CSQT_borderColor");
		const int containerWidth = qMax(0, m_owner->propertyPixels("CSQT_borderWidth"));

		painter.setPen(Qt::NoPen);
		painter.fillRect(rect(), background);
		if (containerBorder.isValid() && containerWidth > 0) {
			const qreal half = containerWidth / 2.0;
			QRectF outer = QRectF(rect()).adjusted(half, half, -half, -half);
			QPen borderPen(containerBorder, containerWidth);
			borderPen.setJoinStyle(Qt::MiterJoin);
			borderPen.setCapStyle(Qt::FlatCap);
			painter.setPen(borderPen);
			painter.setBrush(Qt::NoBrush);
			painter.drawRect(outer);
		}

		const QFont baseFont = m_owner->labelFont();
		const bool selectedBold = m_owner->property("CSQT_tabSelectedBold").toBool();
		const bool unselectedBold = m_owner->property("CSQT_tabUnselectedBold").toBool();
		QColor unselectedBg = WidgetUi::colorProperty(m_owner, "CSQT_tabUnselectedBackground");
		QColor selectedBg = WidgetUi::colorProperty(m_owner, "CSQT_tabSelectedBackground");
		QColor unselectedText = WidgetUi::colorProperty(m_owner, "CSQT_tabUnselectedTextColor");
		QColor selectedText = WidgetUi::colorProperty(m_owner, "CSQT_tabSelectedTextColor");
		QColor tabBorder = WidgetUi::colorProperty(m_owner, "CSQT_borderColor");
		const int borderWidth = qMax(0, m_owner->propertyPixels("CSQT_tabBorderWidth"));
		const bool joined = tabStyleOf(m_owner) == u"join"_s;
		const int current = m_owner->currentTab();
		const QStringList labels = m_owner->tabs();
		const QVector<QRectF> rects = m_owner->tabRects();

		for (int i = 0; i < rects.size() && i < labels.size(); ++i) {
			const bool selected = (i == current);
			QRectF r = rects.at(i);
			painter.setBrush(selected ? selectedBg : unselectedBg);
			if (tabBorder.isValid() && borderWidth > 0) {
				QPen tabPen(tabBorder, borderWidth);
				tabPen.setJoinStyle(Qt::MiterJoin);
				tabPen.setCapStyle(Qt::FlatCap);
				painter.setPen(tabPen);
			} else {
				painter.setPen(Qt::NoPen);
			}
			if (selected && joined) {
				// Omit the bottom edge so the selected tab joins the body.
				QPainterPath path;
				path.moveTo(r.bottomLeft());
				path.lineTo(r.topLeft());
				path.lineTo(r.topRight());
				path.lineTo(r.bottomRight());
				painter.drawPath(path);
			} else {
				painter.drawRect(r);
			}

			QFont labelFont = baseFont;
			labelFont.setBold(selected ? selectedBold : unselectedBold);
			painter.setFont(labelFont);
			painter.setPen(selected ? selectedText : unselectedText);
			painter.drawText(r, Qt::AlignCenter, labels.at(i));
		}

		if (!isEnabled())
			QuteWidget::paintDisabledOverlay(painter, rect());
	}

	void mousePressEvent(QMouseEvent *event) override
	{
		const int index = m_owner->tabAt(event->position().toPoint());
		if (index >= 0) {
			m_owner->selectTab(index);
			event->accept();
			return;
		}
		QWidget::mousePressEvent(event);
	}

private:
	QuteTabContainer *m_owner = nullptr;
};

QuteTabContainer::QuteTabContainer(QWidget *parent) : QuteWidget(parent)
{
	m_containerWidget = new TabContainerWidget(this, this);
	m_widget = m_containerWidget;
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
	m_widget->setFocusPolicy(Qt::NoFocus);

	setProperty("CSQT_objectName", QString());
	setProperty("CSQT_tabs", QStringList{u"Tab 1"_s, u"Tab 2"_s});
	m_tabs = property("CSQT_tabs").toStringList();
	setProperty("CSQT_value", 0.0);
	m_value = 0;

	QColor panelBackground;
	QColor panelForeground;
	if (QWidget *panel = parentWidget()) {
		panelBackground = panel->property("CSQT_bgcolor").value<QColor>();
		if (!panelBackground.isValid() || !panel->property("CSQT_bg").toBool())
			panelBackground = panel->palette().color(QPalette::Window);
		panelForeground = panel->property("CSQT_defaultForeground").value<QColor>();
	}
	if (!panelBackground.isValid())
		panelBackground = palette().color(QPalette::Window);
	if (!panelForeground.isValid())
		panelForeground = palette().color(QPalette::WindowText);
	const bool lightPanel = !WidgetUi::panelBackgroundIsDark(this);
	const QColor containerBackground = lightPanel
	        ? QColor(u"#f4f4f4"_s) : QColor(u"#2e3032"_s);
	const QColor selectedBackground = lightPanel
	        ? QColor(u"#dfdef7"_s) : QColor(u"#4a4870"_s);
	const QColor borderColor = lightPanel
	        ? QColor(u"#adbdc2"_s) : QColor(u"#5c6064"_s);
	const QColor unselectedText =
	        WidgetUi::blendColors(panelBackground, panelForeground, 0.65);

	setProperty("CSQT_tabUnselectedBackground", containerBackground.name());
	setProperty("CSQT_tabSelectedBackground", selectedBackground.name());
	setProperty("CSQT_tabUnselectedTextColor", unselectedText.name());
	setProperty("CSQT_tabSelectedTextColor", panelForeground.name());
	setProperty("CSQT_tabSelectedBold", false);
	setProperty("CSQT_tabUnselectedBold", false);
	setProperty("CSQT_tabBorderWidth", 2);
	setProperty("CSQT_font", QApplication::font().family());
	setProperty("CSQT_fontsize", 12.0);
	setProperty("CSQT_color", containerBackground.name());
	setProperty("CSQT_borderColor", borderColor.name());
	setProperty("CSQT_borderWidth", 2);
	setProperty("CSQT_tabHPadding", 6);
	setProperty("CSQT_tabVPadding", 4);
	setProperty("CSQT_tabStyle", u"extend"_s);

	updateGeometryFromTabs();
}

QuteTabContainer::~QuteTabContainer() = default;

QuteWidgetType QuteTabContainer::getWidgetTypeID() { return QuteWidgetType::TABCONTAINER; }

QString QuteTabContainer::getWidgetType() { return u"BSBTabContainer"_s; }

QHash<QString, QString> QuteTabContainer::propertyDescriptions() const
{
	auto descriptions = QuteWidget::propertyDescriptions();
	descriptions.insert(u"tabs"_s, tr("Tab labels, one per line. Spaces widen a tab."));
	descriptions.insert(u"tabUnselectedBackground"_s, tr("Background colour of an unselected tab."));
	descriptions.insert(u"tabSelectedBackground"_s, tr("Background colour of the selected tab."));
	descriptions.insert(u"tabUnselectedTextColor"_s, tr("Text colour of an unselected tab."));
	descriptions.insert(u"tabSelectedTextColor"_s, tr("Text colour of the selected tab."));
	descriptions.insert(u"tabSelectedBold"_s, tr("Draw the selected tab label in bold."));
	descriptions.insert(u"tabUnselectedBold"_s, tr("Draw unselected tab labels in bold."));
	descriptions.insert(u"tabBorderWidth"_s, tr("Border width of the tabs in points."));
	descriptions.insert(u"font"_s, tr("Font family used by the tab labels."));
	descriptions.insert(u"fontsize"_s, tr("Font size of the tab labels in points."));
	descriptions.insert(u"color"_s, tr("Background colour of the whole container."));
	descriptions.insert(u"borderColor"_s, tr("Border colour of the whole container."));
	descriptions.insert(u"borderWidth"_s, tr("Border width of the whole container in points."));
	descriptions.insert(u"tabHPadding"_s, tr("Horizontal padding of each tab label in points."));
	descriptions.insert(u"tabVPadding"_s, tr("Vertical padding of each tab label in points."));
	descriptions.insert(u"tabStyle"_s, tr("Tab layout: left, extend or join."));
	return descriptions;
}

QFont QuteTabContainer::labelFont() const
{
	return WidgetUi::widgetFont(this);
}

QSize QuteTabContainer::minimumTabSize() const
{
	const QFontMetrics metrics(labelFont());
	const int border = qMax(qMax(0, propertyPixels("CSQT_borderWidth")),
	                        qMax(0, propertyPixels("CSQT_tabBorderWidth")));
	const int hpad = qMax(0, propertyPixels("CSQT_tabHPadding"));
	const int vpad = qMax(0, propertyPixels("CSQT_tabVPadding"));
	// The first tab shares the widget's left and top border, so only one
	// border width is reserved on those sides.
	int width = border;
	for (const QString &label : m_tabs)
		width += metrics.horizontalAdvance(label) + 2 * hpad;
	return QSize(qMax(24 + border, width),
	             qMax(16 + border, metrics.height() + 2 * vpad + border));
}

QSize QuteTabContainer::minimumSizeHint() const { return minimumTabSize(); }

QSize QuteTabContainer::sizeHint() const { return minimumTabSize(); }

QSize QuteTabContainer::constrainedWidgetSize(int w, int h) const
{
	const QSize min = minimumTabSize();
	return QSize(qMax(w, min.width()), qMax(h, min.height()));
}

QVector<QRectF> QuteTabContainer::tabRects() const
{
	QVector<QRectF> rects;
	const QFontMetrics metrics(labelFont());
	const int tabBorder = qMax(0, propertyPixels("CSQT_tabBorderWidth"));
	const int hpad = qMax(0, propertyPixels("CSQT_tabHPadding"));
	const int vpad = qMax(0, propertyPixels("CSQT_tabVPadding"));
	const qreal height = metrics.height() + 2 * vpad;

	QVector<qreal> widths;
	widths.reserve(m_tabs.size());
	qreal total = 0;
	for (const QString &label : m_tabs) {
		const qreal width = metrics.horizontalAdvance(label) + 2 * hpad;
		widths.append(width);
		total += width;
	}
	// Optionally stretch the tabs to the available width. The extra space is
	// shared equally so the relative widths still follow the label lengths.
	const qreal available = width() - tabBorder;
	if (tabStyleOf(this) != u"left"_s && !widths.isEmpty()
	        && available > total) {
		const qreal extra = (available - total) / widths.size();
		for (int i = 0; i < widths.size(); ++i)
			widths[i] += extra;
	}

	// Qt centres a pen on the rectangle path. Placing the tab path at half the
	// *tab* border width keeps the complete stroke inside the widget, even when
	// the tab border is wider than the container border; otherwise the outer
	// half would be clipped at the left/top/right edges. With equal widths the
	// stroke still overlaps the widget border exactly. Adjacent tabs share the
	// same path at their common edge.
	const qreal edge = tabBorder / 2.0;
	qreal x = edge;
	for (qreal width : widths) {
		rects.append(QRectF(x, edge, width, height));
		x += width;
	}
	return rects;
}

int QuteTabContainer::tabAt(const QPoint &pos) const
{
	const QVector<QRectF> rects = tabRects();
	for (int i = 0; i < rects.size(); ++i) {
		if (rects.at(i).contains(QPointF(pos)))
			return i;
	}
	return -1;
}

void QuteTabContainer::updateGeometryFromTabs()
{
	const QSize min = minimumTabSize();
	if (width() < min.width() || height() < min.height()) {
		const int w = qMax(width(), min.width());
		const int h = qMax(height(), min.height());
		setProperty("CSQT_width", pointsFromPixels(w));
		setProperty("CSQT_height", pointsFromPixels(h));
		setWidgetGeometry(x(), y(), w, h);
	}
	updateAppearance();
}

void QuteTabContainer::updateAppearance()
{
	m_tabs = property("CSQT_tabs").toStringList();
	const int current = currentTab();
	if (m_value != current)
		m_value = current;
	m_containerWidget->update();
	update();
}

void QuteTabContainer::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	updateGeometryFromTabs();
}

bool QuteTabContainer::applyProperty(const QString &name)
{
	static const QStringList styleProperties{
		u"CSQT_tabs"_s, u"CSQT_tabStyle"_s,
		u"CSQT_tabUnselectedBackground"_s,
		u"CSQT_tabSelectedBackground"_s, u"CSQT_tabUnselectedTextColor"_s,
		u"CSQT_tabSelectedTextColor"_s,
		u"CSQT_tabSelectedBold"_s, u"CSQT_tabUnselectedBold"_s,
		u"CSQT_tabBorderWidth"_s,
		u"CSQT_tabHPadding"_s, u"CSQT_tabVPadding"_s,
		u"CSQT_font"_s, u"CSQT_fontsize"_s,
		u"CSQT_color"_s, u"CSQT_borderColor"_s, u"CSQT_borderWidth"_s,
		u"CSQT_value"_s};
	if (name == u"CSQT_value"_s) {
		setValue(property(name.toLocal8Bit().constData()).toDouble());
		return true;
	}
	if (name == u"CSQT_tabStyle"_s) {
		if (property(name.toLocal8Bit().constData()).toString() == u"join"_s) {
			setProperty("CSQT_tabSelectedBackground",
			            property("CSQT_color").toString());
		}
		updateAppearance();
		return true;
	}
	if (!styleProperties.contains(name))
		return QuteWidget::applyProperty(name);
	if (name == u"CSQT_tabs"_s || name == u"CSQT_font"_s
	        || name == u"CSQT_fontsize"_s || name == u"CSQT_tabHPadding"_s
	        || name == u"CSQT_tabVPadding"_s || name == u"CSQT_borderWidth"_s) {
		updateGeometryFromTabs();
	} else {
		updateAppearance();
	}
	return true;
}

void QuteTabContainer::setValue(double value)
{
	const int index = m_tabs.isEmpty() ? 0 : qBound(0, int(value), m_tabs.size() - 1);
	QuteWidget::setValue(double(index));
	updateAppearance();
	emit tabChanged(currentTab());
}

void QuteTabContainer::selectTab(int index)
{
	if (index < 0 || index >= m_tabs.size() || index == currentTab())
		return;
	setValue(index);
	markChanged();
	emit newValue(QPair<QString, double>(m_channel, double(index)));
}

bool QuteTabContainer::editModeClick(const QPoint &pos)
{
	const int index = tabAt(pos);
	if (index < 0 || index == currentTab())
		return false;
	selectTab(index);
	return true;
}

void QuteTabContainer::setAssignment(const QString &uuid, int tab)
{
	if (uuid.isEmpty())
		return;
	if (tab < 0)
		m_assignments.remove(uuid);
	else
		m_assignments.insert(uuid, tab);
}

void QuteTabContainer::removeAssignment(const QString &uuid)
{
	m_assignments.remove(uuid);
}

QString QuteTabContainer::getWidgetXmlText()
{
	xmlText.clear();
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

	s.writeStartElement(u"tabs"_s);
	for (const QString &label : m_tabs)
		s.writeTextElement(u"tab"_s, label);
	s.writeEndElement();
	QHash<QString, int>::const_iterator it = m_assignments.constBegin();
	while (it != m_assignments.constEnd()) {
		s.writeStartElement(u"assign"_s);
		s.writeAttribute(u"uuid"_s, it.key());
		s.writeAttribute(u"tab"_s, QString::number(it.value()));
		s.writeEndElement();
		++it;
	}

	s.writeTextElement(u"font"_s, property("CSQT_font").toString());
	s.writeTextElement(u"fontsize"_s, WidgetUi::formatPoints(property("CSQT_fontsize").toDouble()));
	s.writeTextElement(u"tabHPadding"_s, WidgetUi::formatPoints(property("CSQT_tabHPadding").toDouble()));
	s.writeTextElement(u"tabVPadding"_s, WidgetUi::formatPoints(property("CSQT_tabVPadding").toDouble()));
	s.writeTextElement(u"tabSelectedBold"_s,
	                   property("CSQT_tabSelectedBold").toBool() ? u"true"_s : u"false"_s);
	s.writeTextElement(u"tabUnselectedBold"_s,
	                   property("CSQT_tabUnselectedBold").toBool() ? u"true"_s : u"false"_s);
	s.writeTextElement(u"tabStyle"_s, tabStyleOf(this));
	s.writeTextElement(u"tabBorderWidth"_s, WidgetUi::formatPoints(property("CSQT_tabBorderWidth").toDouble()));
	s.writeTextElement(u"borderWidth"_s, WidgetUi::formatPoints(property("CSQT_borderWidth").toDouble()));

	writeColorElement(s, u"color"_s, WidgetUi::colorProperty(this, "CSQT_color"));
	writeColorElement(s, u"tabUnselectedBackground"_s,
	                  WidgetUi::colorProperty(this, "CSQT_tabUnselectedBackground"));
	writeColorElement(s, u"tabSelectedBackground"_s,
	                  WidgetUi::colorProperty(this, "CSQT_tabSelectedBackground"));
	writeColorElement(s, u"tabUnselectedTextColor"_s,
	                  WidgetUi::colorProperty(this, "CSQT_tabUnselectedTextColor"));
	writeColorElement(s, u"tabSelectedTextColor"_s,
	                  WidgetUi::colorProperty(this, "CSQT_tabSelectedTextColor"));
	writeColorElement(s, u"borderColor"_s,
	                  WidgetUi::colorProperty(this, "CSQT_borderColor"));

	s.writeEndElement(); // bsbObject
	return xmlText;
}

void QuteTabContainer::createPropertiesDialog()
{
	m_footerRow = 4;
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle(tr("Tab Container"));

	// Tabs: comma-separated, like the menu widget's item list.
	auto *tabsGroup = new QGroupBox(tr("Tabs"), dialog);
	auto *tabsLayout = new QVBoxLayout(tabsGroup);
	m_tabsEdit = new QLineEdit(tabsGroup);
	m_tabsEdit->setText(m_tabs.join(u','));
	m_tabsEdit->setPlaceholderText(tr("Comma-separated tabs"));
	m_tabsEdit->setToolTip(tr("Tab labels, separated by commas. Add spaces to widen a tab."));
	m_tabsEdit->setMinimumWidth(300);
	tabsLayout->addWidget(m_tabsEdit);
	auto *styleRow = new QHBoxLayout;
	styleRow->setContentsMargins(0, 0, 0, 0);
	styleRow->setSpacing(6);
	styleRow->addWidget(new QLabel(tr("Tab Style"), tabsGroup));
	m_styleCombo = new QComboBox(tabsGroup);
	m_styleCombo->addItem(tr("Left Aligned"), u"left"_s);
	m_styleCombo->addItem(tr("Extend"), u"extend"_s);
	m_styleCombo->addItem(tr("Join"), u"join"_s);
	const int styleIndex = m_styleCombo->findData(tabStyleOf(this));
	m_styleCombo->setCurrentIndex(styleIndex >= 0 ? styleIndex : 1);
	styleRow->addWidget(m_styleCombo);
	styleRow->addStretch();
	tabsLayout->addLayout(styleRow);
	layout->addWidget(tabsGroup, 1, 0, 1, -1);

	// Tab style
	auto *styleGroup = new QGroupBox(tr("Tab Style"), dialog);
	auto *styleLayout = new QGridLayout(styleGroup);
	styleLayout->setHorizontalSpacing(6);
	styleLayout->setColumnMinimumWidth(0, 120);
	styleLayout->setColumnStretch(3, 1);
	int row = 0;
	auto addLabel = [styleLayout, styleGroup](int r, const QString &text) {
		styleLayout->addWidget(new QLabel(text, styleGroup), r, 0, Qt::AlignRight|Qt::AlignVCenter);
	};
	const auto makeColorButton = [this, styleGroup](const char *propertyName) {
		auto *button = new SelectColorButton(styleGroup);
		button->setColor(WidgetUi::colorProperty(this, propertyName));
		button->setFixedWidth(64);
		return button;
	};

	addLabel(row, tr("Font"));
	m_fontCombo = WidgetUi::createFontFamilyComboBox(styleGroup);
	m_fontCombo->setCurrentText(
	            BundledFonts::resolveFamily(property("CSQT_font").toString()));
	m_fontSizeSpin = WidgetUi::createPointSpinBox(styleGroup, 1.0, 200.0, 0.5);
	m_fontSizeSpin->setValue(property("CSQT_fontsize").toDouble());
	m_fontSizeSpin->setFixedWidth(72);
	auto *fontRow = new QHBoxLayout;
	fontRow->setContentsMargins(0, 0, 0, 0);
	fontRow->setSpacing(6);
	fontRow->addWidget(m_fontCombo);
	fontRow->addWidget(m_fontSizeSpin);
	fontRow->addStretch();
	styleLayout->addLayout(fontRow, row++, 1);

	addLabel(row, tr("Padding"));
	m_tabVPaddingSpin = WidgetUi::createPointSpinBox(styleGroup, 0.0, 100.0);
	m_tabVPaddingSpin->setValue(property("CSQT_tabVPadding").toDouble());
	m_tabVPaddingSpin->setFixedWidth(72);
	m_tabVPaddingSpin->setToolTip(tr("Vertical padding (top and bottom), in points."));
	m_tabHPaddingSpin = WidgetUi::createPointSpinBox(styleGroup, 0.0, 100.0);
	m_tabHPaddingSpin->setValue(property("CSQT_tabHPadding").toDouble());
	m_tabHPaddingSpin->setFixedWidth(72);
	m_tabHPaddingSpin->setToolTip(tr("Horizontal padding (left and right), in points."));
	auto *paddingRow = new QHBoxLayout;
	paddingRow->setContentsMargins(0, 0, 0, 0);
	paddingRow->setSpacing(6);
	paddingRow->addWidget(m_tabVPaddingSpin);
	paddingRow->addWidget(m_tabHPaddingSpin);
	paddingRow->addStretch();
	styleLayout->addLayout(paddingRow, row++, 1);

	addLabel(row, tr("Border Width"));
	m_tabBorderWidthSpin = WidgetUi::createPointSpinBox(styleGroup, 0.0, 32.0);
	m_tabBorderWidthSpin->setValue(property("CSQT_tabBorderWidth").toDouble());
	styleLayout->addWidget(m_tabBorderWidthSpin, row++, 1);

	// Colour matrix: rows Background/Text/Bold, columns Selected/Unselected. Keep it
	// as a compact nested grid so the buttons stay next to each other instead
	// of inheriting the wide font/control column.
	auto *colorMatrix = new QGridLayout;
	colorMatrix->setHorizontalSpacing(6);
	colorMatrix->setContentsMargins(0, 0, 0, 0);
	colorMatrix->setColumnMinimumWidth(0, 120);
	auto *selectedHeader = new QLabel(tr("Selected"), styleGroup);
	auto *unselectedHeader = new QLabel(tr("Unselected"), styleGroup);
	selectedHeader->setAlignment(Qt::AlignHCenter);
	unselectedHeader->setAlignment(Qt::AlignHCenter);
	colorMatrix->addWidget(selectedHeader, 0, 1);
	colorMatrix->addWidget(unselectedHeader, 0, 2);
	colorMatrix->addWidget(new QLabel(tr("Background"), styleGroup), 1, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	m_selectedBgButton = makeColorButton("CSQT_tabSelectedBackground");
	m_unselectedBgButton = makeColorButton("CSQT_tabUnselectedBackground");
	colorMatrix->addWidget(m_selectedBgButton, 1, 1);
	colorMatrix->addWidget(m_unselectedBgButton, 1, 2);
	colorMatrix->addWidget(new QLabel(tr("Text"), styleGroup), 2, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	m_selectedTextButton = makeColorButton("CSQT_tabSelectedTextColor");
	m_unselectedTextButton = makeColorButton("CSQT_tabUnselectedTextColor");
	colorMatrix->addWidget(m_selectedTextButton, 2, 1);
	colorMatrix->addWidget(m_unselectedTextButton, 2, 2);
	colorMatrix->addWidget(new QLabel(tr("Bold"), styleGroup), 3, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	m_selectedBoldCheck = new QCheckBox(styleGroup);
	m_selectedBoldCheck->setChecked(property("CSQT_tabSelectedBold").toBool());
	colorMatrix->addWidget(m_selectedBoldCheck, 3, 1, Qt::AlignHCenter);
	m_unselectedBoldCheck = new QCheckBox(styleGroup);
	m_unselectedBoldCheck->setChecked(property("CSQT_tabUnselectedBold").toBool());
	colorMatrix->addWidget(m_unselectedBoldCheck, 3, 2, Qt::AlignHCenter);
	// Keep the matrix compact: all spare width goes to a trailing spacer, so
	// the headers stay centred over their buttons instead of drifting right.
	colorMatrix->setColumnStretch(3, 1);
	colorMatrix->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding,
	                                     QSizePolicy::Minimum),
	                     0, 3, colorMatrix->rowCount(), 1);
	styleLayout->addLayout(colorMatrix, row++, 0, 1, 3);

	// Keep the controls left-aligned when the dialog is widened.
	styleLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding,
	                                     QSizePolicy::Minimum),
	                     0, 3, styleLayout->rowCount(), 1);
	layout->addWidget(styleGroup, 2, 0, 1, -1);

	// Container style
	auto *containerGroup = new QGroupBox(tr("Container"), dialog);
	auto *containerLayout = new QGridLayout(containerGroup);
	containerLayout->setHorizontalSpacing(6);
	containerLayout->setColumnMinimumWidth(0, 100);
	containerLayout->setColumnMinimumWidth(2, 100);
	containerLayout->setColumnStretch(4, 1);
	containerLayout->addWidget(new QLabel(tr("Background"), containerGroup), 0, 0,
	                           Qt::AlignRight|Qt::AlignVCenter);
	m_backgroundButton = new SelectColorButton(containerGroup);
	m_backgroundButton->setColor(WidgetUi::colorProperty(this, "CSQT_color"));
	m_backgroundButton->setFixedWidth(64);
	containerLayout->addWidget(m_backgroundButton, 0, 1);
	containerLayout->addWidget(new QLabel(tr("Border"), containerGroup), 0, 2,
	                           Qt::AlignRight|Qt::AlignVCenter);
	m_borderColorButton = new SelectColorButton(containerGroup);
	m_borderColorButton->setColor(WidgetUi::colorProperty(this, "CSQT_borderColor"));
	m_borderColorButton->setFixedWidth(64);
	containerLayout->addWidget(m_borderColorButton, 0, 3);
	containerLayout->addWidget(new QLabel(tr("Border Width"), containerGroup), 1, 0,
	                           Qt::AlignRight|Qt::AlignVCenter);
	m_borderWidthSpin = WidgetUi::createPointSpinBox(containerGroup, 0.0, 32.0);
	m_borderWidthSpin->setValue(property("CSQT_borderWidth").toDouble());
	containerLayout->addWidget(m_borderWidthSpin, 1, 1);
	containerLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Expanding,
	                                         QSizePolicy::Minimum),
	                         0, 4, containerLayout->rowCount(), 1);
	layout->addWidget(containerGroup, 3, 0, 1, -1);

	// Entering Join mode makes the selected tab adopt the container background
	// once; the user can change the colour afterwards.
	connect(m_styleCombo, &QComboBox::currentIndexChanged, this, [this]() {
		if (m_styleCombo->currentData().toString() == u"join"_s
		        && m_backgroundButton != nullptr) {
			m_selectedBgButton->setColor(m_backgroundButton->getColor());
		}
	});
}

void QuteTabContainer::applyProperties()
{
	const QString tabText = m_tabsEdit->text();
	QStringList newTabs = tabText.isEmpty() ? QStringList() : tabText.split(u',');
	setProperty("CSQT_tabs", newTabs);
	setProperty("CSQT_tabStyle", m_styleCombo->currentData().toString());
	setProperty("CSQT_font", m_fontCombo->currentText());
	setProperty("CSQT_fontsize", m_fontSizeSpin->value());
	setProperty("CSQT_tabHPadding", m_tabHPaddingSpin->value());
	setProperty("CSQT_tabVPadding", m_tabVPaddingSpin->value());
	setProperty("CSQT_tabBorderWidth", m_tabBorderWidthSpin->value());
	setProperty("CSQT_borderWidth", m_borderWidthSpin->value());
	setProperty("CSQT_color", m_backgroundButton->getColor());
	setProperty("CSQT_borderColor", m_borderColorButton->getColor());
	setProperty("CSQT_tabUnselectedBackground", m_unselectedBgButton->getColor());
	setProperty("CSQT_tabSelectedBackground", m_selectedBgButton->getColor());
	setProperty("CSQT_tabUnselectedTextColor", m_unselectedTextButton->getColor());
	setProperty("CSQT_tabSelectedTextColor", m_selectedTextButton->getColor());
	setProperty("CSQT_tabSelectedBold", m_selectedBoldCheck->isChecked());
	setProperty("CSQT_tabUnselectedBold", m_unselectedBoldCheck->isChecked());
	QuteWidget::applyProperties();
}

