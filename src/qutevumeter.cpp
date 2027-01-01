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
#include "spinbox.h"
using namespace Qt::StringLiterals;

namespace {

struct MeterColorStop {
	double db;
	QColor color;
};

const QVector<MeterColorStop> &meterColorStops()
{
	static const QVector<MeterColorStop> stops = {
		{-90.0, QColor(40, 50, 56)},
		{-60.0, QColor(55, 71, 79)},
		{-48.0, QColor(23, 107, 80)},
		{-36.0, QColor(32, 164, 100)},
		{-24.0, QColor(101, 200, 74)},
		{-18.0, QColor(185, 217, 43)},
		{-12.0, QColor(240, 210, 47)},
		{-6.0,  QColor(245, 165, 35)},
		{-2.0,  QColor(230, 60, 53)},
		{0.0,   QColor(255, 23, 68)},
		{12.1,  QColor(255, 0, 170)}
	};
	return stops;
}

QColor meterColorForDb(double db)
{
	const QVector<MeterColorStop> &stops = meterColorStops();
	if (db <= stops.first().db)
		return stops.first().color;
	for (int i = 1; i < stops.size(); ++i) {
		if (db <= stops[i].db) {
			const double span = stops[i].db - stops[i - 1].db;
			const double t = span > 0.0 ? (db - stops[i - 1].db) / span : 0.0;
			auto mix = [t](int a, int b) {
				return qRound(a + (b - a) * t);
			};
			return QColor(mix(stops[i - 1].color.red(), stops[i].color.red()),
			              mix(stops[i - 1].color.green(), stops[i].color.green()),
			              mix(stops[i - 1].color.blue(), stops[i].color.blue()));
		}
	}
	return stops.last().color;
}

} // namespace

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

int VUMeterWidget::ledSegmentCount() const
{
	const int length = isVertical() ? height() : width();
	const int pitch = qMax(1, WidgetUi::pointsToPixels(this, m_ledSize));
	return qBound(1, length / pitch, 4096);
}

int VUMeterWidget::ledLitSegmentsForCount(int count) const
{
	if (count <= 0)
		return 0;
	return qBound(0, qRound(fractionForDb(m_value) * count), count);
}

int VUMeterWidget::ledLitSegments() const
{
	return ledLitSegmentsForCount(ledSegmentCount());
}

void VUMeterWidget::paintLed(QPainter &p, bool vertical) const
{
	const QRect fullRect = rect();
	if (fullRect.isEmpty())
		return;
	// In LED mode the background colour always fills the strip; the "On"
	// checkbox controls the outer border instead.
	p.fillRect(fullRect, m_bgColor);

	const int length = vertical ? fullRect.height() : fullRect.width();
	const int targetPitch = qMax(1, WidgetUi::pointsToPixels(this, m_ledSize));
	const int count = qBound(1, length / targetPitch, 4096);
	const double pitch = double(length) / count;
	// The separator is one panel point (1 pixel at zoom 1.0), independent of
	// the configured LED size, and scales with panel zoom.
	const int gap = qMax(1, WidgetUi::pointsToPixels(this, 1.0));
	const bool enabled = isEnabled();
	const int lit = enabled ? ledLitSegmentsForCount(count) : 0;
	// Follow the configured background colour for the unlit LED bodies too,
	// keeping a slightly darker tone so the separators stay visible.
	const QColor offColor = WidgetUi::blendColors(
	            m_bgColor, QColor(31, 37, 42), 0.55);

	for (int i = 0; i < count; ++i) {
		const int edge0 = qRound(i * pitch);
		const int edge1 = qRound((i + 1) * pitch);
		int segLength = edge1 - edge0 - gap;
		if (segLength < 1)
			segLength = qMax(1, edge1 - edge0);
		QRect segment;
		if (vertical) {
			const int bottom = fullRect.top() + fullRect.height();
			segment = QRect(fullRect.left(), bottom - edge0 - segLength,
			                fullRect.width(), segLength);
		} else {
			segment = QRect(fullRect.left() + edge0, fullRect.top(),
			                segLength, fullRect.height());
		}
		QColor color = offColor;
		if (i < lit) {
			// Match the continuous gradient: colours are anchored to dB values
			// through the same exponent-skewed mapping.
			const double centerDb = ValueMapping{m_min, m_max, m_exponent}
			        .toValue((i + 0.5) / count);
			color = meterColorForDb(centerDb);
		}
		p.fillRect(segment, color);
	}

	if (!enabled)
		QuteWidget::paintDisabledOverlay(p, fullRect);

	if (m_drawBackground) {
		p.setPen(m_borderColor);
		p.setBrush(Qt::NoBrush);
		p.drawRect(fullRect.adjusted(0, 0, -1, -1));
	}

	if (enabled && m_cursorVisible && m_cursor >= m_min && m_cursor <= m_max) {
		const double f = fractionForDb(m_cursor);
		p.setPen(QPen(m_cursorColor, m_cursorWidth));
		if (vertical) {
			const int y = fullRect.top()
			        + qRound((1.0 - f) * qMax(0, fullRect.height() - 1));
			p.drawLine(QPointF(fullRect.left(), y),
			           QPointF(fullRect.right(), y));
		} else {
			const int x = fullRect.left()
			        + qRound(f * qMax(0, fullRect.width() - 1));
			p.drawLine(QPointF(x, fullRect.top()),
			           QPointF(x, fullRect.bottom()));
		}
	}
}

int VUMeterWidget::quantizedFillPixels() const
{
	if (!m_rulerGeometry.valid)
		return -1;
	const QRectF scale = m_rulerGeometry.scale;
	const double length = isVertical() ? scale.height() : scale.width();
	return qRound(length * fractionForDb(m_value));
}

int VUMeterWidget::quantizedCursorPosition() const
{
	if (!m_rulerGeometry.valid)
		return -1;
	const QRectF scale = m_rulerGeometry.scale;
	const double f = fractionForDb(m_cursor);
	if (isVertical())
		return qRound(scale.bottom() - f * scale.height());
	return qRound(scale.left() + f * scale.width());
}

void VUMeterWidget::updateDynamicArea()
{
	if (m_mode == Led || !m_rulerGeometry.valid) {
		update();
		return;
	}
	QRect area = m_rulerGeometry.bar.toAlignedRect();
	const int margin = qMax(2, (m_cursorWidth + 1) / 2 + 1);
	area.adjust(-margin, -margin, margin, margin);
	area = area.intersected(rect());
	update(area.isEmpty() ? rect() : area);
}

void VUMeterWidget::rebuildGradientCache(const QRectF &scaleRect,
                                         bool vertical, qreal devicePixelRatio)
{
	const qreal dpr = devicePixelRatio > 0.0 ? devicePixelRatio : 1.0;
	const int logicalWidth = qMax(1, qRound(scaleRect.width()));
	const int logicalHeight = qMax(1, qRound(scaleRect.height()));
	const QSize pixelSize(qMax(1, qRound(logicalWidth * dpr)),
	                      qMax(1, qRound(logicalHeight * dpr)));
	QPixmap pixmap(pixelSize);
	pixmap.fill(Qt::transparent);
	QPainter gradientPainter(&pixmap);
	gradientPainter.scale(dpr, dpr);
	gradientPainter.setRenderHint(QPainter::Antialiasing, false);

	QLinearGradient grad;
	if (vertical) {
		grad = QLinearGradient(0, logicalHeight, 0, 0);
	} else {
		grad = QLinearGradient(0, 0, logicalWidth, 0);
	}
	// Colour stops are anchored to dB values (not to fractions of the bar), so
	// a colour always corresponds to the same dB regardless of the skew: green
	// up to -18 dB, yellow around -6 dB, red at/above 0 dB.
	QVector<QPair<double, QColor>> stops;
	auto addStop = [&](double db, const QColor &color) {
		if (db > m_min && db <= m_max)
			stops << qMakePair(db, color);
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
		grad.setColorAt(std::clamp(fractionForDb(stop.first), 0.0, 1.0),
		                stop.second);
	}
	gradientPainter.fillRect(QRectF(0, 0, logicalWidth, logicalHeight), grad);
	gradientPainter.end();

	m_gradientCache = pixmap;
	m_gradMin = m_min;
	m_gradMax = m_max;
	m_gradExp = m_exponent;
	m_gradRect = scaleRect;
	m_gradVertical = vertical;
	m_gradDpr = dpr;
	m_gradientValid = true;
}

void VUMeterWidget::rebuildRulerCache(const QRectF &full, bool vertical,
                                      qreal scale, qreal devicePixelRatio)
{
	m_rulerCacheValid = false;
	const QVector<double> dbCandidates = WidgetRuler::dbMajorTicks();
	const QString widestLabel = WidgetRuler::widestDbLabel(m_min, m_max, this);
	const WidgetRuler::Mode rulerMode = toWidgetRulerMode(m_rulerMode);
	const WidgetRuler::Mode layoutMode = (rulerMode == WidgetRuler::Hide)
			? WidgetRuler::Compact : rulerMode;
	m_rulerGeometry = WidgetRuler::layout(
			full, vertical, layoutMode, WidgetRuler::dbLabel(m_min),
			WidgetRuler::dbLabel(m_max), widestLabel, this);
	m_rulerCache = QPixmap();
	if (m_rulerGeometry.valid && rulerMode != WidgetRuler::Hide) {
		const qreal dpr = devicePixelRatio > 0.0 ? devicePixelRatio : 1.0;
		const QSize pixelSize(qMax(1, qRound(width() * dpr)),
		                      qMax(1, qRound(height() * dpr)));
		QPixmap pixmap(pixelSize);
		pixmap.fill(Qt::transparent);
		pixmap.setDevicePixelRatio(dpr);
		QPainter rulerPainter(&pixmap);
		rulerPainter.setRenderHint(QPainter::Antialiasing, false);
		WidgetRuler::draw(rulerPainter, m_rulerGeometry, rulerMode,
		                  m_rulerColor, ValueMapping{m_min, m_max, m_exponent},
		                  [](double db) { return WidgetRuler::dbLabel(db); },
		                  dbCandidates, {0.0}, {}, 0.0, 0, true, this);
		rulerPainter.end();
		m_rulerCache = pixmap;
	}
	m_rulerCacheSize = size();
	m_rulerCacheScale = scale;
	m_rulerCacheDpr = devicePixelRatio;
	m_rulerCacheValid = true;
}

void VUMeterWidget::paintEvent(QPaintEvent * /*event*/)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, false);

	const bool vertical = isVertical();
	if (m_mode == Led) {
		paintLed(p, vertical);
		return;
	}
	const QRectF full = rect();
	const qreal scale = WidgetUi::widgetScale(this);
	const qreal dpr = devicePixelRatioF();
	if (!m_rulerCacheValid || m_rulerCacheSize != size()
	        || !qFuzzyCompare(m_rulerCacheScale, scale)
	        || !qFuzzyCompare(m_rulerCacheDpr, dpr)) {
		rebuildRulerCache(full, vertical, scale, dpr);
	}
	if (!m_rulerGeometry.valid)
		return;
	const QRectF bar = m_rulerGeometry.bar;
	const QRectF scaleRect = m_rulerGeometry.scale;

	// Meter background.
	if (m_drawBackground) {
		p.fillRect(bar, m_bgColor);
	}

	// Disabled: grey only the meter bar (not the ruler area) and show no value.
	const bool enabled = isEnabled();
	if (!enabled) {
		QuteWidget::paintDisabledOverlay(p, bar.toRect());
	}

	// Filled portion. The gradient is rasterized once and the fill rect is
	// quantized to whole pixels, so sub-pixel value changes do not cause partial
	// pixel blending or extra repaints.
	if (enabled) {
		const int fillPixels = quantizedFillPixels();
		QRectF fillRect;
		if (vertical) {
			fillRect = QRectF(scaleRect.left(),
			                  scaleRect.bottom() - fillPixels,
			                  scaleRect.width(), fillPixels);
		} else {
			fillRect = QRectF(scaleRect.left(), scaleRect.top(),
			                  fillPixels, scaleRect.height());
		}
		if (!m_gradientValid || m_gradMin != m_min || m_gradMax != m_max
		        || m_gradExp != m_exponent || m_gradRect != scaleRect
		        || m_gradVertical != vertical || !qFuzzyCompare(m_gradDpr, dpr)) {
			rebuildGradientCache(scaleRect, vertical, dpr);
		}
		if (fillPixels > 0 && !m_gradientCache.isNull()) {
			const qreal gradDpr = m_gradDpr > 0.0 ? m_gradDpr : 1.0;
			const QRectF sourceLogical(
			            fillRect.x() - scaleRect.left(),
			            fillRect.y() - scaleRect.top(),
			            fillRect.width(), fillRect.height());
			QRect sourcePixels(qRound(sourceLogical.x() * gradDpr),
			                   qRound(sourceLogical.y() * gradDpr),
			                   qMax(1, qRound(sourceLogical.width() * gradDpr)),
			                   qMax(1, qRound(sourceLogical.height() * gradDpr)));
			sourcePixels = sourcePixels.intersected(
			            QRect(0, 0, m_gradientCache.width(),
			                  m_gradientCache.height()));
			if (!sourcePixels.isEmpty()) {
				const QRectF target(
				            scaleRect.left() + sourcePixels.x() / gradDpr,
				            scaleRect.top() + sourcePixels.y() / gradDpr,
				            sourcePixels.width() / gradDpr,
				            sourcePixels.height() / gradDpr);
				p.drawPixmap(target, m_gradientCache, sourcePixels);
			}
		}
	}

	// Border.
	p.setPen(m_borderColor);
	p.setBrush(Qt::NoBrush);
	p.drawRect(bar.adjusted(0, 0, -1, -1));

	// Ruler: cached ticks and labels, drawn over the bar.
	if (!m_rulerCache.isNull()) {
		p.drawPixmap(QPointF(0, 0), m_rulerCache);
	}

	// Cursor (second channel): a line across the meter at the cursor's dB value
	// (horizontal for a vertical meter, vertical otherwise). Drawn on top.
	// Not shown while disabled.
	if (enabled && m_cursorVisible && m_cursor >= m_min && m_cursor <= m_max) {
		p.setPen(QPen(m_cursorColor, m_cursorWidth));
		if (vertical) {
			const int y = quantizedCursorPosition();
			p.drawLine(QPointF(scaleRect.left(), y), QPointF(scaleRect.right(), y));
		} else {
			const int x = quantizedCursorPosition();
			p.drawLine(QPointF(x, scaleRect.top()), QPointF(x, scaleRect.bottom()));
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

static VUMeterWidget::MeterMode meterModeFromString(const QString &mode)
{
	return mode.trimmed().compare(u"led"_s, Qt::CaseInsensitive) == 0
	        ? VUMeterWidget::Led : VUMeterWidget::Continuous;
}

QuteVUMeter::QuteVUMeter(QWidget *parent) : QuteWidget(parent)
{
	auto w = new VUMeterWidget(this);
	m_widget = w;

	setProperty("CSQT_minimum", -90.0);
	setProperty("CSQT_maximum", 0.0);
	setProperty("CSQT_mode", "continuous");
	setProperty("CSQT_ledsize", 6.0);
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
	if (meterModeFromString(property("CSQT_mode").toString()) == VUMeterWidget::Led)
		return QMargins();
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
	const bool valueChanged = m_valueChanged;
	const bool cursorChanged = m_value2Changed;
	m_valueChanged = false;
	m_value2Changed = false;
	const double value = m_value;
	const double cursor = m_value2;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	auto w = static_cast<VUMeterWidget *>(m_widget);
	if (valueChanged)
		w->setValue(value);
	if (cursorChanged)
		w->setCursor(cursor);
}

void QuteVUMeter::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	auto w = static_cast<VUMeterWidget *>(m_widget);
	w->setRange(property("CSQT_minimum").toDouble(), property("CSQT_maximum").toDouble());
	w->setMode(meterModeFromString(property("CSQT_mode").toString()));
	const double ledSize = property("CSQT_ledsize").toDouble();
	w->setLedSize(ledSize > 0.0 ? ledSize : 6.0);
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
	if (name == "CSQT_mode") {
		w->setMode(meterModeFromString(property("CSQT_mode").toString()));
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_ledsize") {
		const double ledSize = property("CSQT_ledsize").toDouble();
		w->setLedSize(ledSize > 0.0 ? ledSize : 6.0);
		return true;
	}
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
	s.writeTextElement("mode", property("CSQT_mode").toString());
	s.writeTextElement("ledsize", WidgetUi::formatPoints(property("CSQT_ledsize").toDouble()));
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

	minSpinBox = new CSpinBox(dialog);
	minSpinBox->setRange(-200, 200);
	minSpinBox->setValue(qRound(property("CSQT_minimum").toDouble()));
	minSpinBox->setFixedWidth(80);
	layout->addWidget(minSpinBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	label = new QLabel("Max (dB) =", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	maxSpinBox = new CSpinBox(dialog);
	maxSpinBox->setRange(-200, 200);
	maxSpinBox->setValue(qRound(property("CSQT_maximum").toDouble()));
	maxSpinBox->setFixedWidth(80);
	layout->addWidget(maxSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	QLabel *modeLabel = new QLabel(tr("Mode ="), dialog);
	layout->addWidget(modeLabel, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	modeComboBox = new QComboBox(dialog);
	modeComboBox->addItem(tr("Continuous"), u"continuous"_s);
	modeComboBox->addItem(tr("LED"), u"led"_s);
	{
		const int modeIndex = modeComboBox->findData(property("CSQT_mode").toString());
		modeComboBox->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);
	}
	layout->addWidget(modeComboBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	QLabel *ledSizeLabel = new QLabel(tr("LED size ="), dialog);
	layout->addWidget(ledSizeLabel, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	ledSizeSpinBox = WidgetUi::createPointSpinBox(dialog, 1.0, 100.0, 0.5);
	const double ledSize = property("CSQT_ledsize").toDouble();
	ledSizeSpinBox->setValue(ledSize > 0.0 ? ledSize : 6.0);
	ledSizeSpinBox->setToolTip(
	            tr("LED segment size in points. The number of segments follows "
	               "from the meter size."));
	layout->addWidget(ledSizeSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	QLabel *rulerLabel = new QLabel(tr("Ruler ="), dialog);
	layout->addWidget(rulerLabel, row, 0, Qt::AlignRight | Qt::AlignVCenter);

	rulerComboBox = new QComboBox(dialog);
	rulerComboBox->addItem(tr("Hide"), u"hide"_s);
	rulerComboBox->addItem(tr("Full"), u"full"_s);
	rulerComboBox->addItem(tr("Compact"), u"compact"_s);
	{
		const int modeIndex = rulerComboBox->findData(property("CSQT_rulermode").toString());
		rulerComboBox->setCurrentIndex(modeIndex >= 0 ? modeIndex : 1);
	}
	layout->addWidget(rulerComboBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	QLabel *exponentLabel = new QLabel("Exponent =", dialog);
	layout->addWidget(exponentLabel, row, 2, Qt::AlignRight | Qt::AlignVCenter);

	exponentSpinBox = new CompactDoubleSpinBox(dialog);
	exponentSpinBox->setDecimals(3);
	exponentSpinBox->setRange(0.10, 4.00);
	exponentSpinBox->setSingleStep(0.05);
	exponentSpinBox->setValue(property("CSQT_exponent").toDouble());
	exponentSpinBox->setToolTip("Skew of the dB scale: 1 is linear in dB, "
	                            "0.5 gives the top of the scale more room");
	layout->addWidget(exponentSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	QLabel *rulerColorLabel = new QLabel("Ruler color", dialog);
	layout->addWidget(rulerColorLabel, row, 0, Qt::AlignRight | Qt::AlignVCenter);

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
	// The "On" checkbox controls background visibility in continuous mode and
	// border visibility in LED mode; updateModeControls() applies both below.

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

	auto updateModeControls = [this, ledSizeLabel, rulerLabel,
	                           rulerColorLabel](const QString &mode) {
		const bool led = mode.compare(u"led"_s, Qt::CaseInsensitive) == 0;
		ledSizeSpinBox->setEnabled(led);
		ledSizeLabel->setEnabled(led);
		rulerComboBox->setEnabled(!led);
		rulerLabel->setEnabled(!led);
		rulerColorButton->setEnabled(!led);
		rulerColorLabel->setEnabled(!led);
		bgColorCheckBox->setToolTip(led
		        ? tr("Draw the LED meter border")
		        : tr("Draw the background colour"));
		bgColorButton->setEnabled(led ? true : bgColorCheckBox->isChecked());
		borderColorButton->setEnabled(led ? bgColorCheckBox->isChecked() : true);
	};
	connect(modeComboBox, &QComboBox::currentIndexChanged, dialog,
	        [this, updateModeControls](int) {
		updateModeControls(modeComboBox->currentData().toString());
	});
	connect(bgColorCheckBox, &QCheckBox::toggled, dialog,
	        [this, updateModeControls](bool) {
		updateModeControls(modeComboBox->currentData().toString());
	});
	updateModeControls(modeComboBox->currentData().toString());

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
	setProperty("CSQT_mode", modeComboBox->currentData().toString());
	setProperty("CSQT_ledsize", ledSizeSpinBox->value());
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
