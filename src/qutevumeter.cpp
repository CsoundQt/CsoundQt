/*
	Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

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

#include "qutevumeter.h"
#include "widgetruler.h"

#include <algorithm>
#include <cmath>

#include <QPainter>
#include <QLinearGradient>
#include <QXmlStreamWriter>
#include <QGridLayout>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
using namespace Qt::StringLiterals;

// ------------------------------------------------------ VUMeterWidget

static WidgetRuler::Mode toWidgetRulerMode(VUMeterWidget::RulerMode mode)
{
	switch (mode) {
	case VUMeterWidget::RulerHide:
		return WidgetRuler::Hide;
	case VUMeterWidget::RulerCompact:
		return WidgetRuler::Compact;
	case VUMeterWidget::RulerFull:
	default:
		return WidgetRuler::Full;
	}
}

VUMeterWidget::VUMeterWidget(QWidget *parent) : QWidget(parent)
{
	setFocusPolicy(Qt::NoFocus);
	setMouseTracking(false);
	setAttribute(Qt::WA_TransparentForMouseEvents, true); // output only
}

double VUMeterWidget::fractionForDb(double db) const
{
	// The dB scale is already logarithmic; this adds a further (configurable)
	// skew so the top of the scale gets more room, as on DAW meters.
	return ValueMapping{ m_min, m_max, m_exponent }.toPosition(db);
}

void VUMeterWidget::paintEvent(QPaintEvent * /*event*/)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, false);

	const bool vertical = isVertical();
	const QRectF full = rect();

	const QVector<double> dbCandidates = WidgetRuler::dbMajorTicks();

	// Reserve space for the widest candidate label, not only the two ends.
	const QString widestLabel = WidgetRuler::widestDbLabel(m_min, m_max, this);

	// The stored rect is the meter body only and the ruler lives in extra space
	// around it. The space is always reserved (as for a compact ruler) so
	// hiding the ruler never resizes the body.
	const WidgetRuler::Mode rulerMode = toWidgetRulerMode(m_rulerMode);
	const WidgetRuler::Mode layoutMode = (rulerMode == WidgetRuler::Hide)
			? WidgetRuler::Compact : rulerMode;
	const WidgetRuler::Geometry rulerGeometry = WidgetRuler::layout(
			full, vertical, layoutMode,
			WidgetRuler::dbLabel(m_min), WidgetRuler::dbLabel(m_max), widestLabel,
			this);
	if (!rulerGeometry.valid) {
		return;
	}
	const QRectF bar = rulerGeometry.bar;
	const QRectF scale = rulerGeometry.scale;

	// Meter background.
	if (m_drawBackground) {
		p.fillRect(bar, m_bgColor);
	}

	// Disabled: grey only the meter bar (not the ruler area) and show no value.
	const bool enabled = isEnabled();
	if (!enabled) {
		QuteWidget::paintDisabledOverlay(p, bar.toRect());
	}

	// Filled portion. The gradient depends only on the range/exponent and the
	// scale rect (not on the value), so it is cached and rebuilt only when one
	// of those changes.
	if (enabled) {
		const double frac = fractionForDb(m_value);
		QRectF fillRect = scale;
		if (vertical) {
			fillRect.setTop(scale.bottom() - scale.height() * frac);
		} else {
			fillRect.setWidth(scale.width() * frac);
		}
		if (!m_gradientValid || m_gradMin != m_min || m_gradMax != m_max
		        || m_gradExp != m_exponent || m_gradRect != scale
		        || m_gradVertical != vertical) {
			QLinearGradient grad;
			if (vertical) {
				grad = QLinearGradient(scale.left(), scale.bottom(), scale.left(), scale.top());
			} else {
				grad = QLinearGradient(scale.left(), scale.top(), scale.right(), scale.top());
			}
			// Colour stops are anchored to dB values (not to fractions of the bar),
			// so a colour always corresponds to the same dB regardless of the skew:
			// green up to -18 dB, yellow around -6 dB, red at/above 0 dB.
			QVector<QPair<double, QColor>> stops;
			// Adds an interior stop only when the dB value lies inside the range
			// (the endpoints are added explicitly below).
			auto addStop = [&](double db, const QColor &color) {
				if (db > m_min && db <= m_max) {
					stops << qMakePair(db, color);
				}
			};
			stops << qMakePair(m_min, QColor(40, 50, 56));
			addStop(-90.0, QColor(40, 50, 56));
			addStop(-60.0, QColor(55, 71, 79));
			addStop(-48.0, QColor(23, 107, 80));
			addStop(-36.0, QColor(32, 164, 100));
			addStop(-24.0, QColor(101, 200, 74));
			addStop(-18.0, QColor(185, 217, 43));
			addStop(-12.0, QColor(240, 210, 47));
			addStop(-6.0,  QColor(245, 165, 35));
			addStop(-2.0,  QColor(230, 60, 53));
			addStop(0.0,   QColor(255, 23, 68));
			addStop(+12.1, QColor(255, 0, 170));
			stops << qMakePair(m_max, QColor(255, 0, 170));
			std::sort(stops.begin(), stops.end(),
			          [](const QPair<double, QColor> &a, const QPair<double, QColor> &b) {
			              return a.first < b.first;
			          });
			for (const auto &stop : stops) {
				grad.setColorAt(std::clamp(fractionForDb(stop.first), 0.0, 1.0), stop.second);
			}
			m_gradient = grad;
			m_gradMin = m_min;
			m_gradMax = m_max;
			m_gradExp = m_exponent;
			m_gradRect = scale;
			m_gradVertical = vertical;
			m_gradientValid = true;
		}
		p.fillRect(fillRect, m_gradient);
	}

	// Border.
	p.setPen(m_borderColor);
	p.setBrush(Qt::NoBrush);
	p.drawRect(bar.adjusted(0, 0, -1, -1));

	// Ruler: labelled dB ticks (the values DAW meters usually show) plus, in
	// full mode, minor ticks between them. Min, max and 0 dB are always
	// labelled. The drawing itself is shared with the flat slider.
	if (rulerMode != WidgetRuler::Hide) {
		WidgetRuler::draw(p, rulerGeometry, rulerMode,
		                  m_rulerColor, ValueMapping{m_min, m_max, m_exponent},
		                  [](double db) { return WidgetRuler::dbLabel(db); },
		                  dbCandidates, {0.0}, {}, 0.0, 0, true, this);
	}

	// Cursor (second channel): a line across the meter at the cursor's dB value
	// (horizontal for a vertical meter, vertical otherwise). Drawn on top.
	// Not shown while disabled.
	if (enabled && m_cursorVisible && m_cursor >= m_min && m_cursor <= m_max) {
		const double f = fractionForDb(m_cursor);
		p.setPen(QPen(m_cursorColor, m_cursorWidth));
		if (vertical) {
			const int y = qRound(scale.bottom() - f * scale.height());
			p.drawLine(QPointF(scale.left(), y), QPointF(scale.right(), y));
		} else {
			const int x = qRound(scale.left() + f * scale.width());
			p.drawLine(QPointF(x, scale.top()), QPointF(x, scale.bottom()));
		}
	}
}

// ------------------------------------------------------ QuteVUMeter

static VUMeterWidget::RulerMode rulerModeFromString(const QString &mode)
{
	const QString m = mode.trimmed().toLower();
	if (m == "hide"_L1) {
		return VUMeterWidget::RulerHide;
	}
	if (m == "compact"_L1) {
		return VUMeterWidget::RulerCompact;
	}
	return VUMeterWidget::RulerFull;
}

QuteVUMeter::QuteVUMeter(QWidget *parent) : QuteWidget(parent)
{
	auto w = new VUMeterWidget(this);
	m_widget = w;

	setProperty("CSQT_minimum", -90.0);
	setProperty("CSQT_maximum", 0.0);
	setProperty("CSQT_rulermode", "compact");
	setProperty("CSQT_rulercolor", QColor(90, 90, 90).name());
	setProperty("CSQT_exponent", 0.5);
	setProperty("CSQT_cursorcolor", QColor(255, 255, 255).name());
	setProperty("CSQT_cursorwidth", 1);
	setProperty("CSQT_bgcolor", QColor(32, 32, 32));
	setProperty("CSQT_bgcolormode", true);
	setProperty("CSQT_bordercolor", QColor(90, 90, 90));
	// Start empty (at the minimum) until the channel drives a value.
	setValue(property("CSQT_minimum").toDouble());
}

QuteVUMeter::~QuteVUMeter() {}

QuteWidgetType QuteVUMeter::getWidgetTypeID() { return QuteWidgetType::VUMETER; }

void QuteVUMeter::setWidgetGeometry(int x, int y, int width, int height)
{
	// The base implementation grows the live rect by the ruler margins and
	// sizes the inner widget to it.
	QuteWidget::setWidgetGeometry(x, y, width, height);
	// The body aspect (not the live rect, which includes the ruler) decides
	// whether the meter runs vertically.
	const QRect body = bodyGeometry();
	auto w = static_cast<VUMeterWidget *>(m_widget);
	w->setBodyVertical(body.height() >= body.width());
	w->update();
}

void QuteVUMeter::upgradeLegacyGeometry()
{
	// The properties still hold the rect from the file. Replace it with the
	// meter body that was visible inside it, in panel points.
	const QRect stored(propertyPixels("CSQT_x"), propertyPixels("CSQT_y"),
	                   qMax(1, propertyPixels("CSQT_width")),
	                   qMax(1, propertyPixels("CSQT_height")));
	const bool vertical = stored.height() >= stored.width();
	const double minimum = property("CSQT_minimum").toDouble();
	const double maximum = property("CSQT_maximum").toDouble();
	QString mode = property("CSQT_rulermode").toString().trimmed();
	if (mode.isEmpty() && property("CSQT_showruler").isValid()) {
		// Legacy boolean property.
		mode = property("CSQT_showruler").toBool() ? "full" : "hide";
	}
	const QRectF bar = WidgetRuler::legacyBar(
			QRectF(0, 0, stored.width(), stored.height()), vertical,
			toWidgetRulerMode(rulerModeFromString(mode)),
			WidgetRuler::dbLabel(minimum), WidgetRuler::dbLabel(maximum),
			WidgetRuler::widestDbLabel(minimum, maximum, this), this);
	setProperty("CSQT_x", pointsFromPixels(stored.x() + qRound(bar.x())));
	setProperty("CSQT_y", pointsFromPixels(stored.y() + qRound(bar.y())));
	setProperty("CSQT_width", pointsFromPixels(qRound(bar.width())));
	setProperty("CSQT_height", pointsFromPixels(qRound(bar.height())));
}

QMargins QuteVUMeter::bodyMargins(const QSize &body) const
{
	if (body.isEmpty()) {
		return QMargins();
	}
	const bool vertical = body.height() >= body.width();
	const double minimum = property("CSQT_minimum").toDouble();
	const double maximum = property("CSQT_maximum").toDouble();
	// Always reserve the space a compact ruler needs. Full and compact use the
	// same labels, and hiding the ruler keeps the reserved space, so the body
	// never changes size when the ruler mode changes.
	return WidgetRuler::reservedMargins(
			body, vertical, WidgetRuler::Compact,
			WidgetRuler::dbLabel(minimum), WidgetRuler::dbLabel(maximum),
			WidgetRuler::widestDbLabel(minimum, maximum, this), this);
}

void QuteVUMeter::applyGeometryFromProperties()
{
	setWidgetGeometry(propertyPixels("CSQT_x"), propertyPixels("CSQT_y"),
	                  propertyPixels("CSQT_width"),
	                  propertyPixels("CSQT_height"));
}

void QuteVUMeter::refreshWidget()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	m_valueChanged = false;
	m_value2Changed = false;
	const double value = m_value;
	const double cursor = m_value2;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	auto w = static_cast<VUMeterWidget *>(m_widget);
	w->setValue(value);
	w->setCursor(cursor);
}

void QuteVUMeter::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	auto w = static_cast<VUMeterWidget *>(m_widget);
	w->setRange(property("CSQT_minimum").toDouble(), property("CSQT_maximum").toDouble());
	QString rulerMode = property("CSQT_rulermode").toString().trimmed();
	if (rulerMode.isEmpty() && property("CSQT_showruler").isValid()) {
		// Legacy boolean property.
		rulerMode = property("CSQT_showruler").toBool() ? "full" : "hide";
	}
	w->setRulerMode(rulerModeFromString(rulerMode));
	w->setRulerColor(QColor(property("CSQT_rulercolor").toString()));
	w->setExponent(property("CSQT_exponent").toDouble());
	w->setCursorColor(QColor(property("CSQT_cursorcolor").toString()));
	w->setCursorWidth(propertyPixels("CSQT_cursorwidth"));
	w->setCursorVisible(!m_channel2.isEmpty());
	w->setCursor(m_value2);
	w->setBgColor(property("CSQT_bgcolor").value<QColor>());
	w->setDrawBackground(property("CSQT_bgcolormode").toBool());
	w->setBorderColor(property("CSQT_bordercolor").value<QColor>());
	w->setValue(m_value);
	// The reserved ruler space depends on the label widths, i.e. on the range,
	// which the base apply did not know yet. Size the (body) geometry again.
	applyGeometryFromProperties();
}

bool QuteVUMeter::applyProperty(const QString &name)
{
	auto w = static_cast<VUMeterWidget *>(m_widget);
	if (name == "CSQT_minimum" || name == "CSQT_maximum") {
		w->setRange(property("CSQT_minimum").toDouble(), property("CSQT_maximum").toDouble());
		// The label widths (and with them the reserved space) follow the range.
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_rulermode") {
		w->setRulerMode(rulerModeFromString(property("CSQT_rulermode").toString()));
		return true;
	}
	if (name == "CSQT_showruler") {
		w->setRulerMode(property("CSQT_showruler").toBool() ? VUMeterWidget::RulerFull
		                                                    : VUMeterWidget::RulerHide);
		return true;
	}
	if (name == "CSQT_rulercolor") {
		w->setRulerColor(QColor(property("CSQT_rulercolor").toString()));
		return true;
	}
	if (name == "CSQT_exponent") {
		w->setExponent(property("CSQT_exponent").toDouble());
		return true;
	}
	if (name == "CSQT_cursorcolor") {
		w->setCursorColor(QColor(property("CSQT_cursorcolor").toString()));
		return true;
	}
	if (name == "CSQT_cursorwidth") {
		w->setCursorWidth(propertyPixels("CSQT_cursorwidth"));
		return true;
	}
	if (name == "CSQT_bgcolor") {
		w->setBgColor(property("CSQT_bgcolor").value<QColor>());
		return true;
	}
	if (name == "CSQT_bgcolormode") {
		w->setDrawBackground(property("CSQT_bgcolormode").toBool());
		return true;
	}
	if (name == "CSQT_bordercolor") {
		w->setBorderColor(property("CSQT_bordercolor").value<QColor>());
		return true;
	}
	return QuteWidget::applyProperty(name);
}

QString QuteVUMeter::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	s.writeTextElement("minimum", QString::number(property("CSQT_minimum").toDouble(), 'f', 8));
	s.writeTextElement("maximum", QString::number(property("CSQT_maximum").toDouble(), 'f', 8));
	s.writeTextElement("objectName2", m_channel2);
	s.writeTextElement("rulermode", property("CSQT_rulermode").toString());
	s.writeTextElement("rulercolor", property("CSQT_rulercolor").toString());
	s.writeTextElement("exponent", QString::number(property("CSQT_exponent").toDouble(), 'f', 8));
	s.writeTextElement("cursorcolor", property("CSQT_cursorcolor").toString());
	s.writeTextElement("cursorwidth", WidgetUi::formatPoints(property("CSQT_cursorwidth").toDouble()));

	writeColorElement(s, "bgcolor", property("CSQT_bgcolor").value<QColor>());
	s.writeTextElement("bgcolormode", property("CSQT_bgcolormode").toBool() ? "true" : "false");

	writeColorElement(s, "bordercolor", property("CSQT_bordercolor").value<QColor>());
	// Marks the stored geometry as the meter body without ruler space. Files
	// written before this format omit the element and are converted on load.
	s.writeTextElement("bodySize", "true");

	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteVUMeter::getWidgetType()
{
	return QString("BSBVUMeter");
}

void QuteVUMeter::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();

#ifdef USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	dialog->setWindowTitle("VU Meter");

	int row = 2;

	QLabel *label = new QLabel("Min (dB) =", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	minSpinBox = new QSpinBox(dialog);
	minSpinBox->setRange(-200, 200);
	minSpinBox->setValue(qRound(property("CSQT_minimum").toDouble()));
	minSpinBox->setFixedWidth(80);
	layout->addWidget(minSpinBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	label = new QLabel("Max (dB) =", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	maxSpinBox = new QSpinBox(dialog);
	maxSpinBox->setRange(-200, 200);
	maxSpinBox->setValue(qRound(property("CSQT_maximum").toDouble()));
	maxSpinBox->setFixedWidth(80);
	layout->addWidget(maxSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	// Row 3 is the common channel row.
	row = 4;

	label = new QLabel(tr("Ruler ="), dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	rulerComboBox = new QComboBox(dialog);
	rulerComboBox->addItem(tr("Hide"), u"hide"_s);
	rulerComboBox->addItem(tr("Full"), u"full"_s);
	rulerComboBox->addItem(tr("Compact"), u"compact"_s);
	{
		const int modeIndex = rulerComboBox->findData(property("CSQT_rulermode").toString());
		rulerComboBox->setCurrentIndex(modeIndex >= 0 ? modeIndex : 1);
	}
	layout->addWidget(rulerComboBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	label = new QLabel("Exponent =", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	exponentSpinBox = new QDoubleSpinBox(dialog);
	exponentSpinBox->setDecimals(3);
	exponentSpinBox->setRange(0.10, 4.00);
	exponentSpinBox->setSingleStep(0.05);
	exponentSpinBox->setValue(property("CSQT_exponent").toDouble());
	exponentSpinBox->setToolTip("Skew of the dB scale: 1 is linear in dB, "
	                            "0.5 gives the top of the scale more room");
	layout->addWidget(exponentSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	label = new QLabel("Ruler color", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	rulerColorButton = new SelectColorButton(dialog);
	rulerColorButton->setColor(QColor(property("CSQT_rulercolor").toString()));
	layout->addWidget(rulerColorButton, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	label = new QLabel("Background", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	bgColorButton = new SelectColorButton(dialog);
	bgColorButton->setColor(property("CSQT_bgcolor").value<QColor>());
	layout->addWidget(bgColorButton, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	bgColorCheckBox = new QCheckBox(tr("On"), dialog);
	bgColorCheckBox->setChecked(property("CSQT_bgcolormode").toBool());
	layout->addWidget(bgColorCheckBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);
	connect(bgColorCheckBox, SIGNAL(toggled(bool)), bgColorButton, SLOT(setEnabled(bool)));
	bgColorButton->setEnabled(bgColorCheckBox->isChecked());

	label = new QLabel("Border color", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	borderColorButton = new SelectColorButton(dialog);
	borderColorButton->setColor(property("CSQT_bordercolor").value<QColor>());
	layout->addWidget(borderColorButton, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	label = new QLabel("Cursor channel =", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	cursorChannelLineEdit = new QLineEdit(dialog);
	cursorChannelLineEdit->setText(m_channel2);
	cursorChannelLineEdit->setFixedWidth(160);
	cursorChannelLineEdit->setToolTip("Optional second channel (same dB range) shown as a "
	                                  "cursor line: horizontal for a vertical meter, "
	                                  "vertical otherwise");
	layout->addWidget(cursorChannelLineEdit, row, 1, 1, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	label = new QLabel("Cursor color", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	cursorColorButton = new SelectColorButton(dialog);
	cursorColorButton->setColor(QColor(property("CSQT_cursorcolor").toString()));
	layout->addWidget(cursorColorButton, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	label = new QLabel("Cursor width =", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	cursorWidthSpinBox = WidgetUi::createPointSpinBox(dialog, 0.0, 20.0);
	cursorWidthSpinBox->setValue(property("CSQT_cursorwidth").toDouble());
	layout->addWidget(cursorWidthSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteVUMeter::applyProperties()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	setProperty("CSQT_minimum", minSpinBox->value());
	setProperty("CSQT_maximum", maxSpinBox->value());
	setProperty("CSQT_rulermode", rulerComboBox->currentData().toString());
	setProperty("CSQT_rulercolor", rulerColorButton->getColor().name());
	setProperty("CSQT_exponent", exponentSpinBox->value());
	setProperty("CSQT_objectName2", cursorChannelLineEdit->text());
	setProperty("CSQT_cursorcolor", cursorColorButton->getColor().name());
	setProperty("CSQT_cursorwidth", cursorWidthSpinBox->value());
	setProperty("CSQT_bgcolor", bgColorButton->getColor());
	setProperty("CSQT_bgcolormode", bgColorCheckBox->isChecked());
	setProperty("CSQT_bordercolor", borderColorButton->getColor());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	QuteWidget::applyProperties(); // Must be last
}
