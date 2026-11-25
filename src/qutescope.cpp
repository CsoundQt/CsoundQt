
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

#include "qutescope.h"
#include "selectcolorbutton.h"
#include <QGraphicsPathItem>
#include <QPainterPath>
#include <cmath>
#include "types.h"  //necessary for the userdata struct
#include "csoundqt.h"  //necessary for the userdata struct

using namespace Qt::StringLiterals;

bool ScopeWidget::s_globalAntialias = true;

// Colour properties are QColor when they come from the file or the dialog, and
// strings when they are sent from Csound via outvalue.
static QColor scopeColorFromProperty(const QVariant &value,
                                     const QColor &fallback = QColor("#161616"))
{
    QColor color = value.value<QColor>();
    if (!color.isValid())
        color = QColor(value.toString());
    return color.isValid() ? color : fallback;
}

void ScopeWidget::paintEvent(QPaintEvent *event)
{
	const bool antialias = m_antialiasOverride < 0
	        ? s_globalAntialias : (m_antialiasOverride != 0);
	setRenderHint(QPainter::Antialiasing, antialias);
	QGraphicsView::paintEvent(event);
	paintRuler();
	if (!isEnabled()) {
		QPainter painter(viewport());
		QuteWidget::paintDisabledOverlay(painter, viewport()->rect());
	}
}

namespace {

// Tick interval of 1, 2 or 5 times a power of ten.
double niceRulerStep(double raw)
{
    if (!(raw > 0.0) || !std::isfinite(raw))
        return 1.0;
    const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
    const double fraction = raw / magnitude;
    return (fraction <= 1.0 ? 1.0
            : fraction <= 2.0 ? 2.0
            : fraction <= 5.0 ? 5.0 : 10.0) * magnitude;
}

// Pick a tick step from the 1/2/5 sequence whose pixel spacing is as close
// as possible to `idealPixels`, but never tighter than `minimumPixels`.
double chooseRulerStep(double unitsPerPixel, double idealPixels,
                       double minimumPixels)
{
    if (!(unitsPerPixel > 0.0) || !(idealPixels > 0.0))
        return 1.0;
    const double ideal = idealPixels * unitsPerPixel;
    const double magnitude = std::pow(10.0, std::floor(std::log10(ideal)));
    double best = 0.0;
    double bestDistance = 0.0;
    for (double scale : {0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0}) {
        const double step = magnitude * scale;
        const double spacing = step / unitsPerPixel;
        if (spacing < minimumPixels)
            continue;
        const double distance = std::abs(spacing - idealPixels);
        if (best == 0.0 || distance < bestDistance) {
            best = step;
            bestDistance = distance;
        }
    }
    return best > 0.0 ? best : magnitude * 10.0;
}

QString formatRulerValue(double value, double step)
{
    if (std::abs(value) < step * 1e-6)
        return u"0"_s;
    if (step >= 1.0)
        return QString::number(value, 'f', 0);
    const int decimals = std::clamp(
                int(std::ceil(-std::log10(step))), 1, 3);
    return QString::number(value, 'f', decimals);
}

} // namespace

void ScopeWidget::setRuler(bool visible, double msPerUnit,
                           double amplitudeTop, double amplitudeBottom,
                           const QColor &color)
{
    const QColor rulerColor = color.isValid() ? color
                                              : QColor(196, 196, 196);

    // Reserve margins for the ruler so it never covers the trace: the widest
    // amplitude label on the left, one text line at the bottom.
    int leftInset = 0;
    int bottomInset = 0;
    if (visible) {
        QFont font = this->font();
        font.setPixelSize(8);
        const QFontMetrics metrics(font);
        // The text line sits directly under the two-pixel tick marks.
        bottomInset = metrics.ascent() + 4;
        // Size the margin to the labels that will actually be drawn, using the
        // same steps and formatting as paintRuler(), so no empty strip is
        // reserved at the left edge.
        // The widget height is reliable here; the viewport may still have its
        // pre-layout size when this runs during loading.
        const int plotHeight = std::max(1, height() - bottomInset);
        int widest = 0;
        const double range = amplitudeTop - amplitudeBottom;
        if (range > 0.0) {
            const int targetTicks = std::clamp(
                        int(std::lround(plotHeight / 34.0)), 2, 10);
            const double step = niceRulerStep(range / targetTicks);
            widest = std::max(
                        metrics.horizontalAdvance(
                            QString::number(amplitudeTop, 'g', 3)),
                        metrics.horizontalAdvance(
                            QString::number(amplitudeBottom, 'g', 3)));
            if (amplitudeBottom < 0.0 && amplitudeTop > 0.0) {
                widest = std::max(
                            widest,
                            metrics.horizontalAdvance(
                                formatRulerValue(0.0, step)));
            }
            for (double value = std::ceil(amplitudeBottom / step - 1e-6) * step;
                 value <= amplitudeTop + step * 1e-6; value += step) {
                if (value > amplitudeBottom + step * 1e-6
                        && value < amplitudeTop - step * 1e-6) {
                    widest = std::max(
                                widest,
                                metrics.horizontalAdvance(
                                    formatRulerValue(value, step)));
                }
            }
        }
        // Two pixels to the axis tick plus one at the widget edge.
        leftInset = widest > 0 ? widest + 3 : 16;
    }

    if (m_rulerVisible == visible
            && m_rulerLeftInset == leftInset
            && m_rulerBottomInset == bottomInset
            && m_rulerMsPerUnit == msPerUnit
            && m_rulerAmplitudeTop == amplitudeTop
            && m_rulerAmplitudeBottom == amplitudeBottom
            && m_rulerColor == rulerColor) {
        return;
    }
    m_rulerVisible = visible;
    m_rulerLeftInset = leftInset;
    m_rulerBottomInset = bottomInset;
    m_rulerMsPerUnit = msPerUnit;
    m_rulerAmplitudeTop = amplitudeTop;
    m_rulerAmplitudeBottom = amplitudeBottom;
    m_rulerColor = rulerColor;
    viewport()->update();
}

void ScopeWidget::paintRuler()
{
    if (!m_rulerVisible)
        return;
    const QRect viewRect = viewport()->rect();
    const int plotLeft = viewRect.left() + m_rulerLeftInset;
    const int plotRight = viewRect.left() + viewRect.width();
    const int plotWidth = plotRight - plotLeft;
    const int plotHeight = viewRect.height() - m_rulerBottomInset;
    if (plotWidth < 20 || plotHeight < 20)
        return;

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, false);
    QFont font = painter.font();
    font.setPixelSize(8);
    painter.setFont(font);
    const QFontMetrics metrics(font);

    QColor textColor = m_rulerColor;
    textColor.setAlpha(215);
    QColor tickColor = m_rulerColor;
    tickColor.setAlpha(130);

    // Tick labels are skipped when they would sit closer than this, so a
    // short widget never shows stacked values.
    const int minimumLabelGap = metrics.height() + 3;

    // Axis lines on the boundary between the plot and the margins, so the
    // labels are visibly attached to the trace area.
    QColor axisColor = m_rulerColor;
    axisColor.setAlpha(170);
    painter.setPen(axisColor);
    painter.drawLine(plotLeft - 1, viewRect.top(),
                     plotLeft - 1, plotHeight);
    painter.drawLine(plotLeft, plotHeight, plotRight - 1, plotHeight);

    const double top = m_rulerAmplitudeTop;
    const double bottom = m_rulerAmplitudeBottom;

    // Zero line, in the grid colour, only while the axis is shown (the trace
    // itself no longer closes along zero).
    if (bottom < 0.0 && top > 0.0) {
        const int zeroRow = plotHeight / 2;
        QColor zeroColor = m_rulerColor;
        zeroColor.setAlpha(110);
        painter.setPen(zeroColor);
        painter.drawLine(plotLeft, zeroRow, plotRight - 1, zeroRow);
    }

    // Amplitude axis in the left margin. The extremes are always labelled;
    // nice intermediate steps are added where they do not collide. The number
    // of ticks follows the available height, like the table display.
    if (top - bottom > 0.0) {
        const double range = top - bottom;
        const int targetTicks = std::clamp(
                    int(std::lround(plotHeight / 34.0)), 2, 10);
        const double step = niceRulerStep(range / targetTicks);

        struct Tick {
            double value;
            int y;
            int baseline;
            bool extreme;
        };
        QVector<Tick> ticks;
        const auto addTick = [&](double value, bool extreme) {
            for (const Tick &tick : ticks) {
                if (std::abs(tick.value - value) < step * 1e-6)
                    return;
            }
            // Mirror ScopeData's mapping exactly (integer half height and
            // truncation), so a tick lines up with the sample it labels.
            const int y = plotHeight / 2
                    - int(value / top * (plotHeight / 2));
            const int baseline = std::clamp(
                        y + metrics.ascent() / 2 - 1,
                        metrics.ascent(), plotHeight - metrics.descent());
            ticks.append(Tick{value, y, baseline, extreme});
        };

        addTick(top, true);
        addTick(bottom, true);
        if (bottom < 0.0 && top > 0.0)
            addTick(0.0, false);
        for (double value = std::ceil(bottom / step - 1e-6) * step;
             value <= top + step * 1e-6; value += step) {
            if (value > bottom + step * 1e-6 && value < top - step * 1e-6)
                addTick(value, false);
        }

        // The extremes always win; intermediate ticks are only added when
        // they stay clear of an already drawn label.
        QVector<Tick> drawn;
        for (const Tick &tick : ticks) {
            if (tick.extreme)
                drawn.append(tick);
        }
        for (const Tick &tick : ticks) {
            if (tick.extreme)
                continue;
            bool collides = false;
            for (const Tick &other : drawn) {
                if (std::abs(other.baseline - tick.baseline)
                        < minimumLabelGap) {
                    collides = true;
                    break;
                }
            }
            if (!collides)
                drawn.append(tick);
        }
        std::sort(drawn.begin(), drawn.end(),
                  [](const Tick &a, const Tick &b) {
                      return a.baseline < b.baseline;
                  });

        for (const Tick &tick : drawn) {
            painter.setPen(tickColor);
            // Two-pixel tick marks next to the axis.
            painter.drawLine(plotLeft - 2, tick.y, plotLeft - 1, tick.y);
            painter.setPen(textColor);
            const QString label = tick.extreme
                    ? QString::number(tick.value, 'g', 3)
                    : formatRulerValue(tick.value, step);
            const int width = metrics.horizontalAdvance(label);
            painter.drawText(plotLeft - 2 - width, tick.baseline, label);
        }
    }

    // Time axis in the bottom margin, in milliseconds. The newest samples are
    // on the right, so 0 sits on the right and time increases to the left.
    const double totalMs = plotWidth * m_rulerMsPerUnit;
    if (m_rulerMsPerUnit > 0.0 && totalMs > 0.0) {
        // Aim for a tick about every 40 px, never closer than 20 px (the
        // labels are short, but they must stay readable on narrow scopes).
        const double step = chooseRulerStep(m_rulerMsPerUnit, 40.0, 20.0);
        // Text starts two pixels below the axis line (where the ticks end).
        const int baseline = plotHeight + 2 + metrics.ascent();
        const QString unit = u"ms"_s;
        const int unitWidth = metrics.horizontalAdvance(unit);
        painter.setPen(textColor);
        // Right-aligned with the amplitude labels, in the bottom-left corner,
        // so it never competes with the time ticks.
        painter.drawText(plotLeft - 2 - unitWidth, baseline, unit);
        const int labelLeft = plotLeft + 3;
        const int labelRight = plotRight - 2;
        for (double ms = 0.0; ms <= totalMs + step * 1e-6; ms += step) {
            const double position = ms / m_rulerMsPerUnit;
            const int tickX = plotRight - int(std::lround(position));
            if (tickX < plotLeft - 1 || tickX > plotRight)
                continue;
            const int x = std::clamp(tickX, plotLeft, plotRight - 1);
            painter.setPen(tickColor);
            // Two-pixel tick marks below the time axis.
            painter.drawLine(x, plotHeight + 1, x, plotHeight + 2);
            painter.setPen(textColor);
            const QString label = formatRulerValue(ms, step);
            const int width = metrics.horizontalAdvance(label);
            int textX = x - width / 2;
            textX = std::clamp(textX, labelLeft,
                               std::max(labelLeft, labelRight - width));
            painter.drawText(textX, baseline, label);
        }
    }
}

QuteScope::QuteScope(QWidget *parent) : QuteWidget(parent)
{
	QGraphicsScene *m_scene = new QGraphicsScene(this);
    // m_scene->setBackgroundBrush(QBrush(Qt::black));
    m_scene->setBackgroundBrush(QBrush(QColor("#161616")));
	m_widget = new ScopeWidget(this);
	m_widget->show();
	m_widget->setAutoFillBackground(true);
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    // Necessary to pass mouse tracking to widget panel for _MouseX channels
    m_widget->setMouseTracking(true);
	//  m_widget->setWindowFlags(Qt::WindowStaysOnTopHint);
	canFocus(false);
	static_cast<ScopeWidget *>(m_widget)->setScene(m_scene);
	static_cast<ScopeWidget *>(m_widget)->setResizeAnchor(QGraphicsView::AnchorViewCenter);
    // static_cast<ScopeWidget *>(m_widget)->setRenderHints(QPainter::Antialiasing);
    m_label = new QLabel(this);
	QPalette palette = m_widget->palette();
    palette.setColor(QPalette::WindowText, QColor(196, 196, 196));
	m_label->setPalette(palette);
    auto font = m_label->font();
    font.setPixelSize(11);
    m_label->setFont(font);
	m_label->setText("Scope");
    m_label->move(10, 0);
	m_label->resize(500, 25);

    m_params = new ScopeParams(nullptr,
                               m_scene,
                               static_cast<ScopeWidget *>(m_widget),
                               &scopeLock,
                               this->width(),
                               this->height());
    m_params->triggerMode = TriggerMode::NoTrigger;

    m_scopeData    = new ScopeData(m_params);
	m_lissajouData = new LissajouData(m_params);
	m_poincareData = new PoincareData(m_params);

    m_dataDisplay = (DataDisplay *)m_scopeData;
	m_dataDisplay->show();

	// Default properties
	setProperty("CSQT_type", "scope");
	setZoomx(1.0);
	setZoomy(1.0);
	setProperty("CSQT_dispx", 1.0);
	setProperty("CSQT_dispy", 1.0);
	setProperty("CSQT_mode", "lin");
    setProperty("CSQT_triggermode", "NoTrigger");
	// Optional audio channel to monitor instead of the audio output. The value
	// is the name of a Csound audio channel (created from the orchestra with
	// e.g. "chnset asignal, \"name\""). "channel2" is a friendlier alias of the
	// canonical "objectName2", so it can be set from Csound via
	// outvalue "<scope channel>/channel2", "myaudio".
	setProperty("CSQT_objectName2", QString());
	setProperty("CSQT_channel2", QString());
	setProperty("CSQT_bgcolor", QColor("#161616"));
	setProperty("CSQT_foreground", QColor("#40ff40"));
	setProperty("CSQT_gridcolor", QColor("#c4c4c4"));
	// New scopes listen to output channel 1 and show the channel overlay.
	setProperty("CSQT_value", 1.0);
	// Antialiased drawing is the default for scopes.
	setProperty("CSQT_antialias", true);
	setProperty("CSQT_showoverlay", true);
	setProperty("CSQT_showruler", false);

	// Release the monitored audio channel when the widget is deleted at
	// runtime (the engine is still alive here; only teardown skips this).
	connect(this, &QuteWidget::deleteThisWidget, this, [this](QuteWidget *) {
		if (m_monitor != nullptr && m_params != nullptr && m_params->ud != nullptr
		        && m_params->ud->csEngine != nullptr) {
			m_params->ud->csEngine->releaseAudioMonitor(m_monitor);
			m_monitor = nullptr;
		}
	});
}

QuteScope::~QuteScope()
{
	// Note: the monitor is not released here. During document teardown the
	// engine is destroyed before its widgets, so touching m_params->ud would be
	// a use-after-free; the engine frees all monitors in its own destructor.
	delete m_poincareData;
	delete m_lissajouData;
	delete m_scopeData;
	delete m_params;
}

QuteWidgetType QuteScope::getWidgetTypeID() { return QuteWidgetType::SCOPE; } 


TriggerMode triggerNameToMode(QString s) {
    if(s == "NoTrigger")
        return TriggerMode::NoTrigger;
    else if(s =="TriggerUp")
        return TriggerMode::TriggerUp;
    else
        return TriggerMode::NoTrigger;
}

QString triggerModeToName(TriggerMode t) {
    if(t == TriggerMode::NoTrigger)
        return "NoTrigger";
    else if(t == TriggerMode::TriggerUp)
        return "TriggerUp";
    else
        return QString();
}


QString QuteScope::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif

	s.writeTextElement("objectName2", m_channel2);
	s.writeTextElement("value", QString::number(m_value, 'f', 8));
	s.writeTextElement("type", property("CSQT_type").toString());
	s.writeTextElement("zoomx", QString::number(zoomx(), 'f', 8));
	s.writeTextElement("zoomy", QString::number(zoomy(), 'f', 8));
	s.writeTextElement("dispx", QString::number(property("CSQT_dispx").toDouble(), 'f', 8));
	s.writeTextElement("dispy", QString::number(property("CSQT_dispy").toDouble(), 'f', 8));
    s.writeTextElement("mode",  QString::number(property("CSQT_mode").toDouble(), 'f', 8));
    s.writeTextElement("triggermode", property("CSQT_triggermode").toString());
    if (property("CSQT_antialias").isValid()) {
        s.writeTextElement("antialias",
                           property("CSQT_antialias").toBool() ? "true" : "false");
    }
	writeColorElement(s, "bgcolor", scopeColorFromProperty(property("CSQT_bgcolor")));
	writeColorElement(s, "foreground",
	                  scopeColorFromProperty(property("CSQT_foreground")));
	writeColorElement(s, "gridcolor",
	                  scopeColorFromProperty(property("CSQT_gridcolor"),
	                                         QColor("#c4c4c4")));
	s.writeTextElement("showoverlay",
	                   property("CSQT_showoverlay").toBool() ? "true" : "false");
	s.writeTextElement("showruler",
	                   property("CSQT_showruler").toBool() ? "true" : "false");
	s.writeEndElement();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
	return xmlText;
}

QString QuteScope::getWidgetType()
{
	return QString("BSBScope");
}

void QuteScope::setType(QString type)
{
	updateLabel();
	m_dataDisplay->hide();
	if (type == "scope") {
		m_dataDisplay = (DataDisplay *)m_scopeData;
	}
	else if (type == "lissajou") {
		m_dataDisplay = (DataDisplay *)m_lissajouData;
	}
	else if (type == "poincare") {
		m_dataDisplay = (DataDisplay *)m_poincareData;
	}
	m_dataDisplay->show();
	updateRuler();
}

void QuteScope::setValue(double value)
{
	QuteWidget::setValue(value);
	updateLabel();
}

void QuteScope::setBackgroundColor(const QColor &color)
{
    const QColor bg = color.isValid() ? color : QColor("#161616");
    if (m_params != nullptr && m_params->scene != nullptr)
        m_params->scene->setBackgroundBrush(QBrush(bg));
    if (m_widget != nullptr) {
        auto *view = static_cast<ScopeWidget *>(m_widget);
        view->setBackgroundBrush(QBrush(bg));
        QPalette pal = view->palette();
        pal.setColor(QPalette::Window, bg);
        view->setPalette(pal);
        view->setAutoFillBackground(true);
        view->viewport()->update();
    }
}

void QuteScope::setForegroundColor(const QColor &color)
{
    const QColor fg = color.isValid() ? color : QColor("#40ff40");
    if (m_scopeData != nullptr)
        m_scopeData->setColor(fg);
    if (m_lissajouData != nullptr)
        m_lissajouData->setColor(fg);
    if (m_poincareData != nullptr)
        m_poincareData->setColor(fg);
}

void QuteScope::setOverlayVisible(bool visible)
{
    if (m_label != nullptr)
        m_label->setVisible(visible);
}

void QuteScope::updateRuler()
{
    auto *view = static_cast<ScopeWidget *>(m_widget);
    if (view == nullptr)
        return;
    CsoundUserData *ud = m_params != nullptr ? m_params->ud : nullptr;
    const bool oscilloscope = property("CSQT_type").toString() == "scope";
    const bool show = property("CSQT_showruler").toBool();
    const double zoomY = zoomy();
    if (!oscilloscope || !show || ud == nullptr || zoomY <= 0.0) {
        view->setRuler(false, 0.0, 1.0, -1.0, QColor());
        m_params->leftInset = 0;
        m_params->bottomInset = 0;
        if (m_label != nullptr)
            m_label->move(10, 0);
        return;
    }
    // One scene unit is one pixel. The oscilloscope shows width*factor samples
    // across the width, and the trace uses +-height/2 for +-1/zoomY.
    const int channels = qMax(1, ud->numChnls);
    const double factor = channels * qMax(1.0, zoomx());
    const double sampleRate = double(ud->sampleRate);
    const double msPerPixel = sampleRate > 0.0
            ? 1000.0 * factor / sampleRate : 0.0;
    view->setRuler(true, msPerPixel, 1.0 / zoomY, -1.0 / zoomY,
                   scopeColorFromProperty(property("CSQT_gridcolor"),
                                          QColor("#c4c4c4")));
    m_params->leftInset = view->rulerLeftInset();
    m_params->bottomInset = view->rulerBottomInset();
    if (m_label != nullptr)
        m_label->move(m_params->leftInset + 8, 0);
}

void QuteScope::setUd(CsoundUserData *ud)
{
	m_params->ud = ud;
}

void QuteScope::updateLabel()
{
	QString chan;
	if (!m_channel2.isEmpty()) {
		// Monitoring a named audio channel instead of the output.
		chan = m_channel2;
	}
	else if ((int) m_value < 0) {
        chan = tr("all", "meaning 'all' channels in scope, 4 letter max");
	}
	else if ((int) m_value <= 0) {
        chan = tr("None", "meaning 'no' channels in scope, 4 letter max");
	}
	else {
		chan =  QString::number((int) m_value );
	}
	m_label->setText(tr("ch: %1").arg(chan));
}


bool QuteScope::applyProperty(const QString &name)
{
	if (name == "CSQT_value") {
		setValue(property("CSQT_value").toDouble());
		return true;
	}
	if (name == "CSQT_type") {
		setType(property("CSQT_type").toString());
		return true;
	}
	if (name == "CSQT_objectName2" || name == "CSQT_channel2") {
		const QByteArray key = name.toLatin1();
		const QString name2 = property(key.constData()).toString();
		setProperty("CSQT_objectName2", name2);
		setProperty("CSQT_channel2", name2);
		m_channel2 = name2;
		return true;
	}
	if (name == "CSQT_antialias") {
		static_cast<ScopeWidget *>(m_widget)->setAntialiasOverride(
		            property("CSQT_antialias").toBool() ? 1 : 0);
		return true;
	}
	if (name == "CSQT_bgcolor") {
		setBackgroundColor(scopeColorFromProperty(property("CSQT_bgcolor")));
		return true;
	}
	if (name == "CSQT_foreground") {
		setForegroundColor(scopeColorFromProperty(property("CSQT_foreground")));
		return true;
	}
	if (name == "CSQT_showoverlay") {
		setOverlayVisible(property("CSQT_showoverlay").toBool());
		return true;
	}
	if (name == "CSQT_showruler") {
		updateRuler();
		return true;
	}
	if (name == "CSQT_gridcolor") {
		updateRuler();
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteScope::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	// Keep the "channel2" alias in sync with the canonical objectName2.
	setProperty("CSQT_channel2", m_channel2);
	setType(property("CSQT_type").toString());
	setValue(property("CSQT_value").toDouble());
	setBackgroundColor(scopeColorFromProperty(property("CSQT_bgcolor")));
	setForegroundColor(scopeColorFromProperty(property("CSQT_foreground")));
	setOverlayVisible(property("CSQT_showoverlay").toBool());
	updateRuler();
    m_params->triggerMode = triggerNameToMode(property("CSQT_triggermode").toString());
	const QVariant antialias = property("CSQT_antialias");
	static_cast<ScopeWidget *>(m_widget)->setAntialiasOverride(
	            antialias.isValid() ? (antialias.toBool() ? 1 : 0) : -1);
}

void QuteScope::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle("Scope");

	int row = 4;
	QLabel *label = new QLabel(dialog);
	label->setText("Type");
	layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	typeComboBox = new QComboBox(dialog);
	typeComboBox->addItem("Oscilloscope", QVariant(QString("scope")));
	typeComboBox->addItem("Lissajou curve", QVariant(QString("lissajou")));
	typeComboBox->addItem("Poincare map", QVariant(QString("poincare")));
	layout->addWidget(typeComboBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	label = new QLabel(dialog);
	label->setText("Channel");
	layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
	channelBox = new QComboBox(dialog);
	channelBox->addItem("all", QVariant((int) -255));
    int maxChannels = 16;
    if(m_params->ud != nullptr && m_params->ud->csEngine->isRunning()) {
        maxChannels = m_params->ud->numChnls;
    }
    for(int i=1; i <= maxChannels; i++) {
        channelBox->addItem(QString::number(i), QVariant((int) i));
    }
    channelBox->setToolTip(
                tr("Output channel to listen to. Set \"Audio Channel\" to a "
                   "named channel to send audio from csound via \"chnset\""));
	layout->addWidget(channelBox, row, 3, Qt::AlignLeft|Qt::AlignVCenter);
	++row;
	label = new QLabel(tr("Audio Channel"));
	label->setToolTip(tr("Name of a Csound audio channel (created with e.g. "
	                     "chnset asignal, \"name\") to monitor instead of the "
	                     "audio output. Leave empty to scope the output."));
	layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	name2LineEdit = new QLineEdit(dialog);
	name2LineEdit->setToolTip(label->toolTip());
	name2LineEdit->setFixedWidth(160);
	layout->addWidget(name2LineEdit, row, 1, 1, 4, Qt::AlignLeft|Qt::AlignVCenter);
	++row;
	// A named audio channel overrides the output channel selection.
	const auto updateChannelEnabled = [this]() {
		if (channelBox == nullptr || name2LineEdit == nullptr)
			return;
		channelBox->setEnabled(name2LineEdit->text().trimmed().isEmpty());
	};
	connect(name2LineEdit, &QLineEdit::textChanged, dialog,
	        [updateChannelEnabled](const QString &) { updateChannelEnabled(); });
	updateChannelEnabled();
	label = new QLabel("Zoom X");
	layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
	zoomxBox = new QDoubleSpinBox(dialog);
	zoomxBox->setRange(1, 20);
	layout->addWidget(zoomxBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
	label = new QLabel("Zoom Y");
	layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
	zoomyBox = new QDoubleSpinBox(dialog);
	zoomyBox->setRange(1, 20);
	layout->addWidget(zoomyBox, row, 3, Qt::AlignLeft|Qt::AlignVCenter);
	++row;
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	typeComboBox->setCurrentIndex(typeComboBox->findData(QVariant(property("CSQT_type").toString())));
	channelBox->setCurrentIndex(channelBox->findData(QVariant((int) m_value)));
	name2LineEdit->setText(getChannel2Name());
	zoomxBox->setValue(zoomx());
	zoomyBox->setValue(zoomy());

    label = new QLabel("Foreground", dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    foregroundColorButton = new SelectColorButton(dialog);
    {
        QColor fg = scopeColorFromProperty(property("CSQT_foreground"));
        foregroundColorButton->setColor(fg.isValid() ? fg : QColor("#40ff40"));
    }
    layout->addWidget(foregroundColorButton, row, 1,
                      Qt::AlignLeft|Qt::AlignVCenter);

    label = new QLabel("Background", dialog);
    layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
    backgroundColorButton = new SelectColorButton(dialog);
    {
        QColor bg = scopeColorFromProperty(property("CSQT_bgcolor"));
        backgroundColorButton->setColor(bg.isValid() ? bg : QColor("#161616"));
    }
    layout->addWidget(backgroundColorButton, row, 3, Qt::AlignLeft|Qt::AlignVCenter);
	++row;

    label = new QLabel("Grid", dialog);
    label->setToolTip(tr("Colour of the ruler: axis lines, ticks and labels."));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    gridColorButton = new SelectColorButton(dialog);
    {
        QColor grid = scopeColorFromProperty(property("CSQT_gridcolor"),
                                             QColor("#c4c4c4"));
        gridColorButton->setColor(grid);
    }
    gridColorButton->setToolTip(label->toolTip());
    layout->addWidget(gridColorButton, row, 1,
                      Qt::AlignLeft|Qt::AlignVCenter);
	++row;

    label = new QLabel("Trigger");
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    triggerBox = new QComboBox(dialog);
    triggerBox->addItem("No Trigger", "NoTrigger");
    triggerBox->addItem("Trigger Up", "TriggerUp");
    triggerBox->setCurrentIndex(triggerBox->findData(property("CSQT_triggermode").toString()));
    layout->addWidget(triggerBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);

    antialiasCheckBox = new QCheckBox(tr("Antialias"), dialog);
    antialiasCheckBox->setToolTip(
                tr("Draw this scope with antialiasing. When the property is unset, "
                   "the global Settings → Widgets value is used."));
    const QVariant antialias = property("CSQT_antialias");
    antialiasCheckBox->setChecked(antialias.isValid()
                                  ? antialias.toBool()
                                  : ScopeWidget::globalAntialias());
    ++row;
    layout->addWidget(antialiasCheckBox, row, 1, 1, 2,
                      Qt::AlignLeft|Qt::AlignVCenter);
	++row;

    overlayCheckBox = new QCheckBox(tr("Show channel overlay"), dialog);
    overlayCheckBox->setToolTip(
                tr("Show the channel the scope listens to in the top left "
                   "corner."));
    overlayCheckBox->setChecked(property("CSQT_showoverlay").toBool());
    layout->addWidget(overlayCheckBox, row, 1, 1, 2,
                      Qt::AlignLeft|Qt::AlignVCenter);
	++row;

    rulerCheckBox = new QCheckBox(tr("Show ruler"), dialog);
    rulerCheckBox->setToolTip(
                tr("Show a time (ms) and amplitude ruler over the "
                   "oscilloscope."));
    rulerCheckBox->setChecked(property("CSQT_showruler").toBool());
    layout->addWidget(rulerCheckBox, row, 1, 1, 2,
                      Qt::AlignLeft|Qt::AlignVCenter);
	++row;
    // The ruler is only drawn for the oscilloscope display.
    const auto updateRulerEnabled = [this]() {
        if (rulerCheckBox == nullptr || typeComboBox == nullptr)
            return;
        rulerCheckBox->setEnabled(
                    typeComboBox->currentData().toString() == "scope");
    };
    connect(typeComboBox, &QComboBox::currentIndexChanged, dialog,
            [updateRulerEnabled](int) { updateRulerEnabled(); });
    updateRulerEnabled();
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
}

void QuteScope::applyProperties()
{
#ifdef  USE_WIDGET_MUTEX
	widgetLock.lockForRead();
#endif
	setProperty("CSQT_type", typeComboBox->itemData(typeComboBox->currentIndex()).toString());
	setZoomx(zoomxBox->value());
	setZoomy(zoomyBox->value());
	setProperty("CSQT_value", channelBox->itemData(channelBox->currentIndex()).toInt());
	const QString monitorChannel = name2LineEdit != nullptr ? name2LineEdit->text().trimmed() : QString();
	setProperty("CSQT_objectName2", monitorChannel);
	setProperty("CSQT_channel2", monitorChannel);
    auto triggerModeStr = triggerBox->currentData().toString();
    setProperty("CSQT_triggermode", triggerModeStr);
    setProperty("CSQT_bgcolor", backgroundColorButton->getColor());
    setProperty("CSQT_foreground", foregroundColorButton->getColor());
    setProperty("CSQT_gridcolor", gridColorButton->getColor());
    setProperty("CSQT_showoverlay", overlayCheckBox->isChecked());
    setProperty("CSQT_showruler", rulerCheckBox->isChecked());
    m_params->triggerMode = triggerNameToMode(triggerModeStr);
    if (antialiasCheckBox != nullptr) {
        const bool checked = antialiasCheckBox->isChecked();
        // Keep the property unset when the widget follows the global setting,
        // so a later global change still applies to it.
        if (checked == ScopeWidget::globalAntialias())
            setProperty("CSQT_antialias", QVariant());
        else
            setProperty("CSQT_antialias", checked);
    }
#ifdef  USE_WIDGET_MUTEX
	widgetLock.unlock();
#endif
    //Must be last to make sure the widgetChanged signal is last
    QuteWidget::applyProperties();
}

void QuteScope::resizeEvent(QResizeEvent * event)
{
	QuteWidget::resizeEvent(event);
	m_params->setWidth(this->width());
	m_params->setHeight(this->height());
	m_scopeData->resize();
	m_lissajouData->resize();
	m_poincareData->resize();
	//   QGraphicsScene *m_scene = static_cast<ScopeWidget *>(m_widget)->scene();
	//   m_scene->setSceneRect(-m_ud->zerodBFS, m_ud->zerodBFS, width() - 5, m_ud->zerodBFS *2);
	//   static_cast<ScopeWidget *>(m_widget)->setSceneRect(-m_ud->zerodBFS , m_ud->zerodBFS, width() - 5, m_ud->zerodBFS *2);
}

void QuteScope::updateMonitor()
{
    CsoundUserData *ud = m_params->ud;
    if (ud == nullptr || ud->csEngine == nullptr) {
        return;
    }
    if (m_channel2 == m_activeMonitorName) {
        return;
    }
    if (m_monitor != nullptr) {
        ud->csEngine->releaseAudioMonitor(m_monitor);
        m_monitor = nullptr;
    }
    m_activeMonitorName = m_channel2;
    if (!m_activeMonitorName.isEmpty()) {
        m_monitor = ud->csEngine->acquireAudioMonitor(m_activeMonitorName);
    }
    updateLabel();
}

void QuteScope::updateData()
{
    CsoundUserData *ud = m_params->ud;
    if (ud == nullptr) {
        return;
    }
    updateMonitor();
    RingBuffer *buffer = &ud->audioOutputBuffer;
    int numChnls = ud->numChnls;
    int channel = (int) m_value;
    if (m_monitor != nullptr) {
        // Display the monitored mono audio channel instead of the output.
        buffer = &m_monitor->buffer;
        numChnls = 1;
        channel = 1;
    }
    m_dataDisplay->updateData(buffer, numChnls, channel,
                              zoomx(),
                              zoomy(),
                              static_cast<ScopeWidget *>(m_widget)->freeze);
    updateRuler();
}

ScopeItem::ScopeItem(int width, int height)
{
	m_width = width;
	m_height = height;
}

void ScopeItem::paint(QPainter *p,
                      const QStyleOptionGraphicsItem */*option*/,
                      QWidget */*widget*/)
{
	p->setPen(m_pen);
	p->drawPoints(m_polygon);
}

void ScopeItem::setPen(const QPen & pen)
{
	m_pen = pen;
}

void ScopeItem::setPolygon(const QPolygonF & polygon)
{
	m_polygon = polygon;
	update(boundingRect());
}

void ScopeItem::setSize(int width, int height)
{
	m_width = width;
	m_height = height;
	prepareGeometryChange();
}

ScopeData::ScopeData(ScopeParams *params) : DataDisplay(params)
{
	curveData.resize(m_params->width + 2);
	curve = new QGraphicsPathItem();
    curve->setPen(QPen(QColor(64, 255, 64), 0));   // "#40FF40"

	curve->hide();
	m_params->scene->addItem(curve);
}

void ScopeData::setColor(const QColor &color)
{
    if (curve != nullptr)
        curve->setPen(QPen(color, 0));
}

void ScopeData::resize()
{
	curveData.resize(m_params->width + 2);
}

void ScopeData::updateData(RingBuffer *buffer, int numChnls, int channel,
                           double zoomx, double zoomy, bool freeze)
{
	CsoundUserData *ud = m_params->ud;
	int width = m_params->width;
	int height = m_params->height;
    if (ud == 0 || !ud->csEngine->isRunning() )
		return;
	if (freeze)
		return;
	double value;
	cs_float newValue;
    if (channel == 0 || channel > numChnls ) {
        return;
	}
	channel = (channel < 0 ? -1: channel - 1);
#ifdef  USE_WIDGET_MUTEX
    //FIXME is this locking needed, or should a separate locking mechanism be implemented?
    QReadWriteLock *mutex = m_params->mutex;
	mutex->lockForWrite();
#endif
    // FIXME how to make sure the buffer is read before it is flushed when recorded?
    // Have another buffer?
	buffer->lock();
	QList<cs_float> list = buffer->buffer;
	buffer->unlock();
	long listSize = list.size();
	// The ruler, when shown, owns the left and bottom margins; the trace is
	// drawn into the remaining plot area so nothing overlaps.
	const int leftInset = std::max(0, m_params->leftInset);
	const int plotWidth = std::max(1, width - leftInset);
	const int plotHeight = std::max(
	            1, height - std::max(0, m_params->bottomInset));
	const int yCentre = -height / 2 + plotHeight / 2;
	double factor = numChnls * zoomx;
	const long span = (long)(plotWidth * factor);
	auto wrapIndex = [listSize](long v) {
		v %= listSize;
		if (v < 0) {
			v += listSize;
		}
		return v;
	};
	// Anchor the window at the newest samples. currentPos points just past the
	// most recent sample, so starting there would display the oldest data in the
	// ring (adding a delay of the whole buffer).
	long offset = wrapIndex(buffer->currentPos - span);
    long maxFrames = plotWidth;

    if(m_params->triggerMode == TriggerMode::TriggerUp) {
        // Newer samples are drawn on the right, so the trigger is placed at
        // the right edge: find the most recent rising edge and show the span
        // of samples just before it.
        const long searchStart = wrapIndex(buffer->currentPos - 2 * span);
        const int searchFrames = int(2 * maxFrames);
        long trigIndex = -1;
        double lastValue = 1.0;
        if(channel >= 0) {
            for(int i = 0; i < searchFrames; i++) {
                const long frame = searchStart + (long)(i * factor);
                const int idx = (int)((frame + channel) % listSize);
                const double value = list[idx];
                if(value >= 0 && lastValue < 0)
                    trigIndex = frame;  // keep scanning: the newest edge wins
                lastValue = value;
            }
        }
        else {
            for(int i = 0; i < searchFrames; i++) {
                const long frame = searchStart + (long)(i * factor);
                const int baseidx = (int)(frame % listSize);
                double value = 0;
                for(int chan = 0; chan < numChnls; chan++) {
                    const double newValue = list[(baseidx + chan) % listSize];
                    if(fabs(newValue) > fabs(value))
                        value = newValue;
                }
                if(value >= 0 && lastValue < 0)
                    trigIndex = frame;
                lastValue = value;
            }
        }
        if (trigIndex >= 0) {
            // Put the rising sample on the rightmost pixel.
            offset = wrapIndex(trigIndex - span + (long)factor);
        }
    }
    const int halfheight = plotHeight / 2;
    if(channel >= 0) {
        for(int i = 0; i < maxFrames; i++) {
            int idx = (int)((offset+channel+ (int)(i*factor)) % listSize);
            value = (double) list[idx];
            curveData[i+1] = QPoint(leftInset + i,
                                    yCentre - int(zoomy*value*halfheight));
        }
    } else {
        for(int i = 0; i < maxFrames; i++) {
            value = 0;
            for(int chan = 0; chan < numChnls; chan++) {
                int idx = (int)((offset+chan+ (int)(i*factor)) % listSize);
                newValue = (double) list[idx];
                if(fabs(newValue) > fabs(value))
                    value = newValue;
            }
            curveData[i+1] = QPoint(leftInset + i,
                                    yCentre - int(zoomy*value*halfheight));
        }

    }


    /*
    for (int i = 0; i < width; i++) {
		value = 0;
        for (int j = 0; j < (int) zoomx; j++) {
			if (channel == -1) {
                // all channels
				newValue = 0;
				for (int k = 0; k < numChnls; k++) {
                    int bufIdx = (int)((((i*zoomx)+j)*numChnls) + offset + k) % listSize;
                    newValue += list[bufIdx];
				}
				newValue /= numChnls;
				if (fabs(newValue) > fabs(value))
					value = -(double) newValue;
			}
			else {
                int bufIdx = (int)((((i*zoomx)+j)*numChnls) + offset + channel) % listSize;
                if (fabs(list[bufIdx]) > fabs(value))
                    value = (double) -list[bufIdx];
			}
		}
        curveData[i+1] = QPoint(i, zoomy*value*height/2);
	}
    */
    // buffer->currentReadPos += width;
    buffer->currentReadPos = (offset + span) % buffer->size;
	m_params->widget->setSceneRect(0, -height/2, width, height );
	// Open polyline: no closing segment along the zero line, which would look
	// like part of the trace when the scope has no grid.
	QPainterPath path;
	for (int i = 0; i < maxFrames; ++i) {
		const QPointF point = curveData.at(i + 1);
		if (i == 0)
			path.moveTo(point);
		else
			path.lineTo(point);
	}
	curve->setPath(path);
#ifdef  USE_WIDGET_MUTEX
	mutex->unlock();
#endif
}

void ScopeData::show()
{
	curve->show();
}

void ScopeData::hide()
{
	curve->hide();
}

LissajouData::LissajouData(ScopeParams *params) : DataDisplay(params)
{
	curveData.resize(m_params->width);
	curve = new ScopeItem(m_params->width, m_params->height);
    auto pen = QPen(Qt::green);
    pen.setCosmetic(true);
    curve->setPen(pen);
	curve->hide();
	m_params->scene->addItem(curve);
}

void LissajouData::setColor(const QColor &color)
{
    if (curve == nullptr)
        return;
    QPen pen(color);
    pen.setCosmetic(true);
    curve->setPen(pen);
}

void LissajouData::resize()
{
	// We take 8 times the display width points for each pass
	// to have a smooth animation
	curveData.resize(m_params->width * 8);
	curve->setSize(m_params->width, m_params->height);
}

void LissajouData::updateData(RingBuffer *buffer, int numChnls, int channel,
                              double zoomx, double zoomy, bool freeze)
{
	// The decimation factor (zoom) is not used here
	CsoundUserData *ud = m_params->ud;
	int width = m_params->width;
	int height = m_params->height;
    if (ud == nullptr || !ud->csEngine->isRunning())
		return;
	if (freeze)
		return;
	double x, y;
	// We take two consecutives channels, the first one for abscissas and
	// the second one for ordinates
    if (channel == 0 || channel >= numChnls || numChnls < 2) {
        return;
	}
	channel = (channel < 0 ? 0 : channel - 1);
#ifdef  USE_WIDGET_MUTEX
	QReadWriteLock *mutex = m_params->mutex;
	mutex->lockForWrite();
#endif
	buffer->lock();
	QList<cs_float> list = buffer->buffer;
	buffer->unlock();
	long listSize = list.size();
	// Anchor at the newest samples (see ScopeData::updateData).
	long offset = buffer->currentPos - (long)((long)curveData.size() * numChnls);
	offset %= listSize;
	if (offset < 0) {
		offset += listSize;
	}
	for (int i = 0; i < curveData.size(); i++) {
		int bufferIndex = (int)((i*numChnls) + offset + channel) % listSize;
		x = (double)list[bufferIndex];
        bufferIndex = (bufferIndex + 1) % listSize;
        y = (double) -list[bufferIndex];
		curveData[i] = QPoint(x*width*zoomx/4, y*height*zoomy/4);
	}
	m_params->widget->setSceneRect(-width/2, -height/2, width, height );
	curve->setPolygon(curveData);
#ifdef  USE_WIDGET_MUTEX
	mutex->unlock();
#endif
}

void LissajouData::show()
{
	curve->show();
}

void LissajouData::hide()
{
	curve->hide();
}

PoincareData::PoincareData(ScopeParams *params) : DataDisplay(params)
{
	curveData.resize(m_params->width);
	curve = new ScopeItem(m_params->width, m_params->height);
    curve->setPen(QPen(Qt::green, 0));
	curve->hide();
	lastValue = 0.0;
	m_params->scene->addItem(curve);
}

void PoincareData::setColor(const QColor &color)
{
    if (curve != nullptr)
        curve->setPen(QPen(color, 0));
}

void PoincareData::resize()
{
	// We take 8 times the display width points for each pass
	// to have a smooth animation
	curveData.resize(m_params->width * 8);
	curve->setSize(m_params->width, m_params->height);
}

void PoincareData::updateData(RingBuffer *buffer, int numChnls, int channel,
                              double zoomx, double zoomy, bool freeze)
{
	CsoundUserData *ud = m_params->ud;
	int width = m_params->width;
	int height = m_params->height;
    if (ud == 0 || !ud->csEngine->isRunning() )
		return;
	if (freeze)
		return;
	double value;
    if (channel == 0 || channel > numChnls) {
        return;
	}
	channel = (channel < 0 ? 0 :  channel - 1);
#ifdef  USE_WIDGET_MUTEX
	QReadWriteLock *mutex = m_params->mutex;
	mutex->lockForWrite();
#endif
	buffer->lock();
	QList<cs_float> list = buffer->buffer;
	buffer->unlock();
	long listSize = list.size();
	// Anchor at the newest samples (see ScopeData::updateData).
	long offset = buffer->currentPos - (long)((long)curveData.size() * zoomx * numChnls);
	offset %= listSize;
	if (offset < 0) {
		offset += listSize;
	}
	for (int i = 0; i < curveData.size(); i++) {
		int bufferIndex = (int)((i*zoomx*numChnls) + offset + channel) % listSize;
		value = (double)list[bufferIndex];
		curveData[i] = QPoint(lastValue*width*zoomx/2, -value*height*zoomy/2);
		lastValue = value;
	}
	m_params->widget->setSceneRect(-width/2, -height/2, width, height );
	curve->setPolygon(curveData);
#ifdef  USE_WIDGET_MUTEX
	mutex->unlock();
#endif
}

void PoincareData::show()
{
	curve->show();
}

void PoincareData::hide()
{
	curve->hide();
}

