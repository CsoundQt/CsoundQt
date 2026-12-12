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
    {}
    virtual ~QVdial() override;
    void setScaleFactor(double factor) { m_scale_factor = factor; }
    void setDecimals(int decimals) { m_decimals = decimals; }
    void setDisplayRange(double min, double max) {
        m_display_min = min;
        m_display_max = max;
        max = qAbs(max);
        if(max < 10)
            m_decimals = 3;
        else if(max < 100)
            m_decimals = 2;
        else if(max < 1000)
            m_decimals = 1;
        else
            m_decimals = 0;
        update();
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
    enum ValueFormat { AutoFormat, IntegerFormat, General3Format, General4Format, General5Format };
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
        double position = mapping().toPosition(display_value);
        setValue(qRound(position * (double)this->maximum()));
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
    SelectColorButton *borderColorButton;
    QLabel *borderColorLabel = nullptr;

};

#endif
