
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

#include "qutespectrogram.h"

#include "types.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFontMetrics>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSpinBox>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include "spinbox.h"

using namespace Qt::StringLiterals;

namespace {

struct ColorStop
{
    double position;
    int red;
    int green;
    int blue;
};

const QVector<ColorStop> &colorStopsFor(const QString &name)
{
    static const QVector<ColorStop> viridis = {
        {0.00, 68, 1, 84},
        {0.25, 59, 82, 139},
        {0.50, 33, 145, 140},
        {0.75, 94, 201, 98},
        {1.00, 253, 231, 37}
    };
    static const QVector<ColorStop> magma = {
        {0.00, 0, 0, 4},
        {0.25, 80, 18, 123},
        {0.50, 182, 54, 121},
        {0.75, 251, 136, 97},
        {1.00, 252, 253, 191}
    };
    static const QVector<ColorStop> inferno = {
        {0.00, 0, 0, 4},
        {0.25, 87, 15, 109},
        {0.50, 187, 55, 84},
        {0.75, 249, 142, 8},
        {1.00, 252, 255, 164}
    };
    static const QVector<ColorStop> plasma = {
        {0.00, 13, 8, 135},
        {0.25, 126, 3, 168},
        {0.50, 204, 71, 120},
        {0.75, 248, 149, 64},
        {1.00, 240, 249, 33}
    };
    static const QVector<ColorStop> grayscale = {
        {0.00, 0, 0, 0},
        {1.00, 255, 255, 255}
    };
    static const QVector<ColorStop> hot = {
        {0.00, 0, 0, 0},
        {0.33, 255, 0, 0},
        {0.66, 255, 255, 0},
        {1.00, 255, 255, 255}
    };

    if (name == u"magma"_s)
        return magma;
    if (name == u"inferno"_s)
        return inferno;
    if (name == u"plasma"_s)
        return plasma;
    if (name == u"grayscale"_s)
        return grayscale;
    if (name == u"hot"_s)
        return hot;
    return viridis;
}

QRgb colormapSample(const QString &name, double t)
{
    const QVector<ColorStop> &stops = colorStopsFor(name);
    t = std::clamp(t, 0.0, 1.0);
    if (stops.isEmpty())
        return qRgb(0, 0, 0);
    if (t <= stops.first().position)
        return qRgb(stops.first().red, stops.first().green,
                    stops.first().blue);
    for (int i = 1; i < stops.size(); ++i) {
        const ColorStop &high = stops.at(i);
        if (t > high.position)
            continue;
        const ColorStop &low = stops.at(i - 1);
        const double span = std::max(1e-9, high.position - low.position);
        const double f = (t - low.position) / span;
        return qRgb(
                    int(std::lround(low.red + (high.red - low.red) * f)),
                    int(std::lround(low.green + (high.green - low.green) * f)),
                    int(std::lround(low.blue + (high.blue - low.blue) * f)));
    }
    const ColorStop &last = stops.last();
    return qRgb(last.red, last.green, last.blue);
}

} // namespace

// ---------------------------------------------------------------------------
// SpectrogramView
// ---------------------------------------------------------------------------

SpectrogramView::SpectrogramView(QWidget *parent) : QWidget(parent)
{
    setAutoFillBackground(false);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    setContextMenuPolicy(Qt::NoContextMenu);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    rebuildColorLut();
}

QStringList SpectrogramView::colormapNames()
{
    return {u"viridis"_s, u"magma"_s, u"inferno"_s, u"plasma"_s,
            u"grayscale"_s, u"hot"_s};
}

QString SpectrogramView::canonicalColormap(const QString &name)
{
    const QString candidate = name.trimmed().toLower();
    return colormapNames().contains(candidate) ? candidate
                                               : u"viridis"_s;
}

void SpectrogramView::setColormap(const QString &name)
{
    const QString value = canonicalColormap(name);
    if (value == m_colormap)
        return;
    m_colormap = value;
    rebuildColorLut();
    renderHistory();
}

void SpectrogramView::setAmplitudeRange(double minDb, double maxDb)
{
    if (!std::isfinite(minDb))
        minDb = -90.0;
    if (!std::isfinite(maxDb))
        maxDb = 0.0;
    if (maxDb <= minDb)
        maxDb = minDb + 1.0;
    if (qFuzzyCompare(minDb, m_minDb)
            && qFuzzyCompare(maxDb, m_maxDb))
        return;
    m_minDb = minDb;
    m_maxDb = maxDb;
    rebuildColorLut();
    renderHistory();
}

void SpectrogramView::setTuning(double a4)
{
    if (std::isfinite(a4) && a4 > 0.0)
        m_a4 = a4;
    else
        m_a4 = 440.0;
}

void SpectrogramView::setUpdatePeriod(double seconds)
{
    if (!std::isfinite(seconds) || seconds <= 0.0)
        return;
    if (qFuzzyCompare(seconds, m_updatePeriod))
        return;
    m_updatePeriod = seconds;
    m_pendingColumns = 0.0;
    updateTimeStep();
}

void SpectrogramView::setHistorySeconds(double seconds)
{
    if (!std::isfinite(seconds))
        seconds = 10.0;
    seconds = std::clamp(seconds, 1.0, 60.0);
    if (qFuzzyCompare(seconds, m_historySeconds))
        return;
    m_historySeconds = seconds;
    m_pendingColumns = 0.0;
    updateTimeStep();
    trimHistory();
    clampTimeView();
    renderHistory();
    update();
}

void SpectrogramView::updateTimeStep()
{
    // One image column covers history / width seconds, so the whole history
    // fills the widget width at maximum zoom-out. The image keeps one pixel
    // per column; the number of columns inserted per FFT update follows from
    // this step.
    const double columns = double(std::max(1, width()));
    m_timeStep = m_historySeconds / columns;
}

void SpectrogramView::setFrequencyBounds(double minFreq, double maxFreq)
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
    m_viewMinFreq = minFreq;
    m_viewMaxFreq = maxFreq;
    updateRowMapping();
    renderHistory();
}

void SpectrogramView::setSpectrumInfo(int bins, double nyquist)
{
    bins = std::max(0, bins);
    if (bins == m_bins && qFuzzyCompare(nyquist, m_nyquist))
        return;
    m_bins = bins;
    m_nyquist = std::max(1.0, nyquist);
    m_columns.clear();
    m_firstColumn = 0;
    m_totalColumns = 0;
    m_viewEnd = 0.0;
    m_followLatest = true;
    m_timeScale = std::clamp(m_timeScale, minTimeScale(), 8.0);
    m_hasPeak = false;
    ensureImage();
    if (!m_image.isNull())
        m_image.fill(backgroundRgb());
    updateRowMapping();
    update();
}

void SpectrogramView::addSpectrumColumn(const QVector<double> &spectrumDb)
{
    if (spectrumDb.isEmpty())
        return;
    if (spectrumDb.size() != m_bins) {
        m_bins = spectrumDb.size();
        m_columns.clear();
        m_firstColumn = 0;
        m_totalColumns = 0;
        m_viewEnd = 0.0;
        m_followLatest = true;
        m_timeScale = std::clamp(m_timeScale, minTimeScale(), 8.0);
        ensureImage();
        updateRowMapping();
    }

    QVector<float> column;
    column.reserve(spectrumDb.size());
    for (double value : spectrumDb)
        column.append(float(value));

    // One FFT update may cover several image columns (short history) or only
    // a fraction of one (long history). Accumulate the fraction so the time
    // axis stays correct on average.
    const int maxColumns = std::max(1, width());
    if (m_timeStep > 0.0)
        m_pendingColumns += m_updatePeriod / m_timeStep;
    if (m_pendingColumns < 0.0)
        m_pendingColumns = 0.0;
    // Safety valve: a long stall must not insert a huge burst of columns.
    m_pendingColumns = std::min(m_pendingColumns, double(maxColumns));
    const int newColumns = int(std::floor(m_pendingColumns));
    m_pendingColumns -= newColumns;
    if (newColumns < 1)
        return;

    for (int i = 0; i < newColumns; ++i)
        m_columns.push_back(column);
    m_totalColumns += quint64(newColumns);
    if (m_followLatest)
        m_viewEnd = double(m_totalColumns);
    trimHistory();

    ensureImage();
    if (m_image.isNull())
        return;
    // At one column per pixel the image can simply be shifted. Any other
    // scale or a panned view needs the horizontal mapping to be redone.
    const bool fastScroll =
            m_followLatest && qFuzzyCompare(m_timeScale, 1.0);
    if (fastScroll) {
        const int shift = std::min(newColumns, m_image.width());
        if (m_image.width() > shift) {
            const int bytes = (m_image.width() - shift) * int(sizeof(QRgb));
            for (int y = 0; y < m_image.height(); ++y) {
                auto *line = reinterpret_cast<QRgb *>(m_image.scanLine(y));
                std::memmove(line, line + shift, size_t(bytes));
            }
        }
        for (int i = 0; i < shift; ++i)
            drawColumn(m_image, m_image.width() - shift + i, column);
        update();
    } else {
        // Keep a panned view anchored to its absolute time. If old columns
        // were discarded, clamp so the view does not fall off the history.
        clampTimeView();
        renderHistory();
    }
}

void SpectrogramView::setPeakFrequency(double frequency, bool visible)
{
    m_peakFrequency = frequency;
    m_hasPeak = visible;
    update();
}

void SpectrogramView::clear()
{
    m_columns.clear();
    m_firstColumn = 0;
    m_totalColumns = 0;
    m_viewEnd = 0.0;
    m_followLatest = true;
    m_hasPeak = false;
    m_peakFrequency = 0.0;
    ensureImage();
    if (!m_image.isNull())
        m_image.fill(backgroundRgb());
    update();
}

void SpectrogramView::ensureImage()
{
    const QSize target(width(), height());
    if (target.isEmpty()) {
        m_image = QImage();
        return;
    }
    if (m_image.size() != target
            || m_image.format() != QImage::Format_RGB32) {
        m_image = QImage(target, QImage::Format_RGB32);
        m_image.fill(backgroundRgb());
        updateRowMapping();
    }
}

int SpectrogramView::maxHistoryColumns() const
{
    // The history duration is mapped onto the widget width (see
    // updateTimeStep()), so one screen of columns is the whole history. Memory
    // therefore depends on the widget width and the FFT size, not on the
    // configured duration.
    const int screen = std::max(1, width());
    return std::clamp(screen, 1, 32768);
}

double SpectrogramView::minTimeScale() const
{
    const int screen = std::max(1, width());
    const int columns = std::max(screen, maxHistoryColumns());
    return std::clamp(double(screen) / double(columns), 1.0 / 64.0, 1.0);
}

double SpectrogramView::visibleColumnCount() const
{
    if (m_timeScale <= 0.0)
        return 0.0;
    return double(std::max(0, width())) / m_timeScale;
}

double SpectrogramView::visibleTimeSpan() const
{
    return visibleColumnCount() * m_timeStep;
}

double SpectrogramView::columnPositionAtPixel(double x) const
{
    if (m_timeScale <= 0.0)
        return double(m_totalColumns);
    return m_viewEnd
            - (double(width()) - (x + 0.5)) / m_timeScale;
}

int SpectrogramView::columnIndexAtPixel(int x) const
{
    const double position = columnPositionAtPixel(x);
    if (!std::isfinite(position))
        return -1;
    const double relative =
            std::floor(position) - double(m_firstColumn);
    if (relative < 0.0 || relative >= double(m_columns.size()))
        return -1;
    return int(relative);
}

void SpectrogramView::clampTimeView()
{
    const double visible = visibleColumnCount();
    const double oldestEnd = std::min(
                double(m_totalColumns),
                std::max(double(m_firstColumn) + visible, 0.0));
    const double minEnd = std::max(0.0, oldestEnd);
    const double maxEnd = double(m_totalColumns);
    if (minEnd <= maxEnd)
        m_viewEnd = std::clamp(m_viewEnd, minEnd, maxEnd);
    else
        m_viewEnd = maxEnd;
    m_followLatest = (m_totalColumns == 0)
            || (m_viewEnd >= maxEnd - 1e-9);
}

void SpectrogramView::zoomTime(double steps, int anchorX)
{
    if (steps == 0.0 || width() <= 0)
        return;
    const double oldScale = m_timeScale;
    const bool wasFollowing = m_followLatest;
    const double anchorColumn = columnPositionAtPixel(anchorX);

    constexpr double maxScale = 8.0;
    double newScale = oldScale * std::pow(1.25, steps);
    newScale = std::clamp(newScale, minTimeScale(), maxScale);
    if (qFuzzyCompare(newScale, oldScale))
        return;

    m_timeScale = newScale;
    if (wasFollowing) {
        // Keep the live view pinned to the newest column while zooming.
        m_viewEnd = double(m_totalColumns);
    } else {
        // Keep the column under the pointer in place.
        m_viewEnd = anchorColumn
                + (double(width()) - (anchorX + 0.5)) / newScale;
    }
    clampTimeView();
    renderHistory();
}

void SpectrogramView::trimHistory()
{
    const int limit = maxHistoryColumns();
    while (int(m_columns.size()) > limit) {
        m_columns.pop_front();
        ++m_firstColumn;
    }
}

void SpectrogramView::renderHistory()
{
    ensureImage();
    if (m_image.isNull())
        return;
    updateRowMapping();
    m_recolorNextX = 0;
    scheduleRecolorStep();
}

void SpectrogramView::scheduleRecolorStep()
{
    if (m_recolorStepPending)
        return;
    m_recolorStepPending = true;
    // A short timer (rather than a zero timer) returns to the event loop
    // between slices, so pending paints and input events are processed.
    QTimer::singleShot(1, this, [this]() {
        m_recolorStepPending = false;
        recolorHistoryStep();
    });
}

void SpectrogramView::recolorHistoryStep()
{
    if (m_image.isNull())
        return;
    constexpr int columnsPerStep = 48;
    const int start = m_recolorNextX;
    const int end = std::min(m_image.width(), start + columnsPerStep);
    const QRgb background = backgroundRgb();
    for (int x = start; x < end; ++x) {
        const int index = columnIndexAtPixel(x);
        if (index >= 0) {
            drawColumn(m_image, x, m_columns.at(index));
        } else {
            // Clear this column instead of filling the whole image up front:
            // the old history stays visible while a colormap change is
            // recoloured in place.
            for (int y = 0; y < m_image.height(); ++y)
                reinterpret_cast<QRgb *>(m_image.scanLine(y))[x] = background;
        }
    }
    m_recolorNextX = end;
    update(QRect(start, 0, end - start, m_image.height()));
    if (end < m_image.width())
        scheduleRecolorStep();
}

void SpectrogramView::updateRowMapping()
{
    const int h = height();
    m_rowBinStart = QVector<int>(h, -1);
    m_rowBinEnd = QVector<int>(h, -1);
    if (h <= 0 || m_bins <= 0 || m_nyquist <= 0.0)
        return;

    const double span = m_viewMaxFreq - m_viewMinFreq;
    if (span <= 0.0)
        return;

    for (int y = 0; y < h; ++y) {
        const double highFreq =
                m_viewMaxFreq - (double(y) / h) * span;
        const double lowFreq =
                m_viewMaxFreq - (double(y + 1) / h) * span;
        if (highFreq <= 0.0 || lowFreq >= m_nyquist)
            continue;

        const double binHigh =
                highFreq / m_nyquist * (m_bins - 1);
        const double binLow =
                lowFreq / m_nyquist * (m_bins - 1);
        int start = std::clamp(
                    int(std::floor(std::min(binLow, binHigh))),
                    0, m_bins - 1);
        int end = std::clamp(
                    int(std::ceil(std::max(binLow, binHigh))),
                    0, m_bins - 1);
        if (end < start)
            std::swap(start, end);
        m_rowBinStart[y] = start;
        m_rowBinEnd[y] = end;
    }
}

void SpectrogramView::rebuildColorLut()
{
    constexpr int lutSize = 1024;
    m_colorLut.resize(lutSize);
    for (int i = 0; i < lutSize; ++i) {
        const double t = double(i) / (lutSize - 1);
        m_colorLut[i] = colormapSample(m_colormap, t);
    }
}

QRgb SpectrogramView::backgroundRgb() const
{
    // The lowest colormap entry doubles as the canvas background, so the
    // display has no separate user-selectable background colour.
    return m_colorLut.isEmpty() ? qRgb(0, 0, 0) : m_colorLut.first();
}

void SpectrogramView::drawColumn(QImage &image, int x,
                                 const QVector<float> &spectrumDb)
{
    if (image.isNull() || x < 0 || x >= image.width())
        return;
    if (spectrumDb.size() != m_bins || m_colorLut.isEmpty())
        return;

    const int lutMax = m_colorLut.size() - 1;
    const QRgb background = backgroundRgb();
    for (int y = 0; y < image.height() && y < m_rowBinStart.size(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        const int start = m_rowBinStart.at(y);
        const int end = m_rowBinEnd.at(y);
        if (start < 0 || start >= spectrumDb.size()) {
            line[x] = background;
            continue;
        }
        double db = m_minDb;
        const int last = std::min(end, int(spectrumDb.size()) - 1);
        for (int bin = start; bin <= last; ++bin)
            db = std::max(db, double(spectrumDb.at(bin)));

        const double span = std::max(1e-9, m_maxDb - m_minDb);
        double normalized = (db - m_minDb) / span;
        normalized = std::clamp(normalized, 0.0, 1.0);
        const int lutIndex = std::clamp(
                    int(std::lround(normalized * lutMax)), 0, lutMax);
        line[x] = m_colorLut.at(lutIndex);
    }
}

void SpectrogramView::setViewRange(double minFreq, double maxFreq)
{
    if (maxFreq <= minFreq)
        return;
    m_viewMinFreq = minFreq;
    m_viewMaxFreq = maxFreq;
    clampViewRange();
    updateRowMapping();
    renderHistory();
}

void SpectrogramView::clampViewRange()
{
    const double fullSpan = m_fullMaxFreq - m_fullMinFreq;
    if (fullSpan <= 0.0) {
        m_viewMinFreq = m_fullMinFreq;
        m_viewMaxFreq = m_fullMaxFreq;
        return;
    }

    double span = m_viewMaxFreq - m_viewMinFreq;
    const double minSpan = std::max(1.0, fullSpan / 2000.0);
    if (span > fullSpan)
        span = fullSpan;
    if (span < std::min(minSpan, fullSpan))
        span = std::min(minSpan, fullSpan);

    if (m_viewMinFreq < m_fullMinFreq) {
        m_viewMinFreq = m_fullMinFreq;
        m_viewMaxFreq = m_fullMinFreq + span;
    }
    if (m_viewMaxFreq > m_fullMaxFreq) {
        m_viewMaxFreq = m_fullMaxFreq;
        m_viewMinFreq = m_fullMaxFreq - span;
    }
    if (m_viewMinFreq < m_fullMinFreq)
        m_viewMinFreq = m_fullMinFreq;
    if (m_viewMaxFreq > m_fullMaxFreq)
        m_viewMaxFreq = m_fullMaxFreq;
    if (m_viewMaxFreq <= m_viewMinFreq) {
        m_viewMinFreq = m_fullMinFreq;
        m_viewMaxFreq = m_fullMaxFreq;
    }
}

double SpectrogramView::yToFrequency(int y) const
{
    const int h = height();
    if (h <= 1)
        return m_viewMaxFreq;
    const double t = std::clamp(double(y) / double(h - 1), 0.0, 1.0);
    return m_viewMaxFreq - t * (m_viewMaxFreq - m_viewMinFreq);
}

int SpectrogramView::frequencyToY(double frequency) const
{
    const double span = m_viewMaxFreq - m_viewMinFreq;
    if (span <= 0.0 || height() <= 1)
        return -1;
    const double t = (m_viewMaxFreq - frequency) / span;
    if (t < -0.001 || t > 1.001)
        return -1;
    return int(std::lround(t * (height() - 1)));
}

const QVector<float> *SpectrogramView::columnAtX(int x) const
{
    if (x < 0 || x >= width() || m_columns.empty())
        return nullptr;
    const int index = columnIndexAtPixel(x);
    if (index < 0)
        return nullptr;
    return &m_columns.at(index);
}

QColor SpectrogramView::contrastColor() const
{
    if (m_colorLut.isEmpty())
        return QColor(255, 255, 255);
    // Averaged luminance of the colormap decides whether overlay text reads
    // better in black or white.
    double luminance = 0.0;
    for (QRgb color : m_colorLut) {
        luminance += 0.2126 * qRed(color)
                + 0.7152 * qGreen(color)
                + 0.0722 * qBlue(color);
    }
    luminance /= double(m_colorLut.size());
    return luminance < 140.0 ? QColor(255, 255, 255) : QColor(0, 0, 0);
}

void SpectrogramView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_pendingColumns = 0.0;
    updateTimeStep();
    m_timeScale = std::clamp(m_timeScale, minTimeScale(), 8.0);
    trimHistory();
    clampTimeView();
    renderHistory();
}

void SpectrogramView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    if (!m_image.isNull())
        painter.drawImage(0, 0, m_image);
    else
        painter.fillRect(rect(), QColor::fromRgb(backgroundRgb()));

    // Frequency grid and labels.
    QFont font = painter.font();
    font.setPixelSize(WidgetUi::pointsToPixels(this, 10));
    painter.setFont(font);
    const QFontMetrics metrics(font);

    const double span = m_viewMaxFreq - m_viewMinFreq;
    if (span > 0.0 && height() > 20) {
        const double rawStep = span / 6.0;
        const double magnitude = std::pow(
                    10.0, std::floor(std::log10(std::max(rawStep, 1e-9))));
        const double normalized = rawStep / magnitude;
        const double step = (normalized <= 1.0 ? 1.0
                             : normalized <= 2.0 ? 2.0
                             : normalized <= 5.0 ? 5.0 : 10.0) * magnitude;
        if (step > 0.0) {
            const QColor labelColor = contrastColor();
            const QColor shade = labelColor.lightness() < 128
                    ? QColor(255, 255, 255) : QColor(0, 0, 0);
            QColor grid = labelColor;
            grid.setAlpha(36);
            QColor labelBackground = shade;
            labelBackground.setAlpha(180);
            double frequency = std::ceil(m_viewMinFreq / step) * step;
            for (int guard = 0; guard < 1000 && frequency <= m_viewMaxFreq;
                 ++guard, frequency += step) {
                const int y = frequencyToY(frequency);
                if (y < 18 || y >= height())
                    continue;
                painter.setPen(grid);
                painter.drawLine(0, y, width(), y);


                const QString label = Spectrum::formatFrequency(frequency, 1000);
                const int textWidth = metrics.horizontalAdvance(label);
                const QRect textRect(4, y - metrics.height() / 2 - 1,
                                     textWidth + 6, metrics.height() + 2);
                painter.fillRect(textRect, labelBackground);
                painter.setPen(labelColor);
                painter.drawText(textRect, Qt::AlignCenter, label);
            }
        }
    }

    // Visible time span, giving the horizontal zoom a reference.
    const double timeSpan = visibleTimeSpan();
    if (timeSpan > 0.0 && height() > metrics.height() + 10) {
        QString duration;
        if (timeSpan < 1.0) {
            duration = tr("%1 ms").arg(
                        QString::number(timeSpan * 1000.0, 'f', 0));
        } else if (timeSpan < 60.0) {
            duration = tr("%1 s").arg(QString::number(
                        timeSpan, 'f', timeSpan < 10.0 ? 2 : 1));
        } else {
            const int seconds = int(std::lround(timeSpan));
            duration = tr("%1:%2 min").arg(seconds / 60)
                    .arg(seconds % 60, 2, 10, QLatin1Char('0'));
        }
        const QString text = tr("Span: %1").arg(duration);
        const QColor spanColor = contrastColor();
        QColor spanBackground = spanColor.lightness() < 128
                ? QColor(255, 255, 255) : QColor(0, 0, 0);
        spanBackground.setAlpha(180);
        const int textWidth = metrics.horizontalAdvance(text);
        const QRect textRect(std::max(2, width() - textWidth - 10),
                             4, textWidth + 8, metrics.height() + 2);
        painter.fillRect(textRect, spanBackground);
        painter.setPen(spanColor);
        painter.drawText(textRect, Qt::AlignCenter, text);
    }

    // Clicked peak marker.
    if (m_hasPeak) {
        const int y = frequencyToY(m_peakFrequency);
        if (y >= 0 && y < height()) {
            const QColor marker = contrastColor();
            painter.setPen(QPen(marker, 1, Qt::DashLine));
            painter.drawLine(0, y, width(), y);

            const QString text =
                    Spectrum::formatFrequency(m_peakFrequency)
                    + u" ("_s
                    + Spectrum::noteLabel(m_peakFrequency, m_a4)
                    + u")"_s;
            const int textWidth = metrics.horizontalAdvance(text);
            const int textHeight = metrics.height();
            int x = width() - textWidth - 12;
            int textY = y - textHeight - 4;
            if (textY < 2)
                textY = y + 4;
            x = std::max(4, x);
            const QRect textRect(x - 4, textY - 1,
                                 textWidth + 8, textHeight + 2);
            const QColor overlayText =
                    marker.lightness() < 128 ? QColor(255, 255, 255)
                                             : QColor(0, 0, 0);
            QColor textBackground = marker;
            textBackground.setAlpha(200);
            painter.fillRect(textRect, textBackground);
            painter.setPen(overlayText);
            painter.drawText(textRect.adjusted(4, 1, -4, -1),
                             Qt::AlignLeft | Qt::AlignVCenter, text);
        }
    }
}

void SpectrogramView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton
            || event->button() == Qt::MiddleButton) {
        m_panning = false;
        m_pressPos = event->position().toPoint();
        m_pressViewMin = m_viewMinFreq;
        m_pressViewMax = m_viewMaxFreq;
        m_pressViewEnd = m_viewEnd;
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void SpectrogramView::mouseMoveEvent(QMouseEvent *event)
{
    const bool left = event->buttons() & Qt::LeftButton;
    const bool middle = event->buttons() & Qt::MiddleButton;
    if (!left && !middle) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    const QPoint pos = event->position().toPoint();
    if (!m_panning
            && (pos - m_pressPos).manhattanLength() > 3) {
        m_panning = true;
        setCursor(Qt::ClosedHandCursor);
    }
    if (m_panning) {
        const double span = m_pressViewMax - m_pressViewMin;
        const double dy = double(pos.y() - m_pressPos.y());
        const double shift = height() > 0
                ? dy / height() * span : 0.0;
        m_viewMinFreq = m_pressViewMin + shift;
        m_viewMaxFreq = m_pressViewMax + shift;
        clampViewRange();

        if (m_timeScale > 0.0) {
            // Drag horizontally to move the time view: dragging right reveals
            // older columns (the content follows the hand).
            const double dx = double(pos.x() - m_pressPos.x());
            m_viewEnd = m_pressViewEnd - dx / m_timeScale;
        }
        clampTimeView();
        renderHistory();
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void SpectrogramView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !m_panning) {
        const QPoint position = event->position().toPoint();
        emit peakClicked(yToFrequency(position.y()), position.x());
        event->accept();
        m_panning = false;
        unsetCursor();
        return;
    }
    if (event->button() == Qt::LeftButton
            || event->button() == Qt::MiddleButton) {
        m_panning = false;
        unsetCursor();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void SpectrogramView::wheelEvent(QWheelEvent *event)
{
    const int rawY = event->angleDelta().y();
    const int rawX = event->angleDelta().x();
    if (rawY == 0 && rawX == 0) {
        event->ignore();
        return;
    }

    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;
    const QPoint position = event->position().toPoint();
    const double span = m_viewMaxFreq - m_viewMinFreq;

    if (event->modifiers() & Qt::ControlModifier) {
        // A touchpad can report both axes at once; the larger motion wins.
        const bool horizontal = std::abs(rawX) > std::abs(rawY);
        const double steps = (horizontal ? rawX : rawY) / 120.0;
        if (horizontal || shift) {
            // Ctrl+horizontal scroll (or Ctrl+Shift+scroll with a wheel
            // mouse) zooms the frequency axis around the pointer.
            if (span > 0.0) {
                const double cursor = yToFrequency(position.y());
                const double fullSpan = m_fullMaxFreq - m_fullMinFreq;
                const double minSpan = std::min(
                            std::max(1.0, fullSpan / 2000.0), fullSpan);
                double newSpan = span * std::pow(0.8, steps);
                newSpan = std::clamp(newSpan, minSpan, fullSpan);
                const double ratio = newSpan / span;
                const double newMin = cursor - (cursor - m_viewMinFreq) * ratio;
                const double newMax = cursor + (m_viewMaxFreq - cursor) * ratio;
                setViewRange(newMin, newMax);
            }
        } else {
            // Ctrl+scroll zooms the time axis.
            zoomTime(steps, position.x());
        }
        event->accept();
        return;
    }

    int deltaY = rawY;
    int deltaX = rawX;
    // Shift+wheel is the mouse equivalent of a horizontal scroll, so that the
    // frequency axis is reachable without a touchpad. Shift+wheel up scrolls
    // left, like other applications.
    if (shift && deltaX == 0) {
        deltaX = -deltaY;
        deltaY = 0;
    }

    // Settings/Widgets "Invert vertical scrolling" (on by default): scrolling
    // up pans the view up. Turned off, the wheel drags the canvas instead.
    // Horizontal scrolling pans left.
    const double vertical =
            QuteWidget::invertVerticalScroll() ? 1.0 : -1.0;
    if (deltaY != 0 && span > 0.0) {
        const double shiftAmount = vertical * deltaY / 120.0 * span * 0.1;
        setViewRange(m_viewMinFreq + shiftAmount,
                     m_viewMaxFreq + shiftAmount);
    }
    if (deltaX != 0) {
        const double visible = visibleColumnCount();
        if (visible > 0.0) {
            m_viewEnd -= deltaX / 120.0 * visible * 0.1;
            clampTimeView();
            renderHistory();
        }
    }
    event->accept();
}

// ---------------------------------------------------------------------------
// QuteSpectrogram
// ---------------------------------------------------------------------------

QuteSpectrogram::QuteSpectrogram(QWidget *parent) : QuteWidget(parent)
{
    m_view = new SpectrogramView(this);
    m_widget = m_view;
    m_view->show();
    m_view->setContextMenuPolicy(Qt::NoContextMenu);
    m_view->setMouseTracking(true);
    // Spectrograms take keyboard focus during performance.
    m_widget->setFocusPolicy(Qt::StrongFocus);

    setProperty("CSQT_fftsize", 2048);
    setProperty("CSQT_updatefreq", 20);
    setProperty("CSQT_history", 10);
    setProperty("CSQT_windowtype", u"hann"_s);
    setProperty("CSQT_beta", 8.6);
    setProperty("CSQT_minfreq", 0.0);
    setProperty("CSQT_maxfreq", 0.0);
    setProperty("CSQT_colormap", u"viridis"_s);
    setProperty("CSQT_minamp", -90.0);
    setProperty("CSQT_maxamp", 0.0);
    setProperty("CSQT_value", 0.0);

    // Updates are driven by WidgetLayout::updateData(); the elapsed-time
    // credit limits them to the configured update frequency.
    m_updateClock.start();
    m_updateCreditMs = m_period * 1000.0;

    connect(m_view, &SpectrogramView::peakClicked,
            this, &QuteSpectrogram::onPeakClicked);
    connect(this, &QuteWidget::deleteThisWidget, this,
            [this](QuteWidget *) { releaseMonitor(); });

    rebuildWindow();
}

QuteSpectrogram::~QuteSpectrogram() = default;

QuteWidgetType QuteSpectrogram::getWidgetTypeID()
{
    return QuteWidgetType::SPECTROGRAM;
}

QString QuteSpectrogram::getWidgetType()
{
    return u"BSBSpectrogram"_s;
}

QString QuteSpectrogram::getWidgetXmlText()
{
    xmlText.clear();
    QXmlStreamWriter writer(&xmlText);
    createXmlWriter(writer);
    writer.writeTextElement(u"fftsize"_s, QString::number(m_fftSize));
    writer.writeTextElement(u"updatefreq"_s, QString::number(m_updateFreq));
    writer.writeTextElement(u"history"_s, QString::number(m_historySeconds));
    writer.writeTextElement(u"windowtype"_s,
                            Spectrum::windowTypeName(m_windowType));
    writer.writeTextElement(u"beta"_s, QString::number(m_beta, 'g', 12));
    writer.writeTextElement(u"minfreq"_s,
                            QString::number(m_minFreq, 'g', 12));
    writer.writeTextElement(u"maxfreq"_s,
                            QString::number(m_maxFreq, 'g', 12));
    writer.writeTextElement(u"colormap"_s, m_colormap);
    writer.writeTextElement(u"minamp"_s,
                            QString::number(m_minAmp, 'g', 12));
    writer.writeTextElement(u"maxamp"_s,
                            QString::number(m_maxAmp, 'g', 12));
    writer.writeEndElement();
    return xmlText;
}

void QuteSpectrogram::setCsoundUserData(CsoundUserData *ud)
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
    updateMonitor();
    syncViewSettings();
}

void QuteSpectrogram::updateMonitor()
{
    if (m_csoundUserData == nullptr || m_csoundUserData->csEngine == nullptr) {
        releaseMonitor();
        m_activeMonitorName.clear();
        return;
    }

    // The widget's primary channel is the audio channel: a one-way transport
    // from Csound to CsoundQt.
    const QString name = m_channel.trimmed();
    if (name == m_activeMonitorName)
        return;

    releaseMonitor();
    m_activeMonitorName = name;
    if (!name.isEmpty())
        m_monitor = m_csoundUserData->csEngine->acquireAudioMonitor(name);
    clearSpectrum();
}

void QuteSpectrogram::releaseMonitor()
{
    if (m_monitor != nullptr && m_csoundUserData != nullptr
            && m_csoundUserData->csEngine != nullptr)
        m_csoundUserData->csEngine->releaseAudioMonitor(m_monitor);
    m_monitor = nullptr;
}

void QuteSpectrogram::rebuildWindow()
{
    m_window = Spectrum::makeWindow(m_windowType, m_fftSize, m_beta);
}

void QuteSpectrogram::clearSpectrum()
{
    m_spectrumDb.clear();
    m_view->clear();
    m_hasPeak = false;
    m_peakFrequency = 0.0;
}

void QuteSpectrogram::updateTimerInterval()
{
    if (m_updateClock.isValid())
        m_updateClock.restart();
    m_updateCreditMs = 0.0;
    if (m_view != nullptr) {
        m_view->setUpdatePeriod(m_period);
        m_view->setHistorySeconds(m_historySeconds);
    }
}

int QuteSpectrogram::clampFftSize(int value)
{
    static const int allowed[] = {512, 1024, 2048, 4096, 8192};
    int best = allowed[0];
    for (int candidate : allowed) {
        if (std::abs(candidate - value) < std::abs(best - value))
            best = candidate;
    }
    return best;
}

void QuteSpectrogram::applyInternalProperties()
{
    QuteWidget::applyInternalProperties();

    // The primary channel (CSQT_objectName) is the audio channel: it carries
    // samples from Csound to CsoundQt. It can also be addressed as
    // "<channel>/<property>" from Csound.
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

    int historySeconds = property("CSQT_history").toInt();
    if (historySeconds <= 0)
        historySeconds = 10;
    historySeconds = std::clamp(historySeconds, 1, 60);
    m_historySeconds = historySeconds;
    setProperty("CSQT_history", m_historySeconds);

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

    m_colormap = SpectrogramView::canonicalColormap(
                property("CSQT_colormap").toString());
    setProperty("CSQT_colormap", m_colormap);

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

    updateMonitor();
    syncViewSettings();
}

bool QuteSpectrogram::applyProperty(const QString &name)
{
    if (name == u"CSQT_fftsize"_s
            || name == u"CSQT_updatefreq"_s
            || name == u"CSQT_history"_s
            || name == u"CSQT_windowtype"_s
            || name == u"CSQT_beta"_s
            || name == u"CSQT_minfreq"_s
            || name == u"CSQT_maxfreq"_s
            || name == u"CSQT_colormap"_s
            || name == u"CSQT_minamp"_s
            || name == u"CSQT_maxamp"_s) {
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

void QuteSpectrogram::setWidgetEnabled(bool enabled)
{
    QuteWidget::setWidgetEnabled(enabled);
    if (m_view == nullptr)
        return;
    m_view->setEnabled(enabled);
    if (enabled) {
        if (m_view->graphicsEffect() != nullptr)
            m_view->setGraphicsEffect(nullptr);
    } else if (m_view->graphicsEffect() == nullptr) {
        auto *effect = new QGraphicsOpacityEffect(m_view);
        effect->setOpacity(0.35);
        m_view->setGraphicsEffect(effect);
    }
}

double QuteSpectrogram::sampleRate() const
{
    if (m_csoundUserData != nullptr && m_csoundUserData->sampleRate > 0)
        return double(m_csoundUserData->sampleRate);
    return 48000.0;
}

double QuteSpectrogram::tuningA4() const
{
    if (m_csoundUserData != nullptr && m_csoundUserData->csound != nullptr) {
        const double a4 = double(csoundGetA4(m_csoundUserData->csound));
        if (std::isfinite(a4) && a4 > 0.0)
            return a4;
    }
    return 440.0;
}

double QuteSpectrogram::nyquist() const
{
    return std::max(1.0, sampleRate() * 0.5);
}

double QuteSpectrogram::effectiveMaxFreq() const
{
    const double nyq = nyquist();
    return m_maxFreq > 0.0 ? std::min(m_maxFreq, nyq) : nyq;
}

void QuteSpectrogram::syncViewSettings()
{
    const double nyq = nyquist();
    const int bins = m_fftSize / 2 + 1;

    m_view->setColormap(m_colormap);
    m_view->setAmplitudeRange(m_minAmp, m_maxAmp);
    m_view->setTuning(tuningA4());
    m_view->setSpectrumInfo(bins, nyq);

    double fullMin = std::clamp(m_minFreq, 0.0, nyq);
    double fullMax = effectiveMaxFreq();
    if (fullMax <= fullMin) {
        fullMin = 0.0;
        fullMax = nyq;
    }
    m_view->setFrequencyBounds(fullMin, fullMax);
    m_view->setHistorySeconds(m_historySeconds);
    updateTimerInterval();
}

void QuteSpectrogram::updateData()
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

    if (!isWidgetEnabled() || !isVisible())
        return;
    if (m_csoundUserData == nullptr || m_csoundUserData->csEngine == nullptr)
        return;
    if (!m_csoundUserData->csEngine->isRunning())
        return;

    updateMonitor();
    if (m_monitor == nullptr)
        return;
    if (m_fftSize <= 0)
        return;
    if (m_window.size() != m_fftSize)
        rebuildWindow();

    RingBuffer *buffer = &m_monitor->buffer;
    if (buffer->size < m_fftSize)
        return;

    QVector<double> samples(m_fftSize);
    buffer->lock();
    const int size = buffer->size;
    long offset = buffer->currentPos - m_fftSize;
    if (offset < 0)
        offset += size;
    for (int i = 0; i < m_fftSize; ++i)
        samples[i] = double(buffer->buffer.at((offset + i) % size));
    buffer->unlock();

    m_spectrumDb = Spectrum::analyze(samples, m_window, m_fftSize);
    if (m_spectrumDb.isEmpty())
        return;

    const double nyq = nyquist();
    const int bins = m_spectrumDb.size();
    m_view->setSpectrumInfo(bins, nyq);

    double fullMin = std::clamp(m_minFreq, 0.0, nyq);
    double fullMax = m_maxFreq > 0.0 ? std::min(m_maxFreq, nyq) : nyq;
    if (fullMax <= fullMin) {
        fullMin = 0.0;
        fullMax = nyq;
    }
    m_view->setFrequencyBounds(fullMin, fullMax);
    m_view->addSpectrumColumn(m_spectrumDb);
}

void QuteSpectrogram::onPeakClicked(double frequency, int columnX)
{
    const QVector<float> *column = m_view->columnAtX(columnX);
    if (column != nullptr && !column->isEmpty()) {
        QVector<double> spectrum;
        spectrum.reserve(column->size());
        for (float value : *column)
            spectrum.append(double(value));
        findNearestPeak(frequency, spectrum);
    } else {
        findNearestPeak(frequency, m_spectrumDb);
    }
}

void QuteSpectrogram::findNearestPeak(
        double clickFrequency, const QVector<double> &spectrum)
{
    const int bins = spectrum.size();
    if (bins < 3)
        return;

    const double nyq = nyquist();
    const double span =
            m_view->displayMaxFreq() - m_view->displayMinFreq();
    const int height = std::max(1, m_view->height());
    const double binHz = nyq / (bins - 1);

    const double windowPx = std::clamp(height / 10.0, 8.0, 48.0);
    const double windowHz =
            std::max(binHz * 2.0, windowPx * span / height);
    const double binsPerPixel =
            (bins - 1) * (span / std::max(nyq, 1.0)) / height;
    const int step = std::max(1, int(std::lround(binsPerPixel)));

    const int peakBin = Spectrum::nearestPeakIndex(
                spectrum, nyq, clickFrequency, windowHz, step);
    if (peakBin < 0)
        return;

    double peakFrequency = peakBin * binHz;
    if (peakBin > 0 && peakBin + 1 < bins) {
        const double a0 =
                std::pow(10.0, spectrum.at(peakBin - 1) / 20.0);
        const double a1 =
                std::pow(10.0, spectrum.at(peakBin) / 20.0);
        const double a2 =
                std::pow(10.0, spectrum.at(peakBin + 1) / 20.0);
        const double f0 = (peakBin - 1) * binHz;
        const double f1 = peakBin * binHz;
        const double f2 = (peakBin + 1) * binHz;
        const double denominator = a0 * a0 + a1 * a1 + a2 * a2;
        if (denominator > 0.0) {
            peakFrequency = (f0 * a0 * a0 + f1 * a1 * a1
                             + f2 * a2 * a2) / denominator;
        }
    }

    m_hasPeak = true;
    m_peakFrequency = std::clamp(peakFrequency, 0.0, nyq);
    m_view->setPeakFrequency(m_peakFrequency, true);
}

void QuteSpectrogram::createPropertiesDialog()
{
    QuteWidget::createPropertiesDialog();
    dialog->setWindowTitle(tr("Spectrogram"));

    const QString channelTip =
            tr("Name of the Csound audio channel to analyze, for example "
               "created with chnset asignal, \"spec\".");
    channelLabel->setToolTip(channelTip);
    nameLineEdit->setToolTip(channelTip);

    int row = 4;
    const int spinWidth = 90;
    const int comboWidth = 90;
    // Labels in the second control column are right-aligned, so the column
    // width is the visible gap between the two control columns. Hidden labels
    // (Kaiser Beta) do not contribute, so set a common minimum to keep the
    // Spectrogram and Spectrograph dialogs aligned.
    layout->setColumnMinimumWidth(2, 70);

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
    m_updateFreqSpin = new CSpinBox(dialog);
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
    m_betaSpin = new CompactDoubleSpinBox(dialog);
    m_betaSpin->setRange(0.0, 20.0);
    m_betaSpin->setDecimals(2);
    m_betaSpin->setSingleStep(0.1);
    m_betaSpin->setFixedWidth(spinWidth);
    layout->addWidget(m_betaSpin, row, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);
    ++row;

    label = new QLabel(tr("History"), dialog);
    label->setToolTip(tr("Longest time span the widget can display. The time "
                         "axis is scaled so the history fills the widget "
                         "width."));
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_historySpin = new CSpinBox(dialog);
    m_historySpin->setRange(1, 60);
    m_historySpin->setSuffix(tr(" s"));
    m_historySpin->setFixedWidth(comboWidth);
    m_historySpin->setToolTip(label->toolTip());
    layout->addWidget(m_historySpin, row, 1,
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

    const int maxFrequency = int(std::lround(sampleRate() * 0.5));

    m_minFreqSpin = new CSpinBox(dialog);
    m_minFreqSpin->setRange(0, maxFrequency);
    m_minFreqSpin->setSingleStep(10);
    m_minFreqSpin->setSuffix(tr(" Hz"));
    m_minFreqSpin->setFixedWidth(spinWidth);
    m_minFreqSpin->setToolTip(tr("Lowest displayed frequency."));

    m_maxFreqSpin = new CSpinBox(dialog);
    m_maxFreqSpin->setRange(0, maxFrequency);
    m_maxFreqSpin->setSingleStep(10);
    m_maxFreqSpin->setSuffix(tr(" Hz"));
    m_maxFreqSpin->setFixedWidth(spinWidth);
    m_maxFreqSpin->setToolTip(tr("Highest displayed frequency. The Nyquist "
                                 "value follows the Csound sample rate."));

    addRangeRow(row, tr("Frequency Range"), m_minFreqSpin, m_maxFreqSpin);
    ++row;

    m_minAmpSpin = new CSpinBox(dialog);
    m_minAmpSpin->setRange(-200, 0);
    m_minAmpSpin->setSingleStep(3);
    m_minAmpSpin->setSuffix(tr(" dB"));
    m_minAmpSpin->setFixedWidth(spinWidth);
    m_minAmpSpin->setToolTip(tr("Amplitude mapped to the low end of the "
                                "colormap, in dB."));

    m_maxAmpSpin = new CSpinBox(dialog);
    m_maxAmpSpin->setRange(-200, 0);
    m_maxAmpSpin->setSingleStep(3);
    m_maxAmpSpin->setSuffix(tr(" dB"));
    m_maxAmpSpin->setFixedWidth(spinWidth);
    m_maxAmpSpin->setToolTip(tr("Amplitude mapped to the high end of the "
                                "colormap, in dB."));

    addRangeRow(row, tr("Amplitude Range"), m_minAmpSpin, m_maxAmpSpin);
    ++row;

    label = new QLabel(tr("Colormap"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_colormapCombo = new QComboBox(dialog);
    for (const QString &name : SpectrogramView::colormapNames()) {
        QString caption = name;
        caption[0] = caption.at(0).toUpper();
        m_colormapCombo->addItem(caption, name);
    }
    m_colormapCombo->setFixedWidth(comboWidth);
    layout->addWidget(m_colormapCombo, row, 1, 1, 3,
                      Qt::AlignLeft | Qt::AlignVCenter);

    const int fftIndex = m_fftSizeCombo->findData(m_fftSize);
    m_fftSizeCombo->setCurrentIndex(fftIndex >= 0 ? fftIndex : 2);
    m_updateFreqSpin->setValue(m_updateFreq);
    m_historySpin->setValue(m_historySeconds);
    const int windowIndex = m_windowCombo->findData(
                Spectrum::windowTypeName(m_windowType));
    m_windowCombo->setCurrentIndex(windowIndex >= 0 ? windowIndex : 0);
    m_betaSpin->setValue(m_beta);
    m_minFreqSpin->setValue(int(std::lround(m_minFreq)));
    m_maxFreqSpin->setValue(int(std::lround(
                                      m_maxFreq > 0.0 ? m_maxFreq
                                                      : sampleRate() * 0.5)));
    m_minAmpSpin->setValue(int(std::lround(m_minAmp)));
    m_maxAmpSpin->setValue(int(std::lround(m_maxAmp)));
    const int colormapIndex = m_colormapCombo->findData(m_colormap);
    m_colormapCombo->setCurrentIndex(colormapIndex >= 0 ? colormapIndex : 0);

    auto updateBetaEnabled = [this]() {
        if (m_betaSpin == nullptr || m_windowCombo == nullptr)
            return;
        const bool kaiser = m_windowCombo->currentData().toString()
                == u"kaiser"_s;
        m_betaSpin->setVisible(kaiser);
        if (m_betaLabel != nullptr)
            m_betaLabel->setVisible(kaiser);
    };
    connect(m_windowCombo, &QComboBox::currentIndexChanged,
            dialog, [updateBetaEnabled](int) { updateBetaEnabled(); });
    updateBetaEnabled();
}

void QuteSpectrogram::applyProperties()
{
    setProperty("CSQT_fftsize",
                m_fftSizeCombo->currentData().toInt());
    setProperty("CSQT_updatefreq", m_updateFreqSpin->value());
    setProperty("CSQT_history", m_historySpin->value());
    setProperty("CSQT_windowtype",
                m_windowCombo->currentData().toString());
    setProperty("CSQT_beta", m_betaSpin->value());
    setProperty("CSQT_minfreq", m_minFreqSpin->value());

    const double sr = sampleRate();
    const double maxFreq = m_maxFreqSpin->value();
    setProperty("CSQT_maxfreq",
                maxFreq >= sr * 0.5 - 0.5 ? 0.0 : maxFreq);
    setProperty("CSQT_colormap",
                m_colormapCombo->currentData().toString());
    setProperty("CSQT_minamp", m_minAmpSpin->value());
    setProperty("CSQT_maxamp", m_maxAmpSpin->value());

    QuteWidget::applyProperties();
}

QHash<QString, QString> QuteSpectrogram::propertyDescriptions() const
{
    QHash<QString, QString> descriptions =
            QuteWidget::propertyDescriptions();
    descriptions.insert(u"fftsize"_s,
                        tr("FFT size: 512, 1024, 2048, 4096 or 8192."));
    descriptions.insert(u"updatefreq"_s,
                        tr("FFT updates per second (1 to 30)."));
    descriptions.insert(u"history"_s,
                        tr("Longest displayed time span, in seconds (1 to "
                           "60). The time axis is scaled so the history fills "
                           "the widget width."));
    descriptions.insert(u"windowtype"_s,
                        tr("Analysis window: hann, hanning or kaiser."));
    descriptions.insert(u"beta"_s,
                        tr("Kaiser window beta."));
    descriptions.insert(u"minfreq"_s,
                        tr("Lowest displayed frequency."));
    descriptions.insert(u"maxfreq"_s,
                        tr("Highest displayed frequency; 0 follows "
                           "Nyquist."));
    descriptions.insert(u"colormap"_s,
                        tr("Colormap: viridis, magma, inferno, plasma, "
                           "grayscale or hot."));
    descriptions.insert(u"minamp"_s,
                        tr("Amplitude in dB mapped to the low end of the "
                           "colormap."));
    descriptions.insert(u"maxamp"_s,
                        tr("Amplitude in dB mapped to the high end of the "
                           "colormap."));
    return descriptions;
}
