#include "qutetable.h"
#include "src/types.h"
#include "spinbox.h"

#include <cmath>
#include <cstring>
#include <QByteArray>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QHash>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRect>
#include <QRectF>
#include <QResizeEvent>
#include <QString>
#include <QStringList>
#include <QStringView>
#include <QTimer>
#include <QWheelEvent>
#include <QXmlStreamWriter>

using namespace Qt::StringLiterals;

namespace {

// Csound may load f-tables asynchronously (e.g. gen 1 reading an audio file),
// so wait before asking the table for its sample rate. If it is not available
// yet, retry with a growing, bounded delay (see qutewaveform.cpp).
const int tableSampleRateSettleMs = 100;
const int tableSampleRatePollMs = 100;
const int tableSampleRateMaxAttempts = 4;

// A pen wider than one pixel makes Qt stroke the whole curve into an
// antialiased polygon, which is about a hundred times slower than the
// one-pixel line rasterizer for a dense curve. Table plots emulate a thicker
// line by drawing the curve several times with small offsets instead. The
// offsets cover a disc; the step grows with the width so the number of passes
// stays bounded (very wide lines may show slight banding).
const QVector<QPointF> &thickLineOffsets(int width)
{
    static QHash<int, QVector<QPointF>> cache;
    const auto existing = cache.constFind(width);
    if (existing != cache.constEnd())
        return existing.value();

    QVector<QPointF> offsets;
    const double radius = (width - 1) / 2.0;
    const double step = radius > 2.0 ? radius / 2.0 : 1.0;
    for (double dy = -radius; dy <= radius + 1e-9; dy += step) {
        for (double dx = -radius; dx <= radius + 1e-9; dx += step) {
            if (dx * dx + dy * dy > radius * radius + 0.25)
                continue;
            offsets.append(QPointF(dx, dy));
        }
    }
    if (offsets.isEmpty())
        offsets.append(QPointF(0.0, 0.0));
    return cache.insert(width, offsets).value();
}

QuteTableWidget::PlotType tablePlotTypeFromString(const QString &type)
{
    const QString value = type.trimmed().toLower();
    if (value == "bar"_L1) {
        return QuteTableWidget::Bar;
    }
    if (value == "filledline"_L1 || value == "filled"_L1
            || value == "filled line"_L1) {
        return QuteTableWidget::FilledLine;
    }
    return QuteTableWidget::Line;
}

} // namespace


enum CsoundEngineStatus {
    Running=0,
    UserDataNotSet,
    CsoundInstanceNotSet,
    EngineNotSet,
    NotRunning
};


inline CsoundEngineStatus csoundEngineStatus(CsoundUserData *ud) {
    if(ud == nullptr) {
        return CsoundEngineStatus::UserDataNotSet;
    }
    if(ud->csound == nullptr) {
        return CsoundEngineStatus::CsoundInstanceNotSet;
    }
    if(ud->csEngine == nullptr) {
        return CsoundEngineStatus::EngineNotSet;
    }
    if(!ud->csEngine->isRunning()) {
        return CsoundEngineStatus::NotRunning;
    }
    return CsoundEngineStatus::Running;
}

void QuteTableWidget::updatePanelFonts()
{
	gridFont.setPixelSize(WidgetUi::pointsToPixels(this, BundledFonts::rulerPixelSize()));
	gridFontMetrics = QFontMetrics(gridFont);
}


// ----------------------
QuteTableWidget::~QuteTableWidget() {
}




void QuteTableWidget::reset() {
    // This needs to be called with the lock
    m_tabnum = 0;
    m_running = false;
    // Forget the table number so a later run cannot persist an unrelated table
    // (possibly from a fresh Csound instance) into the snapshot.
    m_snapshotTabnum.store(0, std::memory_order_relaxed);
    // A later run gets a fresh Csound instance, so its tables must be queried
    // again. Keep m_tableSampleRate so the snapshot keeps its time axis.
    m_sampleRateTable = -1;
    m_sampleRateQueryActive = false;
    m_sampleRateQueryAttempt = 0;
    // Keep the table copy (if any) so the last plot survives the stop.
    showSnapshot();
}

void QuteTableWidget::startSampleRateQuery()
{
    // Only the auto mode (sample rate == 0) needs the table's sample rate, and
    // only while a table is being performed.
    if (m_sampleRate > 0.0 || m_sampleRateQueryActive)
        return;
    if (!m_running || m_tabnum <= 0)
        return;
    if (m_sampleRateTable == m_tabnum)
        return; // already resolved for this table
    m_sampleRateQueryActive = true;
    m_sampleRateQueryAttempt = 0;
    QTimer::singleShot(tableSampleRateSettleMs, this,
                       &QuteTableWidget::querySampleRate);
}

void QuteTableWidget::querySampleRate()
{
    if (!m_sampleRateQueryActive || m_sampleRate > 0.0
            || !m_running || m_tabnum <= 0) {
        m_sampleRateQueryActive = false;
        return;
    }
    CsoundUserData *ud = m_ud;
    bool issued = false;
    if (ud != nullptr && ud->perfThread != nullptr && ud->playMutex != nullptr
            && ud->playMutex->tryLock(1)) {
        // Do not query while Csound is being torn down or is not performing.
        if (ud->perfThread->GetStatus() == 0) {
            m_detectedSampleRate.store(0, std::memory_order_relaxed);
            m_sampleRateReady.store(0, std::memory_order_relaxed);
            const QByteArray code =
                    u"return(ftsr(%1))"_s.arg(m_tabnum).toLatin1();
            ud->perfThread->EvalCode(code.constData(),
                                     &QuteTableWidget::sampleRateQueryCallback,
                                     this);
            issued = true;
        }
        ud->playMutex->unlock();
    }
    if (issued) {
        QTimer::singleShot(tableSampleRatePollMs, this,
                           &QuteTableWidget::finishSampleRateQuery);
    } else {
        retrySampleRateQuery();
    }
}

void QuteTableWidget::finishSampleRateQuery()
{
    if (!m_sampleRateQueryActive)
        return;
    if (m_sampleRateReady.load(std::memory_order_acquire) > 0) {
        const int sampleRate =
                m_detectedSampleRate.load(std::memory_order_relaxed);
        m_sampleRateQueryActive = false;
        m_sampleRateTable = m_tabnum;
        const double rate = sampleRate > 0 ? double(sampleRate) : 0.0;
        if (rate != m_tableSampleRate) {
            m_tableSampleRate = rate;
            update();
        }
        return;
    }
    retrySampleRateQuery();
}

void QuteTableWidget::retrySampleRateQuery()
{
    if (!m_sampleRateQueryActive
            || ++m_sampleRateQueryAttempt >= tableSampleRateMaxAttempts) {
        // Give up: the table may not define a sample rate, in which case the
        // auto mode falls back to 1.
        m_sampleRateQueryActive = false;
        m_sampleRateTable = m_tabnum;
        update();
        return;
    }
    QTimer::singleShot(tableSampleRateSettleMs * (1 << m_sampleRateQueryAttempt),
                       this, &QuteTableWidget::querySampleRate);
}

void QuteTableWidget::sampleRateQueryCallback(cs_float out, void *userdata)
{
    // Runs on the performance thread; only touch atomics here.
    auto *widget = static_cast<QuteTableWidget *>(userdata);
    if (widget == nullptr)
        return;
    widget->m_detectedSampleRate.store(int(out), std::memory_order_relaxed);
    widget->m_sampleRateReady.store(1, std::memory_order_release);
}

void QuteTableWidget::persistTable(CSOUND *cs) {
    // Called by the engine on the stopping thread, while the Csound instance is
    // still alive. Copy the table so the display can survive the teardown.
    const int tabnum = m_snapshotTabnum.load(std::memory_order_relaxed);
    if (cs == nullptr || tabnum <= 0) {
        return;
    }
    const int len = csoundTableLength(cs, tabnum);
    cs_float *data = nullptr;
    if (len > 0) {
        csoundGetTable(cs, &data, tabnum);
    }
    if (len <= 0 || data == nullptr) {
        return;
    }
    m_snapshot.resize(len);
    memcpy(m_snapshot.data(), data, size_t(len) * sizeof(cs_float));
    m_hasSnapshot.store(true, std::memory_order_release);
}

void QuteTableWidget::showSnapshot() {
    const bool hasSnapshot = !m_snapshot.isEmpty();
    m_hasSnapshot.store(hasSnapshot, std::memory_order_release);
    if (!hasSnapshot) {
        m_data = nullptr;
        m_tabsize = 0;
        m_path.clear();
        m_fillRects.clear();
        m_barRects.clear();
        m_points.clear();
        m_visibleCount = 0;
        update();
        return;
    }
    m_data = m_snapshot.data();
    buildPath(m_snapshot.constData(), m_snapshot.size());
    update();
}

void QuteTableWidget::setLineWidth(int width)
{
    width = qMax(1, width);
    if (m_lineWidth == width) {
        return;
    }
    m_lineWidth = width;
    update();
}

void QuteTableWidget::setPlotType(PlotType type)
{
    if (m_plotType == type) {
        return;
    }
    m_plotType = type;
    // Point markers sit at the sample position for line plots and at the bar
    // centre for bar plots, so the cached marker positions must be rebuilt.
    rebuildPath();
}

int QuteTableWidget::visiblePointCount() const
{
    if (m_tabsize <= 0) {
        return 0;
    }
    const double zoom = m_zoom > 0.0 ? m_zoom : 1.0;
    const int visible = int(double(m_tabsize) / zoom);
    return qBound(1, visible, m_tabsize);
}

bool QuteTableWidget::canShowPoints() const
{
    const int visible = visiblePointCount();
    if (visible <= 0) {
        // The table size is not known yet; allow the setting and enforce the
        // condition again when drawing.
        return plotRect().width() > 0.0;
    }
    return plotRect().width() > double(visible);
}

void QuteTableWidget::updateVisibleRange()
{
    if (m_tabsize <= 0) {
        m_visibleCount = 0;
        m_viewStart = 0;
        return;
    }
    m_visibleCount = visiblePointCount();
    m_viewStart = qBound(0, m_viewStart, m_tabsize - m_visibleCount);
}

void QuteTableWidget::setZoom(double zoom)
{
    zoom = qBound(1.0, zoom, 1.0e6);
    if (qFuzzyCompare(m_zoom, zoom)) {
        return;
    }
    m_zoom = zoom;
    rebuildPath();
}

void QuteTableWidget::rebuildPath()
{
    QMutexLocker locker(&mutex);
    if (m_running && m_tabnum > 0) {
        updatePath();
    } else if (m_hasSnapshot.load(std::memory_order_acquire)
               && !m_snapshot.isEmpty()) {
        buildPath(m_snapshot.constData(), m_snapshot.size());
    } else {
        update();
    }
}


QRectF QuteTableWidget::plotRect() const
{
    const QRect r = rect();
    constexpr int tickLength = 6;
    constexpr int textGap = 3;
    // Top margin holds the table size, the bottom one the x tick labels.
    const int topMargin = gridFontMetrics.height() + 3;
    const int rightMargin = m_margin;
    const int bottomMargin = gridFontMetrics.height() + tickLength + textGap + 1;

    const int usableHeight = qMax(1, r.height() - topMargin - bottomMargin);
    const int targetTicks = qBound(2, usableHeight / 34, 10);
    double yMin = 0.0;
    double yMax = 0.0;
    visibleYRange(&yMin, &yMax);
    const double step = niceTickStep(yMax - yMin, targetTicks);

    // The left margin has to fit the widest tick label.
    const int labelWidth = qMax(
                gridFontMetrics.horizontalAdvance(formatTickValue(yMax, step)),
                gridFontMetrics.horizontalAdvance(formatTickValue(yMin, step)));
    constexpr int labelGap = 5;
    int leftMargin = labelWidth + tickLength + labelGap;
    // Never let the labels eat more than a third of the widget.
    leftMargin = qBound(m_margin, leftMargin, qMax(m_margin, r.width() / 3));

    return QRectF(r.left() + leftMargin,
                  r.top() + topMargin,
                  qMax(0, r.width() - leftMargin - rightMargin),
                  qMax(0, r.height() - topMargin - bottomMargin));
}

void QuteTableWidget::visibleYRange(double *miny, double *maxy) const
{
    const double baseMin = m_miny;
    const double baseMax = m_maxy;
    const double baseSpan = baseMax - baseMin;
    if (!(baseSpan > 0.0)) {
        *miny = baseMin;
        *maxy = baseMax;
        return;
    }
    const double span = baseSpan / std::max(1.0, m_yZoom);
    double center = m_yCenterValid ? m_yCenter : (baseMin + baseMax) * 0.5;
    // Keep the window inside the data range. At zoom 1 this pins the centre.
    center = std::clamp(center, baseMin + span * 0.5, baseMax - span * 0.5);
    *miny = center - span * 0.5;
    *maxy = center + span * 0.5;
}

void QuteTableWidget::zoomY(double factor, const QPointF &anchor)
{
    const QRectF plot = plotRect();
    double viewMin = 0.0;
    double viewMax = 0.0;
    visibleYRange(&viewMin, &viewMax);
    const double baseSpan = m_maxy - m_miny;
    const double oldSpan = viewMax - viewMin;
    if (!(baseSpan > 0.0) || !(oldSpan > 0.0) || !(factor > 0.0))
        return;

    double t = 0.5;
    if (plot.height() > 0.0)
        t = (anchor.y() - plot.top()) / plot.height();
    t = std::clamp(t, 0.0, 1.0);

    const double newZoom = std::clamp(m_yZoom * factor, 1.0, 1.0e6);
    if (qFuzzyCompare(newZoom, m_yZoom))
        return;
    // Data value under the pointer before the zoom.
    const double value = viewMax - t * oldSpan;
    m_yZoom = newZoom;
    const double newSpan = baseSpan / m_yZoom;
    m_yCenter = value - newSpan * 0.5 + t * newSpan;
    m_yCenterValid = true;
    rebuildPath();
}

void QuteTableWidget::panY(double steps)
{
    if (steps == 0.0)
        return;
    double viewMin = 0.0;
    double viewMax = 0.0;
    visibleYRange(&viewMin, &viewMax);
    const double span = viewMax - viewMin;
    if (!(span > 0.0))
        return;
    // Positive steps (wheel up) move the view up along the value axis.
    m_yCenter = (viewMin + viewMax) * 0.5 + steps * span * 0.1;
    m_yCenterValid = true;
    rebuildPath();
}

void QuteTableWidget::resetYView()
{
    if (m_yZoom == 1.0 && !m_yCenterValid)
        return;
    m_yZoom = 1.0;
    m_yCenterValid = false;
    m_yCenter = 0.0;
    rebuildPath();
}

double QuteTableWidget::valueToY(double value, const QRectF &plot) const
{
    double miny = 0.0;
    double maxy = 0.0;
    visibleYRange(&miny, &maxy);
    const double range = maxy - miny;
    if (!(range > 0.0))
        return plot.center().y();
    return plot.bottom() - (value - miny) / range * plot.height();
}

double QuteTableWidget::niceTickStep(double range, int targetTicks)
{
    if (!(range > 0.0) || !std::isfinite(range) || targetTicks <= 0)
        return 1.0;
    const double raw = range / targetTicks;
    if (!(raw > 0.0) || !std::isfinite(raw))
        return 1.0;
    const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
    const double fraction = raw / magnitude;
    double nice = 10.0;
    if (fraction <= 1.0)
        nice = 1.0;
    else if (fraction <= 2.0)
        nice = 2.0;
    else if (fraction <= 5.0)
        nice = 5.0;
    return nice * magnitude;
}

QString QuteTableWidget::formatTickValue(double value, double step) const
{
    // Avoid displaying "-0".
    if (qFuzzyIsNull(value) || (step > 0.0 && std::abs(value) < step * 1e-6))
        value = 0.0;
    if (!(step > 0.0) || !std::isfinite(step))
        return QString::number(value, 'g', 4);
    if (step < 1e-6)
        return QString::number(value, 'g', 4);
    if (step >= 1.0)
        return QString::number(qRound64(value));
    int decimals = int(std::ceil(-std::log10(step)));
    decimals = qBound(0, decimals, 6);
    return QString::number(value, 'f', decimals);
}

void QuteTableWidget::paintGrid(QPainter *painter) {
    const QRectF plot = plotRect();
    if (plot.width() < 4.0 || plot.height() < 4.0)
        return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setFont(gridFont);
    painter->setBrush(Qt::NoBrush);

    constexpr int tickLength = 6;
    constexpr int minorTickLength = 3;
    constexpr int textGap = 3;

    // Colour of the tick marks and labels: explicit, or following the
    // background when the property is not set.
    const QColor axisColor = m_axisColor.isValid()
            ? m_axisColor : defaultAxisColor(m_background);
    const QColor textColor = axisColor;
    const int fontHeight = gridFontMetrics.height();

    // ------------------------- y axis -------------------------
    double yMin = 0.0;
    double yMax = 0.0;
    visibleYRange(&yMin, &yMax);
    const int targetTicks = qBound(2, int(plot.height() / 34.0), 10);
    const double step = niceTickStep(yMax - yMin, targetTicks);
    const bool zeroVisible = yMin < 0.0 && yMax > 0.0;
    bool zeroIsTick = false;

    if (step > 0.0) {
        const long long first = (long long)std::ceil((yMin - step * 1e-9) / step);
        const long long last = (long long)std::floor((yMax + step * 1e-9) / step);
        if (last >= first && last - first < 1000) {
            for (long long i = first; i <= last; ++i) {
                const double value = double(i) * step;
                const double y = valueToY(value, plot);
                const bool isZero = zeroVisible && std::abs(value) < step * 1e-6;
                if (isZero)
                    zeroIsTick = true;
                // Major gridline. The zero line uses the same colour.
                painter->setPen(QPen(m_gridColor, 0));
                painter->drawLine(QPointF(plot.left(), y),
                                  QPointF(plot.right(), y));
                // Major tick mark.
                painter->setPen(QPen(axisColor, 0));
                painter->drawLine(QPointF(plot.left() - tickLength, y),
                                  QPointF(plot.left(), y));
                // Tick label, right-aligned in the left margin.
                const QRectF labelRect(0.0, y - fontHeight / 2.0,
                                       plot.left() - tickLength - textGap,
                                       fontHeight);
                painter->setPen(textColor);
                painter->drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter,
                                  formatTickValue(value, step));
            }
        }

        // Minor ticks: five sub-intervals per major tick, no text.
        const int minorDivisions = 5;
        const double minorStep = step / minorDivisions;
        const long long firstMinor =
                (long long)std::ceil((yMin - minorStep * 1e-9) / minorStep);
        const long long lastMinor =
                (long long)std::floor((yMax + minorStep * 1e-9) / minorStep);
        if (lastMinor >= firstMinor && lastMinor - firstMinor < 5000) {
            painter->setPen(QPen(axisColor, 0));
            for (long long i = firstMinor; i <= lastMinor; ++i) {
                if (i % minorDivisions == 0)
                    continue; // already drawn as a major tick
                const double y = valueToY(double(i) * minorStep, plot);
                painter->drawLine(QPointF(plot.left() - minorTickLength, y),
                                  QPointF(plot.left(), y));
            }
        }
    }

    // Always mark zero when it lies inside the range, even if the tick
    // selection would not put a major tick there. It is drawn in the same
    // colour as every other gridline.
    if (zeroVisible && !zeroIsTick) {
        const double y = valueToY(0.0, plot);
        painter->setPen(QPen(m_gridColor, 0));
        painter->drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        const QRectF labelRect(0.0, y - fontHeight / 2.0,
                               plot.left() - tickLength - textGap, fontHeight);
        painter->setPen(textColor);
        painter->drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter,
                          u"0"_s);
    }

    // ------------------------- x axis -------------------------
    if (m_tabsize > 0) {
        updateVisibleRange();
    }
    const double xFactorValue = xFactor();
    const double xStart = double(m_viewStart) * xFactorValue;
    const double xEnd = double(m_viewStart + m_visibleCount) * xFactorValue;
    const double xSpan = xEnd - xStart;
    if (xSpan > 0.0 && std::isfinite(xSpan)) {
        const int xTargetTicks = qBound(2, int(plot.width() / 80.0), 10);
        const double xStep = niceTickStep(xSpan, xTargetTicks);
        if (xStep > 0.0) {
            const long long first =
                    (long long)std::ceil((xStart - xStep * 1e-9) / xStep);
            const long long last =
                    (long long)std::floor((xEnd + xStep * 1e-9) / xStep);
            const int widgetWidth = rect().width();
            for (long long i = first; i <= last && i - first < 1000; ++i) {
                const double value = double(i) * xStep;
                const double x = plot.left()
                        + (value - xStart) / xSpan * plot.width();
                // Major gridline.
                painter->setPen(QPen(m_gridColor, 0));
                painter->drawLine(QPointF(x, plot.top()),
                                  QPointF(x, plot.bottom()));
                // Major tick mark.
                painter->setPen(QPen(axisColor, 0));
                painter->drawLine(QPointF(x, plot.bottom()),
                                  QPointF(x, plot.bottom() + tickLength));
                // Label, centred under the tick and kept inside the widget.
                const QString text = formatTickValue(value, xStep);
                const int textWidth = gridFontMetrics.horizontalAdvance(text);
                const double labelLeft = qBound(0.0, x - textWidth / 2.0,
                                                double(widgetWidth - textWidth));
                const QRectF labelRect(labelLeft, plot.bottom() + tickLength + textGap,
                                       textWidth, fontHeight);
                painter->setPen(textColor);
                painter->drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop,
                                  text);
            }

            // Minor ticks on the x axis, no text.
            const int minorDivisions = 5;
            const double minorStep = xStep / minorDivisions;
            const long long firstMinor =
                    (long long)std::ceil((xStart - minorStep * 1e-9) / minorStep);
            const long long lastMinor =
                    (long long)std::floor((xEnd + minorStep * 1e-9) / minorStep);
            if (lastMinor - firstMinor < 5000) {
                painter->setPen(QPen(axisColor, 0));
                for (long long i = firstMinor; i <= lastMinor; ++i) {
                    if (i % minorDivisions == 0)
                        continue; // already drawn as a major tick
                    const double value = double(i) * minorStep;
                    const double x = plot.left()
                            + (value - xStart) / xSpan * plot.width();
                    painter->drawLine(QPointF(x, plot.bottom()),
                                      QPointF(x, plot.bottom() + minorTickLength));
                }
            }
        }
    }

    // Number of table points, in the free space above the plot.
    painter->setPen(textColor);
    const QRectF sizeRect(plot.left(), 0.0, plot.width(), plot.top());
    painter->drawText(sizeRect, Qt::AlignRight | Qt::AlignBottom,
                      QString::number(m_tabsize));

    painter->restore();
}


void QuteTableWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const bool hasSnapshot = m_hasSnapshot.load(std::memory_order_acquire);
    if(!m_running && !hasSnapshot) {
        painter.setBrush(QColor(176, 0, 32));
        painter.drawRect(this->rect());
        painter.setPen(Qt::white);
        painter.drawText(this->rect(), Qt::AlignCenter, "Stopped");
        if (!isEnabled())
            QuteWidget::paintDisabledOverlay(painter, this->rect());
        return;
    }
    if(m_running && m_tabnum <= 0 && !hasSnapshot) {
        // table not set
        painter.setBrush(QColor(0, 176, 32));
        painter.drawRect(this->rect());
        painter.setPen(Qt::white);
        painter.drawText(this->rect(), Qt::AlignCenter, "Table not set");
        if (!isEnabled())
            QuteWidget::paintDisabledOverlay(painter, this->rect());
        return;
    }
    // running OK (or showing the persisted table after stop)
    painter.setBrush(m_background);
    painter.drawRect(this->rect());
    painter.setBrush(Qt::NoBrush);
    // The frame marks the limits of the plot even when the grid is hidden, so
    // it belongs to the axis and uses the axis colour.
    const QColor axisColor = m_axisColor.isValid()
            ? m_axisColor : defaultAxisColor(m_background);
    painter.setPen(QPen(axisColor, 0));
    painter.drawRect(plotRect());
    // blockSignals(true);
    mutex.lock();
    if(m_showGrid) {
        this->paintGrid(&painter);
    }
    // Keep the plot inside the plotting area so it cannot run over the tick
    // labels or outside the widget.
    painter.save();
    painter.setClipRect(plotRect());
    // Always use the fast one-pixel pen; see thickLineOffsets().
    QPen linePen(m_color, 0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    const auto strokeCurve = [this, &linePen](QPainter &p) {
        p.setPen(linePen);
        p.setBrush(Qt::NoBrush);
        if (m_lineWidth <= 1) {
            p.drawPath(m_path);
            return;
        }
        for (const QPointF &offset : thickLineOffsets(m_lineWidth))
            p.drawPath(m_path.translated(offset));
    };
    switch (m_plotType) {
    case Bar:
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_color);
        painter.drawRects(m_barRects.constData(), m_barRects.size());
        break;
    case FilledLine: {
        QColor fillColor = m_color;
        fillColor.setAlpha(m_color.alpha() / 3);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fillColor);
        painter.drawRects(m_fillRects.constData(), m_fillRects.size());
        strokeCurve(painter);
        break;
    }
    case Line:
    default:
        strokeCurve(painter);
        break;
    }
    if (m_pointRadius > 0 && !m_points.isEmpty()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_color);
        const qreal radius = m_pointRadius;
        for (const QPointF &point : m_points) {
            painter.drawEllipse(point, radius, radius);
        }
    }
    painter.restore();
    mutex.unlock();
    if (!isEnabled())
        QuteWidget::paintDisabledOverlay(painter, this->rect());
    // blockSignals(false);
}

void QuteTableWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    QMutexLocker locker(&mutex);
    if (!m_running && m_hasSnapshot.load(std::memory_order_acquire)
            && !m_snapshot.isEmpty()) {
        buildPath(m_snapshot.constData(), m_snapshot.size());
    } else if (m_running && m_data != nullptr && m_tabsize > 0) {
        buildPath(m_data, m_tabsize);
    }
}

void QuteTableWidget::wheelEvent(QWheelEvent *event)
{
    const int rawY = event->angleDelta().y();
    const int rawX = event->angleDelta().x();
    if ((rawY == 0 && rawX == 0) || m_tabsize <= 0) {
        QWidget::wheelEvent(event);
        return;
    }

    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;

    if (event->modifiers() & Qt::ControlModifier) {
        // A touchpad can report both axes at once; the larger motion wins.
        const bool horizontal = std::abs(rawX) > std::abs(rawY);
        const double steps = (horizontal ? rawX : rawY) / 120.0;
        if (horizontal || shift) {
            // Ctrl+horizontal scroll (or Ctrl+Shift+scroll with a wheel
            // mouse) zooms the value axis around the pointer.
            zoomY(std::pow(1.25, steps), event->position());
        } else {
            // Ctrl+scroll zooms the table axis around the data under the
            // pointer.
            const QRectF plot = plotRect();
            if (plot.width() <= 0.0) {
                QWidget::wheelEvent(event);
                return;
            }
            const double relative = qBound(0.0,
                    (event->position().x() - plot.left()) / plot.width(), 1.0);
            const int oldVisible = visiblePointCount();
            const int indexUnderMouse = m_viewStart
                    + int(relative * oldVisible);
            m_zoom = qBound(1.0, m_zoom * std::pow(1.25, steps), 1.0e6);
            const int newVisible = visiblePointCount();
            m_viewStart = qBound(0,
                                 indexUnderMouse
                                 - int(relative * newVisible),
                                 qMax(0, m_tabsize - newVisible));
            rebuildPath();
        }
        event->accept();
        return;
    }

    int deltaY = rawY;
    int deltaX = rawX;
    // Shift+wheel is the mouse equivalent of a horizontal scroll, so that the
    // value axis is reachable without a touchpad. Shift+wheel up scrolls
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
    if (deltaY != 0)
        panY(vertical * deltaY / 120.0);
    if (deltaX != 0) {
        const int visible = visiblePointCount();
        const int maxStart = qMax(0, m_tabsize - visible);
        m_viewStart = qBound(0,
                             m_viewStart
                             - int(std::lround(deltaX / 120.0 * visible * 0.1)),
                             maxStart);
        rebuildPath();
    }
    event->accept();
}

void QuteTableWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_tabsize > 0) {
        m_panning = true;
        m_pressPos = event->pos();
        m_pressViewStart = m_viewStart;
        double viewMin = 0.0;
        double viewMax = 0.0;
        visibleYRange(&viewMin, &viewMax);
        m_pressYCenter = (viewMin + viewMax) * 0.5;
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void QuteTableWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning && (event->buttons() & Qt::LeftButton)) {
        const QRectF plot = plotRect();
        if (plot.width() > 0.0) {
            const int visible = visiblePointCount();
            const double xscale = double(visible) / plot.width();
            const int dx = event->pos().x() - m_pressPos.x();
            const int maxStart = qMax(0, m_tabsize - visible);
            m_viewStart = qBound(0, m_pressViewStart - int(dx * xscale),
                                 maxStart);
            if (m_yZoom > 1.0) {
                // The content follows the hand: dragging down shows higher
                // values.
                double viewMin = 0.0;
                double viewMax = 0.0;
                visibleYRange(&viewMin, &viewMax);
                const double span = viewMax - viewMin;
                const int dy = event->pos().y() - m_pressPos.y();
                m_yCenter = m_pressYCenter
                        + double(dy) / plot.height() * span;
                m_yCenterValid = true;
            }
            rebuildPath();
        }
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void QuteTableWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_panning) {
        m_panning = false;
        unsetCursor();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void QuteTableWidget::setRange(double maxy) {
    if(maxy == 0.0) {
        m_autorange = true;
    } else {
        m_autorange = false;
        m_maxy = maxy;
        m_miny = -maxy;
    }
}

void QuteTableWidget::setMaxRange(double maxy) {
    // Fixed upper bound; keep the lower bound non-positive so the zero line
    // remains visible.
    m_autorange = false;
    m_maxy = maxy;
    m_miny = qMin(m_miny, 0.0);
    if (m_running)
        updatePath();
    else
        showSnapshot();
    update();
}

void QuteTableWidget::setMinRange(double miny) {
    // Fixed lower bound; keep the upper bound at least 1 so the plot cannot
    // collapse to a negative range.
    m_autorange = false;
    m_miny = miny;
    m_maxy = qMax(m_maxy, 1.0);
    if (m_running)
        updatePath();
    else
        showSnapshot();
    update();
}

void QuteTableWidget::updatePath() {
    if(!m_running || m_tabnum <= 0) {
        QDEBUG << "Not running or table number not set";
        return;
    }

    //CS7 changes
    int tabsize = csoundTableLength(m_ud->csound, m_tabnum);
    if(tabsize <= 0) {
        QDEBUG << "Table not found: " << m_tabnum;
        return;
    }

    // data = new double[tabsize]();  // <--- no need to allocate memory, we get a pointer to the table
    // old: csoundTableCopyOut(m_ud->csound, m_tabnum, data, 0);
    cs_float *data = nullptr;
    int result = csoundGetTable(m_ud->csound, &data, m_tabnum);
    if (result <= 0 || data == nullptr) {
        QDEBUG << "Table could not be read: " << m_tabnum;
        return;
    }

    m_data = data;
    buildPath(data, tabsize);
}

void QuteTableWidget::buildPath(const cs_float *data, int tabsize) {
    m_fillRects.clear();
    m_barRects.clear();
    m_points.clear();

    if (data == nullptr || tabsize <= 0) {
        m_tabsize = 0;
        m_visibleCount = 0;
        m_viewStart = 0;
        m_path.clear();
        return;
    }

    m_tabsize = tabsize;
    updateVisibleRange();

    if(m_autorange) {
        double newmaxy = m_maxy;
        double newminy = m_miny;
        // A rough sampling step; the exact one is computed once the plot area
        // (and therefore the label width) is known.
        int scanStep = int(tabsize / qMax(1, rect().width()));
        if (scanStep < 1)
            scanStep = 1;
        for(int i=0; i < tabsize; i+=scanStep) {
            double y = data[i];
            if(y > newmaxy)
                newmaxy = y;
            else if (y < newminy)
                newminy = y;
        }
        m_maxy = ceil(newmaxy);
        m_miny = floor(newminy);
    }

    if (m_maxy - m_miny < 1.0e-12) {
        m_maxy += 0.5;
        m_miny -= 0.5;
    }

    // The y zoom and pan select a sub-range of the data range. Everything
    // below maps through that sub-range.
    double maxy = 0.0;
    double miny = 0.0;
    visibleYRange(&miny, &maxy);

    // Keep the curve inside the same area used by the grid and labels.
    const QRectF plot = plotRect();
    if (plot.width() <= 0.0 || plot.height() <= 0.0 || m_visibleCount <= 0) {
        m_path.clear();
        return;
    }

    const int first = m_viewStart;
    const int visible = m_visibleCount;
    const int last = qMin(tabsize, first + visible);
    if (last <= first) {
        m_path.clear();
        return;
    }

    const double xscale = plot.width() / double(visible);
    const double yscale = -plot.height() / (maxy - miny);
    auto xForIndex = [&](int index) {
        return plot.left() + (index - first) * xscale;
    };
    auto yForValue = [&](double value) {
        return (value - miny) * yscale + plot.bottom();
    };

    // The line/path is decimated when there are more points than pixels.
    int step = int(double(last - first) / qMax(1.0, plot.width()));
    if (step < 1)
        step = 1;

    m_path = QPainterPath();
    QPolygonF poly;
    poly.reserve((last - first) / step + 2);
    poly.append(QPointF(xForIndex(first), yForValue(data[first])));
    for (int i = first + step; i < last; i += step) {
        poly.append(QPointF(xForIndex(i), yForValue(data[i])));
    }
    // Always finish at the last visible sample, even if the decimation step
    // does not land on it.
    if (poly.constLast().x() < xForIndex(last - 1) - 0.01) {
        poly.append(QPointF(xForIndex(last - 1), yForValue(data[last - 1])));
    }
    m_path.addPolygon(poly);

    // Filled line: one rectangle per pixel column between the curve and the
    // zero line (or the nearest plot edge when zero is outside the range).
    // A single antialiased polygon is far slower for a dense curve.
    if (poly.size() >= 2) {
        const double baselineValue = qBound(miny, 0.0, maxy);
        const double baselineY = yForValue(baselineValue);
        const int firstX = int(std::floor(poly.constFirst().x()));
        const int lastX = int(std::ceil(poly.constLast().x()));
        m_fillRects.reserve(qMax(0, lastX - firstX + 2));
        qsizetype segment = 0;
        for (int x = firstX; x <= lastX; ++x) {
            while (segment + 1 < poly.size()
                   && poly.at(segment + 1).x() < double(x)) {
                ++segment;
            }
            const QPointF &a = poly.at(segment);
            double y = a.y();
            if (segment + 1 < poly.size()) {
                const QPointF &b = poly.at(segment + 1);
                const double dx = b.x() - a.x();
                if (dx > 0.0) {
                    y = a.y() + (b.y() - a.y())
                            * (double(x) - a.x()) / dx;
                }
            }
            const double top = qMin(y, baselineY);
            const double height = qMax(1.0, qAbs(y - baselineY));
            m_fillRects.append(QRectF(double(x), top, 1.0, height));
        }
    }

    // Bars: one bar per pixel-safe sample, from the baseline to the value.
    const int barStep = qMax(1, int(std::ceil(double(last - first)
                                              / qMax(1.0, plot.width()))));
    const double barSlot = xscale * barStep;
    double barWidth = barSlot > 2.0 ? barSlot - 1.0 : barSlot;
    barWidth = qMax(1.0, barWidth);
    const double baselineValue = qBound(miny, 0.0, maxy);
    const double baselineY = yForValue(baselineValue);
    for (int i = first; i < last; i += barStep) {
        const double left = plot.left() + (i - first) * xscale
                + (barSlot - barWidth) / 2.0;
        const double y = yForValue(data[i]);
        const double top = qMin(y, baselineY);
        const double height = qMax(1.0, qAbs(y - baselineY));
        m_barRects.append(QRectF(left, top, barWidth, height));
    }

    // Point markers are only possible when every visible point has at least
    // one pixel of its own.
    if (plot.width() > double(visible)) {
        m_points.reserve(last - first);
        if (m_plotType == Bar) {
            for (int i = first; i < last; ++i) {
                const double x = xForIndex(i) + xscale / 2.0;
                m_points.append(QPointF(x, yForValue(data[i])));
            }
        } else {
            for (int i = first; i < last; ++i) {
                m_points.append(QPointF(xForIndex(i), yForValue(data[i])));
            }
        }
    }

    // Repaint at once so wheel zooming and dragging feel responsive instead
    // of waiting for the next data update.
    update();
}

void QuteTableWidget::updateData(int tabnum) {
    QMutexLocker locker(&mutex);
    if(!m_running) {
        QDEBUG << "Not running, cannot update";
        return;
    }
    if(tabnum >= 0 && tabnum != m_tabnum) {
        QDEBUG << "Changing/Setting table number to new/first value";
        // A new table replaces the persisted copy from the previous run.
        m_snapshot.clear();
        m_hasSnapshot.store(false, std::memory_order_release);
        if(m_autorange) {
            m_maxy = 1.0;
            m_miny = 0;
        }
        m_tabnum = tabnum;
        m_viewStart = 0;
        m_yZoom = 1.0;
        m_yCenter = 0.0;
        m_yCenterValid = false;
        // The new table may define a different sample rate (or none at all).
        m_sampleRateTable = -1;
        m_sampleRateQueryActive = false;
        m_sampleRateQueryAttempt = 0;
    }
    if (m_tabnum > 0) {
        m_snapshotTabnum.store(m_tabnum, std::memory_order_relaxed);
    }
    this->updatePath();
    if (m_sampleRate == 0.0)
        this->startSampleRateQuery();
    this->update();
}


// -------------------------

QuteTable::~QuteTable() {
    if (m_registeredEngine) {
        m_registeredEngine->removeBeforeCleanupCallback(m_widget);
    }
}

// void QuteTable::mousePressEvent(QMouseEvent *event) {};
// void QuteTable::mouseReleaseEvent(QMouseEvent *event) {};

QuteTable::QuteTable(QWidget *parent) : QuteWidget(parent) {
    m_widget = new QuteTableWidget(this);
    m_value = 0;
    m_tabnum = 0;
    // auto w = static_cast<QuteTableWidget*>(m_widget);
    m_widget->setContextMenuPolicy(Qt::NoContextMenu);
    m_widget->setMouseTracking(true);
    // Table displays take keyboard focus during performance.
    m_widget->setFocusPolicy(Qt::StrongFocus);
    setProperty("CSQT_range", 0.0);
    setProperty("CSQT_foreground", QColor(255, 193, 3));
    setProperty("CSQT_background", QColor(24, 24, 24));
    setProperty("CSQT_gridcolor", QColor(160, 160, 160, 72));
    // Keep the property addressable from Csound ("<channel>/axiscolor") while
    // leaving it empty: an empty value follows the background.
    setProperty("CSQT_axiscolor", QString());
    setProperty("CSQT_samplerate", 1.0);
    setProperty("CSQT_showGrid", true);
    setProperty("CSQT_linewidth", 1);
    setProperty("CSQT_plottype", "line");
    setProperty("CSQT_pointradius", 0);
    setProperty("CSQT_zoom", 1.0);
    // Transitory ("method-like") table methods (see transitoryProperties()).
    // They are created here so that they can be addressed as
    // "<channel>/<method>"; the values are neither saved nor restored.
    setProperty("CSQT_update", 0);
    setProperty("CSQT_setmaxrange", 0.0);
    setProperty("CSQT_setminrange", 0.0);
}


QuteWidgetType QuteTable::getWidgetTypeID() { return QuteWidgetType::TABLEDISPLAY; }


void QuteTable::setColor(QColor color) {
    setProperty("CSQT_foreground", color);
    static_cast<QuteTableWidget*>(m_widget)->setColor(color);
}

QStringList QuteTable::transitoryProperties() const
{
    // Table "methods": addressed as "<channel>/<method>", applied immediately
    // and never written to or read from the file.
    return { "update", "setmaxrange", "setminrange" };
}

QHash<QString, QString> QuteTable::propertyDescriptions() const
{
    return {
        { u"update"_s,
          tr("Method: update the current table plot when the value is non-zero") },
        { u"setmaxrange"_s,
          tr("Method: disable auto-range and set the maximum amplitude; the "
             "minimum stays at or below zero") },
        { u"setminrange"_s,
          tr("Method: disable auto-range and set the minimum amplitude; the "
             "maximum stays at or above 1") },
        { u"range"_s,
          tr("Zero enables auto-range, otherwise a fixed symmetric +/- range") },
        { u"foreground"_s, tr("Colour of the plotted curve") },
        { u"background"_s, tr("Background colour of the plot") },
        { u"gridcolor"_s, tr("Colour of the grid and of the zero line") },
        { u"samplerate"_s,
          tr("Sample rate used for the x axis (index / sample rate gives "
             "seconds). Zero selects auto mode: the table's sample rate when "
             "it defines one, otherwise 1") },
        { u"showGrid"_s, tr("Show the value grid") },
        { u"linewidth"_s, tr("Width of the plotted line in points") },
        { u"plottype"_s, tr("Plot type: \"line\", \"bar\" or \"filledline\"") },
        { u"pointradius"_s,
          tr("Radius of the point markers in points (0 hides them). Markers "
             "are only drawn when the plot is wider than the visible points") },
        { u"axiscolor"_s,
          tr("Colour of the tick marks and labels. Unset follows the "
             "background.") },
        { u"zoom"_s,
          tr("Horizontal zoom factor. Drag to pan, scroll to pan "
             "vertically, Shift+scroll to pan horizontally, Ctrl+scroll to "
             "zoom horizontally and Ctrl+Shift+scroll to zoom vertically") }
    };
}

bool QuteTable::applyProperty(const QString &name)
{
	auto w = static_cast<QuteTableWidget*>(m_widget);
	if (name == "CSQT_foreground") {
		w->setColor(WidgetUi::colorFromProperty(property("CSQT_foreground")));
		return true;
	}
	if (name == "CSQT_background") {
		w->setBackgroundColor(WidgetUi::colorFromProperty(property("CSQT_background")));
		return true;
	}
	if (name == "CSQT_gridcolor") {
		w->setGridColor(WidgetUi::colorFromProperty(property("CSQT_gridcolor")));
		return true;
	}
	if (name == "CSQT_axiscolor") {
		w->setAxisColor(WidgetUi::colorFromProperty(property("CSQT_axiscolor")));
		return true;
	}
	if (name == "CSQT_samplerate") {
		w->setSampleRate(property("CSQT_samplerate").toDouble());
		return true;
	}
	if (name == "CSQT_range") {
		w->setRange(property("CSQT_range").toDouble());
		return true;
	}
	if (name == "CSQT_showGrid") {
		w->showGrid(property("CSQT_showGrid").toBool());
		return true;
	}
	if (name == "CSQT_linewidth") {
		w->setLineWidth(propertyPixels("CSQT_linewidth"));
		return true;
	}
	if (name == "CSQT_plottype") {
		w->setPlotType(tablePlotTypeFromString(property("CSQT_plottype").toString()));
		return true;
	}
	if (name == "CSQT_pointradius") {
		w->setPointRadius(propertyPixels("CSQT_pointradius"));
		return true;
	}
	if (name == "CSQT_zoom") {
		w->setZoom(property("CSQT_zoom").toDouble());
		return true;
	}
	if (name == "CSQT_update") {
		// A non-zero value requests an update of the current table, exactly like
		// sending -1 to the widget channel.
		if (property("CSQT_update").toInt() != 0 && m_tabnum > 0)
			m_valueChanged = true;
		return true;
	}
	if (name == "CSQT_setmaxrange") {
		w->setMaxRange(property("CSQT_setmaxrange").toDouble());
		return true;
	}
	if (name == "CSQT_setminrange") {
		w->setMinRange(property("CSQT_setminrange").toDouble());
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteTable::applyInternalProperties() {
    QuteWidget::applyInternalProperties();
    auto w = static_cast<QuteTableWidget*>(m_widget);
    w->setColor(WidgetUi::colorFromProperty(property("CSQT_foreground")));
    w->setBackgroundColor(WidgetUi::colorFromProperty(property("CSQT_background")));
    w->setGridColor(WidgetUi::colorFromProperty(property("CSQT_gridcolor")));
    w->setAxisColor(WidgetUi::colorFromProperty(property("CSQT_axiscolor")));
    w->setSampleRate(property("CSQT_samplerate").toDouble());
    w->setRange(property("CSQT_range").toDouble());
    w->showGrid(property("CSQT_showGrid").toBool());
    w->setLineWidth(propertyPixels("CSQT_linewidth"));
    w->setPlotType(tablePlotTypeFromString(property("CSQT_plottype").toString()));
    w->setPointRadius(propertyPixels("CSQT_pointradius"));
    w->setZoom(property("CSQT_zoom").toDouble());
    w->updatePanelFonts();
}

void QuteTable::createPropertiesDialog() {
    QuteWidget::createPropertiesDialog();
    dialog->setWindowTitle("Table Plot");
    int row = 4;
    auto label = new QLabel(tr("Foreground"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);

    colorButton = new SelectColorButton(dialog);
    colorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_foreground")));
    layout->addWidget(colorButton, row, 1, Qt::AlignLeft|Qt::AlignVCenter);

    label = new QLabel(tr("Background"), dialog);
    layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);

    backgroundColorButton = new SelectColorButton(dialog);
    backgroundColorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_background")));
    layout->addWidget(backgroundColorButton, row, 3, Qt::AlignLeft|Qt::AlignVCenter);

    ++row;
    
    gridCheckBox = new QCheckBox("Show Grid", dialog);
    gridCheckBox->setChecked(property("CSQT_showGrid").toBool());
    layout->addWidget(gridCheckBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
    
    label = new QLabel(tr("Grid color"), dialog);
    layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);

    gridColorButton = new SelectColorButton(dialog);
    gridColorButton->setColor(WidgetUi::colorFromProperty(property("CSQT_gridcolor")));
    layout->addWidget(gridColorButton, row, 3, Qt::AlignLeft|Qt::AlignVCenter);

    // The grid colour only matters while the grid is drawn.
    label->setEnabled(gridCheckBox->isChecked());
    gridColorButton->setEnabled(gridCheckBox->isChecked());
    connect(gridCheckBox, &QCheckBox::toggled, this, [this, label](bool checked) {
        label->setEnabled(checked);
        gridColorButton->setEnabled(checked);
    });

    ++row;
    label = new QLabel(tr("Axis color"), dialog);
    label->setToolTip(tr("Colour of the tick marks and labels."));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    axisColorButton = new SelectColorButton(dialog);
    {
        QColor axis = WidgetUi::colorFromProperty(property("CSQT_axiscolor"));
        if (!axis.isValid())
            axis = QuteTableWidget::defaultAxisColor(
                        WidgetUi::colorFromProperty(property("CSQT_background")));
        axisColorButton->setColor(axis);
    }
    axisColorButton->setToolTip(label->toolTip());
    layout->addWidget(axisColorButton, row, 1,
                      Qt::AlignLeft|Qt::AlignVCenter);

    ++row;
    label = new QLabel(tr("Sample rate"), dialog);
    label->setToolTip(tr("Sample rate used to convert the table index to time on "
                         "the x axis. Zero selects automatic mode: the table's "
                         "sample rate when it defines one, otherwise 1."));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);

    sampleRateSpinBox = new CompactDoubleSpinBox(dialog);
    sampleRateSpinBox->setDecimals(3);
    sampleRateSpinBox->setRange(0.0, 1000000.0);
    sampleRateSpinBox->setSingleStep(100.0);
    // A sample rate is normally typed or pasted, so the step arrows are just clutter.
    sampleRateSpinBox->setButtonSymbols(QAbstractSpinBox::NoButtons);
    sampleRateSpinBox->setToolTip(label->toolTip());
    sampleRateSpinBox->setValue(property("CSQT_samplerate").toDouble());
    layout->addWidget(sampleRateSpinBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);

    ++row;
    double range = property("CSQT_range").toDouble();
    rangeCheckBox = new QCheckBox("Fixed Range", dialog);
    rangeCheckBox->setToolTip("If checked the range is fixed to the value set on the right."
                              "If the table has values outside this range these will not be"
                              "displayed");
    rangeCheckBox->setChecked(range > 0.0);
    layout->addWidget(rangeCheckBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);

    rangeSpinBox = new CompactDoubleSpinBox(dialog);
    rangeSpinBox->setRange(0.1, 999999.0);
    rangeSpinBox->setSingleStep(0.1);
    rangeSpinBox->setToolTip("Sets the max. range to plot. Disable this to use autorange"
                             "With a fixed range, values outside the range will not be "
                             "visible");
    rangeSpinBox->setValue(range > 0 ? range : 1.0);
    layout->addWidget(rangeSpinBox, row, 2, Qt::AlignLeft|Qt::AlignVCenter);
    connect(rangeCheckBox, SIGNAL(toggled(bool)), rangeSpinBox, SLOT(setEnabled(bool)));

    ++row;
    label = new QLabel(tr("Plot type"), dialog);
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);

    plotTypeComboBox = new QComboBox(dialog);
    plotTypeComboBox->addItem(tr("Line"), u"line"_s);
    plotTypeComboBox->addItem(tr("Bar"), u"bar"_s);
    plotTypeComboBox->addItem(tr("Filled line"), u"filledline"_s);
    {
        const int index = plotTypeComboBox->findData(
                    property("CSQT_plottype").toString());
        plotTypeComboBox->setCurrentIndex(index >= 0 ? index : 0);
    }
    layout->addWidget(plotTypeComboBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);

    QLabel *lineWidthLabel = new QLabel(tr("Line width"), dialog);
    layout->addWidget(lineWidthLabel, row, 2, Qt::AlignRight|Qt::AlignVCenter);
    lineWidthSpinBox = WidgetUi::createPointSpinBox(dialog, 0.0, 64.0);
    lineWidthSpinBox->setValue(property("CSQT_linewidth").toDouble());
    layout->addWidget(lineWidthSpinBox, row, 3, Qt::AlignLeft|Qt::AlignVCenter);

    auto updateLineWidthEnabled = [this, lineWidthLabel]() {
        const bool bar = plotTypeComboBox->currentData().toString() == "bar"_L1;
        lineWidthLabel->setEnabled(!bar);
        lineWidthSpinBox->setEnabled(!bar);
    };
    connect(plotTypeComboBox, &QComboBox::currentIndexChanged,
            this, updateLineWidthEnabled);
    updateLineWidthEnabled();

    ++row;
    label = new QLabel(tr("Point radius"), dialog);
    label->setToolTip(tr("Radius of a circle drawn at each point. Markers are "
                         "only available when the plot is wider than the "
                         "visible points, otherwise they would overlap."));
    layout->addWidget(label, row, 0, Qt::AlignRight|Qt::AlignVCenter);
    pointRadiusSpinBox = WidgetUi::createPointSpinBox(dialog, 0.0, 64.0);
    pointRadiusSpinBox->setValue(property("CSQT_pointradius").toDouble());
    pointRadiusSpinBox->setToolTip(label->toolTip());
    layout->addWidget(pointRadiusSpinBox, row, 1, Qt::AlignLeft|Qt::AlignVCenter);
    {
        auto tableWidget = static_cast<QuteTableWidget *>(m_widget);
        const bool pointsAvailable = tableWidget->canShowPoints();
        label->setEnabled(pointsAvailable);
        pointRadiusSpinBox->setEnabled(pointsAvailable);
    }

    label = new QLabel(tr("Zoom X"), dialog);
    label->setToolTip(tr("Horizontal zoom factor. Drag to pan, scroll to pan "
                         "vertically, Shift+scroll to pan horizontally, "
                         "Ctrl+scroll to zoom horizontally and "
                         "Ctrl+Shift+scroll to zoom vertically."));
    layout->addWidget(label, row, 2, Qt::AlignRight|Qt::AlignVCenter);
    zoomSpinBox = new CompactDoubleSpinBox(dialog);
    zoomSpinBox->setDecimals(2);
    zoomSpinBox->setRange(1.0, 1000000.0);
    zoomSpinBox->setSingleStep(0.25);
    zoomSpinBox->setValue(property("CSQT_zoom").toDouble());
    zoomSpinBox->setToolTip(label->toolTip());
    layout->addWidget(zoomSpinBox, row, 3, Qt::AlignLeft|Qt::AlignVCenter);

}

void QuteTable::applyProperties() {
#ifdef  USE_WIDGET_MUTEX
    widgetLock.lockForWrite();
#endif
    setProperty("CSQT_foreground", colorButton->getColor());
    setProperty("CSQT_background", backgroundColorButton->getColor());
    setProperty("CSQT_gridcolor", gridColorButton->getColor());
    setProperty("CSQT_axiscolor", axisColorButton->getColor());
    setProperty("CSQT_samplerate", sampleRateSpinBox->value());
    bool fixedrange = rangeCheckBox->isChecked();
    double range = rangeSpinBox->value();
    if(fixedrange) {
        Q_ASSERT(range > 0.0);
        setProperty("CSQT_range", range);
    } else {
        setProperty("CSQT_range", 0.0);
    }
    setProperty("CSQT_showGrid", gridCheckBox->isChecked());
    setProperty("CSQT_linewidth", lineWidthSpinBox->value());
    setProperty("CSQT_plottype", plotTypeComboBox->currentData().toString());
    setProperty("CSQT_pointradius", pointRadiusSpinBox->value());
    setProperty("CSQT_zoom", zoomSpinBox->value());

#ifdef  USE_WIDGET_MUTEX
    widgetLock.unlock();
#endif
    QuteWidget::applyProperties();
}

void QuteTable::refreshWidget() {
    Q_ASSERT(m_valueChanged);
    QMutexLocker locker(&mutex);
    m_valueChanged = false;
    auto status = csoundEngineStatus(m_csoundUserData);
    m_csoundRunning = status == CsoundEngineStatus::Running;
    auto w = static_cast<QuteTableWidget*>(m_widget);
    w->setRunningStatus(m_csoundRunning);
    if(status != CsoundEngineStatus::Running) {
        return;
    }
    w->updateData(m_tabnum);
}

QString QuteTable::getWidgetXmlText() {
    xmlText = "";
    QXmlStreamWriter s(&xmlText);
    createXmlWriter(s);        // --------- start

    // The curve colour used to be stored as <color>; it is now <foreground>
    // (the old name is still read back by WidgetLayout).
    writeColorElement(s, "foreground",
                      WidgetUi::colorFromProperty(property("CSQT_foreground")));
    writeColorElement(s, "background",
                      WidgetUi::colorFromProperty(property("CSQT_background")));
    // Keep the alpha channel of the default (translucent) grid colour.
    s.writeTextElement("gridcolor",
                       WidgetUi::colorFromProperty(property("CSQT_gridcolor"))
                       .name(QColor::HexArgb));
    // An unset axis colour follows the background, so only store an override.
    const QColor axisColor = WidgetUi::colorFromProperty(property("CSQT_axiscolor"));
    if (axisColor.isValid())
        writeColorElement(s, "axiscolor", axisColor);

    s.writeTextElement("samplerate",
                       QString::number(property("CSQT_samplerate").toDouble(), 'g', 12));
    auto range = property("CSQT_range").toDouble();
    s.writeTextElement("range", QString::number(range, 'f', 2));
    s.writeTextElement("linewidth",
                       WidgetUi::formatPoints(property("CSQT_linewidth").toDouble()));
    s.writeTextElement("plottype", property("CSQT_plottype").toString());
    s.writeTextElement("pointradius",
                       WidgetUi::formatPoints(property("CSQT_pointradius").toDouble()));
    s.writeTextElement("zoom",
                       QString::number(property("CSQT_zoom").toDouble(), 'f', 6));

    s.writeEndElement();      // --------- end
    return xmlText;
}

void QuteTable::onStop() {
    // this->blockSignals(true);
    mutex.lock();
    m_tabnum = 0;
    m_value = 0;
    m_valueChanged = true;

    static_cast<QuteTableWidget*>(m_widget)->stop(m_csoundUserData);
    mutex.unlock();
    // this->applyInternalProperties();
    // this->blockSignals(false);
}

void QuteTable::setCsoundUserData(CsoundUserData *ud) {
    if(ud == nullptr) {
        qDebug()<<"CsoundUserData is null";
        return;
    }
    m_csoundUserData = ud;
    auto w = static_cast<QuteTableWidget*>(m_widget);
    if(w == nullptr) {
        qDebug() << "widget is null";
        return;
    }
    w->setUserData(ud);
    if (ud->csEngine) {
        connect(ud->csEngine, SIGNAL(stopSignal()), this, SLOT(onStop()), Qt::UniqueConnection);
        // Copy the table out of Csound just before the instance is destroyed so
        // the plot survives the stop.
        if (m_registeredEngine != ud->csEngine) {
            if (m_registeredEngine) {
                m_registeredEngine->removeBeforeCleanupCallback(m_widget);
            }
            m_registeredEngine = ud->csEngine;
            ud->csEngine->addBeforeCleanupCallback(m_widget, [w](CSOUND *cs) {
                w->persistTable(cs);
            });
        }
    }
}

/*
void QuteTable::setWidgetGeometry(int x, int y, int width, int height) {

    if(csoundEngineStatus(m_csoundUserData)==CsoundEngineStatus::Running) {
        return;
    }
    QuteWidget::setWidgetGeometry(x,y,width, height);
}
*/

void QuteTable::setTableNumber(int tabnum) {
    if(tabnum <= 0) {
        qWarning() << "Table number must be greater than 0";
        return;
    }
    if(tabnum == m_tabnum)
        return;
    m_valueChanged = true;
    m_value = tabnum;
    m_tabnum = tabnum;
    auto w = static_cast<QuteTableWidget*>(m_widget);
    w->updateData(m_tabnum);
}

void QuteTable::setValue(double value) {
    if(value == 0) {
        m_value = m_tabnum;
        return;
    }
    else if(value < 0.) {
        if(m_tabnum <= 0) {
            QDEBUG << "Table number not set, can't update";
            return;
        }
        // update data, don't change table number
        m_valueChanged = true;
        // auto w = static_cast<QuteTableWidget*>(m_widget);
        // w->updateData(m_tabnum);
    }
    else if(value > 0 && value != m_tabnum) {
        setTableNumber(static_cast<int>(value));
    }
};

void QuteTable::setValue(QString s) {
    auto parts = QStringView(s).split(' ', SKIP_EMPTY_PARTS); // was splitRef
    if(parts.size() == 0) {
        qWarning() << "TablePLot: Message not understood, expected @set <tabnum> "
                    "or @update";
        return;
    }
    if(parts[0] == "@set"_L1) {
        if(parts.size() != 2) {
            qWarning() << "@set message expects a table number (example: @set 103)";
            return;
        }
        int tabnum = parts[1].toInt();
        setTableNumber(tabnum);
    } else if (parts[0] == "@update"_L1 && m_tabnum > 0) {
        setValue(-1);
    } else
        qWarning() << "Message not supported:" << s;
}

