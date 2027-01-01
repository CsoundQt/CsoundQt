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

#ifndef QUTEVUMETER_H
#define QUTEVUMETER_H

#include "qutewidget.h"
#include "selectcolorbutton.h"
#include "valuemapping.h"
#include "widgetruler.h"

#include <QLinearGradient>
#include <QPixmap>

class QPainter;

// The painted meter. Output only: it never emits a value, it just displays the
// dB value it is given (from the widget's channel).
class VUMeterWidget : public QWidget
{
	Q_OBJECT
public:
	explicit VUMeterWidget(QWidget *parent = nullptr);

	enum RulerMode { RulerHide, RulerFull, RulerCompact };
	enum MeterMode { Continuous, Led };

	void setValue(double db) {
		if (m_value == db) return;
		if (m_mode == Led) {
			const int oldLit = ledLitSegments();
			m_value = db;
			if (ledLitSegments() != oldLit)
				update();
			return;
		}
		if (!m_rulerGeometry.valid) {
			m_value = db;
			update();
			return;
		}
		const int oldFill = quantizedFillPixels();
		m_value = db;
		// Only repaint when the fill actually changes by at least one pixel.
		if (quantizedFillPixels() != oldFill)
			updateDynamicArea();
	}
	void setMode(MeterMode mode) {
		if (m_mode == mode) return;
		m_mode = mode;
		invalidateRulerCache();
		update();
	}
	MeterMode mode() const { return m_mode; }
	// LED segment pitch in panel points; converted to pixels at paint time so
	// it follows panel zoom.
	void setLedSize(double points) {
		points = points > 0.0 ? points : 1.0;
		if (qFuzzyCompare(m_ledSize, points)) return;
		m_ledSize = points;
		invalidateRulerCache();
		update();
	}
	void setRange(double minDb, double maxDb) {
		if (m_min == minDb && m_max == maxDb) return;
		m_min = minDb; m_max = maxDb; invalidateRulerCache(); update();
	}
	void setRulerMode(RulerMode mode) {
		if (m_rulerMode == mode) return;
		m_rulerMode = mode; invalidateRulerCache(); update();
	}
	void setRulerColor(QColor color) {
		if (m_rulerColor == color) return;
		m_rulerColor = color; invalidateRulerCache(); update();
	}
	// Orientation of the meter body. It cannot be derived from the widget rect,
	// which also contains the reserved ruler space.
	void setBodyVertical(bool vertical) {
		if (m_bodyVertical == vertical) return;
		m_bodyVertical = vertical; invalidateRulerCache(); update();
	}
	void setExponent(double exponent) {
		exponent = ValueMapping::validExponent(exponent);
		if (m_exponent == exponent) return;
		m_exponent = exponent; invalidateRulerCache(); update();
	}
	double getExponent() const { return m_exponent; }
	void setBgColor(QColor color) { if (m_bgColor == color) return; m_bgColor = color; updateDynamicArea(); }
	void setBorderColor(QColor color) { if (m_borderColor == color) return; m_borderColor = color; updateDynamicArea(); }
	void setDrawBackground(bool show) { if (m_drawBackground == show) return; m_drawBackground = show; updateDynamicArea(); }

	// Second (cursor) value, in the same dB space as the meter value.
	void setCursor(double db) {
		if (m_cursor == db) return;
		if (m_mode == Led) {
			m_cursor = db;
			if (m_cursorVisible) update();
			return;
		}
		if (!m_cursorVisible || !m_rulerGeometry.valid) {
			m_cursor = db;
			if (m_cursorVisible) update();
			return;
		}
		const int oldPosition = quantizedCursorPosition();
		m_cursor = db;
		if (quantizedCursorPosition() != oldPosition)
			updateDynamicArea();
	}
	void setCursorColor(QColor color) { if (m_cursorColor == color) return; m_cursorColor = color; if (m_cursorVisible) updateDynamicArea(); }
	void setCursorWidth(int width) { width = qMax(1, width); if (m_cursorWidth == width) return; m_cursorWidth = width; if (m_cursorVisible) updateDynamicArea(); }
	void setCursorVisible(bool visible) { if (m_cursorVisible == visible) return; m_cursorVisible = visible; updateDynamicArea(); }

	// Discard the cached static ruler drawing (geometry + rendered ticks/labels).
	void invalidateRulerCache() { m_rulerCacheValid = false; m_gradientValid = false; }

	double value() const { return m_value; }
	double minDb() const { return m_min; }
	double maxDb() const { return m_max; }

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	bool isVertical() const { return m_bodyVertical; }
	double fractionForDb(double db) const;
	int ledSegmentCount() const;
	int ledLitSegments() const;
	int ledLitSegmentsForCount(int count) const;
	void paintLed(QPainter &p, bool vertical) const;
	void rebuildRulerCache(const QRectF &full, bool vertical, qreal scale,
	                       qreal devicePixelRatio);
	void rebuildGradientCache(const QRectF &scaleRect, bool vertical,
	                          qreal devicePixelRatio);
	int quantizedFillPixels() const;
	int quantizedCursorPosition() const;
	void updateDynamicArea();

	double m_value = -90.0;
	double m_min = -90.0;
	double m_max = 0.0;
	double m_exponent = 0.5;   // skew of the dB scale (0.5 spreads the top)
	RulerMode m_rulerMode = RulerFull;
	MeterMode m_mode = Continuous;
	double m_ledSize = 6.0;    // LED segment pitch in panel points
	bool m_bodyVertical = true;
	QColor m_rulerColor = QColor(170, 170, 170);
	QColor m_bgColor = QColor(20, 20, 20);
	QColor m_borderColor = QColor(90, 90, 90);
	bool m_drawBackground = true;

	// Cursor (second channel): a horizontal line for a vertical meter, vertical
	// for a horizontal one, in the same dB space.
	double m_cursor = -90.0;
	bool m_cursorVisible = false;
	QColor m_cursorColor = QColor(255, 255, 255);
	int m_cursorWidth = 1;

	// Cached fill gradient: rasterized once because it depends only on the
	// range, exponent and scale rect, not on the value.
	QPixmap m_gradientCache;
	bool m_gradientValid = false;
	double m_gradMin = 0.0;
	double m_gradMax = 0.0;
	double m_gradExp = 0.0;
	QRectF m_gradRect;
	bool m_gradVertical = false;
	qreal m_gradDpr = 0.0;

	// Cached ruler layout and rasterized ruler (ticks + labels). They depend
	// only on the widget geometry, scale, range, exponent, ruler mode and
	// colour, so the frequent value repaints just blit the cached pixmap.
	bool m_rulerCacheValid = false;
	QSize m_rulerCacheSize;
	qreal m_rulerCacheScale = 0.0;
	qreal m_rulerCacheDpr = 0.0;
	WidgetRuler::Geometry m_rulerGeometry;
	QPixmap m_rulerCache;
};

class QuteVUMeter : public QuteWidget
{
	Q_OBJECT
public:
	QuteVUMeter(QWidget *parent);
	~QuteVUMeter();

	// Convert a stored rect from a file written before the body-size format:
	// the stored rect included the ruler, so replace it with the visible body.
	void upgradeLegacyGeometry();
	QMargins bodyMargins(const QSize &body) const override;

	virtual void setWidgetGeometry(int x, int y, int width, int height);
	virtual QString getWidgetXmlText();
	virtual QString getWidgetType();
	virtual void refreshWidget();
	virtual void applyInternalProperties();
	virtual bool applyProperty(const QString &name);
	QuteWidgetType getWidgetTypeID() override;

protected:
	virtual void createPropertiesDialog();
	virtual void applyProperties();

private:
	QSpinBox *minSpinBox = nullptr;
	QSpinBox *maxSpinBox = nullptr;
	QComboBox *modeComboBox = nullptr;
	QDoubleSpinBox *ledSizeSpinBox = nullptr;
	QComboBox *rulerComboBox = nullptr;
	SelectColorButton *rulerColorButton = nullptr;
	QDoubleSpinBox *exponentSpinBox = nullptr;
	SelectColorButton *cursorColorButton = nullptr;
	QDoubleSpinBox *cursorWidthSpinBox = nullptr;
	QLineEdit *cursorChannelLineEdit = nullptr;
	SelectColorButton *bgColorButton = nullptr;
	SelectColorButton *borderColorButton = nullptr;
	QCheckBox *bgColorCheckBox = nullptr;

	void applyGeometryFromProperties();
};

#endif // QUTEVUMETER_H
