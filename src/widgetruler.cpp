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

#include "widgetruler.h"
#include "bundledfonts.h"
#include "qutewidget.h"

#include <QFontMetrics>
#include <QPainter>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

WidgetRuler::Mode WidgetRuler::modeFromString(const QString &mode)
{
	const QString m = mode.trimmed().toLower();
	if (m == "hide"_L1) {
		return Hide;
	}
	if (m == "compact"_L1) {
		return Compact;
	}
	return Full;
}

QString WidgetRuler::modeToString(Mode mode)
{
	switch (mode) {
	case Hide:
		return u"hide"_s;
	case Compact:
		return u"compact"_s;
	case Full:
	default:
		return u"full"_s;
	}
}

namespace {

// Space between the bar and its labels, in pixels. It follows the same
// magnification as the ruler font, so the ruler keeps its proportions when the
// panel is zoomed.
int labelGap(qreal scale)
{
	return qMax(1, qRound(6.0 * scale));
}

} // namespace

QFont WidgetRuler::rulerFont(const QWidget *context)
{
	QFont font;
	font.setFamily(BundledFonts::rulerFamily());
	font.setPixelSize(qMax(1, qRound(BundledFonts::rulerPixelSize()
	                               * WidgetUi::widgetScale(context))));
	return font;
}

QMargins WidgetRuler::reservedMargins(const QSize &body, bool vertical, Mode mode,
                                      const QString &minLabel,
                                      const QString &maxLabel,
                                      const QString &widestLabel,
                                      const QWidget *context)
{
	if (mode == Hide || body.isEmpty()) {
		return QMargins();
	}
	const QFontMetrics fm(rulerFont(context));
	const int minLabelWidth = fm.horizontalAdvance(minLabel);
	const int maxLabelWidth = fm.horizontalAdvance(maxLabel);
	const int labelLen = widestLabel.isEmpty()
			? qMax(minLabelWidth, maxLabelWidth)
			: fm.horizontalAdvance(widestLabel);
	if (labelLen <= 0) {
		return QMargins();
	}
	const qreal scale = WidgetUi::widgetScale(context);
	const int gap = labelGap(scale);
	// A small margin on the far side of the labels keeps them from touching the
	// widget edge; it follows the magnification like every other distance.
	const int pad = qMax(1, qRound(2 * scale));
	if (vertical) {
		// Labels to the right of the bar. Half a label above and below keeps
		// the extreme labels centred on their ticks inside the widget.
		const int end = (fm.height() + 1) / 2;
		return QMargins(0, end, labelLen + gap + pad, end);
	}
	// Labels below the bar. Half a label left and right for the same reason.
	const int end = (labelLen + 1) / 2;
	return QMargins(end, 0, end, fm.height() + gap + pad);
}

WidgetRuler::Geometry WidgetRuler::layout(const QRectF &full, bool vertical,
                                          Mode mode, const QString &minLabel,
                                          const QString &maxLabel,
                                          const QString &widestLabel,
                                          const QWidget *context)
{
	Geometry geometry;
	geometry.full = full;
	geometry.vertical = vertical;

	// The reserved space is the exact complement of the size a widget grows
	// by: a widget sized as bar + reservedMargins() always gets its bar back,
	// so the ruler never changes the widget body, at any magnification.
	QRectF bar = full;
	if (mode != Hide) {
		const QMargins space = reservedMargins(full.size().toSize(), vertical,
		                                       mode, minLabel, maxLabel,
		                                       widestLabel, context);
		const QRectF candidate = full.marginsRemoved(space);
		if (candidate.width() >= 1 && candidate.height() >= 1) {
			bar = candidate;
			geometry.labels = true;
		}
	}
	if (bar.width() < 1 || bar.height() < 1) {
		return geometry;
	}

	geometry.bar = bar;
	// The tick scale spans the bar itself: its first and last rows (columns)
	// are the border rows, so the extreme ticks line up with the border just
	// like the VU meter's. (QRectF::bottom()/right() are one past the last
	// pixel, hence the -1.)
	geometry.scale = bar.adjusted(0, 0, -1, -1);
	if (geometry.scale.width() < 1 || geometry.scale.height() < 1) {
		geometry.scale = bar;
	}
	geometry.valid = true;
	return geometry;
}

double WidgetRuler::niceStep(double minimum, double maximum, int targetTicks)
{
	const double span = maximum - minimum;
	if (!std::isfinite(span) || span <= 0.0) {
		return 0.0;
	}
	targetTicks = qMax(2, targetTicks);
	const double raw = span / targetTicks;
	const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
	const double normalized = raw / magnitude;
	double nice = 10.0;
	if (normalized <= 1.0) {
		nice = 1.0;
	} else if (normalized <= 2.0) {
		nice = 2.0;
	} else if (normalized <= 2.5) {
		nice = 2.5;
	} else if (normalized <= 5.0) {
		nice = 5.0;
	}
	return nice * magnitude;
}

QVector<double> WidgetRuler::niceTicks(double minimum, double maximum,
                                       int targetTicks)
{
	QVector<double> values;
	const double step = niceStep(minimum, maximum, targetTicks);
	if (step <= 0.0) {
		values << minimum;
		return values;
	}

	const double epsilon = step * 1e-9;
	double value = std::ceil((minimum - epsilon) / step) * step;
	// Guard against a huge number of ticks if the range/step combination is
	// degenerate (e.g. extremely small step with an extreme range).
	const int maxTicks = qMax(2, targetTicks) * 20;
	for (int i = 0; i < maxTicks && value <= maximum + epsilon; ++i) {
		if (value >= minimum - epsilon) {
			values << value;
		}
		value += step;
	}
	return values;
}

int WidgetRuler::decimalsForStep(double step)
{
	if (!std::isfinite(step) || step <= 0.0) {
		return 0;
	}
	for (int decimals = 0; decimals <= 9; ++decimals) {
		const double scaled = step * std::pow(10.0, decimals);
		if (std::abs(scaled - std::round(scaled)) < 1e-6) {
			return decimals;
		}
	}
	return 9;
}

QVector<double> WidgetRuler::dbMajorTicks()
{
	return { -120.0, -100.0, -90.0, -80.0, -70.0, -60.0, -50.0, -40.0,
	         -30.0, -24.0, -20.0, -16.0, -12.0, -9.0, -6.0, -3.0,
	         0.0, 3.0, 6.0, 9.0, 12.0, 18.0, 24.0, 30.0, 36.0, 42.0, 48.0 };
}

QString WidgetRuler::dbLabel(double db)
{
	// Ruler labels drop the minus sign and mark positive values with '+'.
	const double a = qAbs(db);
	const QString magnitude = (a == qRound(a)) ? QString::number(qRound(a))
	                                            : QString::number(a, 'f', 1);
	if (db > 0.0) {
		return u"+"_s + magnitude;
	}
	return magnitude; // negative sign dropped, zero stays "0"
}

QRectF WidgetRuler::legacyBar(const QRectF &stored, bool vertical, Mode mode,
                              const QString &minLabel, const QString &maxLabel,
                              const QString &widestLabel, const QWidget *context)
{
	// Reproduce the layout used before the body-size geometry: the stored rect
	// holds both the bar and the ruler, the label gap is unscaled on the
	// horizontal ruler, and there is no far-side padding.
	if (mode == Hide || stored.isEmpty()) {
		return stored;
	}
	const QFontMetrics fm(rulerFont(context));
	const qreal scale = WidgetUi::widgetScale(context);
	const int minLabelWidth = fm.horizontalAdvance(minLabel);
	const int maxLabelWidth = fm.horizontalAdvance(maxLabel);
	const int labelLen = widestLabel.isEmpty()
			? qMax(minLabelWidth, maxLabelWidth)
			: fm.horizontalAdvance(widestLabel);
	const int rulerSize = vertical ? labelLen + labelGap(scale)
	                               : fm.height() + qRound(4 * scale);

	QRectF meter = stored;
	if (vertical) {
		const int margin = (fm.height() + 1) / 2;
		meter.setTop(stored.top() + margin);
		meter.setHeight(stored.height() - 2 * margin);
	} else {
		const int margin = (labelLen + 1) / 2;
		meter.setLeft(stored.left() + margin);
		meter.setRight(stored.right() - margin);
	}

	QRectF bar = meter;
	if (vertical) {
		if (meter.width() - rulerSize >= qRound(4 * scale)) {
			bar.setWidth(meter.width() - rulerSize);
		}
	} else if (meter.height() - rulerSize >= qRound(4 * scale)) {
		bar.setHeight(meter.height() - rulerSize);
	}
	if (bar.width() < 1 || bar.height() < 1) {
		return stored;
	}
	return bar;
}

QString WidgetRuler::widestDbLabel(double minimum, double maximum,
                                   const QWidget *context)
{
	// Reserve room for the widest dB label in range (not only the two ends),
	// measured with the ruler font at the current magnification.
	const QFontMetrics metrics(rulerFont(context));
	QString widest = dbLabel(minimum);
	int widestWidth = metrics.horizontalAdvance(widest);
	auto consider = [&](double db) {
		const QString text = dbLabel(db);
		const int width = metrics.horizontalAdvance(text);
		if (width > widestWidth) {
			widest = text;
			widestWidth = width;
		}
	};
	consider(maximum);
	for (double db : dbMajorTicks()) {
		if (db >= minimum && db <= maximum) {
			consider(db);
		}
	}
	return widest;
}

void WidgetRuler::draw(QPainter &painter, const Geometry &geometry, Mode mode,
                       const QColor &color, const ValueMapping &mapping,
                       const ValueFormatter &formatter,
                       const QVector<double> &candidates,
                       const QVector<double> &alwaysLabel,
                       const MinorGenerator &minorGenerator,
                       double majorStep, int minorSubdivisions,
                       bool discreteMinorTicks, const QWidget *context)
{
	if (!geometry.valid || mode == Hide) {
		return;
	}

	// Rulers are drawn at pixel coordinates and must stay crisp. The slider
	// paints with antialiasing for its rounded body, while the VU meter turns
	// it off globally; disable it here so both widgets render identical ticks
	// and labels regardless of their caller's painter state.
	painter.save();
	painter.setRenderHint(QPainter::Antialiasing, false);

	const bool vertical = geometry.vertical;
	const qreal panelScale = WidgetUi::widgetScale(context);
	const QRectF &full = geometry.full;
	const QRectF &bar = geometry.bar;
	const QRectF &scale = geometry.scale;
	// Distances follow the magnification, exactly like reservedMargins().
	const int gap = labelGap(panelScale);
	const int majorTickLen = qMax(1, qRound(4 * panelScale));
	const int minorTickLen = qMax(1, qRound(2 * panelScale));
	// A compact ruler only labels values, so its ticks use the minor-tick
	// length (three pixels at 100 %) instead of the long ticks of a full ruler.
	const int labelTickLen = (mode == Compact) ? minorTickLen : majorTickLen;
	const double minTickSpacing = 5.0 * panelScale;
	const double minDbTickSpacing = 8.0 * panelScale;

	QFont font = rulerFont(context);
	painter.setFont(font);
	painter.setPen(color);
	const QFontMetrics fm(font);

	auto tickPos = [&](double value) -> double {
		const double f = mapping.toPosition(value);
		return vertical ? scale.bottom() - f * scale.height()
		                : scale.left() + f * scale.width();
	};
	auto drawTickAt = [&](double t, int len) {
		const int ti = qRound(t);
		if (vertical) {
			// Start at the bar's right edge (its border), like the VU meter.
			painter.drawLine(QPointF(bar.right(), ti), QPointF(bar.right() + len, ti));
		} else {
			painter.drawLine(QPointF(ti, bar.bottom()), QPointF(ti, bar.bottom() + len));
		}
	};

	const double epsilon = 1e-9 * qMax(1.0, qAbs(mapping.maximum - mapping.minimum));
	const bool regularGrid = majorStep > 0.0 && std::isfinite(majorStep);

	// Major tick positions: either a regular grid at `majorStep`, or the
	// caller's candidate values. The minimum and maximum are always included.
	QVector<double> majors;
	auto addMajor = [&](double value) {
		if (value < mapping.minimum - epsilon || value > mapping.maximum + epsilon) {
			return;
		}
		for (double existing : majors) {
			if (qAbs(existing - value) < epsilon) {
				return;
			}
		}
		majors << value;
	};
	if (regularGrid) {
		double value = std::ceil((mapping.minimum - epsilon) / majorStep) * majorStep;
		const int maxTicks = 5000;
		for (int i = 0; i < maxTicks && value <= mapping.maximum + epsilon; ++i) {
			addMajor(value);
			value += majorStep;
		}
	} else {
		for (double value : candidates) {
			addMajor(value);
		}
	}
	addMajor(mapping.minimum);
	addMajor(mapping.maximum);
	std::sort(majors.begin(), majors.end());

	// Decide which ticks are labelled. Min and max are always labelled; the
	// rest are dropped if they would overlap.
	QVector<double> labelled;
	QVector<double> labelledPos;
	const double labelSpacing = vertical ? fm.height()
	                                     : fm.horizontalAdvance(u"-000"_s);
	auto positionAlreadyLabelled = [&](double t) {
		for (double p : labelledPos) {
			if (qAbs(t - p) < 1e-6) {
				return true;
			}
		}
		return false;
	};
	auto tryLabel = [&](double value) {
		const double t = tickPos(value);
		for (double p : labelledPos) {
			if (qAbs(t - p) < labelSpacing) {
				return;
			}
		}
		labelled << value;
		labelledPos << t;
	};
	tryLabel(mapping.maximum);
	tryLabel(mapping.minimum);
	// Values that must always be shown when they are in range.
	for (double value : alwaysLabel) {
		if (value < mapping.minimum - epsilon || value > mapping.maximum + epsilon) {
			continue;
		}
		const double t = tickPos(value);
		if (!positionAlreadyLabelled(t)) {
			labelled << value;
			labelledPos << t;
		}
	}
	for (double value : majors) {
		if (qAbs(value - mapping.minimum) < epsilon
		        || qAbs(value - mapping.maximum) < epsilon) {
			continue;
		}
		tryLabel(value);
	}
	std::sort(labelled.begin(), labelled.end());

	if (regularGrid) {
		// Minor ticks are a regular subdivision of each major interval. On a
		// skewed scale some intervals are much shorter than others, so decide
		// per interval how many subdivisions actually fit with at least 5
		// pixels between ticks. On a linear scale use the same count for every
		// interval, so floating-point rounding cannot make the ruler alternate
		// between "has minor ticks" and "has none".
		if (mode == Full && minorSubdivisions > 1) {
			const double minMinorSpacing = minTickSpacing;
			const bool linearScale = qAbs(mapping.exponent - 1.0) < 1e-9;
			for (int i = 0; i + 1 < majors.size(); ++i) {
				const double a = majors[i];
				const double b = majors[i + 1];
				if (b <= a + epsilon) {
					continue;
				}
				const double pixelGap = qAbs(tickPos(b) - tickPos(a));
				int subdivisions = minorSubdivisions;
				if (!linearScale) {
					// Fit as many equal parts as possible, up to the global
					// maximum. A narrow interval may fit only one minor tick.
					subdivisions = qMin(minorSubdivisions,
					                    static_cast<int>((pixelGap + 1e-6)
					                                     / minMinorSpacing));
					while (subdivisions >= 2
					       && pixelGap / subdivisions < minMinorSpacing - 1e-6) {
						--subdivisions;
					}
				}
				if (subdivisions < 2) {
					continue;
				}
				for (int j = 1; j < subdivisions; ++j) {
					const double value = a + (b - a) * j / subdivisions;
					drawTickAt(tickPos(value), minorTickLen);
				}
			}
		}
		// Every major tick is drawn, even when a label had to be dropped to
		// avoid overlap.
		for (double value : majors) {
			drawTickAt(tickPos(value), labelTickLen);
		}
	} else {
		// Candidate-based behaviour (used by the VU meter's dB scale).
		if (mode == Full && labelled.size() > 1) {
			if (discreteMinorTicks) {
				// Legacy dB/VU ruler: use regular integer dB steps between two
				// labelled values, choosing the finest divisor that keeps the
				// ticks at least 8 pixels apart. This must stay separate from
				// the adaptive, equal-pixel subdivisions used by the slider.
				const double minTickSpacing = minDbTickSpacing;
				for (int i = 0; i + 1 < labelled.size(); ++i) {
					const double a = labelled[i];
					const double b = labelled[i + 1];
					const int gapDb = qRound(b - a);
					if (gapDb <= 1 || qAbs((b - a) - gapDb) > 1e-6) {
						continue;
					}
					int step = 0;
					for (int s = 1; s < gapDb; ++s) {
						if (gapDb % s != 0) {
							continue;
						}
						if (qAbs(tickPos(a + s) - tickPos(a)) >= minTickSpacing) {
							step = s;
							break;
						}
					}
					if (step > 0) {
						for (double value = a + step; value < b - 1e-6;
						     value += step) {
							drawTickAt(tickPos(value), minorTickLen);
						}
					}
				}
			} else {
				QVector<double> minor;
				for (int i = 0; i + 1 < labelled.size(); ++i) {
					const double a = labelled[i];
					const double b = labelled[i + 1];
					if (minorGenerator) {
						minor += minorGenerator(a, b);
					} else {
						for (int j = 1; j < 5; ++j) {
							minor << a + (b - a) * j / 5.0;
						}
					}
				}
				std::sort(minor.begin(), minor.end());

				const double minTickSpacing = 8.0;
				double lastTick = -1e9;
				for (double value : minor) {
					if (value <= mapping.minimum + epsilon
					        || value >= mapping.maximum - epsilon) {
						continue;
					}
					const double t = tickPos(value);
					bool nearLabel = false;
					for (double p : labelledPos) {
						if (qAbs(t - p) < 1.0) {
							nearLabel = true;
							break;
						}
					}
					if (nearLabel || qAbs(t - lastTick) < minTickSpacing) {
						continue;
					}
					drawTickAt(t, minorTickLen);
					lastTick = t;
				}
			}
		}

		// Candidate-based rulers only draw ticks for labelled values.
		for (double value : labelled) {
			drawTickAt(tickPos(value), labelTickLen);
		}
	}

	// Labels, with the tick at the exact centre of the number.
	if (geometry.labels) {
		for (double value : labelled) {
			const QString text = formatter ? formatter(value)
			                               : QString::number(value);
			const double t = tickPos(value);
			const QRectF br = fm.boundingRect(text);
			if (vertical) {
				double baseline = t - br.center().y();
				baseline = qBound(full.top() - br.top(),
				                  baseline,
				                  full.bottom() - br.bottom());
				painter.drawText(QPointF(qRound(bar.right() + gap), qRound(baseline)),
				                 text);
			} else {
				const double adv = fm.horizontalAdvance(text);
				double x = t - adv / 2.0;
				x = qBound(full.left(), x, full.right() - adv);
				const double baseline = bar.bottom() + gap + fm.ascent();
				painter.drawText(QPointF(qRound(x), qRound(baseline)), text);
			}
		}
	}

	painter.restore();
}
