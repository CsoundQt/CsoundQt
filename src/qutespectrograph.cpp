
/*
    Copyright (C) 2026 Eduardo Moguillansky and CsoundQt contributors

    This file is part of CsoundQt.

    CsoundQt is free software; you can redistribute it
    and/or modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    CsoundQt is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU Lesser General Public License for more details.
*/

#include "qutespectrograph.h"

#include "selectcolorbutton.h"
#include "types.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

QStringList renderModesForRealFrequencies(bool realFrequencies)
{
    if (realFrequencies)
        return {u"points"_s, u"gaussianhull"_s};
    return {u"line"_s, u"fill"_s, u"step"_s, u"stepfill"_s};
}

QString renderModeDisplayName(const QString &mode)
{
    if (mode == u"line"_s)
        return QObject::tr("Line");
    if (mode == u"fill"_s)
        return QObject::tr("Fill");
    if (mode == u"step"_s)
        return QObject::tr("Step");
    if (mode == u"stepfill"_s)
        return QObject::tr("Step Filled");
    if (mode == u"points"_s)
        return QObject::tr("Points");
    if (mode == u"gaussianhull"_s)
        return QObject::tr("Gaussian");
    return mode;
}

double niceStep(double rawStep)
{
    const double magnitude = std::pow(
                10.0, std::floor(std::log10(std::max(rawStep, 1e-9))));
    const double normalized = rawStep / magnitude;
    return (normalized <= 1.0 ? 1.0
            : normalized <= 2.0 ? 2.0
            : normalized <= 5.0 ? 5.0 : 10.0) * magnitude;
}

// WCAG relative luminance of an opaque colour.
double relativeLuminance(const QColor &color)
{
    const auto linear = [](int value) {
        const double channel = value / 255.0;
        return channel <= 0.04045
                ? channel / 12.92
                : std::pow((channel + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.red())
            + 0.7152 * linear(color.green())
            + 0.0722 * linear(color.blue());
}

double contrastRatio(const QColor &a, const QColor &b)
{
    const double luminanceA = relativeLuminance(a);
    const double luminanceB = relativeLuminance(b);
    return (std::max(luminanceA, luminanceB) + 0.05)
            / (std::min(luminanceA, luminanceB) + 0.05);
}

} // namespace

// ---------------------------------------------------------------------------
// SpectrographView
// ---------------------------------------------------------------------------

SpectrographView::SpectrographView(QWidget *parent) : QWidget(parent)
{
    setAutoFillBackground(false);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setContextMenuPolicy(Qt::NoContextMenu);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_peakDelayTimer = new QTimer(this);
    m_peakDelayTimer->setSingleShot(true);
    m_peakDelayTimer->setInterval(100);
    connect(m_peakDelayTimer, &QTimer::timeout,
            this, &SpectrographView::showDelayedPeak);
}

void SpectrographView::setColors(const QColor &background,
                                 const QColor &foreground)
{
    const QColor bg = background.isValid() ? background : QColor("#101010");
    const QColor fg = foreground.isValid() ? foreground : QColor("#40ff40");
    if (bg == m_bgColor && fg == m_fgColor)
        return;
    m_bgColor = bg;
    m_fgColor = fg;
    invalidateBackground();
}

void SpectrographView::setGridColor(const QColor &color)
{
    const QColor grid = color.isValid() ? color : QColor("#ffff7f");
    if (grid == m_gridColor)
        return;
    m_gridColor = grid;
    invalidateBackground();
}

QColor SpectrographView::peakColor() const
{
    // The peak marker has to stand out from the spectrum curve, so it keeps
    // the foreground hue but is desaturated. Its lightness only has to move
    // when the result would be hard to read on the background or too close to
    // the curve colour.
    float hue = 0.0f;
    float saturation = 0.0f;
    float lightness = 0.0f;
    float alpha = 1.0f;
    m_fgColor.getHslF(&hue, &saturation, &lightness, &alpha);
    Q_UNUSED(lightness);
    Q_UNUSED(alpha);
    if (hue < 0.0f)
        hue = 0.0f;
    saturation = qMin(saturation * 0.45f, 0.5f);

    QColor marker = QColor::fromHslF(hue, saturation,
                                     m_fgColor.lightnessF(), 1.0);
    const bool darkBackground = relativeLuminance(m_bgColor) < 0.18;
    if (contrastRatio(marker, m_bgColor) < 3.0) {
        marker = QColor::fromHslF(hue, saturation,
                                  darkBackground ? 0.82 : 0.22, 1.0);
    }
    // A grey or very pale foreground can desaturate to almost its own colour.
    // Move the marker's lightness towards the middle so the dashed line and
    // the label stay recognisable as a separate annotation.
    if (std::abs(marker.lightnessF() - m_fgColor.lightnessF()) < 0.1f
            && std::abs(marker.saturationF() - m_fgColor.saturationF()) < 0.12f) {
        const float shifted = m_fgColor.lightnessF() > 0.5f
                ? m_fgColor.lightnessF() - 0.25f
                : m_fgColor.lightnessF() + 0.25f;
        marker = QColor::fromHslF(hue, saturation, shifted, 1.0);
    }
    return marker;
}
void SpectrographView::setFrequencyBounds(double minFreq, double maxFreq)
{
    minFreq = std::max(0.0, minFreq);
    maxFreq = std::max(minFreq, maxFreq);
    if (m_nyquist > 0.0)
        maxFreq = std::min(maxFreq, m_nyquist);
    if (maxFreq <= minFreq) {
        minFreq = 0.0;
        maxFreq = m_nyquist > 0.0 ? m_nyquist : 1.0;
    }
    if (qFuzzyCompare(minFreq, m_fullMinFreq)
            && qFuzzyCompare(maxFreq, m_fullMaxFreq))
        return;
    m_fullMinFreq = minFreq;
    m_fullMaxFreq = maxFreq;
    m_minFreq = minFreq;
    m_maxFreq = maxFreq;
    invalidateBackground();
}

void SpectrographView::setAmplitudeRange(double minDb, double maxDb)
{
    if (!std::isfinite(minDb))
        minDb = -90.0;
    if (!std::isfinite(maxDb))
        maxDb = 0.0;
    if (maxDb <= minDb)
        maxDb = minDb + 1.0;
    if (qFuzzyCompare(minDb, m_fullMinDb)
            && qFuzzyCompare(maxDb, m_fullMaxDb))
        return;
    m_fullMinDb = minDb;
    m_fullMaxDb = maxDb;
    m_minDb = minDb;
    m_maxDb = maxDb;
    invalidateBackground();
}

QStringList SpectrographView::renderModeNames()
{
    return {u"line"_s, u"fill"_s, u"step"_s, u"stepfill"_s,
            u"points"_s, u"gaussianhull"_s};
}

QString SpectrographView::canonicalRenderMode(const QString &name)
{
    const QString candidate = name.trimmed().toLower();
    // Legacy name from before the Points / Gaussian Hull split.
    if (candidate == u"stems"_s)
        return u"points"_s;
    return renderModeNames().contains(candidate) ? candidate
                                                 : u"fill"_s;
}

void SpectrographView::setRenderMode(const QString &mode)
{
    const QString value = canonicalRenderMode(mode);
    if (value == m_renderMode)
        return;
    m_renderMode = value;
    update(plotRect());
}

void SpectrographView::setDecimate(bool enabled)
{
    if (enabled == m_decimate)
        return;
    m_decimate = enabled;
    update(plotRect());
}

void SpectrographView::setPointRadius(int pixels)
{
    const int radius = std::clamp(pixels, 1, 64);
    if (radius == m_pointRadius)
        return;
    m_pointRadius = radius;
    update(plotRect());
}

void SpectrographView::setPointOpacity(double opacity)
{
    const double value = std::clamp(opacity, 0.0, 1.0);
    if (qFuzzyCompare(value, m_pointOpacity))
        return;
    m_pointOpacity = value;
    update(plotRect());
}

void SpectrographView::setGaussianWidth(double hz)
{
    if (!std::isfinite(hz) || hz <= 0.0 || qFuzzyCompare(hz, m_gaussWidthHz))
        return;
    m_gaussWidthHz = hz;
    update(plotRect());
}

void SpectrographView::setGaussianPower(bool enabled)
{
    if (enabled == m_gaussPower)
        return;
    m_gaussPower = enabled;
    update(plotRect());
}

void SpectrographView::setTuning(double a4)
{
    if (std::isfinite(a4) && a4 > 0.0)
        m_a4 = a4;
    else
        m_a4 = 440.0;
}

void SpectrographView::spectrumUpdated(double nyquist)
{
    m_nyquist = std::max(1.0, nyquist);
    update(plotRect());
}

void SpectrographView::setPeakFrequency(double frequency, bool visible)
{
    m_peakFrequency = frequency;
    m_hasPeak = visible;
    update(plotRect());
}

void SpectrographView::clear()
{
    m_magnitudes.clear();
    m_frequencies.clear();
    m_hasPeak = false;
    m_peakFrequency = 0.0;
    update(plotRect());
}

void SpectrographView::cancelPress()
{
    m_pressed = false;
    m_panning = false;
    m_peakDelayFired = false;
    if (m_peakDelayTimer != nullptr)
        m_peakDelayTimer->stop();
    unsetCursor();
}

QRect SpectrographView::plotRect() const
{
    // The left margin follows the widest amplitude label (see paintEvent());
    // the bottom margin leaves room for the frequency labels.
    QRect plot = rect().adjusted(std::max(20, m_leftMargin), 6, -8, -20);
    if (plot.width() < 2 || plot.height() < 2)
        return QRect();
    return plot;
}

int SpectrographView::plotWidth() const
{
    return plotRect().width();
}

bool SpectrographView::plotContains(const QPoint &pos) const
{
    const QRect plot = plotRect();
    return !plot.isEmpty() && plot.contains(pos);
}

double SpectrographView::frequencyAtX(int x) const
{
    const QRect plot = plotRect();
    if (plot.isEmpty())
        return m_minFreq;
    const double t = std::clamp(
                double(x - plot.left()) / double(std::max(1, plot.width() - 1)),
                0.0, 1.0);
    return m_minFreq + t * (m_maxFreq - m_minFreq);
}

int SpectrographView::frequencyToX(double frequency) const
{
    const QRect plot = plotRect();
    const double span = m_maxFreq - m_minFreq;
    if (plot.isEmpty() || span <= 0.0
            || frequency < m_minFreq || frequency > m_maxFreq)
        return -1;
    const double t = (frequency - m_minFreq) / span;
    return plot.left() + int(std::lround(t * (plot.width() - 1)));
}

int SpectrographView::dbToY(double db) const
{
    const QRect plot = plotRect();
    const double span = m_maxDb - m_minDb;
    if (plot.isEmpty() || span <= 0.0)
        return plot.top();
    const double t = (m_maxDb - db) / span;
    return plot.top()
            + int(std::lround(std::clamp(t, 0.0, 1.0)
                              * (plot.height() - 1)));
}

double SpectrographView::dbAtY(int y) const
{
    const QRect plot = plotRect();
    if (plot.isEmpty())
        return m_maxDb;
    const double t = std::clamp(
                double(y - plot.top()) / double(std::max(1, plot.height() - 1)),
                0.0, 1.0);
    return m_maxDb - t * (m_maxDb - m_minDb);
}

void SpectrographView::zoomFrequency(double factor, double anchorFreq)
{
    if (!std::isfinite(factor) || factor <= 0.0)
        return;
    const double fullSpan = m_fullMaxFreq - m_fullMinFreq;
    if (fullSpan <= 0.0)
        return;
    const double span = m_maxFreq - m_minFreq;
    const double minSpan = std::min(fullSpan,
                                    std::max(1.0, fullSpan / 4096.0));
    const double newSpan = std::clamp(span / factor, minSpan, fullSpan);
    if (qFuzzyCompare(newSpan, span))
        return;

    const double ratio = newSpan / span;
    anchorFreq = std::clamp(anchorFreq, m_minFreq, m_maxFreq);
    double newMin = anchorFreq - (anchorFreq - m_minFreq) * ratio;
    double newMax = anchorFreq + (m_maxFreq - anchorFreq) * ratio;
    if (newMin < m_fullMinFreq) {
        newMax += m_fullMinFreq - newMin;
        newMin = m_fullMinFreq;
    }
    if (newMax > m_fullMaxFreq) {
        newMin -= newMax - m_fullMaxFreq;
        newMax = m_fullMaxFreq;
    }
    m_minFreq = std::max(m_fullMinFreq, newMin);
    m_maxFreq = std::min(m_fullMaxFreq, newMax);
    if (m_maxFreq <= m_minFreq) {
        m_minFreq = m_fullMinFreq;
        m_maxFreq = m_fullMaxFreq;
    }
    invalidateBackground();
}

void SpectrographView::zoomAmplitude(double factor, double anchorDb)
{
    if (!std::isfinite(factor) || factor <= 0.0)
        return;
    const double fullSpan = m_fullMaxDb - m_fullMinDb;
    if (fullSpan <= 0.0)
        return;
    const double span = m_maxDb - m_minDb;
    const double minSpan = std::min(fullSpan,
                                    std::max(0.1, fullSpan / 4096.0));
    const double newSpan = std::clamp(span / factor, minSpan, fullSpan);
    if (qFuzzyCompare(newSpan, span))
        return;

    const double ratio = newSpan / span;
    anchorDb = std::clamp(anchorDb, m_minDb, m_maxDb);
    double newMin = anchorDb - (anchorDb - m_minDb) * ratio;
    double newMax = anchorDb + (m_maxDb - anchorDb) * ratio;
    if (newMin < m_fullMinDb) {
        newMax += m_fullMinDb - newMin;
        newMin = m_fullMinDb;
    }
    if (newMax > m_fullMaxDb) {
        newMin -= newMax - m_fullMaxDb;
        newMax = m_fullMaxDb;
    }
    m_minDb = std::max(m_fullMinDb, newMin);
    m_maxDb = std::min(m_fullMaxDb, newMax);
    if (m_maxDb <= m_minDb) {
        m_minDb = m_fullMinDb;
        m_maxDb = m_fullMaxDb;
    }
    invalidateBackground();
}

void SpectrographView::panFrequency(double fraction)
{
    const double fullSpan = m_fullMaxFreq - m_fullMinFreq;
    const double span = m_maxFreq - m_minFreq;
    if (fullSpan <= 0.0 || span >= fullSpan - 1e-9)
        return;
    double shift = fraction * span;
    m_minFreq += shift;
    m_maxFreq += shift;
    if (m_minFreq < m_fullMinFreq) {
        shift = m_fullMinFreq - m_minFreq;
        m_minFreq += shift;
        m_maxFreq += shift;
    }
    if (m_maxFreq > m_fullMaxFreq) {
        shift = m_maxFreq - m_fullMaxFreq;
        m_minFreq -= shift;
        m_maxFreq -= shift;
    }
    invalidateBackground();
}

void SpectrographView::panAmplitude(double fraction)
{
    const double fullSpan = m_fullMaxDb - m_fullMinDb;
    const double span = m_maxDb - m_minDb;
    if (fullSpan <= 0.0 || span >= fullSpan - 1e-9)
        return;
    double shift = fraction * span;
    m_minDb += shift;
    m_maxDb += shift;
    if (m_minDb < m_fullMinDb) {
        shift = m_fullMinDb - m_minDb;
        m_minDb += shift;
        m_maxDb += shift;
    }
    if (m_maxDb > m_fullMaxDb) {
        shift = m_maxDb - m_fullMaxDb;
        m_minDb -= shift;
        m_maxDb -= shift;
    }
    invalidateBackground();
}

void SpectrographView::dragPan(const QPoint &delta)
{
    const QRect plot = plotRect();
    if (plot.isEmpty())
        return;

    const double xSpan = m_pressMaxFreq - m_pressMinFreq;
    const double ySpan = m_pressMaxDb - m_pressMinDb;

    if (xSpan < (m_fullMaxFreq - m_fullMinFreq) - 1e-9) {
        const double shift = double(delta.x()) * xSpan
                / double(std::max(1, plot.width()));
        double minF = m_pressMinFreq - shift;
        double maxF = m_pressMaxFreq - shift;
        if (minF < m_fullMinFreq) {
            const double fix = m_fullMinFreq - minF;
            minF += fix;
            maxF += fix;
        }
        if (maxF > m_fullMaxFreq) {
            const double fix = maxF - m_fullMaxFreq;
            minF -= fix;
            maxF -= fix;
        }
        m_minFreq = std::clamp(minF, m_fullMinFreq, m_fullMaxFreq);
        m_maxFreq = std::clamp(maxF, m_fullMinFreq, m_fullMaxFreq);
        if (m_maxFreq <= m_minFreq) {
            m_minFreq = m_pressMinFreq;
            m_maxFreq = m_pressMaxFreq;
        }
    }

    if (ySpan < (m_fullMaxDb - m_fullMinDb) - 1e-9) {
        // Dragging down moves the content down, which shifts the amplitude
        // view towards higher dB values.
        const double shift = double(delta.y()) * ySpan
                / double(std::max(1, plot.height()));
        double minD = m_pressMinDb + shift;
        double maxD = m_pressMaxDb + shift;
        if (minD < m_fullMinDb) {
            const double fix = m_fullMinDb - minD;
            minD += fix;
            maxD += fix;
        }
        if (maxD > m_fullMaxDb) {
            const double fix = maxD - m_fullMaxDb;
            minD -= fix;
            maxD -= fix;
        }
        m_minDb = std::clamp(minD, m_fullMinDb, m_fullMaxDb);
        m_maxDb = std::clamp(maxD, m_fullMinDb, m_fullMaxDb);
        if (m_maxDb <= m_minDb) {
            m_minDb = m_pressMinDb;
            m_maxDb = m_pressMaxDb;
        }
    }

    invalidateBackground();
}

void SpectrographView::resetView()
{
    m_minFreq = m_fullMinFreq;
    m_maxFreq = m_fullMaxFreq;
    m_minDb = m_fullMinDb;
    m_maxDb = m_fullMaxDb;
    invalidateBackground();
}

void SpectrographView::invalidateBackground()
{
    m_backgroundDirty = true;
    update();
}

void SpectrographView::ensureBackground()
{
    const qreal dpr = devicePixelRatioF();
    if (m_backgroundDirty || m_background.isNull()
            || m_backgroundSize != size()
            || m_backgroundDpr != dpr) {
        rebuildBackground();
    }
}

void SpectrographView::rebuildBackground()
{
    m_backgroundDirty = false;
    m_backgroundSize = size();
    m_backgroundDpr = devicePixelRatioF();

    if (size().isEmpty()) {
        m_background = QPixmap();
        return;
    }

    const qreal dpr = devicePixelRatioF();
    m_background = QPixmap(
                std::max(1, int(std::ceil(width() * dpr))),
                std::max(1, int(std::ceil(height() * dpr))));
    m_background.setDevicePixelRatio(dpr);
    m_background.fill(m_bgColor);

    QPainter painter(&m_background);
    QFont font = painter.font();
    font.setPixelSize(WidgetUi::pointsToPixels(this, 10));
    painter.setFont(font);
    const QFontMetrics metrics(font);

    // Size the left margin to the widest amplitude label actually in use.
    const double ampSpan = m_maxDb - m_minDb;
    double ampStep = 0.0;
    int ampDecimals = 0;
    int widestAmpLabel = 0;
    if (ampSpan > 0.0) {
        ampStep = niceStep(ampSpan / 5.0);
        ampDecimals = ampStep < 0.1 ? 2 : ampStep < 1.0 ? 1 : 0;
        for (double db = std::ceil(m_minDb / ampStep) * ampStep;
             db <= m_maxDb; db += ampStep) {
            widestAmpLabel = std::max(
                        widestAmpLabel,
                        metrics.horizontalAdvance(
                            QString::number(db, 'f', ampDecimals)));
        }
    }
    m_leftMargin = std::max(22, widestAmpLabel + 10);

    const QRect plot = plotRect();
    if (plot.isEmpty())
        return;

    QColor grid = m_gridColor;
    grid.setAlpha(48);
    QColor faint = m_gridColor;
    faint.setAlpha(90);
    QColor labelBackground = m_bgColor;
    labelBackground.setAlpha(200);

    // Frequency grid and labels.
    const double freqSpan = m_maxFreq - m_minFreq;
    if (freqSpan > 0.0) {
        const double step = niceStep(freqSpan / 6.0);
        double frequency = std::ceil(m_minFreq / step) * step;
        for (int guard = 0; guard < 1000 && frequency <= m_maxFreq;
             ++guard, frequency += step) {
            const int x = frequencyToX(frequency);
            if (x < plot.left() || x > plot.right())
                continue;
            painter.setPen(grid);
            painter.drawLine(x, plot.top(), x, plot.bottom());

            const QString label = Spectrum::formatFrequency(frequency, 1000);
            const int textWidth = metrics.horizontalAdvance(label);
            QRect textRect(x - textWidth / 2 - 3,
                           plot.bottom() + 2,
                           textWidth + 6, metrics.height() + 2);
            if (textRect.left() < 2)
                textRect.moveLeft(2);
            if (textRect.right() > width() - 2)
                textRect.moveRight(width() - 2);
            painter.fillRect(textRect, labelBackground);
            painter.setPen(m_gridColor);
            painter.drawText(textRect, Qt::AlignCenter, label);
        }
    }

    // Amplitude grid and labels.
    if (ampSpan > 0.0) {
        double db = std::ceil(m_minDb / ampStep) * ampStep;
        for (int guard = 0; guard < 1000 && db <= m_maxDb;
             ++guard, db += ampStep) {
            const int y = dbToY(db);
            painter.setPen(grid);
            painter.drawLine(plot.left(), y, plot.right(), y);

            const QString label = QString::number(db, 'f', ampDecimals);
            const int textWidth = metrics.horizontalAdvance(label);
            const QRect textRect(plot.left() - textWidth - 6,
                                 y - metrics.height() / 2 - 1,
                                 textWidth + 4, metrics.height() + 2);
            painter.fillRect(textRect, labelBackground);
            painter.setPen(m_gridColor);
            painter.drawText(textRect, Qt::AlignRight | Qt::AlignVCenter,
                             label);
        }
    }

    // Plot border.
    painter.setPen(faint);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(plot.adjusted(0, 0, -1, -1));
}

void SpectrographView::paintPoints(QPainter &painter, const QRect &plot,
                                      bool explicitFrequencies,
                                      bool withHull) const
{
    const int bins = m_magnitudes.size();
    if (bins <= 0 || plot.isEmpty())
        return;

    const double binHz = (bins > 1 && m_nyquist > 0.0)
            ? m_nyquist / double(bins - 1) : 0.0;
    const double baseline = double(plot.bottom());
    const double radius = double(std::clamp(m_pointRadius, 1, 64));

    struct VisibleBin {
        double frequency;
        double magnitude;
        double db;
    };
    QVector<VisibleBin> visible;
    visible.reserve(bins);
    for (int i = 0; i < bins; ++i) {
        const double magnitude = m_magnitudes.at(i);
        if (!std::isfinite(magnitude) || magnitude <= 0.0)
            continue;
        const double frequency = explicitFrequencies
                ? m_frequencies.at(i) : double(i) * binHz;
        if (!std::isfinite(frequency))
            continue;
        const double db = magnitude > 1e-12
                ? 20.0 * std::log10(magnitude) : -120.0;
        // Points below the displayed amplitude floor are omitted rather than
        // clamped onto the bottom axis.
        if (db < m_minDb)
            continue;
        visible.append({frequency, magnitude, db});
    }
    if (visible.isEmpty())
        return;

    const double span = m_maxFreq - m_minFreq;
    const bool computeHull = withHull && span > 0.0 && m_gaussWidthHz > 0.0;
    QPolygonF fillPolygon;
    QVector<QPolygonF> outlineRuns;
    if (computeHull) {
        const double sigma = m_gaussWidthHz;
        // One sample per pixel is enough for smooth Gaussians; oversample only
        // when the configured sigma is narrow relative to the display span.
        const int minSamples = int(std::ceil(span / (sigma * 0.5))) + 1;
        const int samples = std::clamp(std::max(plot.width(), minSamples),
                                       2, 8192);
        QVector<double> sum(samples, 0.0);
        const double samplesPerHz = double(samples - 1) / span;
        const double sigmaSamples = sigma * samplesPerHz;
        if (sigmaSamples > 0.0) {
            // Truncated Gaussian kernel sampled once per update. Sampling the
            // kernel onto the integer sample grid avoids exp() and per-sample
            // interpolation in the bin loop.
            const int kernelRadius =
                    std::max(1, int(std::ceil(4.0 * sigmaSamples)));
            QVector<double> kernel(kernelRadius + 1);
            for (int k = 0; k <= kernelRadius; ++k) {
                const double d = double(k) / sigmaSamples;
                kernel[k] = std::exp(-0.5 * d * d);
            }
            const double reach = 4.0 * sigma;
            for (const VisibleBin &bin : visible) {
                if (bin.frequency < m_minFreq - reach
                        || bin.frequency > m_maxFreq + reach)
                    continue;
                const double weight = m_gaussPower
                        ? bin.magnitude * bin.magnitude : bin.magnitude;
                const int center = int(std::lround(
                        (bin.frequency - m_minFreq) * samplesPerHz));
                const int first = std::max(0, center - kernelRadius);
                const int last = std::min(samples - 1, center + kernelRadius);
                for (int s = first; s <= last; ++s)
                    sum[s] += weight * kernel[std::abs(s - center)];
            }
        }

        const double dbSpan = std::max(1e-9, m_maxDb - m_minDb);
        const int yTop = plot.top();
        const double yScale = double(std::max(1, plot.height() - 1)) / dbSpan;
        auto hullY = [&](double db) {
            const double clamped = std::clamp(db, m_minDb, m_maxDb);
            return double(yTop) + std::lround((m_maxDb - clamped) * yScale);
        };
        fillPolygon.reserve(samples + 2);
        fillPolygon.append(QPointF(double(plot.left()), baseline));
        QPolygonF currentRun;
        auto flushRun = [&]() {
            if (currentRun.isEmpty())
                return;
            outlineRuns.append(currentRun);
            currentRun.clear();
        };
        const double xSpan = double(plot.width() - 1) / double(samples - 1);
        for (int s = 0; s < samples; ++s) {
            const double x = double(plot.left()) + xSpan * double(s);
            const double value = sum.at(s);
            const double db = value > 1e-12
                    ? (m_gaussPower ? 10.0 : 20.0) * std::log10(value)
                    : -120.0;
            const double y = hullY(db);
            fillPolygon.append(QPointF(x, y));
            if (db >= m_minDb)
                currentRun.append(QPointF(x, y));
            else
                flushRun();
        }
        flushRun();
        fillPolygon.append(QPointF(double(plot.right()), baseline));
        if (outlineRuns.isEmpty())
            fillPolygon.clear();
    }

    painter.save();
    painter.setClipRect(plot);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Subtle fill of the summed Gaussian hull. The outline below covers the
    // edge, so skipping antialiasing on this large polygon is safe and faster.
    if (!fillPolygon.isEmpty()) {
        QColor fillColor = m_fgColor.lighter(120);
        fillColor.setAlpha(48);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fillColor);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.drawPolygon(fillPolygon);
        painter.setRenderHint(QPainter::Antialiasing, true);
    }

    // Individual bin points. Alpha opacity keeps overlapping points visible.
    QColor pointColor = m_fgColor;
    pointColor.setAlphaF(float(std::clamp(m_pointOpacity, 0.0, 1.0)));
    painter.setPen(Qt::NoPen);
    painter.setBrush(pointColor);
    for (const VisibleBin &bin : visible) {
        const int x = frequencyToX(bin.frequency);
        if (x < plot.left() || x > plot.right())
            continue;
        const double y = dbToY(std::min(bin.db, m_maxDb));
        painter.drawEllipse(QRectF(double(x) - radius, y - radius,
                                   radius * 2.0, radius * 2.0));
    }

    // Outline of the summed Gaussian hull. A 1px antialiased pen is
    // substantially cheaper than the earlier 1.5px stroke while keeping the
    // hull smooth at low resolutions.
    if (!outlineRuns.isEmpty()) {
        QColor outlineColor = m_fgColor.lighter(150);
        outlineColor.setAlpha(220);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(outlineColor, 1.0));
        painter.setBrush(Qt::NoBrush);
        for (const QPolygonF &run : outlineRuns) {
            if (run.size() >= 2)
                painter.drawPolyline(run);
            else if (run.size() == 1)
                painter.drawPoint(run.first());
        }
    }
    painter.restore();
}

void SpectrographView::paintExplicitSpectrum(QPainter &painter,
                                             const QRect &plot) const
{
    const int bins = m_magnitudes.size();
    if (bins <= 0 || m_frequencies.size() != bins || plot.isEmpty())
        return;

    struct Point {
        double frequency;
        double db;
    };
    QVector<Point> points;
    points.reserve(bins);
    for (int i = 0; i < bins; ++i) {
        const double frequency = m_frequencies.at(i);
        const double magnitude = m_magnitudes.at(i);
        if (!std::isfinite(frequency) || !std::isfinite(magnitude)
                || magnitude <= 0.0)
            continue;
        if (frequency < m_minFreq || frequency > m_maxFreq)
            continue;
        const double db = magnitude > 1e-12
                ? 20.0 * std::log10(magnitude) : -120.0;
        if (db < m_minDb)
            continue;
        points.append({frequency, db});
    }
    if (points.isEmpty())
        return;

    std::sort(points.begin(), points.end(),
              [](const Point &a, const Point &b) {
        return a.frequency < b.frequency;
    });
    QPolygonF line;
    line.reserve(points.size());
    for (const Point &point : points) {
        const int x = frequencyToX(point.frequency);
        if (x < plot.left() || x > plot.right())
            continue;
        line.append(QPointF(double(x), dbToY(point.db)));
    }
    if (line.isEmpty())
        return;

    const bool filled = m_renderMode == u"fill"_s
            || m_renderMode == u"stepfill"_s;
    const bool stepped = m_renderMode == u"step"_s
            || m_renderMode == u"stepfill"_s;
    QPolygonF drawLine = line;
    if (stepped) {
        drawLine.clear();
        drawLine.reserve(line.size() * 2);
        for (qsizetype i = 0; i < line.size(); ++i) {
            if (i > 0)
                drawLine.append(QPointF(line.at(i).x(), line.at(i - 1).y()));
            drawLine.append(line.at(i));
        }
    }

    painter.save();
    painter.setClipRect(plot);
    if (filled) {
        QPolygonF area;
        area.reserve(drawLine.size() + 2);
        area.append(QPointF(drawLine.first().x(), plot.bottom()));
        for (const QPointF &point : drawLine)
            area.append(point);
        area.append(QPointF(drawLine.last().x(), plot.bottom()));
        QColor fillColor = m_fgColor;
        fillColor.setAlpha(45);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fillColor);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.drawPolygon(area);
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(m_fgColor, 1.0));
    painter.setBrush(Qt::NoBrush);
    if (drawLine.size() > 1)
        painter.drawPolyline(drawLine);
    else
        painter.drawPoint(drawLine.first());
    painter.restore();
}

void SpectrographView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    ensureBackground();

    QPainter painter(this);
    painter.drawPixmap(0, 0, m_background);

    const QRect plot = plotRect();
    if (plot.isEmpty())
        return;

    QFont font = painter.font();
    font.setPixelSize(WidgetUi::pointsToPixels(this, 10));
    painter.setFont(font);
    const QFontMetrics metrics(font);

    // Spectrum curve. The view stores linear magnitudes; convert only the
    // points that are actually drawn to dB.
    const int bins = m_magnitudes.size();
    const bool explicitFrequencies = !m_frequencies.isEmpty()
            && m_frequencies.size() == bins;
    if (m_renderMode == u"points"_s
            || m_renderMode == u"gaussianhull"_s) {
        paintPoints(painter, plot, explicitFrequencies,
                    m_renderMode == u"gaussianhull"_s);
    } else if (explicitFrequencies) {
        paintExplicitSpectrum(painter, plot);
    } else if (bins > 1 && m_nyquist > 0.0) {
        const double binCount = bins - 1;
        const double minBin = std::clamp(
                    m_minFreq / m_nyquist * binCount, 0.0, binCount);
        const double maxBin = std::clamp(
                    m_maxFreq / m_nyquist * binCount, 0.0, binCount);
        if (maxBin > minBin) {
            const int plotW = std::max(1, plot.width());
            const double binsPerPixel = (maxBin - minBin)
                    / double(std::max(1, plotW - 1));
            // When several bins share a pixel column, keep the loudest bin of
            // that column, like the Graph widget's spectrum. The point keeps
            // the bin's frequency, so line/fill connect bin centres instead of
            // producing a staircase.
            const int step = std::max(1, int(std::lround(binsPerPixel)));
            const int firstBin = std::max(0, int(std::floor(minBin)));
            const int lastBin = std::min(bins - 1, int(std::ceil(maxBin)));
            QPolygonF points;
            points.reserve((lastBin - firstBin) / step + 2);
            for (int first = firstBin; first <= lastBin; first += step) {
                const int end = std::min(first + step, lastBin + 1);
                int bestBin = first;
                double best = m_magnitudes.at(first);
                for (int bin = first + 1; bin < end; ++bin) {
                    const double magnitude = m_magnitudes.at(bin);
                    if (magnitude > best) {
                        best = magnitude;
                        bestBin = bin;
                    }
                }
                const int x = frequencyToX(
                            double(bestBin) / binCount * m_nyquist);
                if (x < plot.left() || x > plot.right())
                    continue;
                const double db = best > 1e-12
                        ? 20.0 * std::log10(best) : -120.0;
                points.append(QPointF(x, dbToY(db)));
            }

            if (points.size() > 1) {
                painter.save();
                painter.setClipRect(plot);

                const bool filled = m_renderMode == u"fill"_s
                        || m_renderMode == u"stepfill"_s;
                const bool stepped = m_renderMode == u"step"_s
                        || m_renderMode == u"stepfill"_s;

                if (filled) {
                    QColor fillColor = m_fgColor;
                    fillColor.setAlpha(45);
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(fillColor);
                    // One non-antialiased polygon under the curve (or under
                    // the stepped outline). Drawing the fill as one scanline
                    // polygon is far cheaper than hundreds of translucent
                    // one-pixel-wide rectangles, which each cost a separate
                    // alpha-blended raster pass (about 11 ms per frame for a
                    // noisy 450-column spectrum). Antialiasing stays off for
                    // the fill: the outline below covers the edge and a
                    // spiky antialiased polygon is an order of magnitude
                    // slower.
                    //
                    // Only the fill polygon is decimated. When the visible
                    // points are denser than one per pixel column, keep the
                    // highest point of each group in the fill so peaks are
                    // preserved. The outline above still uses every point.
                    // The stride drops to 1 when magnified (panel zoom
                    // enlarges plot.width(), frequency zoom reduces the
                    // visible point count) or when decimation is disabled.
                    QPolygonF decimated;
                    const QPolygonF *fillCurve = &points;
                    if (m_decimate) {
                        const int columns = std::max(1, plot.width());
                        const qsizetype stride = std::max(
                                    qsizetype(1),
                                    qsizetype(std::ceil(
                                        double(points.size())
                                        / double(columns))));
                        if (stride > 1) {
                            decimated.reserve(points.size() / stride + 2);
                            for (qsizetype i = 0; i < points.size();
                                 i += stride) {
                                qsizetype best = i;
                                const qsizetype end =
                                        std::min(i + stride, points.size());
                                for (qsizetype j = i + 1; j < end; ++j) {
                                    if (points.at(j).y()
                                            < points.at(best).y()) {
                                        best = j;
                                    }
                                }
                                decimated.append(points.at(best));
                            }
                            if (decimated.last().x()
                                    != points.last().x()) {
                                decimated.append(points.last());
                            }
                            fillCurve = &decimated;
                        }
                    }

                    QPolygonF area;
                    area.reserve(fillCurve->size() + 4);
                    area.append(QPointF(fillCurve->first().x(),
                                        plot.bottom()));
                    for (qsizetype i = 0; i < fillCurve->size(); ++i) {
                        area.append(fillCurve->at(i));
                        if (stepped && i + 1 < fillCurve->size()) {
                            area.append(QPointF(fillCurve->at(i + 1).x(),
                                                fillCurve->at(i).y()));
                        }
                    }
                    area.append(QPointF(fillCurve->last().x(),
                                        plot.bottom()));
                    painter.setRenderHint(QPainter::Antialiasing, false);
                    painter.drawPolygon(area);
                }

                painter.setRenderHint(QPainter::Antialiasing, true);
                // Keep the width at 1.0: with antialiasing, a pen wider than
                // one pixel makes Qt stroke the polyline into a filled polygon
                // and antialias the whole shape. That is dramatically slower
                // for a dense spectrum curve than the fast one-pixel AA line
                // rasterizer (measured roughly 50x).
                painter.setPen(QPen(m_fgColor, 1.0));
                painter.setBrush(Qt::NoBrush);
                if (stepped) {
                    QPolygonF step;
                    step.reserve(points.size() * 2);
                    for (qsizetype i = 0; i < points.size(); ++i) {
                        if (i > 0)
                            step.append(QPointF(points.at(i).x(),
                                                points.at(i - 1).y()));
                        step.append(points.at(i));
                    }
                    painter.drawPolyline(step);
                } else {
                    painter.drawPolyline(points);
                }
                painter.restore();
            }
        }
    }

    // Peak marker.
    if (m_hasPeak) {
        const int x = frequencyToX(m_peakFrequency);
        if (x >= plot.left() && x <= plot.right()) {
            const QColor peak = peakColor();
            painter.setPen(QPen(peak, 1, Qt::DashLine));
            painter.drawLine(x, plot.top(), x, plot.bottom());

            const QString text =
                    Spectrum::formatFrequency(m_peakFrequency)
                    + u" ("_s
                    + Spectrum::noteLabel(m_peakFrequency, m_a4)
                    + u")"_s;
            const int textWidth = metrics.horizontalAdvance(text);
            int textX = x + 7;
            if (textX + textWidth + 8 > plot.right())
                textX = x - textWidth - 10;
            textX = std::max(plot.left() + 2, textX);
            const QRect textRect(textX - 4, plot.top() + 3,
                                 textWidth + 8, metrics.height() + 2);
            QColor background = m_bgColor;
            background.setAlpha(210);
            painter.fillRect(textRect, background);
            painter.setPen(peak);
            painter.drawText(textRect, Qt::AlignCenter, text);
        }
    }

}

void SpectrographView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setFocus(Qt::MouseFocusReason);
        m_pressed = true;
        m_panning = false;
        m_peakDelayFired = false;
        m_pressPos = event->position().toPoint();
        m_currentPos = m_pressPos;
        m_pressMinFreq = m_minFreq;
        m_pressMaxFreq = m_maxFreq;
        m_pressMinDb = m_minDb;
        m_pressMaxDb = m_maxDb;
        // Delay the peak until it is clear that this is not the start of a
        // drag. A drag is the more common gesture.
        m_peakDelayTimer->start();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void SpectrographView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_pressed && (event->buttons() & Qt::LeftButton)) {
        const QPoint position = event->position().toPoint();
        m_currentPos = position;
        if (!m_panning
                && (position - m_pressPos).manhattanLength()
                        > QApplication::startDragDistance()) {
            m_panning = true;
            m_peakDelayFired = false;
            m_peakDelayTimer->stop();
            m_hasPeak = false;
            setCursor(Qt::ClosedHandCursor);
            emit pointerCancelled();
        }
        if (m_panning) {
            dragPan(position - m_pressPos);
            event->accept();
            return;
        }
        if (m_peakDelayFired) {
            const bool valid = plotContains(position);
            emit pointerMoved(valid ? frequencyAtX(position.x()) : 0.0,
                              valid);
        }
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void SpectrographView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_pressed) {
        m_peakDelayTimer->stop();
        m_pressed = false;
        m_panning = false;
        m_peakDelayFired = false;
        unsetCursor();
        emit pointerReleased();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void SpectrographView::showDelayedPeak()
{
    if (!m_pressed || m_panning)
        return;
    m_peakDelayFired = true;
    const bool valid = plotContains(m_currentPos);
    emit pointerMoved(valid ? frequencyAtX(m_currentPos.x()) : 0.0, valid);
}

void SpectrographView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton
            && plotContains(event->position().toPoint())) {
        m_peakDelayTimer->stop();
        m_peakDelayFired = false;
        resetView();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void SpectrographView::wheelEvent(QWheelEvent *event)
{
    const int rawY = event->angleDelta().y();
    const int rawX = event->angleDelta().x();
    if (rawY == 0 && rawX == 0) {
        event->ignore();
        return;
    }

    const Qt::KeyboardModifiers modifiers = event->modifiers();
    const bool shift = modifiers & Qt::ShiftModifier;
    const QPoint position = event->position().toPoint();

    if ((modifiers & Qt::ControlModifier)
            && !(modifiers & (Qt::AltModifier | Qt::MetaModifier))) {
        // A touchpad can report both axes at once; the larger motion wins.
        const bool horizontal = std::abs(rawX) > std::abs(rawY);
        const double steps = (horizontal ? rawX : rawY) / 120.0;
        if (horizontal || shift) {
            // Ctrl+horizontal scroll (or Ctrl+Shift+scroll with a wheel
            // mouse) zooms the amplitude axis.
            const double anchor = plotContains(position)
                    ? dbAtY(position.y()) : (m_minDb + m_maxDb) * 0.5;
            zoomAmplitude(std::pow(1.25, steps), anchor);
        } else {
            // Ctrl+scroll zooms the frequency axis.
            const double anchor = plotContains(position)
                    ? frequencyAtX(position.x()) : (m_minFreq + m_maxFreq) * 0.5;
            zoomFrequency(std::pow(1.25, steps), anchor);
        }
        event->accept();
        return;
    }

    int deltaY = rawY;
    int deltaX = rawX;
    // Shift+wheel is the mouse equivalent of a horizontal scroll, so that the
    // y axis is reachable without a touchpad. Shift+wheel up scrolls left,
    // like other applications.
    if (shift && deltaX == 0) {
        deltaX = -deltaY;
        deltaY = 0;
    }

    // Settings/Widgets "Invert vertical scrolling" (on by default): scrolling
    // up pans the view up. Turned off, the wheel drags the canvas instead.
    // Horizontal scrolling pans left.
    const double vertical =
            QuteWidget::invertVerticalScroll() ? 1.0 : -1.0;
    if (deltaY != 0)
        panAmplitude(vertical * 0.1 * deltaY / 120.0);
    if (deltaX != 0)
        panFrequency(-0.1 * deltaX / 120.0);
    event->accept();
}

bool SpectrographView::event(QEvent *event)
{
    // Claim Ctrl++ / Ctrl+- when focused so the application-wide editor font
    // zoom shortcut does not steal them from the Spectrograph's amplitude
    // zoom. Panel zoom now uses Ctrl+Alt, so there is no conflict there.
    if (event->type() == QEvent::ShortcutOverride && hasFocus()) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers mods = keyEvent->modifiers();
        const bool ctrl = mods & Qt::ControlModifier;
        const bool altMeta = mods & (Qt::AltModifier | Qt::MetaModifier);
        if (ctrl && !altMeta) {
            switch (keyEvent->key()) {
            case Qt::Key_Plus:
            case Qt::Key_Equal:
            case Qt::Key_Minus:
            case Qt::Key_Underscore:
                keyEvent->accept();
                return true;
            default:
                break;
            }
        }
    }
    return QWidget::event(event);
}

void SpectrographView::keyPressEvent(QKeyEvent *event)
{
    // Leave Ctrl+Alt combinations for the widget panel (and do not treat
    // physical Control as the widget-local Ctrl on macOS).
    if (event->modifiers() & (Qt::AltModifier | Qt::MetaModifier)) {
        QWidget::keyPressEvent(event);
        return;
    }
    const bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
    const double centerFreq = (m_minFreq + m_maxFreq) * 0.5;
    const double centerDb = (m_minDb + m_maxDb) * 0.5;
    const bool xZoomed = (m_maxFreq - m_minFreq)
            < (m_fullMaxFreq - m_fullMinFreq) - 1e-9;
    const bool yZoomed = (m_maxDb - m_minDb)
            < (m_fullMaxDb - m_fullMinDb) - 1e-9;

    switch (event->key()) {
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        if (ctrl)
            zoomAmplitude(1.25, centerDb);
        else
            zoomFrequency(1.25, centerFreq);
        event->accept();
        return;
    case Qt::Key_Minus:
    case Qt::Key_Underscore:
        if (ctrl)
            zoomAmplitude(1.0 / 1.25, centerDb);
        else
            zoomFrequency(1.0 / 1.25, centerFreq);
        event->accept();
        return;
    case Qt::Key_Left:
        if (!ctrl && xZoomed) {
            panFrequency(-0.1);
            event->accept();
            return;
        }
        break;
    case Qt::Key_Right:
        if (!ctrl && xZoomed) {
            panFrequency(0.1);
            event->accept();
            return;
        }
        break;
    case Qt::Key_Up:
        if (!ctrl && yZoomed) {
            panAmplitude(0.1);
            event->accept();
            return;
        }
        break;
    case Qt::Key_Down:
        if (!ctrl && yZoomed) {
            panAmplitude(-0.1);
            event->accept();
            return;
        }
        break;
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

void SpectrographView::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
}

void SpectrographView::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
}

void SpectrographView::hideEvent(QHideEvent *event)
{
    if (m_pressed) {
        m_peakDelayTimer->stop();
        m_pressed = false;
        m_panning = false;
        m_peakDelayFired = false;
        unsetCursor();
        emit pointerReleased();
    }
    QWidget::hideEvent(event);
}

// ---------------------------------------------------------------------------
// QuteSpectrograph
// ---------------------------------------------------------------------------

QuteSpectrograph::QuteSpectrograph(QWidget *parent) : QuteWidget(parent)
{
    m_view = new SpectrographView(this);
    m_widget = m_view;
    m_view->show();
    m_view->setContextMenuPolicy(Qt::NoContextMenu);
    // The view itself takes keyboard focus for zoom/pan shortcuts; the widget
    // container stays focusless.
    m_view->setFocusPolicy(Qt::StrongFocus);

    setProperty("CSQT_fftsize", 2048);
    setProperty("CSQT_updatefreq", 20);
    setProperty("CSQT_windowtype", u"hann"_s);
    setProperty("CSQT_beta", 8.6);
    setProperty("CSQT_minfreq", 0.0);
    setProperty("CSQT_maxfreq", 0.0);
    setProperty("CSQT_minamp", -90.0);
    setProperty("CSQT_maxamp", 0.0);
    setProperty("CSQT_rendermode", u"fill"_s);
    setProperty("CSQT_source", u"audio"_s);
    setProperty("CSQT_userealfreqs", true);
    setProperty("CSQT_decimate", true);
    setProperty("CSQT_pointsize", 3.0);
    setProperty("CSQT_pointopacity", 0.95);
    setProperty("CSQT_gausswidth", 25.0);
    setProperty("CSQT_gausspower", false);
    setProperty("CSQT_peakchannel", QString());
    setProperty("CSQT_bgcolor", QColor("#101010"));
    setProperty("CSQT_foreground", QColor("#40ff40"));
    setProperty("CSQT_gridcolor", QColor("#ffff7f"));
    setProperty("CSQT_value", 0.0);

    // Updates are driven by WidgetLayout::updateData(); the elapsed-time
    // credit limits them to the configured update frequency.
    m_updateClock.start();
    m_updateCreditMs = m_period * 1000.0;

    connect(m_view, &SpectrographView::pointerMoved,
            this, &QuteSpectrograph::onPointerMoved);
    connect(m_view, &SpectrographView::pointerCancelled,
            this, &QuteSpectrograph::onPointerCancelled);
    connect(m_view, &SpectrographView::pointerReleased,
            this, &QuteSpectrograph::onPointerReleased);
    connect(this, &QuteWidget::deleteThisWidget, this,
            [this](QuteWidget *) { releaseMonitor(); });

    rebuildWindow();
}

QuteSpectrograph::~QuteSpectrograph() = default;

QuteWidgetType QuteSpectrograph::getWidgetTypeID()
{
    return QuteWidgetType::SPECTROGRAPH;
}

QString QuteSpectrograph::getWidgetType()
{
    return u"BSBSpectrograph"_s;
}

QString QuteSpectrograph::getWidgetXmlText()
{
    xmlText.clear();
    QXmlStreamWriter writer(&xmlText);
    createXmlWriter(writer);
    writer.writeTextElement(u"fftsize"_s, QString::number(m_fftSize));
    writer.writeTextElement(u"updatefreq"_s, QString::number(m_updateFreq));
    writer.writeTextElement(u"windowtype"_s,
                            Spectrum::windowTypeName(m_windowType));
    writer.writeTextElement(u"beta"_s, QString::number(m_beta, 'g', 12));
    writer.writeTextElement(u"minfreq"_s,
                            QString::number(m_minFreq, 'g', 12));
    writer.writeTextElement(u"maxfreq"_s,
                            QString::number(m_maxFreq, 'g', 12));
    writer.writeTextElement(u"minamp"_s,
                            QString::number(m_minAmp, 'g', 12));
    writer.writeTextElement(u"maxamp"_s,
                            QString::number(m_maxAmp, 'g', 12));
    writer.writeTextElement(u"rendermode"_s, m_renderMode);
    writer.writeTextElement(u"source"_s, m_source);
    writer.writeTextElement(u"userealfreqs"_s,
                            m_useRealFreqs ? u"true"_s : u"false"_s);
    writer.writeTextElement(u"decimate"_s,
                            m_decimate ? u"true"_s : u"false"_s);
    writer.writeTextElement(u"pointsize"_s,
                            WidgetUi::formatPoints(m_pointRadiusPoints, 2));
    writer.writeTextElement(u"pointopacity"_s,
                            QString::number(m_pointOpacity, 'g', 12));
    writer.writeTextElement(u"gausswidth"_s,
                            QString::number(m_gaussWidth, 'g', 12));
    writer.writeTextElement(u"gausspower"_s,
                            m_gaussPower ? u"true"_s : u"false"_s);
    writer.writeTextElement(u"peakchannel"_s, m_peakChannel);
    writeColorElement(writer, u"bgcolor"_s, m_bgColor);
    writeColorElement(writer, u"foreground"_s, m_fgColor);
    writeColorElement(writer, u"gridcolor"_s, m_gridColor);
    writer.writeEndElement();
    return xmlText;
}

void QuteSpectrograph::setCsoundUserData(CsoundUserData *ud)
{
    CsoundUserData *old = m_csoundUserData;
    if (old == ud) {
        updateMonitor();
        syncViewSettings();
        return;
    }

    QuteWidget::setCsoundUserData(ud);
    if (m_monitor != nullptr && old != nullptr && old->csEngine != nullptr)
        old->csEngine->releaseAudioMonitor(m_monitor);
    m_monitor = nullptr;
    m_activeMonitorName.clear();
    m_activePvsName.clear();
    m_pvsFrameData.clear();
    m_pvsFftSize = 0;
    m_pvsFormat = -1;
    m_pvsFrameCount = 0;
    m_pvsFrameValid = false;
    m_wasRunning = false;
    m_mousePressed = false;
    m_pointerValid = false;
    if (m_view != nullptr) {
        m_view->cancelPress();
        m_view->setPeakFrequency(0.0, false);
        m_view->clear();
    }
    updateMonitor();
    if (!m_mousePressed)
        writePeakChannel(-1.0);
    syncViewSettings();
}

void QuteSpectrograph::updateMonitor()
{
    if (m_csoundUserData == nullptr || m_csoundUserData->csEngine == nullptr) {
        releaseMonitor();
        m_activeMonitorName.clear();
        m_activePvsName.clear();
        return;
    }

    const QString name = m_channel.trimmed();
    if (m_source == u"pvs"_s) {
        releaseMonitor();
        m_activeMonitorName.clear();
        if (name != m_activePvsName) {
            m_activePvsName = name;
            clearSpectrum();
        }
        return;
    }
    m_activePvsName.clear();
    if (name == m_activeMonitorName)
        return;

    releaseMonitor();
    m_activeMonitorName = name;
    if (!name.isEmpty())
        m_monitor = m_csoundUserData->csEngine->acquireAudioMonitor(name);
    clearSpectrum();
}

void QuteSpectrograph::releaseMonitor()
{
    if (m_monitor != nullptr && m_csoundUserData != nullptr
            && m_csoundUserData->csEngine != nullptr)
        m_csoundUserData->csEngine->releaseAudioMonitor(m_monitor);
    m_monitor = nullptr;
}

void QuteSpectrograph::updatePvsData()
{
    if (m_csoundUserData == nullptr || m_csoundUserData->csound == nullptr)
        return;
    const QString name = m_channel.trimmed();
    if (name.isEmpty()) {
        if (m_pvsFrameValid) {
            m_pvsFrameValid = false;
            clearSpectrum();
        }
        return;
    }

    CSOUND *cs = m_csoundUserData->csound;
    const QByteArray channel = name.toUtf8();
    void *rawChannel = nullptr;
    if (csoundGetChannelPtr(cs, &rawChannel, channel.constData(),
                            CSOUND_PVS_CHANNEL | CSOUND_OUTPUT_CHANNEL)
                != CSOUND_SUCCESS
            || rawChannel == nullptr) {
        if (m_pvsFrameValid) {
            m_pvsFrameValid = false;
            clearSpectrum();
        }
        return;
    }
    auto *pvs = reinterpret_cast<PVSDAT *>(rawChannel);

    // Read the frame metadata under the channel lock. The raw frame copy
    // happens in a second locked step once our buffer has been sized, so no
    // allocation occurs while Csound's channel spinlock is held.
    csoundLockChannel(cs, channel.constData());
    const int32_t format = csoundPvsDataFormat(pvs);
    const int32_t fftSize = csoundPvsDataFFTSize(pvs);
    const uint32_t frameCount = csoundPvsDataFramecount(pvs);
    const bool supportedFormat = format == PVS_AMP_FREQ
            || format == PVS_AMP_PHASE;
    const bool ready = supportedFormat && fftSize >= 2
            && fftSize <= (1 << 20)
            && csoundGetPvsData(pvs) != nullptr;
    csoundUnlockChannel(cs, channel.constData());

    if (!ready) {
        if (m_pvsFrameValid) {
            m_pvsFrameValid = false;
            clearSpectrum();
        }
        return;
    }
    if (m_pvsFrameValid && frameCount == m_pvsFrameCount
            && fftSize == m_pvsFftSize && format == m_pvsFormat)
        return;

    const int frameValues = fftSize + 2;
    if (m_pvsFrameData.size() < frameValues)
        m_pvsFrameData.resize(frameValues);

    bool copied = false;
    csoundLockChannel(cs, channel.constData());
    const auto *frame = csoundGetPvsData(pvs);
    const bool stillMatches = frame != nullptr
            && csoundPvsDataFFTSize(pvs) == fftSize
            && csoundPvsDataFormat(pvs) == format;
    if (stillMatches) {
        for (int i = 0; i < frameValues; ++i)
            m_pvsFrameData[i] = static_cast<float>(frame[i]);
        copied = true;
    }
    csoundUnlockChannel(cs, channel.constData());
    if (!copied)
        return;

    const int bins = fftSize / 2 + 1;
    QVector<double> &magnitudes = m_view->spectrumBuffer();
    magnitudes.resize(bins);
    QVector<double> &frequencies = m_view->frequencyBuffer();
    const bool useRealFrequencies = m_useRealFreqs
            && format == PVS_AMP_FREQ;
    if (useRealFrequencies)
        frequencies.resize(bins);
    else
        frequencies.clear();

    for (int k = 0; k < bins; ++k) {
        const double amplitude = double(m_pvsFrameData.at(2 * k));
        magnitudes[k] = std::isfinite(amplitude)
                ? std::abs(amplitude) : 0.0;
        if (useRealFrequencies)
            frequencies[k] = double(m_pvsFrameData.at(2 * k + 1));
    }

    m_pvsFftSize = fftSize;
    m_pvsFormat = format;
    m_pvsFrameCount = frameCount;
    m_pvsFrameValid = true;

    const double nyq = nyquist();
    m_view->spectrumUpdated(nyq);
    const double fullMin = std::clamp(m_minFreq, 0.0, nyq);
    double fullMax = effectiveMaxFreq();
    if (fullMax <= fullMin)
        m_view->setFrequencyBounds(0.0, nyq);
    else
        m_view->setFrequencyBounds(fullMin, fullMax);

    if (m_mousePressed)
        updatePeakFromPointer();
}

void QuteSpectrograph::writePeakChannel(double value)
{
    if (m_peakChannel.isEmpty() || m_csoundUserData == nullptr
            || m_csoundUserData->csound == nullptr)
        return;
    if (m_csoundUserData->csEngine != nullptr
            && !m_csoundUserData->csEngine->isRunning())
        return;

    // Resolve the channel on every write. A new CSOUND instance is created for
    // each run, so a cached pointer could refer to a destroyed instance.
    cs_float *ptr = nullptr;
    const QByteArray channel = m_peakChannel.toUtf8();
    if (csoundGetChannelPtr(
                m_csoundUserData->csound,
                reinterpret_cast<void **>(&ptr),
                channel.constData(),
                CSOUND_INPUT_CHANNEL | CSOUND_CONTROL_CHANNEL) == 0
            && ptr != nullptr) {
        *ptr = cs_float(value);
    }
}

void QuteSpectrograph::rebuildWindow()
{
    m_window = Spectrum::makeWindow(m_windowType, m_fftSize, m_beta);
}

void QuteSpectrograph::clearSpectrum()
{
    m_pvsFrameValid = false;
    m_pvsFrameCount = 0;
    m_pvsFftSize = 0;
    m_pvsFormat = -1;
    m_view->clear();
    if (m_mousePressed)
        updatePeakFromPointer();
    else
        writePeakChannel(-1.0);
}

void QuteSpectrograph::updateTimerInterval()
{
    if (m_updateClock.isValid())
        m_updateClock.restart();
    m_updateCreditMs = 0.0;
}

int QuteSpectrograph::clampFftSize(int value)
{
    static const int allowed[] = {512, 1024, 2048, 4096, 8192};
    int best = allowed[0];
    for (int candidate : allowed) {
        if (std::abs(candidate - value) < std::abs(best - value))
            best = candidate;
    }
    return best;
}

void QuteSpectrograph::applyInternalProperties()
{
    QuteWidget::applyInternalProperties();

    QString source = property("CSQT_source").toString().trimmed().toLower();
    if (source != u"pvs"_s)
        source = u"audio"_s;
    const bool sourceChanged = source != m_source;
    m_source = source;
    setProperty("CSQT_source", m_source);

    const QVariant useRealValue = property("CSQT_userealfreqs");
    const bool useRealFrequencies = useRealValue.isValid()
            ? useRealValue.toBool() : true;
    const bool useRealChanged = useRealFrequencies != m_useRealFreqs;
    m_useRealFreqs = useRealFrequencies;
    setProperty("CSQT_userealfreqs", m_useRealFreqs);

    const QVariant decimateValue = property("CSQT_decimate");
    m_decimate = decimateValue.isValid() ? decimateValue.toBool() : true;
    setProperty("CSQT_decimate", m_decimate);

    if (sourceChanged || useRealChanged) {
        if (sourceChanged)
            m_activePvsName.clear();
        clearSpectrum();
    }

    double pointRadius = property("CSQT_pointsize").toDouble();
    if (!std::isfinite(pointRadius) || pointRadius <= 0.0)
        pointRadius = 3.0;
    pointRadius = std::clamp(pointRadius, 0.5, 32.0);
    m_pointRadiusPoints = pointRadius;
    setProperty("CSQT_pointsize", m_pointRadiusPoints);

    double pointOpacity = property("CSQT_pointopacity").toDouble();
    if (!std::isfinite(pointOpacity))
        pointOpacity = 0.95;
    pointOpacity = std::clamp(pointOpacity, 0.0, 1.0);
    m_pointOpacity = pointOpacity;
    setProperty("CSQT_pointopacity", m_pointOpacity);

    double gaussWidth = property("CSQT_gausswidth").toDouble();
    if (!std::isfinite(gaussWidth) || gaussWidth <= 0.0)
        gaussWidth = 25.0;
    const double nyquistValue = std::max(1.0, sampleRate() * 0.5);
    gaussWidth = std::clamp(gaussWidth, 0.5, nyquistValue);
    m_gaussWidth = gaussWidth;
    setProperty("CSQT_gausswidth", m_gaussWidth);

    const QVariant gaussPowerValue = property("CSQT_gausspower");
    m_gaussPower = gaussPowerValue.isValid() ? gaussPowerValue.toBool() : false;
    setProperty("CSQT_gausspower", m_gaussPower);

    const int fftSize =
            clampFftSize(property("CSQT_fftsize").toInt());
    if (fftSize != m_fftSize) {
        m_fftSize = fftSize;
        rebuildWindow();
        clearSpectrum();
    }
    setProperty("CSQT_fftsize", m_fftSize);

    double updateFreqValue = property("CSQT_updatefreq").toDouble();
    if (!std::isfinite(updateFreqValue))
        updateFreqValue = 20.0;
    int updateFreq = int(std::lround(updateFreqValue));
    updateFreq = std::clamp(updateFreq, 1, 30);
    if (updateFreq != m_updateFreq) {
        m_updateFreq = updateFreq;
        m_period = 1.0 / double(m_updateFreq);
        updateTimerInterval();
    }
    setProperty("CSQT_updatefreq", m_updateFreq);

    const Spectrum::WindowType windowType =
            Spectrum::windowTypeFromName(
                property("CSQT_windowtype").toString());
    double beta = property("CSQT_beta").toDouble();
    if (!std::isfinite(beta))
        beta = 8.6;
    beta = std::clamp(beta, 0.0, 20.0);
    if (windowType != m_windowType || !qFuzzyCompare(beta, m_beta)) {
        m_windowType = windowType;
        m_beta = beta;
        rebuildWindow();
        clearSpectrum();
    }
    setProperty("CSQT_windowtype",
                Spectrum::windowTypeName(m_windowType));
    setProperty("CSQT_beta", m_beta);

    const double sr = sampleRate();
    const double nyq = std::max(1.0, sr * 0.5);
    double minFreq = property("CSQT_minfreq").toDouble();
    if (!std::isfinite(minFreq))
        minFreq = 0.0;
    minFreq = std::clamp(minFreq, 0.0, nyq);
    double maxFreq = property("CSQT_maxfreq").toDouble();
    if (!std::isfinite(maxFreq))
        maxFreq = 0.0;
    if (maxFreq > 0.0)
        maxFreq = std::clamp(maxFreq, 0.0, nyq);
    if (maxFreq > 0.0 && maxFreq <= minFreq)
        maxFreq = 0.0;
    m_minFreq = minFreq;
    m_maxFreq = maxFreq;
    setProperty("CSQT_minfreq", m_minFreq);
    setProperty("CSQT_maxfreq", m_maxFreq);

    double minAmp = property("CSQT_minamp").toDouble();
    if (!std::isfinite(minAmp))
        minAmp = -90.0;
    minAmp = std::clamp(minAmp, -200.0, 0.0);
    double maxAmp = property("CSQT_maxamp").toDouble();
    if (!std::isfinite(maxAmp))
        maxAmp = 0.0;
    maxAmp = std::clamp(maxAmp, -200.0, 0.0);
    if (maxAmp <= minAmp)
        maxAmp = std::min(0.0, minAmp + 1.0);
    if (maxAmp <= minAmp)
        minAmp = maxAmp - 1.0;
    m_minAmp = minAmp;
    m_maxAmp = maxAmp;
    setProperty("CSQT_minamp", m_minAmp);
    setProperty("CSQT_maxamp", m_maxAmp);

    QString renderMode = SpectrographView::canonicalRenderMode(
                property("CSQT_rendermode").toString());
    const bool realFrequencies = m_source == u"pvs"_s && m_useRealFreqs;
    const QStringList allowedRenderModes =
            renderModesForRealFrequencies(realFrequencies);
    if (!allowedRenderModes.contains(renderMode))
        renderMode = realFrequencies ? u"points"_s : u"fill"_s;
    m_renderMode = renderMode;
    setProperty("CSQT_rendermode", m_renderMode);

    m_bgColor = WidgetUi::colorFromProperty(property("CSQT_bgcolor"),
                                  QColor("#101010"));
    m_fgColor = WidgetUi::colorFromProperty(property("CSQT_foreground"),
                                  QColor("#40ff40"));
    m_gridColor = WidgetUi::colorFromProperty(property("CSQT_gridcolor"),
                                    QColor("#ffff7f"));
    setProperty("CSQT_bgcolor", m_bgColor);
    setProperty("CSQT_foreground", m_fgColor);
    setProperty("CSQT_gridcolor", m_gridColor);

    const QString peakChannel =
            property("CSQT_peakchannel").toString().trimmed();
    if (peakChannel != m_peakChannel) {
        m_peakChannel = peakChannel;
        if (!m_mousePressed)
            writePeakChannel(-1.0);
    }
    setProperty("CSQT_peakchannel", m_peakChannel);

    updateMonitor();
    syncViewSettings();
    if (m_mousePressed)
        updatePeakFromPointer();
}

bool QuteSpectrograph::applyProperty(const QString &name)
{
    if (name == u"CSQT_fftsize"_s
            || name == u"CSQT_updatefreq"_s
            || name == u"CSQT_windowtype"_s
            || name == u"CSQT_beta"_s
            || name == u"CSQT_minfreq"_s
            || name == u"CSQT_maxfreq"_s
            || name == u"CSQT_minamp"_s
            || name == u"CSQT_maxamp"_s
            || name == u"CSQT_rendermode"_s
            || name == u"CSQT_source"_s
            || name == u"CSQT_userealfreqs"_s
            || name == u"CSQT_decimate"_s
            || name == u"CSQT_pointsize"_s
            || name == u"CSQT_pointopacity"_s
            || name == u"CSQT_gausswidth"_s
            || name == u"CSQT_gausspower"_s
            || name == u"CSQT_bgcolor"_s
            || name == u"CSQT_foreground"_s
            || name == u"CSQT_gridcolor"_s
            || name == u"CSQT_peakchannel"_s) {
        applyInternalProperties();
        return true;
    }
    if (name == u"CSQT_objectName"_s) {
        QuteWidget::applyProperty(name);
        updateMonitor();
        return true;
    }
    return QuteWidget::applyProperty(name);
}

void QuteSpectrograph::setWidgetEnabled(bool enabled)
{
    QuteWidget::setWidgetEnabled(enabled);
    if (m_view == nullptr)
        return;
    m_view->setEnabled(enabled);
    if (enabled) {
        if (m_view->graphicsEffect() != nullptr)
            m_view->setGraphicsEffect(nullptr);
    } else {
        m_view->cancelPress();
        if (m_mousePressed)
            onPointerReleased();
        if (m_view->graphicsEffect() == nullptr) {
            auto *effect = new QGraphicsOpacityEffect(m_view);
            effect->setOpacity(0.35);
            m_view->setGraphicsEffect(effect);
        }
    }
}

double QuteSpectrograph::sampleRate() const
{
    if (m_csoundUserData != nullptr && m_csoundUserData->sampleRate > 0)
        return double(m_csoundUserData->sampleRate);
    return 48000.0;
}

double QuteSpectrograph::tuningA4() const
{
    if (m_csoundUserData != nullptr && m_csoundUserData->csound != nullptr) {
        const double a4 = double(csoundGetA4(m_csoundUserData->csound));
        if (std::isfinite(a4) && a4 > 0.0)
            return a4;
    }
    return 440.0;
}

double QuteSpectrograph::nyquist() const
{
    return std::max(1.0, sampleRate() * 0.5);
}

double QuteSpectrograph::effectiveMaxFreq() const
{
    const double nyq = nyquist();
    return m_maxFreq > 0.0 ? std::min(m_maxFreq, nyq) : nyq;
}

void QuteSpectrograph::syncViewSettings()
{
    const double nyq = nyquist();

    m_view->setColors(m_bgColor, m_fgColor);
    m_view->setGridColor(m_gridColor);
    m_view->setAmplitudeRange(m_minAmp, m_maxAmp);
    m_view->setRenderMode(m_renderMode);
    m_view->setDecimate(m_decimate);
    m_view->setPointRadius(propertyPixels("CSQT_pointsize"));
    m_view->setPointOpacity(m_pointOpacity);
    m_view->setGaussianWidth(m_gaussWidth);
    m_view->setGaussianPower(m_gaussPower);
    m_view->setTuning(tuningA4());

    double fullMin = std::clamp(m_minFreq, 0.0, nyq);
    double fullMax = effectiveMaxFreq();
    if (fullMax <= fullMin) {
        fullMin = 0.0;
        fullMax = nyq;
    }
    m_view->setFrequencyBounds(fullMin, fullMax);
    updateTimerInterval();
}

void QuteSpectrograph::updateData()
{
    const double periodMs = std::max(5.0, m_period * 1000.0);
    if (!m_updateClock.isValid()) {
        m_updateClock.start();
        m_updateCreditMs = periodMs;
    } else {
        m_updateCreditMs += double(m_updateClock.restart());
    }
    if (m_updateCreditMs + 0.5 < periodMs)
        return;
    m_updateCreditMs = std::fmod(m_updateCreditMs, periodMs);

    if (m_csoundUserData == nullptr || m_csoundUserData->csEngine == nullptr)
        return;
    if (!m_csoundUserData->csEngine->isRunning()) {
        m_wasRunning = false;
        // Do not carry a press across a Csound stop/start: the next run must
        // see -1 on the peak channel until the mouse is pressed again.
        if (m_mousePressed) {
            m_mousePressed = false;
            m_pointerValid = false;
            m_view->cancelPress();
            m_view->setPeakFrequency(0.0, false);
        }
        return;
    }

    // Write -1 once when a new performance starts. After that the channel is
    // only touched while the mouse is held without dragging, and on release.
    if (!m_wasRunning) {
        m_wasRunning = true;
        if (m_source == u"pvs"_s) {
            m_pvsFrameValid = false;
            m_pvsFrameCount = 0;
            clearSpectrum();
        }
        writePeakChannel(-1.0);
    }

    if (!isWidgetEnabled() || !isVisible())
        return;

    updateMonitor();
    if (m_source == u"pvs"_s) {
        updatePvsData();
        return;
    }
    m_view->clearFrequencyData();
    if (m_monitor == nullptr)
        return;
    if (m_fftSize <= 0)
        return;
    if (m_window.size() != m_fftSize)
        rebuildWindow();

    RingBuffer *buffer = &m_monitor->buffer;
    if (buffer->size < m_fftSize)
        return;

    if (m_samples.size() != m_fftSize)
        m_samples.resize(m_fftSize);
    buffer->lock();
    const int size = buffer->size;
    long offset = buffer->currentPos - m_fftSize;
    if (offset < 0)
        offset += size;
    for (int i = 0; i < m_fftSize; ++i)
        m_samples[i] = double(buffer->buffer.at((offset + i) % size));
    buffer->unlock();

    Spectrum::analyze(m_samples, m_window, m_fftSize,
                      m_view->spectrumBuffer(), m_fftScratch, false);
    if (m_view->spectrum().isEmpty())
        return;

    const double nyq = nyquist();
    m_view->spectrumUpdated(nyq);

    const double fullMin = std::clamp(m_minFreq, 0.0, nyq);
    double fullMax = effectiveMaxFreq();
    if (fullMax <= fullMin) {
        m_view->setFrequencyBounds(0.0, nyq);
    } else {
        m_view->setFrequencyBounds(fullMin, fullMax);
    }

    if (m_mousePressed)
        updatePeakFromPointer();
}

void QuteSpectrograph::onPointerMoved(double frequency, bool valid)
{
    m_mousePressed = true;
    m_pointerValid = valid;
    m_pointerFrequency = frequency;
    updatePeakFromPointer();
}

void QuteSpectrograph::onPointerCancelled()
{
    // A press that became a drag is a pan gesture, not a peak selection.
    // Do not touch the peak channel here: it is only written while the mouse
    // is held without dragging, and on release.
    m_mousePressed = false;
    m_pointerValid = false;
    m_view->setPeakFrequency(0.0, false);
}

void QuteSpectrograph::onPointerReleased()
{
    onPointerCancelled();
    writePeakChannel(-1.0);
}

int QuteSpectrograph::nearestPeakBin(double clickFrequency) const
{
    const QVector<double> &spectrum = m_view->spectrum();
    const int bins = spectrum.size();
    if (bins < 3)
        return -1;

    const QVector<double> &frequencies = m_view->frequencies();
    if (frequencies.size() == bins) {
        const double nyq = nyquist();
        const double minFreq = m_view->viewMinFreq();
        const double maxFreq = m_view->viewMaxFreq();
        const double span = std::max(1e-9, maxFreq - minFreq);
        const int width = std::max(1, m_view->plotWidth());
        const double binHz = nyq / double(std::max(1, bins - 1));
        const double windowPx = std::clamp(width / 10.0, 8.0, 48.0);
        const double windowHz = std::max(binHz * 2.0,
                                         windowPx * span / width);
        const double halfWindow = windowHz * 0.5;

        struct Column {
            double amplitude = -1.0;
            int bin = -1;
        };
        QVector<Column> columns(width);
        for (int i = 0; i < bins; ++i) {
            const double frequency = frequencies.at(i);
            if (!std::isfinite(frequency)
                    || frequency < minFreq || frequency > maxFreq)
                continue;
            const double amplitude = spectrum.at(i);
            if (!std::isfinite(amplitude) || amplitude < 0.0)
                continue;
            const int col = std::clamp(int(std::lround(
                    (frequency - minFreq) / span * double(width - 1))),
                    0, width - 1);
            if (amplitude > columns[col].amplitude) {
                columns[col].amplitude = amplitude;
                columns[col].bin = i;
            }
        }

        const int clickCol = std::clamp(int(std::lround(
                (clickFrequency - minFreq) / span * double(width - 1))),
                0, width - 1);
        const double halfCols = std::max(1.0,
                halfWindow / span * double(width - 1));
        const int firstCol = std::max(0,
                int(std::floor(double(clickCol) - halfCols)));
        const int lastCol = std::min(width - 1,
                int(std::ceil(double(clickCol) + halfCols)));
        auto columnAmplitude = [&columns](int col) {
            if (col < 0 || col >= columns.size() || columns.at(col).bin < 0)
                return -1.0;
            return columns.at(col).amplitude;
        };

        double bestScore = -1.0;
        int bestBin = -1;
        for (int col = firstCol; col <= lastCol; ++col) {
            if (columns.at(col).bin < 0)
                continue;
            const double amplitude = columns.at(col).amplitude;
            const double left = columnAmplitude(col - 1);
            const double right = columnAmplitude(col + 1);
            const bool leftOk = left < 0.0 || amplitude >= left;
            const bool rightOk = right < 0.0 || amplitude > right;
            if (!(leftOk && rightOk))
                continue;
            const double frequency = frequencies.at(columns.at(col).bin);
            const double distance = std::abs(frequency - clickFrequency);
            const double factor = std::max(0.0,
                    1.0 - distance / std::max(1e-9, halfWindow));
            const double score = amplitude * factor;
            if (score > bestScore) {
                bestScore = score;
                bestBin = columns.at(col).bin;
            }
        }
        if (bestBin >= 0)
            return bestBin;
        for (int i = 0; i < bins; ++i) {
            const double frequency = frequencies.at(i);
            if (!std::isfinite(frequency)
                    || frequency < minFreq || frequency > maxFreq)
                continue;
            const double distance = std::abs(frequency - clickFrequency);
            if (distance > halfWindow)
                continue;
            const double amplitude = spectrum.at(i);
            if (!std::isfinite(amplitude) || amplitude < 0.0)
                continue;
            const double factor = std::max(0.0,
                    1.0 - distance / std::max(1e-9, halfWindow));
            const double score = amplitude * factor;
            if (score > bestScore) {
                bestScore = score;
                bestBin = i;
            }
        }
        return bestBin;
    }

    const double nyq = nyquist();
    const double span = std::max(
                1e-9, m_view->viewMaxFreq() - m_view->viewMinFreq());
    const int width = std::max(1, m_view->plotWidth());
    const double binHz = nyq / double(bins - 1);
    const double windowPx = std::clamp(width / 10.0, 8.0, 48.0);
    const double windowHz = std::max(binHz * 2.0, windowPx * span / width);
    const double binsPerPixel =
            (bins - 1) * (span / std::max(nyq, 1.0)) / width;
    const int step = std::max(1, int(std::lround(binsPerPixel)));

    return Spectrum::nearestPeakIndexLinear(
                spectrum, nyq, clickFrequency, windowHz, step);
}

double QuteSpectrograph::peakFrequencyForBin(int bin) const
{
    const QVector<double> &spectrum = m_view->spectrum();
    const int bins = spectrum.size();
    const double nyq = nyquist();
    if (bins < 2 || bin < 0 || bin >= bins)
        return 0.0;

    const QVector<double> &frequencies = m_view->frequencies();
    if (frequencies.size() == bins) {
        const double frequency = frequencies.at(bin);
        if (!std::isfinite(frequency))
            return 0.0;
        return std::clamp(frequency, 0.0, nyq);
    }

    const double binHz = nyq / double(bins - 1);
    double frequency = bin * binHz;
    if (bin > 0 && bin + 1 < bins) {
        const double a0 = spectrum.at(bin - 1);
        const double a1 = spectrum.at(bin);
        const double a2 = spectrum.at(bin + 1);
        const double f0 = (bin - 1) * binHz;
        const double f1 = bin * binHz;
        const double f2 = (bin + 1) * binHz;
        const double denominator = a0 * a0 + a1 * a1 + a2 * a2;
        if (denominator > 0.0) {
            frequency = (f0 * a0 * a0 + f1 * a1 * a1
                         + f2 * a2 * a2) / denominator;
        }
    }
    return std::clamp(frequency, 0.0, nyq);
}

void QuteSpectrograph::updatePeakFromPointer()
{
    if (!m_mousePressed)
        return;

    const QVector<double> &spectrum = m_view->spectrum();
    const double amplitudeThreshold =
            std::pow(10.0, m_minAmp / 20.0);
    double peakFrequency = 0.0;
    bool found = false;
    if (m_pointerValid && spectrum.size() >= 3) {
        const int bin = nearestPeakBin(m_pointerFrequency);
        if (bin >= 0 && spectrum.at(bin) >= amplitudeThreshold) {
            const double candidate = peakFrequencyForBin(bin);
            if (std::isfinite(candidate) && candidate > 0.0) {
                peakFrequency = candidate;
                found = true;
            }
        }
    }

    m_view->setPeakFrequency(peakFrequency, found);
    writePeakChannel(found ? peakFrequency : 0.0);
}

void QuteSpectrograph::createPropertiesDialog()
{
    QuteWidget::createPropertiesDialog();
    dialog->setWindowTitle(tr("Spectrograph"));
    dialog->resize(500, 650);

    int row = 4;
    const int spinWidth = 90;
    const int comboWidth = 90;
    // Labels in the second control column are right-aligned, so the column
    // width is the visible gap between the two control columns. Hidden labels
    // (Kaiser Beta) do not contribute, so set a common minimum to keep the
    // Spectrogram and Spectrograph dialogs aligned.
    layout->setColumnMinimumWidth(2, 70);

    QLabel *sourceLabel = new QLabel(tr("Source"), dialog);
    sourceLabel->setToolTip(tr("Read the spectrum from an audio channel or "
                               "from a PVS (f-signal) channel."));
    layout->addWidget(sourceLabel, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_sourceCombo = new QComboBox(dialog);
    m_sourceCombo->addItem(tr("Audio"), u"audio"_s);
    m_sourceCombo->addItem(tr("PVS"), u"pvs"_s);
    m_sourceCombo->setFixedWidth(comboWidth);
    m_sourceCombo->setToolTip(sourceLabel->toolTip());
    layout->addWidget(m_sourceCombo, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);
    m_useRealFreqCheck = new QCheckBox(tr("Use real frequencies"), dialog);
    m_useRealFreqCheck->setToolTip(
                tr("For PVS_AMP_FREQ frames, plot each bin at its actual "
                   "frequency. When unchecked, the frequency column is "
                   "ignored and bins are placed at uniform FFT bin centers, "
                   "as in PVS_AMP_PHASE."));
    layout->addWidget(m_useRealFreqCheck, row, 2, 1, 2,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    QLabel *label = new QLabel(tr("FFT Size"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    
    m_fftSizeCombo = new QComboBox(dialog);
    for (int size : {512, 1024, 2048, 4096, 8192})
        m_fftSizeCombo->addItem(QString::number(size), size);
    m_fftSizeCombo->setFixedWidth(comboWidth);
    layout->addWidget(m_fftSizeCombo, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);

    label = new QLabel(tr("Update"), dialog);
    label->setToolTip(tr("Number of FFT updates per second (1 to 30)."));
    layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);
    m_updateFreqSpin = new QSpinBox(dialog);
    m_updateFreqSpin->setRange(1, 30);
    m_updateFreqSpin->setSuffix(tr(" Hz"));
    m_updateFreqSpin->setFixedWidth(comboWidth);
    m_updateFreqSpin->setToolTip(label->toolTip());
    layout->addWidget(m_updateFreqSpin, row, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    label = new QLabel(tr("Window"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_windowCombo = new QComboBox(dialog);
    m_windowCombo->addItem(tr("Hann"), u"hann"_s);
    m_windowCombo->addItem(tr("Hanning"), u"hanning"_s);
    m_windowCombo->addItem(tr("Kaiser"), u"kaiser"_s);
    m_windowCombo->setFixedWidth(comboWidth);
    layout->addWidget(m_windowCombo, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);

    m_betaLabel = new QLabel(tr("Kaiser Beta"), dialog);
    layout->addWidget(m_betaLabel, row, 2,
                      Qt::AlignRight | Qt::AlignVCenter);
    m_betaSpin = new QDoubleSpinBox(dialog);
    m_betaSpin->setRange(0.0, 20.0);
    m_betaSpin->setDecimals(2);
    m_betaSpin->setSingleStep(0.1);
    m_betaSpin->setFixedWidth(spinWidth);
    layout->addWidget(m_betaSpin, row, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    auto addRangeRow = [this](int rangeRow, const QString &title,
                              QSpinBox *minimum,
                              QSpinBox *maximum) {
        auto *rangeLabel = new QLabel(title, dialog);
        layout->addWidget(rangeLabel, rangeRow, 0,
                          Qt::AlignRight | Qt::AlignVCenter);

        auto *container = new QWidget(dialog);
        auto *rangeLayout = new QHBoxLayout(container);
        rangeLayout->setContentsMargins(0, 0, 0, 0);
        rangeLayout->setSpacing(4);
        rangeLayout->addWidget(minimum);
        rangeLayout->addWidget(new QLabel(u"-"_s, container));
        rangeLayout->addWidget(maximum);
        rangeLayout->addStretch(1);
        layout->addWidget(container, rangeRow, 1, 1, 3,
                          Qt::AlignLeft | Qt::AlignVCenter);
    };

    label = new QLabel(tr("Render"), dialog);
    label->setToolTip(tr("Audio: Line, Fill, Step or Step Filled. PVS with "
                         "real frequencies: Points or Gaussian Hull. PVS with "
                         "uniform bin centres supports all modes."));
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_renderCombo = new QComboBox(dialog);
    m_renderCombo->setToolTip(label->toolTip());
    m_renderCombo->setFixedWidth(comboWidth);
    layout->addWidget(m_renderCombo, row, 1, 1, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    QLabel *pointRadiusLabel = new QLabel(tr("Point Radius"), dialog);
    pointRadiusLabel->setToolTip(tr("Radius of each bin point, in points."));
    layout->addWidget(pointRadiusLabel, row, 0,
                      Qt::AlignRight | Qt::AlignVCenter);
    m_pointRadiusSpin = WidgetUi::createPointSpinBox(dialog, 0.5, 32.0, 0.5);
    m_pointRadiusSpin->setValue(m_pointRadiusPoints);
    m_pointRadiusSpin->setFixedWidth(spinWidth);
    m_pointRadiusSpin->setToolTip(pointRadiusLabel->toolTip());
    layout->addWidget(m_pointRadiusSpin, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *pointOpacityLabel = new QLabel(tr("Point Opacity"), dialog);
    pointOpacityLabel->setToolTip(tr("Opacity of the bin points."));
    layout->addWidget(pointOpacityLabel, row, 2,
                      Qt::AlignRight | Qt::AlignVCenter);
    m_pointOpacitySpin = new QDoubleSpinBox(dialog);
    m_pointOpacitySpin->unsetLocale();
    m_pointOpacitySpin->setDecimals(2);
    m_pointOpacitySpin->setRange(0.0, 1.0);
    m_pointOpacitySpin->setSingleStep(0.05);
    m_pointOpacitySpin->setValue(m_pointOpacity);
    m_pointOpacitySpin->setFixedWidth(spinWidth);
    m_pointOpacitySpin->setToolTip(pointOpacityLabel->toolTip());
    layout->addWidget(m_pointOpacitySpin, row, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    const int maxFrequency = int(std::lround(sampleRate() * 0.5));

    QLabel *gaussWidthLabel = new QLabel(tr("Gaussian Width"), dialog);
    gaussWidthLabel->setToolTip(tr("Width (sigma) of the Gaussian sum hull "
                                   "drawn in Gaussian Hull mode, in Hz."));
    layout->addWidget(gaussWidthLabel, row, 0,
                      Qt::AlignRight | Qt::AlignVCenter);
    m_gaussWidthSpin = WidgetUi::createPointSpinBox(dialog, 0.5,
                                                    std::max(1.0, sampleRate() * 0.5),
                                                    1.0);
    m_gaussWidthSpin->setSuffix(tr(" Hz"));
    m_gaussWidthSpin->setValue(m_gaussWidth);
    m_gaussWidthSpin->setToolTip(gaussWidthLabel->toolTip());
    layout->addWidget(m_gaussWidthSpin, row, 1, 1, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    m_minFreqSpin = new QSpinBox(dialog);
    m_minFreqSpin->setRange(0, maxFrequency);
    m_minFreqSpin->setSingleStep(10);
    m_minFreqSpin->setSuffix(tr(" Hz"));
    m_minFreqSpin->setFixedWidth(spinWidth);
    m_minFreqSpin->setToolTip(tr("Lowest displayed frequency."));

    m_maxFreqSpin = new QSpinBox(dialog);
    m_maxFreqSpin->setRange(0, maxFrequency);
    m_maxFreqSpin->setSingleStep(10);
    m_maxFreqSpin->setSuffix(tr(" Hz"));
    m_maxFreqSpin->setFixedWidth(spinWidth);
    m_maxFreqSpin->setToolTip(tr("Highest displayed frequency. The Nyquist "
                                 "value follows the Csound sample rate."));

    addRangeRow(row, tr("Frequency Range"), m_minFreqSpin, m_maxFreqSpin);
    ++row;

    m_minAmpSpin = new QSpinBox(dialog);
    m_minAmpSpin->setRange(-200, 0);
    m_minAmpSpin->setSingleStep(3);
    m_minAmpSpin->setSuffix(tr(" dB"));
    m_minAmpSpin->setFixedWidth(spinWidth);
    m_minAmpSpin->setToolTip(tr("Lowest displayed amplitude, in dB."));

    m_maxAmpSpin = new QSpinBox(dialog);
    m_maxAmpSpin->setRange(-200, 0);
    m_maxAmpSpin->setSingleStep(3);
    m_maxAmpSpin->setSuffix(tr(" dB"));
    m_maxAmpSpin->setFixedWidth(spinWidth);
    m_maxAmpSpin->setToolTip(tr("Highest displayed amplitude, in dB."));

    addRangeRow(row, tr("Amplitude Range"), m_minAmpSpin, m_maxAmpSpin);
    ++row;

    label = new QLabel(tr("Background"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_bgColorButton = new SelectColorButton(dialog);
    m_bgColorButton->setColor(m_bgColor);
    layout->addWidget(m_bgColorButton, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);

    label = new QLabel(tr("Foreground"), dialog);
    layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);
    m_fgColorButton = new SelectColorButton(dialog);
    m_fgColorButton->setColor(m_fgColor);
    layout->addWidget(m_fgColorButton, row, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    label = new QLabel(tr("Axis and Grid"), dialog);
    label->setToolTip(tr("Colour of the grid lines, the plot border and the "
                         "axis labels."));
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_gridColorButton = new SelectColorButton(dialog);
    m_gridColorButton->setColor(m_gridColor);
    m_gridColorButton->setToolTip(label->toolTip());
    layout->addWidget(m_gridColorButton, row, 1,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    label = new QLabel(tr("Peak Channel"), dialog);
    label->setToolTip(
                tr("Control channel written by CsoundQt. While the mouse is "
                   "pressed it receives the frequency of the nearest peak "
                   "(or 0 when there is none); when the mouse is not pressed "
                   "it is -1."));
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_peakChannelEdit = new QLineEdit(dialog);
    m_peakChannelEdit->setFixedWidth(180);
    m_peakChannelEdit->setToolTip(label->toolTip());
    layout->addWidget(m_peakChannelEdit, row, 1, 1, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;


    const int sourceIndex = m_sourceCombo->findData(m_source);
    m_sourceCombo->setCurrentIndex(sourceIndex >= 0 ? sourceIndex : 0);
    m_useRealFreqCheck->setChecked(m_useRealFreqs);
    const int fftIndex = m_fftSizeCombo->findData(m_fftSize);
    m_fftSizeCombo->setCurrentIndex(fftIndex >= 0 ? fftIndex : 2);
    m_updateFreqSpin->setValue(m_updateFreq);
    const int winIndex = m_windowCombo->findData(Spectrum::windowTypeName(m_windowType));
    m_windowCombo->setCurrentIndex(winIndex >= 0 ? winIndex : 0);
    m_betaSpin->setValue(m_beta);
    m_minFreqSpin->setValue(int(std::lround(m_minFreq)));
    m_maxFreqSpin->setValue(int(std::lround(m_maxFreq>0.0 ? m_maxFreq : sampleRate()*.5)));
    m_minAmpSpin->setValue(int(std::lround(m_minAmp)));
    m_maxAmpSpin->setValue(int(std::lround(m_maxAmp)));
    m_pointRadiusSpin->setValue(m_pointRadiusPoints);
    m_pointOpacitySpin->setValue(m_pointOpacity);
    m_gaussWidthSpin->setValue(m_gaussWidth);
    m_peakChannelEdit->setText(m_peakChannel);
    m_bgColorButton->setColor(m_bgColor);
    m_fgColorButton->setColor(m_fgColor);
    m_gridColorButton->setColor(m_gridColor);

    auto updateRenderControls = [this, pointRadiusLabel, pointOpacityLabel,
                                 gaussWidthLabel]() {
        if (m_renderCombo == nullptr)
            return;
        const QString mode = m_renderCombo->currentData().toString();
        const bool pointControlsEnabled =
                mode == u"points"_s || mode == u"gaussianhull"_s;
        for (QWidget *widget : {static_cast<QWidget *>(pointRadiusLabel),
                                static_cast<QWidget *>(m_pointRadiusSpin),
                                static_cast<QWidget *>(pointOpacityLabel),
                                static_cast<QWidget *>(m_pointOpacitySpin),
                                static_cast<QWidget *>(gaussWidthLabel),
                                static_cast<QWidget *>(m_gaussWidthSpin)}) {
            if (widget != nullptr)
                widget->setEnabled(pointControlsEnabled);
        }
    };

    auto updateSourceUi = [this, updateRenderControls]() {
        if (m_sourceCombo == nullptr || m_fftSizeCombo == nullptr
                || m_windowCombo == nullptr)
            return;
        const bool pvs = m_sourceCombo->currentData().toString()
                == u"pvs"_s;
        if (m_useRealFreqCheck != nullptr)
            m_useRealFreqCheck->setEnabled(pvs);
        if (m_renderCombo != nullptr) {
            const bool realFrequencies = pvs
                    && m_useRealFreqCheck != nullptr
                    && m_useRealFreqCheck->isChecked();
            const QStringList modes =
                    renderModesForRealFrequencies(realFrequencies);
            const QString previous = m_renderCombo->currentData().toString();
            QString selected;
            if (modes.contains(previous))
                selected = previous;
            else if (modes.contains(m_renderMode))
                selected = m_renderMode;
            else
                selected = realFrequencies ? u"points"_s : u"fill"_s;
            const QSignalBlocker blocker(m_renderCombo);
            m_renderCombo->clear();
            for (const QString &mode : modes)
                m_renderCombo->addItem(renderModeDisplayName(mode), mode);
            const int index = m_renderCombo->findData(selected);
            m_renderCombo->setCurrentIndex(index >= 0 ? index : 0);
            updateRenderControls();
        }
        m_fftSizeCombo->setEnabled(!pvs);
        m_windowCombo->setEnabled(!pvs);
        const bool kaiser = m_windowCombo->currentData().toString()
                == u"kaiser"_s;
        const bool showBeta = kaiser && !pvs;
        if (m_betaSpin != nullptr) {
            m_betaSpin->setVisible(showBeta);
            m_betaSpin->setEnabled(!pvs);
        }
        if (m_betaLabel != nullptr)
            m_betaLabel->setVisible(showBeta);
        const QString channelTip = pvs
                ? tr("Name of the Csound PVS channel to analyze, for example "
                     "created with pvsout fsig, \"spec\".")
                : tr("Name of the Csound audio channel to analyze, for "
                     "example created with chnset asignal, \"spec\".");
        if (channelLabel != nullptr) {
            channelLabel->setText(pvs ? tr("PVS Channel") : tr("Channel"));
            channelLabel->setToolTip(channelTip);
        }
        if (nameLineEdit != nullptr)
            nameLineEdit->setToolTip(channelTip);
    };
    connect(m_sourceCombo, &QComboBox::currentIndexChanged,
            dialog, [updateSourceUi](int) { updateSourceUi(); });
    connect(m_windowCombo, &QComboBox::currentIndexChanged,
            dialog, [updateSourceUi](int) { updateSourceUi(); });
    connect(m_useRealFreqCheck, &QCheckBox::toggled,
            dialog, [updateSourceUi](bool) { updateSourceUi(); });
    connect(m_renderCombo, &QComboBox::currentIndexChanged,
            dialog, [updateRenderControls](int) { updateRenderControls(); });
    updateSourceUi();
}

void QuteSpectrograph::applyProperties()
{
    setProperty("CSQT_source", m_sourceCombo->currentData().toString());
    setProperty("CSQT_userealfreqs", m_useRealFreqCheck->isChecked());
    setProperty("CSQT_fftsize",
                m_fftSizeCombo->currentData().toInt());
    setProperty("CSQT_updatefreq", m_updateFreqSpin->value());
    setProperty("CSQT_windowtype",
                m_windowCombo->currentData().toString());
    setProperty("CSQT_beta", m_betaSpin->value());
    setProperty("CSQT_minfreq", m_minFreqSpin->value());

    const double sr = sampleRate();
    const double maxFreq = m_maxFreqSpin->value();
    setProperty("CSQT_maxfreq",
                maxFreq >= sr * 0.5 - 0.5 ? 0.0 : maxFreq);
    setProperty("CSQT_minamp", m_minAmpSpin->value());
    setProperty("CSQT_maxamp", m_maxAmpSpin->value());
    setProperty("CSQT_rendermode",
                m_renderCombo->currentData().toString());
    setProperty("CSQT_pointsize", m_pointRadiusSpin->value());
    setProperty("CSQT_pointopacity", m_pointOpacitySpin->value());
    setProperty("CSQT_gausswidth", m_gaussWidthSpin->value());
    setProperty("CSQT_peakchannel",
                m_peakChannelEdit->text().trimmed());
    setProperty("CSQT_bgcolor", m_bgColorButton->getColor());
    setProperty("CSQT_foreground", m_fgColorButton->getColor());
    setProperty("CSQT_gridcolor", m_gridColorButton->getColor());

    QuteWidget::applyProperties();
}

QHash<QString, QString> QuteSpectrograph::propertyDescriptions() const
{
    QHash<QString, QString> descriptions =
            QuteWidget::propertyDescriptions();
    descriptions.insert(u"source"_s,
                        tr("Analyze an audio channel or a PVS (f-signal) "
                           "channel."));
    descriptions.insert(u"userealfreqs"_s,
                        tr("For PVS_AMP_FREQ frames, plot bins at their "
                           "actual frequencies. Disable to ignore the "
                           "frequency column and use uniform FFT bin "
                           "centers."));
    descriptions.insert(u"decimate"_s,
                        tr("Decimate the filled polygon (Fill and Step Filled "
                           "modes) to at most one (highest) point per pixel "
                           "column when dense. Line and Step outlines always "
                           "use every sampled point."));
    descriptions.insert(u"fftsize"_s,
                        tr("FFT size: 512, 1024, 2048, 4096 or 8192. "
                           "Ignored in PVS mode, where the size comes from "
                           "the PVS frame."));
    descriptions.insert(u"updatefreq"_s,
                        tr("Spectrum updates per second (1 to 30)."));
    descriptions.insert(u"windowtype"_s,
                        tr("Analysis window: hann, hanning or kaiser."));
    descriptions.insert(u"beta"_s,
                        tr("Kaiser window beta."));
    descriptions.insert(u"minfreq"_s,
                        tr("Lowest displayed frequency."));
    descriptions.insert(u"maxfreq"_s,
                        tr("Highest displayed frequency; 0 follows "
                           "Nyquist."));
    descriptions.insert(u"minamp"_s,
                        tr("Lowest displayed amplitude, in dB."));
    descriptions.insert(u"maxamp"_s,
                        tr("Highest displayed amplitude, in dB."));
    descriptions.insert(u"rendermode"_s,
                        tr("Spectrum rendering. Audio: line, fill, step or "
                           "stepfill. PVS with real frequencies: points or "
                           "gaussianhull. PVS with uniform bin centres: any "
                           "mode."));
    descriptions.insert(u"pointsize"_s,
                        tr("Radius of each bin point, in points."));
    descriptions.insert(u"pointopacity"_s,
                        tr("Opacity of the bin points."));
    descriptions.insert(u"gausswidth"_s,
                        tr("Width (sigma) of the Gaussian sum hull drawn in "
                           "Gaussian Hull mode, in Hz."));
    descriptions.insert(u"gausspower"_s,
                        tr("Sum Gaussian Hull bins as power (squared "
                           "magnitude) instead of amplitude."));
    descriptions.insert(u"peakchannel"_s,
                        tr("Control channel receiving the nearest peak "
                           "frequency while the mouse is pressed, 0 when "
                           "there is no peak, and -1 when the mouse is not "
                           "pressed."));
    descriptions.insert(u"bgcolor"_s,
                        tr("Spectrograph background colour."));
    descriptions.insert(u"foreground"_s,
                        tr("Spectrograph curve and peak marker colour."));
    descriptions.insert(u"gridcolor"_s,
                        tr("Grid lines, plot border and axis label colour."));
    return descriptions;
}
