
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

#include "quteslider.h"

#include <QFontMetrics>
#include <QInputDialog>
#include <QMouseEvent>
#include <QPainter>
#include <QSpacerItem>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

static void applyFlatSliderDefaults(QuteWidget *widget, bool darkPanel)
{
	widget->setProperty("CSQT_bgcolor", QColor(darkPanel ? "#434343" : "#f0f0f0"));
	widget->setProperty("CSQT_foreground", QColor(darkPanel ? "#daeff3" : "#34393a"));
	widget->setProperty("CSQT_fillcolor", QColor(darkPanel ? "#828282" : "#dfdfdf"));
	widget->setProperty("CSQT_bordercolor", QColor(darkPanel ? "#a1a1a1" : "#aebcd2"));
	widget->setProperty("CSQT_borderWidth", 2);
	widget->setProperty("CSQT_borderRadius", 3);
	widget->setProperty("CSQT_thumbWidth", 4);
	widget->setProperty("CSQT_thumbPadding", 0);
	widget->setProperty("CSQT_thumbRadius", 2);
	widget->setProperty("CSQT_fillMode", "fill");
	widget->setProperty("CSQT_rulermode", "hide");
	widget->setProperty("CSQT_rulerscale", "linear");
	widget->setProperty("CSQT_rulercolor", QColor(darkPanel ? "#a1a1a1" : "#aebcd2"));
}

// Sliders saved before the current flat defaults used a fixed set of colours
// and dimensions. If those exact values were stored while the slider was not
// flat, they are only dormant copies of the old defaults: replace them with
// the current panel-aware defaults. Custom flat settings do not match and are
// preserved.
static bool hasOldFlatDefaults(const QuteWidget *widget)
{
	const QColor bg = WidgetUi::colorFromProperty(widget->property("CSQT_bgcolor"));
	const QColor fg = WidgetUi::colorFromProperty(widget->property("CSQT_foreground"));
	const QColor border = WidgetUi::colorFromProperty(widget->property("CSQT_bordercolor"));
	const QColor ruler = WidgetUi::colorFromProperty(widget->property("CSQT_rulercolor"));
	const bool oldLight = bg == QColor("#f3f3f3") && fg == QColor("#202020")
	        && border == QColor("#adadad") && ruler == QColor("#6d6d6d");
	const bool oldDark = bg == QColor("#0c0c0c") && fg == QColor("#dfdfdf")
	        && border == QColor("#525252") && ruler == QColor("#929292");
	return (oldLight || oldDark)
	        && WidgetUi::pointsToPixels(widget, widget->property("CSQT_borderWidth").toDouble()) == 1
	        && WidgetUi::pointsToPixels(widget, widget->property("CSQT_thumbWidth").toDouble()) == 12
	        && WidgetUi::pointsToPixels(widget, widget->property("CSQT_thumbPadding").toDouble()) == 2
	        && WidgetUi::pointsToPixels(widget, widget->property("CSQT_thumbRadius").toDouble()) == 0
	        && widget->property("CSQT_fillMode").toString() == "fill"
	        && widget->property("CSQT_rulermode").toString() == "hide";
}

static QuteSliderControl::RulerScale rulerScaleFromString(const QString &scale)
{
	return scale.trimmed().compare(u"db"_s, Qt::CaseInsensitive) == 0
			? QuteSliderControl::Decibel : QuteSliderControl::Linear;
}

// ---------------------------------------------------------------------------
//  QuteSliderControl
// ---------------------------------------------------------------------------

QuteSliderControl::QuteSliderControl(QWidget *parent) : QSlider(parent)
{
	setMouseTracking(true);
}

void QuteSliderControl::setFlatStyle(bool enable)
{
	m_flat = enable;
	update();
}

void QuteSliderControl::setBackgroundColor(const QColor &color)
{
	m_background = color;
	update();
}

void QuteSliderControl::setForegroundColor(const QColor &color)
{
	m_foreground = color;
	update();
}

void QuteSliderControl::setFillColor(const QColor &color)
{
	m_fill = color;
	update();
}

void QuteSliderControl::setBorderColor(const QColor &color)
{
	m_border = color;
	update();
}

void QuteSliderControl::setBorder(int width, int radius)
{
	m_borderWidth = qMax(0, width);
	m_borderRadius = qMax(0, radius);
	update();
}

void QuteSliderControl::setThumb(int width, int padding, int radius)
{
	// A zero width is allowed in fill mode, where it hides the thumb. In thumb
	// mode thumbLength() enforces a minimum of one pixel.
	m_thumbWidth = qMax(0, width);
	m_thumbPadding = qMax(0, padding);
	m_thumbRadius = qMax(0, radius);
	update();
}

void QuteSliderControl::setFillMode(bool fill)
{
	m_fillMode = fill;
	update();
}

void QuteSliderControl::setBackgroundMode(BackgroundMode mode)
{
	m_backgroundMode = mode;
}

void QuteSliderControl::setRuler(WidgetRuler::Mode mode, const QColor &color)
{
	m_rulerMode = mode;
	m_rulerColor = color;
	update();
}

void QuteSliderControl::setRulerScale(RulerScale scale)
{
	m_rulerScale = scale;
	update();
}

void QuteSliderControl::setDisplayRange(double minimum, double maximum)
{
	if (maximum < minimum) {
		std::swap(minimum, maximum);
	}
	m_minimum = minimum;
	m_maximum = maximum;
	update();
}

void QuteSliderControl::setExponent(double exponent)
{
	m_exponent = ValueMapping::validExponent(exponent);
	update();
}

QString QuteSliderControl::formatValue(double value, double step) const
{
	if (!(step > 0.0)) {
		step = WidgetRuler::niceStep(m_minimum, m_maximum);
	}
	const int decimals = WidgetRuler::decimalsForStep(step);
	if (!std::isfinite(value)) {
		value = 0.0;
	}
	if (qAbs(value) < qMax(1e-12, step * 1e-9)) {
		value = 0.0;
	}
	QString text = QString::number(value, 'f', decimals);
	if (decimals > 0) {
		while (text.endsWith('0'_L1)) {
			text.chop(1);
		}
		if (text.endsWith('.'_L1)) {
			text.chop(1);
		}
	}
	if (text == "-0"_L1 || text.isEmpty()) {
		text = u"0"_s;
	}
	return text;
}

bool QuteSliderControl::isVertical() const
{
	return orientation() == Qt::Vertical;
}

double QuteSliderControl::majorTickStep(double axisLength) const
{
	const double span = m_maximum - m_minimum;
	if (!(span > 0.0) || axisLength <= 0.0) {
		return 0.0;
	}

	// Keep enough room between labels. Vertical labels need a font-height gap;
	// horizontal ones need the width of the widest possible number. The gaps
	// follow the magnification, like the font itself.
	const QFontMetrics metrics(WidgetRuler::rulerFont(this));
	const qreal scale = WidgetUi::widgetScale(this);
	const double labelSpacing = isVertical()
			? metrics.height() + 6.0 * scale
			: metrics.horizontalAdvance(u"-000.0"_s) + 12.0 * scale;
	const int targetTicks = qMax(2, static_cast<int>(axisLength
	                                                / qMax(1.0, labelSpacing)));
	return WidgetRuler::niceStep(m_minimum, m_maximum, targetTicks);
}

int QuteSliderControl::minorSubdivisions(double axisLength,
                                         double majorStep) const
{
	const double span = m_maximum - m_minimum;
	if (!(span > 0.0) || !(majorStep > 0.0) || axisLength <= 0.0) {
		return 1;
	}

	const double pixelsPerMajor = axisLength * majorStep / span;
	const double minTickSpacing = qMax(1.0, 5.0 * WidgetUi::widgetScale(this));
	const int candidates[] = {10, 5, 2};
	for (int subdivisions : candidates) {
		if (pixelsPerMajor / subdivisions >= minTickSpacing) {
			return subdivisions;
		}
	}
	return 1;
}

QString QuteSliderControl::widestRulerLabel(double majorStep) const
{
	// Intermediate labels can be wider than both ends (0.2 between 0 and 1,
	// -0.5 between -1 and 1). Measure the actual major ticks so the ruler
	// reserves enough room and the labels are not clipped to their first
	// character.
	const QFontMetrics metrics(WidgetRuler::rulerFont(this));
	QString widest = formatValue(m_minimum, majorStep);
	int widestWidth = metrics.horizontalAdvance(widest);
	auto consider = [&](const QString &text) {
		const int width = metrics.horizontalAdvance(text);
		if (width > widestWidth) {
			widest = text;
			widestWidth = width;
		}
	};
	consider(formatValue(m_maximum, majorStep));

	if (majorStep > 0.0) {
		const double epsilon = majorStep * 1e-9;
		double value = std::ceil((m_minimum - epsilon) / majorStep) * majorStep;
		for (int i = 0; i < 5000 && value <= m_maximum + epsilon; ++i) {
			consider(formatValue(value, majorStep));
			value += majorStep;
		}
	} else {
		for (double value : WidgetRuler::niceTicks(m_minimum, m_maximum, 6)) {
			consider(formatValue(value));
		}
	}
	return widest;
}

QString QuteSliderControl::widestDbRulerLabel() const
{
	// Match the VU meter: reserve room for the widest dB label in range, not
	// only for the two ends.
	return WidgetRuler::widestDbLabel(m_minimum, m_maximum, this);
}

void QuteSliderControl::rulerLabels(double axisLength, QString &minLabel,
                                    QString &maxLabel,
                                    QString &widestLabel) const
{
	if (m_rulerScale == Decibel) {
		// The dB ruler is candidate-based, so its layout does not depend on an
		// estimated axis length: use the same labels and reserved width as the
		// VU meter.
		minLabel = WidgetRuler::dbLabel(m_minimum);
		maxLabel = WidgetRuler::dbLabel(m_maximum);
		widestLabel = widestDbRulerLabel();
		return;
	}
	const double step = majorTickStep(axisLength);
	minLabel = formatValue(m_minimum, step);
	maxLabel = formatValue(m_maximum, step);
	widestLabel = widestRulerLabel(step);
}

QMargins QuteSliderControl::rulerMargins(const QSize &body) const
{
	if (m_rulerMode == WidgetRuler::Hide || body.isEmpty())
		return QMargins();
	const bool vertical = body.height() >= body.width();
	// Use the same scale length as rulerGeometry(), so the label set (and
	// therefore the reserved width) matches what is actually drawn.
	const double axisLength = qMax(0.0,
			(vertical ? body.height() : body.width()) - 1.0);
	QString minLabel, maxLabel, widestLabel;
	rulerLabels(axisLength, minLabel, maxLabel, widestLabel);
	return WidgetRuler::reservedMargins(body, vertical, m_rulerMode,
	                                    minLabel, maxLabel, widestLabel, this);
}

QRect QuteSliderControl::legacyBodyGeometry(const QRect &stored) const
{
	// Reproduce the old ruler layout of this stored rect (which included the
	// ruler) and return the bar that was visible inside it.
	const bool vertical = !(stored.width() > stored.height());
	const QRectF full(0, 0, stored.width(), stored.height());
	QString minLabel, maxLabel, widestLabel;
	double axisLength = 0.0;
	if (m_rulerScale == Decibel) {
		rulerLabels(0.0, minLabel, maxLabel, widestLabel);
	} else {
		const QRectF preliminary = WidgetRuler::legacyBar(
				full, vertical, m_rulerMode,
				formatValue(m_minimum), formatValue(m_maximum), QString(), this);
		axisLength = vertical ? preliminary.height() - 1.0
		                      : preliminary.width() - 1.0;
		rulerLabels(qMax(0.0, axisLength), minLabel, maxLabel, widestLabel);
	}
	const QRectF bar = WidgetRuler::legacyBar(
			full, vertical, m_rulerMode, minLabel, maxLabel, widestLabel, this);
	return QRect(stored.x() + qRound(bar.x()), stored.y() + qRound(bar.y()),
	             qRound(bar.width()), qRound(bar.height()));
}

WidgetRuler::Geometry QuteSliderControl::rulerGeometry() const
{
	const bool dbScale = m_rulerScale == Decibel;
	const QRectF full = rect();
	QString minLabel, maxLabel, widestLabel;
	if (dbScale) {
		rulerLabels(0.0, minLabel, maxLabel, widestLabel);
	} else {
		// A preliminary layout gives the length available for the scale, which
		// determines how dense the tick grid can be. For a vertical ruler this
		// length does not depend on the label width, so it is exact; horizontally
		// the small end margins make it a close approximation.
		const WidgetRuler::Geometry preliminary = WidgetRuler::layout(
				full, isVertical(), m_rulerMode,
				formatValue(m_minimum), formatValue(m_maximum), QString(), this);
		const double axisLength = preliminary.valid
				? (isVertical() ? preliminary.scale.height()
				                : preliminary.scale.width())
				: 0.0;
		rulerLabels(axisLength, minLabel, maxLabel, widestLabel);
	}

	return WidgetRuler::layout(full, isVertical(), m_rulerMode,
	                           minLabel, maxLabel, widestLabel, this);
}

QRectF QuteSliderControl::sliderRect() const
{
	const QRectF full = rect();
	const WidgetRuler::Geometry geometry = rulerGeometry();
	return geometry.valid ? geometry.bar : full;
}

QRectF QuteSliderControl::innerRect(const QRectF &body) const
{
	// The content starts at the inside edge of the border. The pen is centred
	// on the outer path, so a border of width N covers N pixels inwards from
	// the body edge. Insetting by N (not N plus half the pen) avoids the empty
	// one-pixel band between the border and the fill/thumb.
	QRectF inner = body.adjusted(m_borderWidth, m_borderWidth,
	                              -m_borderWidth, -m_borderWidth);
	if (inner.width() < 1 || inner.height() < 1) {
		const double half = m_borderWidth / 2.0;
		inner = body.adjusted(half, half, -half, -half);
	}
	return inner;
}

int QuteSliderControl::thumbLength(const QRectF &inner) const
{
	// In fill mode a width of zero hides the thumb. In thumb mode the thumb
	// must remain visible, so its minimum length is one pixel.
	const int requested = m_fillMode ? m_thumbWidth : qMax(1, m_thumbWidth);
	if (requested <= 0) {
		return 0;
	}
	// Thumb padding applies across the slider (to the left/right of a vertical
	// thumb, above/below a horizontal one), never along its travel. The thumb
	// may therefore reach the ends of the track.
	const double axis = isVertical() ? inner.height() : inner.width();
	if (axis <= 1) {
		return 1;
	}
	return qBound(1, requested, static_cast<int>(axis));
}

QRectF QuteSliderControl::thumbRect(const QRectF &inner, double position) const
{
	position = std::clamp(position, 0.0, 1.0);
	const int length = thumbLength(inner);
	const int cross = qMax(1, (isVertical() ? static_cast<int>(inner.width())
	                                       : static_cast<int>(inner.height()))
	                          - 2 * m_thumbPadding);
	const double axis = isVertical() ? inner.height() : inner.width();
	const double travel = qMax(0.0, axis - length);

	if (isVertical()) {
		const double y = inner.bottom() - length - position * travel;
		return QRectF(inner.left() + m_thumbPadding, y, cross, length);
	}
	const double x = inner.left() + position * travel;
	return QRectF(x, inner.top() + m_thumbPadding, length, cross);
}

double QuteSliderControl::positionForPoint(const QRectF &inner,
                                           const QPointF &point) const
{
	const int length = thumbLength(inner);
	const double axis = isVertical() ? inner.height() : inner.width();
	const double travel = qMax(0.0, axis - length);
	if (travel <= 0.0) {
		return 0.5;
	}
	double position;
	if (isVertical()) {
		position = (inner.bottom() - length / 2.0 - point.y()) / travel;
	} else {
		position = (point.x() - (inner.left() + length / 2.0)) / travel;
	}
	return std::clamp(position, 0.0, 1.0);
}

double QuteSliderControl::currentPosition() const
{
	const double span = maximum() - minimum();
	if (span <= 0.0) {
		return 0.0;
	}
	return std::clamp((value() - minimum()) / span, 0.0, 1.0);
}

void QuteSliderControl::setPosition(double position)
{
	position = std::clamp(position, 0.0, 1.0);
	// A slider with a step is a switch with discrete rest states: the pointer
	// may move freely, but the written (and therefore displayed) position
	// only changes when the next step is reached.
	if (m_step > 0.0) {
		const double snapped = snappedValue(mapping().toValue(position));
		position = mapping().toPosition(snapped);
	}
	const double span = maximum() - minimum();
	if (span <= 0.0) {
		return;
	}
	setValue(minimum() + qRound(position * span));
}

void QuteSliderControl::performBackgroundClick(const QPointF &point)
{
	const QRectF body = sliderRect();
	if (!body.contains(point)) {
		return;
	}
	const QRectF inner = innerRect(body);
	if (inner.width() < 1 || inner.height() < 1) {
		return;
	}

	const double current = currentPosition();
	const double clicked = positionForPoint(inner, point);
	if (m_backgroundMode == Jump) {
		setPosition(clicked);
		return;
	}

	// Nudge: move 10% of the value range towards the click, but never past it.
	const double span = m_maximum - m_minimum;
	if (clicked > current) {
		const double target = mapping().toPosition(
				mapping().toValue(current) + 0.1 * span);
		setPosition(qMin(target, clicked));
	} else if (clicked < current) {
		const double target = mapping().toPosition(
				mapping().toValue(current) - 0.1 * span);
		setPosition(qMax(target, clicked));
	}
}

void QuteSliderControl::paintEvent(QPaintEvent *event)
{
	if (!m_flat) {
		QSlider::paintEvent(event);
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	const bool enabled = isEnabled();
	const QColor background = enabled ? m_background
	                                  : QuteWidget::disabledColor(m_background);
	const QColor foreground = enabled ? m_foreground
	                                  : QuteWidget::disabledColor(m_foreground);
	QColor fill = m_fill.isValid() ? m_fill : m_foreground;
	if (!enabled) {
		fill = QuteWidget::disabledColor(fill);
	}
	const QColor border = enabled ? m_border
	                              : QuteWidget::disabledColor(m_border);

	const QRectF body = sliderRect();
	if (body.width() < 1 || body.height() < 1) {
		return;
	}

	const double half = m_borderWidth / 2.0;
	const QRectF outer = body.adjusted(half, half, -half, -half);
	const int radius = qBound(0, m_borderRadius,
	                          static_cast<int>(qMin(outer.width(), outer.height()) / 2));

	painter.setPen(Qt::NoPen);
	painter.setBrush(background);
	painter.drawRoundedRect(outer, radius, radius);

	const QRectF inner = innerRect(body);
	const QRectF thumb = thumbRect(inner, currentPosition());

	// Fill/thumb are clipped to the inside of the border so the rounded
	// corners stay clean.
	painter.save();
	QPainterPath clip;
	const int innerRadius = qBound(0, radius - m_borderWidth,
	                               static_cast<int>(qMin(inner.width(), inner.height()) / 2));
	clip.addRoundedRect(inner, innerRadius, innerRadius);
	painter.setClipPath(clip);

	if (m_fillMode) {
		QRectF fillRect = inner;
		if (isVertical()) {
			fillRect.setTop(thumb.center().y());
		} else {
			fillRect.setRight(thumb.center().x());
		}
		painter.fillRect(fillRect, fill);
	}

	// A width of zero hides the thumb in fill mode. The fill above still uses
	// the (zero-size) thumb centre, so the filled part follows the value.
	if (thumb.width() > 0 && thumb.height() > 0) {
		const int thumbRadius = qBound(0, m_thumbRadius,
		                               static_cast<int>(qMin(thumb.width(), thumb.height()) / 2));
		QPainterPath thumbPath;
		thumbPath.addRoundedRect(thumb, thumbRadius, thumbRadius);
		painter.fillPath(thumbPath, foreground);
	}
	painter.restore();

	if (m_borderWidth > 0 && m_border.isValid()) {
		QPen pen(border, m_borderWidth);
		if (m_borderWidth == 1) {
			// Cosmetic pen so a 1px border is not thinned by scaling.
			pen.setWidth(0);
			pen.setCosmetic(true);
		}
		painter.setPen(pen);
		painter.setBrush(Qt::NoBrush);
		painter.drawRoundedRect(outer, radius, radius);
	}

	if (m_rulerMode != WidgetRuler::Hide) {
		const WidgetRuler::Geometry ruler = rulerGeometry();
		if (ruler.valid) {
			if (m_rulerScale == Decibel) {
				// Reproduce the VU meter ruler exactly: the shared dB candidate
				// list and label format, 0 dB always labelled, and the discrete
				// integer-dB minor ticks.
				WidgetRuler::draw(
						painter, ruler, m_rulerMode, m_rulerColor, mapping(),
						[](double db) { return WidgetRuler::dbLabel(db); },
						WidgetRuler::dbMajorTicks(), {0.0}, {}, 0.0, 0, true,
						this);
			} else {
				const double axisLength = isVertical() ? ruler.scale.height()
				                                       : ruler.scale.width();
				if (m_step > 0.0) {
					// Only place ticks on values the slider can actually take.
					// Steps are anchored at the minimum, so use a multiple of
					// the user step for the major interval.
					const double niceStep = majorTickStep(axisLength);
					const int multiple = qMax(1, qRound(niceStep / m_step));
					const double step = multiple * m_step;
					QVector<double> ticks;
					const double epsilon = step * 1e-9;
					for (int i = 0; i < 5000; ++i) {
						const double value = m_minimum + i * step;
						if (value > m_maximum + epsilon)
							break;
						ticks << value;
					}
					WidgetRuler::draw(
							painter, ruler, m_rulerMode, m_rulerColor, mapping(),
							[this, step](double value) { return formatValue(value, step); },
							ticks, {}, {}, 0.0, 0, false, this);
				} else {
					const double step = majorTickStep(axisLength);
					const int subdivisions = minorSubdivisions(axisLength, step);
					WidgetRuler::draw(
							painter, ruler, m_rulerMode, m_rulerColor, mapping(),
							[this, step](double value) { return formatValue(value, step); },
							QVector<double>(), {}, {}, step, subdivisions, false,
							this);
				}
			}
		}
	}
}

void QuteSliderControl::mousePressEvent(QMouseEvent *event)
{
	if (!m_flat) {
		QSlider::mousePressEvent(event);
		return;
	}
	if (!(event->button() & Qt::LeftButton)) {
		return;
	}

	const QPointF pressPoint = event->position();
	const QRectF body = sliderRect();
	if (!body.contains(pressPoint)) {
		return;
	}
	const QRectF inner = innerRect(body);
	if (inner.width() < 1 || inner.height() < 1) {
		return;
	}

	// The value is not changed on press. A press on the thumb, or on the
	// background once the mouse moves, starts a relative drag from the current
	// value. A background press with no movement becomes a click on release.
	m_pressed = true;
	m_dragging = false;
	m_pressedOnThumb = thumbRect(inner, currentPosition()).contains(pressPoint);
	m_pressPoint = pressPoint;
	m_lastPoint = pressPoint;
	m_lastPosition = currentPosition();
	event->accept();
}

void QuteSliderControl::mouseMoveEvent(QMouseEvent *event)
{
	if (!m_flat) {
		QSlider::mouseMoveEvent(event);
		return;
	}
	if (!m_pressed) {
		return;
	}

	if (!m_dragging) {
		// A small movement threshold keeps a less steady click from turning
		// into a drag. Once crossed, the full distance from the press point is
		// used, so the thumb follows the mouse naturally.
		if ((event->position() - m_pressPoint).manhattanLength() < 3.0) {
			return;
		}
		m_dragging = true;
	}

	const QRectF inner = innerRect(sliderRect());
	const int length = thumbLength(inner);
	const double axis = isVertical() ? inner.height() : inner.width();
	const double travel = axis - length;
	if (travel <= 0.0) {
		return;
	}

	const double scale = (event->modifiers() & Qt::AltModifier) ? 0.25 : 1.0;
	double delta;
	if (isVertical()) {
		delta = (m_lastPoint.y() - event->position().y()) / travel;
	} else {
		delta = (event->position().x() - m_lastPoint.x()) / travel;
	}
	m_lastPosition = std::clamp(m_lastPosition + delta * scale, 0.0, 1.0);
	setPosition(m_lastPosition);
	m_lastPoint = event->position();
	event->accept();
}

void QuteSliderControl::mouseReleaseEvent(QMouseEvent *event)
{
	if (!m_flat) {
		QSlider::mouseReleaseEvent(event);
		return;
	}
	if (!m_pressed) {
		return;
	}

	if (!m_dragging && !m_pressedOnThumb) {
		performBackgroundClick(event->position());
	}
	m_pressed = false;
	m_dragging = false;
	m_pressedOnThumb = false;
	event->accept();
}

void QuteSliderControl::mouseDoubleClickEvent(QMouseEvent *event)
{
	if (!event->modifiers()) {
		emit doubleClick();
		event->accept();
		return;
	}
	if (!m_flat) {
		QSlider::mouseDoubleClickEvent(event);
		return;
	}
	event->accept();
}

void QuteSliderControl::keyPressEvent(QKeyEvent *event)
{
	const bool vertical = orientation() == Qt::Vertical;
	const bool up = event->key() == Qt::Key_Up;
	const bool down = event->key() == Qt::Key_Down;
	const bool left = event->key() == Qt::Key_Left;
	const bool right = event->key() == Qt::Key_Right;
	const bool arrow = up || down || left || right;
	const bool relevant = vertical ? (up || down) : (left || right);
	if (arrow && !relevant) {
		// Only the axis the slider moves on responds to arrow keys.
		event->ignore();
		return;
	}
	if (m_step > 0.0 && relevant) {
		// One arrow press moves exactly one step, not one pixel.
		const double current = snappedValue(mapping().toValue(currentPosition()));
		const double target = snappedValue(current + ((up || right) ? m_step : -m_step));
		setPosition(mapping().toPosition(target));
		event->accept();
		return;
	}
	QSlider::keyPressEvent(event);
}

// ---------------------------------------------------------------------------
//  QuteSlider
// ---------------------------------------------------------------------------

QuteSlider::QuteSlider(QWidget *parent) : QuteWidget(parent)
{
	m_widget = new QuteSliderControl(this);

	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
	m_widget->setMouseTracking(true); // Necessary to pass mouse tracking to widget panel for _MouseX channels
	// Arrow-key shortcuts work while the slider itself has focus.
	m_widget->setFocusPolicy(Qt::StrongFocus);
	if (width() > height())    {
		control()->setOrientation(Qt::Horizontal);
	} else {
		control()->setOrientation(Qt::Vertical);
	}

	connect(control(), SIGNAL(valueChanged(int)), this, SLOT(sliderChanged(int)));
	connect(control(), &QuteSliderControl::doubleClick,
	        this, &QuteSlider::setValueFromDialog);

	setProperty("CSQT_minimum", 0.0);
	setProperty("CSQT_maximum", 1.0);
	setProperty("CSQT_value", 0.0);
	setProperty("CSQT_mode", "lin");
	setProperty("CSQT_mouseControl", "continuous");
	setProperty("CSQT_mouseControlAct", "jump");
	setProperty("CSQT_resolution", -1.0);
	setProperty("CSQT_exponent", 1.0);
	setProperty("CSQT_step", 0.0);

	// Flat style. Disabled by default, so existing sliders keep the native
	// look. The defaults are the same ones used for newly created sliders and
	// follow the widget panel's light/dark background.
	setProperty("CSQT_flatStyle", false);
	const bool darkPanel = WidgetUi::panelBackgroundIsDark(this);
	applyFlatSliderDefaults(this, darkPanel);
	setProperty("CSQT_backgroundMode", "jump");
}

QuteSlider::~QuteSlider()
{
}

QuteWidgetType QuteSlider::getWidgetTypeID() { return QuteWidgetType::SLIDER; }

void QuteSlider::setValue(double value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	setInternalValue(value);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteSlider::setMidiValue(int value)
{
	auto w = control();
	// MIDI maps linearly onto the GUI position, then the exponent curve maps
	// that position to the real value.
	double newval = w->mapping().toValue(value / 127.0);
	setValue(newval);
	emitNewValue(w->snappedValue(newval));
}

void QuteSlider::setValueFromDialog()
{
	auto w = control();
	const double minimum = rangeMin();
	const double maximum = rangeMax();
	const double current = w->snappedValue(m_value);
	bool ok = false;
	const double entered = QInputDialog::getDouble(
	            this, tr("Enter New Value"), tr("Value"),
	            current, minimum, maximum, 3, &ok);
	if (!ok)
		return;
	const double value = w->snappedValue(qBound(minimum, entered, maximum));
	setValue(value);
	refreshWidget();
	emitNewValue(m_value);
}

void QuteSlider::refreshWidget()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	auto w = control();
	const double position = w->mapping().toPosition(w->snappedValue(m_value));
	const int val = qRound(position * w->maximum());
	m_valueChanged = false;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	w->blockSignals(true);
	w->setValue(val);
	w->blockSignals(false);
}

bool QuteSlider::applyProperty(const QString &name)
{
	auto w = control();
	if (name == "CSQT_value") {
		m_value = property("CSQT_value").toDouble();
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_minimum" || name == "CSQT_maximum") {
		double min = property("CSQT_minimum").toDouble();
		double max = property("CSQT_maximum").toDouble();
		if (max < min) {
			std::swap(min, max);
		}
		m_min = min;
		m_max = max;
		w->setDisplayRange(m_min, m_max);
		setInternalValue(m_value);
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_exponent") {
		w->setExponent(property("CSQT_exponent").toDouble());
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_step") {
		w->setStep(property("CSQT_step").toDouble());
		m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_flatStyle") {
		w->setFlatStyle(property("CSQT_flatStyle").toBool());
		return true;
	}
	if (name == "CSQT_bgcolor") {
		w->setBackgroundColor(WidgetUi::colorFromProperty(property("CSQT_bgcolor")));
		return true;
	}
	if (name == "CSQT_foreground") {
		w->setForegroundColor(WidgetUi::colorFromProperty(property("CSQT_foreground")));
		return true;
	}
	if (name == "CSQT_fillcolor") {
		w->setFillColor(WidgetUi::colorFromProperty(property("CSQT_fillcolor")));
		return true;
	}
	if (name == "CSQT_bordercolor") {
		w->setBorderColor(WidgetUi::colorFromProperty(property("CSQT_bordercolor")));
		return true;
	}
	if (name == "CSQT_borderWidth" || name == "CSQT_borderRadius") {
		w->setBorder(propertyPixels("CSQT_borderWidth"),
		             propertyPixels("CSQT_borderRadius"));
		return true;
	}
	if (name == "CSQT_thumbWidth" || name == "CSQT_thumbPadding"
	        || name == "CSQT_thumbRadius") {
		const bool fill = property("CSQT_fillMode").toString().trimmed().toLower()
				!= "thumb"_L1;
		int thumbWidth = propertyPixels("CSQT_thumbWidth");
		if (!fill && thumbWidth < 1) {
			// A hidden thumb is only meaningful in fill mode.
			thumbWidth = 1;
			setProperty("CSQT_thumbWidth", pointsFromPixels(thumbWidth));
		}
		w->setThumb(thumbWidth,
		            propertyPixels("CSQT_thumbPadding"),
		            propertyPixels("CSQT_thumbRadius"));
		return true;
	}
	if (name == "CSQT_fillMode") {
		const bool fill = property("CSQT_fillMode").toString().trimmed().toLower()
				!= "thumb"_L1;
		int thumbWidth = propertyPixels("CSQT_thumbWidth");
		if (!fill && thumbWidth < 1) {
			thumbWidth = 1;
			setProperty("CSQT_thumbWidth", pointsFromPixels(thumbWidth));
		}
		w->setFillMode(fill);
		w->setThumb(thumbWidth,
		            propertyPixels("CSQT_thumbPadding"),
		            propertyPixels("CSQT_thumbRadius"));
		return true;
	}
	if (name == "CSQT_backgroundMode") {
		const QString mode = property("CSQT_backgroundMode").toString().trimmed().toLower();
		w->setBackgroundMode(mode == "nudge"_L1
		                     ? QuteSliderControl::Nudge
		                     : QuteSliderControl::Jump);
		return true;
	}
	if (name == "CSQT_rulermode") {
		w->setRuler(WidgetRuler::modeFromString(property("CSQT_rulermode").toString()),
		            WidgetUi::colorFromProperty(property("CSQT_rulercolor")));
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_rulercolor") {
		w->setRuler(WidgetRuler::modeFromString(property("CSQT_rulermode").toString()),
		            WidgetUi::colorFromProperty(property("CSQT_rulercolor")));
		applyGeometryFromProperties();
		return true;
	}
	if (name == "CSQT_rulerscale") {
		w->setRulerScale(rulerScaleFromString(property("CSQT_rulerscale").toString()));
		applyGeometryFromProperties();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteSlider::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();

	if (!property("CSQT_flatStyle").toBool() && hasOldFlatDefaults(this))
		applyFlatSliderDefaults(this, WidgetUi::panelBackgroundIsDark(this));

	double min = property("CSQT_minimum").toDouble();
	double max = property("CSQT_maximum").toDouble();
	if (max < min) {
		std::swap(min, max);
	}
	m_min = min;
	m_max = max;

	auto w = control();
	w->setDisplayRange(m_min, m_max);
	w->setExponent(property("CSQT_exponent").toDouble());
	w->setStep(property("CSQT_step").toDouble());
	w->setFlatStyle(property("CSQT_flatStyle").toBool());
	w->setBackgroundColor(WidgetUi::colorFromProperty(property("CSQT_bgcolor")));
	w->setForegroundColor(WidgetUi::colorFromProperty(property("CSQT_foreground")));
	w->setFillColor(WidgetUi::colorFromProperty(property("CSQT_fillcolor")));
	w->setBorderColor(WidgetUi::colorFromProperty(property("CSQT_bordercolor")));
	w->setBorder(propertyPixels("CSQT_borderWidth"),
	             propertyPixels("CSQT_borderRadius"));
	const bool fillMode = property("CSQT_fillMode").toString().trimmed().toLower()
			!= "thumb"_L1;
	int thumbWidth = propertyPixels("CSQT_thumbWidth");
	if (!fillMode && thumbWidth < 1) {
		thumbWidth = 1;
		setProperty("CSQT_thumbWidth", pointsFromPixels(thumbWidth));
	}
	w->setFillMode(fillMode);
	w->setThumb(thumbWidth,
	            propertyPixels("CSQT_thumbPadding"),
	            propertyPixels("CSQT_thumbRadius"));
	w->setBackgroundMode(property("CSQT_backgroundMode").toString().trimmed().toLower()
	                     == "nudge"_L1
	                     ? QuteSliderControl::Nudge
	                     : QuteSliderControl::Jump);
	w->setRuler(WidgetRuler::modeFromString(property("CSQT_rulermode").toString()),
	            WidgetUi::colorFromProperty(property("CSQT_rulercolor")));
	w->setRulerScale(rulerScaleFromString(property("CSQT_rulerscale").toString()));

	setInternalValue(property("CSQT_value").toDouble());
	// Sync the QSlider position immediately so the first click after loading or
	// after a property change starts from the value that is actually shown.
	refreshWidget();
	m_valueChanged = true;
	// The base apply ran before the ruler mode was known; size the widget now
	// so the slider body keeps the stored width/height.
	applyGeometryFromProperties();
}

void QuteSlider::applyGeometryFromProperties()
{
	setWidgetGeometry(propertyPixels("CSQT_x"), propertyPixels("CSQT_y"),
	                  propertyPixels("CSQT_width"),
	                  propertyPixels("CSQT_height"));
}

void QuteSlider::upgradeLegacyGeometry()
{
	// The properties still hold the rect from the file. Replace it with the
	// body that was visible inside it, in panel points.
	const QRect stored(propertyPixels("CSQT_x"), propertyPixels("CSQT_y"),
	                   qMax(1, propertyPixels("CSQT_width")),
	                   qMax(1, propertyPixels("CSQT_height")));
	const QRect body = control()->legacyBodyGeometry(stored);
	setProperty("CSQT_x", pointsFromPixels(body.x()));
	setProperty("CSQT_y", pointsFromPixels(body.y()));
	setProperty("CSQT_width", pointsFromPixels(body.width()));
	setProperty("CSQT_height", pointsFromPixels(body.height()));
}

QMargins QuteSlider::bodyMargins(const QSize &body) const
{
	return control()->rulerMargins(body);
}

void QuteSlider::setWidgetGeometry(int x, int y, int w, int h)
{
	// The stored size is the slider body; the ruler margins may enlarge the
	// live widget, so orientation must follow the body aspect ratio.
	auto slider = control();
	slider->blockSignals(true);
	if (w > h) {
		slider->setOrientation(Qt::Horizontal);
		slider->setMaximum(w);
		m_len = w;
	} else {
		slider->setOrientation(Qt::Vertical);
		slider->setMaximum(h);
		m_len = h;
	}
	slider->blockSignals(false);
	QuteWidget::setWidgetGeometry(x, y, w, h);
	slider->update();
}

QString QuteSlider::getQml()
{
	QString qml = QString();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	qml = "\n\tSlider {\n";
	//qml += QString("\t\t\id: %1Slider\n").arg(m_channel);
	const QRect body = bodyGeometry();
	qml += QString("\t\tx: %1 * scaleItem.scale\n").arg(body.x());
	qml += QString("\t\ty: %1  * scaleItem.scale\n").arg(body.y());
	qml += QString("\t\twidth: %1 * scaleItem.scale\n").arg(body.width());
	qml += QString("\t\theight: %1 * scaleItem.scale\n").arg(body.height());
	qml += QString("\t\tfrom: %1\n").arg(property("CSQT_minimum").toString());
	qml += QString("\t\tto: %1\n").arg(property("CSQT_maximum").toString());
	qml += QString("\t\tvalue: %1\n").arg(getValue());
	if ( body.width() > body.height() ) {
		qml += "\t\torientation: Qt.Horizontal\n";
	} else {
		qml += "\t\torientation: Qt.Vertical\n";
	}
	qml += QString("\t\tonPositionChanged: csound.setControlChannel(\"%1\", valueAt(position))\n").arg(m_channel); // NB! this is for QtQuick.Controls 2! since onValueChanged works onlu on drag end

	qml += "\t}";
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif

	return qml;
}

QString QuteSlider::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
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
	s.writeTextElement("resolution", QString::number(property("CSQT_resolution").toDouble(), 'f', 8));

	s.writeTextElement("flatStyle",
	                   property("CSQT_flatStyle").toBool() ? "true" : "false");
	writeColorElement(s, "bgcolor", WidgetUi::colorFromProperty(property("CSQT_bgcolor")));
	writeColorElement(s, "foreground", WidgetUi::colorFromProperty(property("CSQT_foreground")));
	const QColor fillColor = WidgetUi::colorFromProperty(property("CSQT_fillcolor"));
	if (fillColor.isValid()) {
		writeColorElement(s, "fillcolor", fillColor);
	} else {
		s.writeTextElement("fillcolor", QString());
	}
	writeColorElement(s, "bordercolor", WidgetUi::colorFromProperty(property("CSQT_bordercolor")));
	s.writeTextElement("borderWidth", WidgetUi::formatPoints(property("CSQT_borderWidth").toDouble()));
	s.writeTextElement("borderRadius", WidgetUi::formatPoints(property("CSQT_borderRadius").toDouble()));
	s.writeTextElement("thumbWidth", WidgetUi::formatPoints(property("CSQT_thumbWidth").toDouble()));
	s.writeTextElement("thumbPadding", WidgetUi::formatPoints(property("CSQT_thumbPadding").toDouble()));
	s.writeTextElement("thumbRadius", WidgetUi::formatPoints(property("CSQT_thumbRadius").toDouble()));
	s.writeTextElement("fillMode", property("CSQT_fillMode").toString());
	s.writeTextElement("backgroundMode", property("CSQT_backgroundMode").toString());
	s.writeTextElement("rulermode", property("CSQT_rulermode").toString());
	s.writeTextElement("rulerscale", property("CSQT_rulerscale").toString());
	writeColorElement(s, "rulercolor", WidgetUi::colorFromProperty(property("CSQT_rulercolor")));
	// Marks the stored geometry as the slider body without ruler space. Files
	// written before this format omit the element and are converted on load.
	s.writeTextElement("bodySize", "true");

	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}


QString QuteSlider::getWidgetType()
{
	const QRect body = bodyGeometry();
	return (body.width() > body.height()? QString("BSBHSlider"):QString("BSBVSlider"));
}

QHash<QString, QString> QuteSlider::propertyDescriptions() const
{
	return {
		{u"flatStyle"_s, u"Draw the slider with a flat, platform-independent style"_s},
		{u"bgcolor"_s, u"Background colour of the slider body"_s},
		{u"foreground"_s, u"Thumb colour"_s},
		{u"fillcolor"_s, u"Fill colour up to the thumb (defaults to the foreground)"_s},
		{u"bordercolor"_s, u"Border colour"_s},
		{u"borderWidth"_s, u"Border width in points (0 = no border)"_s},
		{u"borderRadius"_s, u"Corner radius in points (0 = square)"_s},
		{u"thumbWidth"_s, u"Thumb length along the track in points"_s},
		{u"thumbPadding"_s, u"Gap in points between the thumb and the slider edges"_s},
		{u"thumbRadius"_s, u"Thumb corner radius in points"_s},
		{u"fillMode"_s, u"Slider mode: \"thumb\" or \"fill\""_s},
		{u"backgroundMode"_s, u"Background click mode: \"nudge\" or \"jump\""_s},
		{u"exponent"_s, u"Skew of the value curve (1 = linear)"_s},
		{u"step"_s, u"Round the displayed and transmitted value to this step, anchored at the minimum (0 = no snapping)"_s},
		{u"rulermode"_s, u"Value ruler: hide, full or compact"_s},
		{u"rulerscale"_s, u"Ruler scale: linear or db (VU-meter style)"_s},
		{u"rulercolor"_s, u"Ruler tick and label colour"_s}
	};
}

void QuteSlider::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle("Slider");
	auto *valueGroup = new QGroupBox(tr("Value"), dialog);
	auto *valueLayout = new QGridLayout(valueGroup);
	valueLayout->setHorizontalSpacing(6);
	valueLayout->addWidget(new QLabel(tr("Range"), valueGroup), 0, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);

	minSpinBox = new QDoubleSpinBox(valueGroup);
	minSpinBox->setDecimals(4);
	minSpinBox->setRange(-99999.0, 99999.0);
	minSpinBox->setFixedWidth(100);
	minSpinBox->setValue(property("CSQT_minimum").toDouble());

	maxSpinBox = new QDoubleSpinBox(valueGroup);
	maxSpinBox->setDecimals(4);
	maxSpinBox->setRange(-99999.0, 99999.0);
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

	valueLayout->addWidget(new QLabel(tr("Exponent"), valueGroup), 1, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	exponentSpinBox = new QDoubleSpinBox(valueGroup);
	exponentSpinBox->setDecimals(3);
	exponentSpinBox->setRange(0.001, 100.0);
	exponentSpinBox->setSingleStep(0.1);
	exponentSpinBox->setFixedWidth(100);
	exponentSpinBox->setValue(property("CSQT_exponent").toDouble());
	exponentSpinBox->setToolTip(tr("Skew of the value curve: 1 is linear, "
	                               "values > 1 give finer control near the "
	                               "minimum, values < 1 finer control near the "
	                               "maximum."));
	valueLayout->addWidget(exponentSpinBox, 1, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	valueLayout->addWidget(new QLabel(tr("Step"), valueGroup), 2, 0,
	                       Qt::AlignRight|Qt::AlignVCenter);
	stepSpinBox = new QDoubleSpinBox(valueGroup);
	stepSpinBox->setDecimals(5);
	stepSpinBox->setRange(0.0, 99999.0);
	stepSpinBox->setSingleStep(0.01);
	stepSpinBox->setFixedWidth(100);
	stepSpinBox->setValue(property("CSQT_step").toDouble());
	stepSpinBox->setToolTip(tr("Round the displayed and transmitted value to "
	                           "this step, measured from the minimum. "
	                           "0 = no snapping."));
	valueLayout->addWidget(stepSpinBox, 2, 1,
	                       Qt::AlignLeft|Qt::AlignVCenter);

	// Appearance controls are their own group, arranged below Geometry/Value.
	auto *appearanceGroup = new QGroupBox(tr("Appearance"), dialog);
	auto *appearanceLayout = new QGridLayout(appearanceGroup);
	appearanceLayout->setHorizontalSpacing(6);
	appearanceLayout->setVerticalSpacing(6);
	int row = 0;
	m_flatControls.clear();
	QLabel *label = nullptr;

	flatStyleCheckBox = new QCheckBox(tr("Flat style"), appearanceGroup);
	flatStyleCheckBox->setToolTip(tr("Draw the slider with a flat, platform-independent "
	                                 "appearance instead of the native style."));
	flatStyleCheckBox->setChecked(property("CSQT_flatStyle").toBool());
	appearanceLayout->addWidget(flatStyleCheckBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	QColor backgroundColor = WidgetUi::colorFromProperty(property("CSQT_bgcolor"));
	if (!backgroundColor.isValid()) {
		backgroundColor = m_widget->palette().color(QPalette::Button);
	}
	QColor foregroundColor = WidgetUi::colorFromProperty(property("CSQT_foreground"));
	if (!foregroundColor.isValid()) {
		foregroundColor = m_widget->palette().color(QPalette::ButtonText);
	}
	QColor borderColor = WidgetUi::colorFromProperty(property("CSQT_bordercolor"));
	if (!borderColor.isValid()) {
		borderColor = m_widget->palette().color(QPalette::Mid);
	}
	QColor fillColor = WidgetUi::colorFromProperty(property("CSQT_fillcolor"));
	m_fillColorSet = fillColor.isValid();

	label = new QLabel(tr("Mode"), appearanceGroup);
	appearanceLayout->addWidget(label, row, 0, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << label;
	fillModeComboBox = new QComboBox(appearanceGroup);
	fillModeComboBox->addItem(tr("Thumb"), u"thumb"_s);
	fillModeComboBox->addItem(tr("Fill"), u"fill"_s);
	{
		const int index = fillModeComboBox->findData(property("CSQT_fillMode").toString());
		fillModeComboBox->setCurrentIndex(index >= 0 ? index : 1);
	}
	appearanceLayout->addWidget(fillModeComboBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << fillModeComboBox;

	label = new QLabel(tr("Click"), appearanceGroup);
	appearanceLayout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
	m_flatControls << label;
	backgroundModeComboBox = new QComboBox(appearanceGroup);
	backgroundModeComboBox->addItem(tr("Nudge"), u"nudge"_s);
	backgroundModeComboBox->addItem(tr("Jump"), u"jump"_s);
	{
		const int index = backgroundModeComboBox->findData(
				property("CSQT_backgroundMode").toString());
		backgroundModeComboBox->setCurrentIndex(index >= 0 ? index : 1);
	}
	appearanceLayout->addWidget(backgroundModeComboBox, row, 3, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << backgroundModeComboBox;
	++row;

	label = new QLabel(tr("Background"), appearanceGroup);
	appearanceLayout->addWidget(label, row, 0, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << label;
	backgroundColorButton = new SelectColorButton(appearanceGroup);
	backgroundColorButton->setColor(backgroundColor);
	appearanceLayout->addWidget(backgroundColorButton, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << backgroundColorButton;

	label = new QLabel(tr("Fill"), appearanceGroup);
	label->setToolTip(tr("Colour of the filled part. Defaults to the foreground colour."));
	appearanceLayout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
	m_flatControls << label;
	fillColorButton = new SelectColorButton(appearanceGroup);
	fillColorButton->setColor(m_fillColorSet ? fillColor : foregroundColor);
	appearanceLayout->addWidget(fillColorButton, row, 3, Qt::AlignLeft|Qt::AlignVCenter);
	m_flatControls << fillColorButton;
	++row;

	// Separate the top options from the Thumb/Border table.
	appearanceLayout->addItem(
				new QSpacerItem(0, 4, QSizePolicy::Minimum, QSizePolicy::Fixed),
				row, 0, 1, 4);
	++row;

	// Thumb and border share one compact table: Color, Width, Radius, Pad.
	auto *thumbGrid = new QGridLayout;
	thumbGrid->setHorizontalSpacing(10);
	thumbGrid->setVerticalSpacing(6);
	thumbGrid->setColumnMinimumWidth(0, 74);

	QLabel *thumbColorHeader = new QLabel(tr("Color"), appearanceGroup);
	thumbColorHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	thumbGrid->addWidget(thumbColorHeader, 0, 1, Qt::AlignHCenter);
	QLabel *thumbWidthHeader = new QLabel(tr("Width"), appearanceGroup);
	thumbWidthHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	thumbWidthHeader->setToolTip(tr("Length along the slider track."));
	thumbGrid->addWidget(thumbWidthHeader, 0, 2, Qt::AlignHCenter);
	QLabel *thumbRadiusHeader = new QLabel(tr("Radius"), appearanceGroup);
	thumbRadiusHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	thumbRadiusHeader->setToolTip(tr("Corner radius in points."));
	thumbGrid->addWidget(thumbRadiusHeader, 0, 3, Qt::AlignHCenter);
	QLabel *padHeader = new QLabel(tr("Pad"), appearanceGroup);
	padHeader->setAlignment(Qt::AlignHCenter|Qt::AlignVCenter);
	padHeader->setToolTip(tr("Gap in points between the thumb and the slider edges."));
	thumbGrid->addWidget(padHeader, 0, 4, Qt::AlignHCenter);

	label = new QLabel(tr("Thumb"), appearanceGroup);
	thumbGrid->addWidget(label, 1, 0, Qt::AlignRight|Qt::AlignVCenter);
	m_flatControls << label;
	foregroundColorButton = new SelectColorButton(appearanceGroup);
	foregroundColorButton->setFixedWidth(52);
	foregroundColorButton->setColor(foregroundColor);
	foregroundColorButton->setToolTip(tr("Colour of the thumb."));
	thumbGrid->addWidget(foregroundColorButton, 1, 1, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << foregroundColorButton;
	thumbWidthSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 1000.0); // 0 hides the thumb in fill mode
	thumbWidthSpinBox->setValue(property("CSQT_thumbWidth").toDouble());
	thumbWidthSpinBox->setFixedWidth(60);
	thumbGrid->addWidget(thumbWidthSpinBox, 1, 2, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << thumbWidthSpinBox;
	thumbRadiusSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 1000.0);
	thumbRadiusSpinBox->setValue(property("CSQT_thumbRadius").toDouble());
	thumbRadiusSpinBox->setFixedWidth(60);
	thumbGrid->addWidget(thumbRadiusSpinBox, 1, 3, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << thumbRadiusSpinBox;
	thumbPaddingSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 1000.0);
	thumbPaddingSpinBox->setValue(property("CSQT_thumbPadding").toDouble());
	thumbPaddingSpinBox->setFixedWidth(60);
	thumbGrid->addWidget(thumbPaddingSpinBox, 1, 4, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << thumbPaddingSpinBox;

	label = new QLabel(tr("Border"), appearanceGroup);
	thumbGrid->addWidget(label, 2, 0, Qt::AlignRight|Qt::AlignVCenter);
	m_flatControls << label;
	borderColorLabel = label;
	borderColorButton = new SelectColorButton(appearanceGroup);
	borderColorButton->setFixedWidth(52);
	borderColorButton->setColor(borderColor);
	borderColorButton->setToolTip(tr("Colour of the border. A border is shown only when the width is greater than 0."));
	thumbGrid->addWidget(borderColorButton, 2, 1, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << borderColorButton;
	borderWidthSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 64.0);
	borderWidthSpinBox->setValue(property("CSQT_borderWidth").toDouble());
	borderWidthSpinBox->setFixedWidth(60);
	thumbGrid->addWidget(borderWidthSpinBox, 2, 2, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << borderWidthSpinBox;
	borderRadiusSpinBox = WidgetUi::createPointSpinBox(appearanceGroup, 0.0, 1000.0);
	borderRadiusSpinBox->setValue(property("CSQT_borderRadius").toDouble());
	borderRadiusSpinBox->setFixedWidth(60);
	thumbGrid->addWidget(borderRadiusSpinBox, 2, 3, Qt::AlignHCenter|Qt::AlignVCenter);
	m_flatControls << borderRadiusSpinBox;

	appearanceLayout->addLayout(thumbGrid, row, 0, 1, 4, Qt::AlignLeft|Qt::AlignTop);
	++row;

	// Separate the Thumb/Border table from the Ruler controls.
	appearanceLayout->addItem(
				new QSpacerItem(0, 4, QSizePolicy::Minimum, QSizePolicy::Fixed),
				row, 0, 1, 4);
	++row;


	// A zero thumb width is only useful in fill mode, where it hides the thumb.
	auto updateThumbWidthRange = [this]() {
		const bool fill = fillModeComboBox->currentData().toString() != "thumb"_L1;
		thumbWidthSpinBox->setMinimum(fill ? 0 : 1);
		if (!fill && thumbWidthSpinBox->value() == 0) {
			thumbWidthSpinBox->setValue(1);
		}
	};
	connect(fillModeComboBox, &QComboBox::currentIndexChanged,
	        this, updateThumbWidthRange);
	updateThumbWidthRange();

	label = new QLabel(tr("Ruler"), appearanceGroup);
	appearanceLayout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	m_flatControls << label;
	rulerComboBox = new QComboBox(appearanceGroup);
	rulerComboBox->setObjectName(u"rulerComboBox"_s);
	rulerComboBox->addItem(tr("Hide"), u"hide"_s);
	rulerComboBox->addItem(tr("Full"), u"full"_s);
	rulerComboBox->addItem(tr("Compact"), u"compact"_s);
	{
		const int index = rulerComboBox->findData(property("CSQT_rulermode").toString());
		rulerComboBox->setCurrentIndex(index >= 0 ? index : 0);
	}
	m_flatControls << rulerComboBox;

	rulerColorButton = new SelectColorButton(appearanceGroup);
	rulerColorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_rulercolor")));
	rulerColorButton->setToolTip(tr("Colour of the ruler ticks and labels."));
	m_flatControls << rulerColorButton;

	rulerScaleComboBox = new QComboBox(appearanceGroup);
	rulerScaleComboBox->addItem(tr("Linear"), u"linear"_s);
	rulerScaleComboBox->addItem(tr("dB"), u"db"_s);
	{
		const int index = rulerScaleComboBox->findData(
				property("CSQT_rulerscale").toString());
		rulerScaleComboBox->setCurrentIndex(index >= 0 ? index : 0);
	}
	m_flatControls << rulerScaleComboBox;

	auto *rulerRow = new QHBoxLayout;
	rulerRow->setContentsMargins(0, 0, 0, 0);
	rulerRow->setSpacing(16);
	rulerRow->addWidget(rulerComboBox);
	rulerRow->addWidget(rulerColorButton);
	rulerRow->addWidget(rulerScaleComboBox);
	rulerRow->addStretch();
	appearanceLayout->addLayout(rulerRow, row, 1, 1, 3, Qt::AlignLeft|Qt::AlignVCenter);
	++row;

	// Keep the grid packed to the left instead of distributing spare width
	// through the control columns.
	appearanceLayout->addItem(
				new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum),
				0, 4, row, 1);
	appearanceLayout->setColumnStretch(4, 1);

	auto refreshFlatControls = [this]() {
		const bool flat = flatStyleCheckBox->isChecked();
		for (QWidget *widget : m_flatControls) {
			widget->setEnabled(flat);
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
	if (flatStyleCheckBox != nullptr) {
		connect(flatStyleCheckBox, &QCheckBox::toggled, this,
		        [this, updateBorderColorState]() { updateBorderColorState(borderWidthSpinBox->value()); });
	}
	updateBorderColorState(borderWidthSpinBox->value());

	// Fill colour only applies in Fill mode.
	auto updateFillColorState = [this]() {
		const bool flat = flatStyleCheckBox->isChecked();
		const bool fillMode = fillModeComboBox->currentData().toString() == "fill"_L1;
		fillColorButton->setEnabled(flat && fillMode);
	};
	connect(fillModeComboBox, &QComboBox::currentIndexChanged,
	        this, updateFillColorState);
	connect(flatStyleCheckBox, &QCheckBox::toggled, this,
	        [updateFillColorState](bool) { updateFillColorState(); });
	updateFillColorState();

	// The ruler colour and scale only matter when the ruler is visible.
	auto updateRulerControls = [this]() {
		const bool flat = flatStyleCheckBox->isChecked();
		const bool visible = rulerComboBox->currentData().toString() != "hide"_L1;
		rulerColorButton->setEnabled(flat && visible);
		rulerScaleComboBox->setEnabled(flat && visible);
	};
	connect(rulerComboBox, &QComboBox::currentIndexChanged,
	        this, updateRulerControls);
	connect(flatStyleCheckBox, &QCheckBox::toggled, this,
	        [updateRulerControls](bool) { updateRulerControls(); });
	updateRulerControls();

	// While the fill colour is unset it follows the foreground.
	WidgetUi::linkDerivedColorButton(foregroundColorButton, fillColorButton,
	                                 &m_fillColorSet);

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
}

void QuteSlider::applyProperties()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForWrite();
#endif
	setProperty("CSQT_maximum", maxSpinBox->value());
	setProperty("CSQT_minimum", minSpinBox->value());
	setProperty("CSQT_exponent", exponentSpinBox->value());
	setProperty("CSQT_step", stepSpinBox->value());

	setProperty("CSQT_flatStyle", flatStyleCheckBox->isChecked());

	QColor backgroundColor = backgroundColorButton->getColor();
	if (!backgroundColor.isValid()) {
		backgroundColor = m_widget->palette().color(QPalette::Button);
	}
	setProperty("CSQT_bgcolor", backgroundColor);

	QColor foregroundColor = foregroundColorButton->getColor();
	if (!foregroundColor.isValid()) {
		foregroundColor = m_widget->palette().color(QPalette::ButtonText);
	}
	setProperty("CSQT_foreground", foregroundColor);

	const QColor fillColor = fillColorButton->getColor();
	if (m_fillColorSet && fillColor.isValid()) {
		setProperty("CSQT_fillcolor", fillColor.name());
	} else {
		setProperty("CSQT_fillcolor", QString());
	}

	QColor borderColor = borderColorButton->getColor();
	if (!borderColor.isValid()) {
		borderColor = m_widget->palette().color(QPalette::Mid);
	}
	setProperty("CSQT_bordercolor", borderColor);

	setProperty("CSQT_borderWidth", borderWidthSpinBox->value());
	setProperty("CSQT_borderRadius", borderRadiusSpinBox->value());
	setProperty("CSQT_thumbWidth", thumbWidthSpinBox->value());
	setProperty("CSQT_thumbPadding", thumbPaddingSpinBox->value());
	setProperty("CSQT_thumbRadius", thumbRadiusSpinBox->value());
	setProperty("CSQT_fillMode", fillModeComboBox->currentData().toString());
	setProperty("CSQT_backgroundMode", backgroundModeComboBox->currentData().toString());
	setProperty("CSQT_rulermode", rulerComboBox->currentData().toString());
	setProperty("CSQT_rulerscale", rulerScaleComboBox->currentData().toString());
	setProperty("CSQT_rulercolor", rulerColorButton->getColor());
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	QuteWidget::applyProperties();  // Must be last to make sure the widgetChanged signal is last
}

void QuteSlider::sliderChanged(int value)
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	auto w = control();
	const double span = w->maximum() - w->minimum();
	const double normalized = span > 0.0
			? (value - w->minimum()) / span : 0.0;
	const double scaledValue = w->mapping().toValue(normalized);
	// Native sliders and keyboard handling write pixel positions directly.
	// Put the control back on a rest state before Qt paints, so intermediate
	// positions are never shown. The exact value remains internal.
	const double snapped = w->snappedValue(scaledValue);
	if (snapped != scaledValue) {
		const int snappedInt = qRound(w->mapping().toPosition(snapped) * w->maximum());
		if (snappedInt != value) {
			w->blockSignals(true);
			w->setValue(snappedInt);
			w->blockSignals(false);
		}
	}
	setInternalValue(scaledValue);
	QPair<QString, double> channelValue(m_channel, snapped);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	emit newValue(channelValue);
}

void QuteSlider::setInternalValue(double value)
{
	double max = rangeMax();
	double min = rangeMin();
	if (value > max)
		m_value = max;
	else if (value < min)
		m_value = min;
	else
		m_value = value;
	setProperty("CSQT_value", m_value);
	m_valueChanged = true;
	//  setProperty("CSQT_value", m_value);
}
