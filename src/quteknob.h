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

#ifndef QUTEKNOB_H
#define QUTEKNOB_H

#include "qutewidget.h"
#include "selectcolorbutton.h"
#include "valuemapping.h"

#include <cmath>

/* QVdial: A knob with vertical dragging instead of circular
 *
 */
class QVdial: public QDial {
    Q_OBJECT

public:
    QVdial (QWidget *parent = nullptr)
    : QDial(parent)
    , m_dragging(false)
    , m_scale_factor(1.0)
    , m_temp_scale_factor(1.0)
    , m_draw_value(true)
    , m_decimals(2)
    , m_display_min(0.0)
    , m_display_max(1.0)
    , m_exponent(1.0)
    , m_color(QColor(245, 124, 0))
    , m_textcolor(QColor(81, 41, 0))
    , m_backgroundcolor(QColor(74, 37, 0))
    , m_usebackground(false)
    , m_bordercolor(QColor(245, 124, 0))
    , m_border(0)
    , m_flat(true)
    , m_degrees(300)
    , m_valueFormat(AutoFormat)
    , m_step(0.0)
    , m_valuePadding(0)
    {}
    virtual ~QVdial() override;
    void setScaleFactor(double factor) { m_scale_factor = factor; }
    void setDecimals(int decimals) { m_decimals = decimals; }
    // 0 keeps the dial continuous; otherwise display values snap to steps
    // anchored at the minimum.
    void setStep(double step) {
        m_step = qMax(0.0, step);
        updateAutoDecimals();
        update();
    }
    double snappedDisplayValue(double value) const
    {
        if (!(m_step > 0.0))
            return value;
        double result = m_display_min
                + std::round((value - m_display_min) / m_step) * m_step;
        return qBound(m_display_min, result, m_display_max);
    }
    // Space kept between the value text and the knob ring, in pixels.
    void setValuePadding(int padding) { m_valuePadding = qMax(0, padding); update(); }
    void setDisplayRange(double min, double max) {
        m_display_min = min;
        m_display_max = max;
        updateAutoDecimals();
        update();
    }
    // Move the dial from a normalized 0..1 position. With a step set, the
    // position is snapped to a rest step before changing the QDial value, so
    // intermediate drag positions are never stored or painted.
    void setPosition(double position) {
        position = qBound(0.0, position, 1.0);
        if (m_step > 0.0) {
            const double snapped = snappedDisplayValue(mapping().toValue(position));
            position = mapping().toPosition(snapped);
        }
        const int span = maximum() - minimum();
        if (span <= 0)
            return;
        setValue(minimum() + qRound(position * span));
    }
    void setDrawValue(bool enable) { m_draw_value = enable; update(); }
    void setColor(QColor color) {
        if(!color.isValid()) {
            qDebug() << "QVdial::setColor: invalid color";
            return;
        }
        m_color = color;
        update();
    }
    QColor getColor() { return m_color; }
    void setTextColor(QColor c) { m_textcolor = c; update(); }

    QColor getTextColor() { return m_textcolor; }

    void setBackgroundColor(QColor c) {
        if (!c.isValid()) {
            qDebug() << "QVdial::setBackgroundColor: invalid color";
            return;
        }
        m_backgroundcolor = c;
        update();
    }
    QColor getBackgroundColor() const { return m_backgroundcolor; }
    void setUseBackground(bool enable) {
        m_usebackground = enable;
        update();
    }
    bool useBackground() const { return m_usebackground; }

    void setFlatStyle(bool enable) { m_flat = enable; update(); }
    enum ValueFormat { AutoFormat, IntegerFormat, OneDecimalFormat,
                       General3Format, General4Format, General5Format };
    void setValueFormat(ValueFormat format) { m_valueFormat = format; update(); }
    ValueFormat valueFormat() const { return m_valueFormat; }
    void setIntegerMode(bool enable) {
        setValueFormat(enable ? IntegerFormat : AutoFormat);
    }
    void setBorder(int width, QColor color) {
        m_border = width;
        m_bordercolor = color;
        invalidateGeometryCache();
        update();
    }

    void setValueFromDisplayValue(double display_value) {
        setPosition(mapping().toPosition(display_value));
    }

    // The mapping between the dial position and the real (channel) value.
    ValueMapping mapping() const {
        return ValueMapping{ m_display_min, m_display_max, m_exponent };
    }

    void setExponent(double exponent) {
        m_exponent = ValueMapping::validExponent(exponent);
        update();
    }
    double getExponent() const { return m_exponent; }

    double displayValue() const {
        return mapping().toValue((double)this->value() / (double)this->maximum());
    }
    
    int getDegreeRange() {
        return m_degrees;
    }
    
    double displayMin() { return m_display_min; }
    double displayMax() { return m_display_max; }
    
    QPair<double, double>getDisplayRange() {
        return QPair<double, double>(m_display_min, m_display_max);
    }
    
    

protected:
    virtual void mousePressEvent (QMouseEvent *event) override;
    virtual void mouseReleaseEvent (QMouseEvent *event) override;
    virtual void mouseMoveEvent (QMouseEvent *event) override;
    virtual void paintEvent(QPaintEvent *event) override;
    virtual void mouseDoubleClickEvent (QMouseEvent *event) override;
    virtual void keyPressEvent(QKeyEvent *event) override;
    virtual void wheelEvent(QWheelEvent *event) override;
    virtual void resizeEvent(QResizeEvent *event) override {
        invalidateGeometryCache();
        QDial::resizeEvent(event);
    }

private:
    
    bool   m_dragging;
    QPoint m_mouse_press_point;
    int    m_base_value;
    double m_scale_factor;
    double m_temp_scale_factor;
    bool   m_draw_value;
    int    m_decimals;
    double m_display_min;
    double m_display_max;
    double m_exponent;
    QColor m_color;
    QColor m_textcolor;
    QColor m_backgroundcolor;
    bool   m_usebackground;
    QColor m_bordercolor;
    int    m_border;
    bool   m_flat;
    int    m_degrees;
    ValueFormat m_valueFormat;
    double m_step;
    int    m_valuePadding;

    // Precision of the Auto format. A knob with steps needs enough decimals to
    // show every step; a continuous knob derives them from the width of the
    // range. Looking only at the largest endpoint is wrong for ranges that end
    // at zero: a dB knob from -60 to 0 would be mistaken for a tiny range and
    // show three decimals ("-27.499") instead of one ("-27.5").
    void updateAutoDecimals()
    {
        if (m_step > 0.0) {
            int decimals = 0;
            double scaled = m_step;
            while (decimals < 6
                   && std::fabs(scaled - std::round(scaled)) > 1e-9) {
                scaled *= 10.0;
                ++decimals;
            }
            m_decimals = decimals;
            return;
        }
        const double span = qAbs(m_display_max - m_display_min);
        if (span < 1.0)
            m_decimals = 3;
        else if (span < 10.0)
            m_decimals = 2;
        else if (span < 100.0)
            m_decimals = 1;
        else
            m_decimals = 0;
    }

   void drawKnob(QPainter &painter, int border,
                  QColor fg, QColor bg, QColor borderColor);

    void invalidateGeometryCache() { m_bgPathValid = false; }

    mutable QPainterPath m_bgPath;
    mutable bool         m_bgPathValid = false;
    
    


signals:
    void doubleClick();
};


class QuteKnob : public QuteWidget
{
	Q_OBJECT
public:
	QuteKnob(QWidget *parent);
	~QuteKnob();

	virtual void setWidgetGeometry(int x, int y, int width, int height);
    virtual QString getQml();
	virtual QString getWidgetXmlText();
	virtual QString getWidgetType();
    //    virtual void setResolution(double resolution);
	void setRange(double min, double max);
	virtual void setMidiValue(int value);
	virtual bool acceptsMidi() {return true;}

	virtual void refreshWidget();
	virtual void applyInternalProperties();
	virtual bool applyProperty(const QString &name);

    virtual void setColor(QColor c);
    virtual void setTextColor(QColor c);
    QuteWidgetType getWidgetTypeID() override;
	bool hasSquareSize() const override { return true; }
	

protected:
	virtual void createPropertiesDialog();
	virtual void applyProperties();

protected slots:
    void selectKnobColor();
    void selectKnobTextColor();
    void setValueFromDialog();
	void knobChanged(int value);

private:
	void setInternalValue(double value);
	QDoubleSpinBox *minSpinBox;
    QDoubleSpinBox *maxSpinBox;
    QDoubleSpinBox *exponentSpinBox;
	QDoubleSpinBox *resolutionSpinBox;
    QCheckBox      *displayValueCheckBox;
    QCheckBox      *flatStyleCheckBox;
    SelectColorButton *knobColorButton;
    SelectColorButton *knobTextColorButton;
    SelectColorButton *backgroundColorButton;
    QCheckBox      *useBackgroundCheckBox;
    QComboBox      *formatComboBox = nullptr;
    QDoubleSpinBox *borderWidthSpinBox;
    QDoubleSpinBox *stepSpinBox = nullptr;
    QDoubleSpinBox *valuePaddingSpinBox = nullptr;
    SelectColorButton *borderColorButton;

};

#endif
