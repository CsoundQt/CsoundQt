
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

#include "qutewaveform.h"
#include "selectcolorbutton.h"
#include "types.h"
#include "widgetlayout.h"

#include <QCompleter>

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QWheelEvent>
#include <cmath>
#include <cstring>
using namespace Qt::StringLiterals;

namespace {

// Value stored in CSQT_selectionchangeddur for the "1 cycle" choice. The
// actual duration (ksmps / sr) is resolved when the event is sent.
constexpr double selectionDurationCycle = -2.0;

// Time labels of the selection overlay: seconds with at most three decimals.
QString selectionTimeLabel(double seconds)
{
	QString text = QString::number(seconds, 'f', 3);
	while (text.endsWith('0'_L1))
		text.chop(1);
	if (text.endsWith('.'_L1))
		text.chop(1);
	return text;
}

// Font used for the axes and the selection labels.
QFont axisFont(const QFont &base)
{
	QFont f = base;
	if (f.pointSizeF() > 0.0)
		f.setPointSizeF(qMax(7.0, f.pointSizeF() - 2.0));
	else
		f.setPixelSize(qMax(1, f.pixelSize() - 2));
	return f;
}

// Distinct colours used when the table holds more than one interleaved channel.
const QColor channelColors[] = {
	QColor(80, 200, 255), QColor(255, 150, 0), QColor(120, 230, 120),
	QColor(255, 110, 180), QColor(230, 220, 90), QColor(150, 150, 255),
	QColor(90, 230, 220), QColor(255, 120, 120)
};
const int channelColorCount = int(sizeof(channelColors) / sizeof(channelColors[0]));

// Csound may load f-tables asynchronously (e.g. gen 1 reading an audio file),
// so a table's properties can still change right after the table number is
// assigned. Wait this long before reading them.
const int tableQueryBaseDelayMs = 50;
// If the table properties are still not available, retry with a growing delay
// (x, x*2, x*4) a limited number of times, then give up (a table may never
// expose them).
const int tableInfoQueryMaxAttempts = 3;

// Deadline (relative to the table settle timer) for the given attempt.
int tableInfoQueryDelayMs(int attempt)
{
	return tableQueryBaseDelayMs * ((1 << (attempt + 1)) - 1);
}

// Choose a "nice" step (1, 2, 5 * 10^n) for a range and a target number of ticks.
double niceStep(double range, int targetTicks)
{
	if (range <= 0.0 || targetTicks <= 0) {
		return 1.0;
	}
	const double raw = range / targetTicks;
	const double mag = std::pow(10.0, std::floor(std::log10(raw)));
	const double norm = raw / mag;
	double nice;
	if (norm <= 1.0) {
		nice = 1.0;
	} else if (norm <= 2.0) {
		nice = 2.0;
	} else if (norm <= 5.0) {
		nice = 5.0;
	} else {
		nice = 10.0;
	}
	return nice * mag;
}

} // namespace

// ---------------------------------------------------------------------------
//  WaveformView
// ---------------------------------------------------------------------------

WaveformView::WaveformView(QWidget *parent)
	: QAbstractScrollArea(parent)
{
	setFrameShape(QFrame::NoFrame);
	setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	horizontalScrollBar()->setTracking(true);
	connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, [this](int value) {
		m_viewStart = value;
		invalidateBase();
	});
	viewport()->setMouseTracking(true);
	// Needed for the Escape shortcut that clears the selection.
	setFocusPolicy(Qt::StrongFocus);
	m_tableTimer.start();
}

int WaveformView::frames() const
{
	if (m_tabsize <= 0) {
		return 0;
	}
	return m_tabsize / qMax(1, m_channels);
}

int WaveformView::visibleFrames() const
{
	const int f = frames();
	if (f <= 0) {
		return 1;
	}
	int vis = int(double(f) / m_zoom);
	return qBound(1, vis, f);
}

int WaveformView::dataIndex(int frame, int channel) const
{
	return frame * qMax(1, m_channels) + channel;
}

int WaveformView::waveLeft() const
{
	return m_showAxes ? m_waveLeft : 0;
}

int WaveformView::waveWidth() const
{
	return qMax(1, viewport()->width() - waveLeft() - 4);
}

double WaveformView::sampleRate() const
{
	if (m_tableSampleRate > 0.0) {
		return m_tableSampleRate;
	}
	if (m_ud != nullptr && m_ud->csound != nullptr) {
		const cs_float sr = csoundGetSr(m_ud->csound);
		if (sr > 0.0) {
			return sr;
		}
	}
	return 0.0;
}

QColor WaveformView::channelColor(int channel) const
{
	if (m_channels <= 1) {
		return m_color;
	}
	return channelColors[channel % channelColorCount];
}

void WaveformView::updateScrollBars()
{
	const int vis = visibleFrames();
	const int maxStart = qMax(0, frames() - vis);
	m_viewStart = qBound(0, m_viewStart, maxStart);
	QScrollBar *bar = horizontalScrollBar();
	bar->blockSignals(true);
	bar->setRange(0, maxStart);
	bar->setPageStep(vis);
	bar->setSingleStep(qMax(1, vis / 20));
	bar->setValue(m_viewStart);
	bar->blockSignals(false);
}

void WaveformView::setTableNumber(int tabnum)
{
	if (tabnum <= 0) {
		return;
	}
	if (m_tabnum == tabnum) {
		return;
	}
	m_tabnum = tabnum;
	m_snapshotTabnum.store(tabnum, std::memory_order_relaxed);
	// A selection belongs to the table it was made on.
	m_selecting = false;
	m_selStart = -1;
	m_selEnd = -1;
	// A new table replaces the persisted copy from the previous run.
	m_data = nullptr;
	m_tabsize = 0;
	m_snapshot.clear();
	// The table may still be loading, so restart the settle delay and forget
	// any properties detected for the previous table.
	m_tableTimer.restart();
	m_tableInfoTable = -1;
	m_tableInfoAttempt = 0;
	m_tableInfoPending = false;
	m_detectedChannels.store(0);
	m_detectedSampleRate.store(0);
	m_tableInfoReadyCount.store(0);
	m_tableSampleRate = 0.0;
	m_forceRedraw = true;
	if (m_cursor >= frames()) {
		m_cursor = 0;
	}
	invalidateBase();
}

void WaveformView::setChannels(int channels)
{
	const int prop = qBound(0, channels, 64);
	// Ignore repeated assignments of the same value once the table properties
	// are known; otherwise every outvalue would trigger a new ftchnls/ftsr
	// query.
	if (prop == m_channelsProperty && m_tableInfoTable == m_tabnum) {
		return;
	}
	m_channelsProperty = prop;
	m_tableInfoTable = -1;
	m_tableInfoAttempt = 0;
	m_tableInfoPending = false;
	m_detectedChannels.store(0);
	m_detectedSampleRate.store(0);
	m_tableInfoReadyCount.store(0);
	applyChannels(m_channelsProperty > 0 ? m_channelsProperty : 1);
}

void WaveformView::applyTableSampleRate(int sampleRate)
{
	const double rate = sampleRate > 0 ? double(sampleRate) : 0.0;
	if (rate == m_tableSampleRate) {
		return;
	}
	m_tableSampleRate = rate;
	invalidateBase();
	applyRequestedSelection();
}

void WaveformView::applyChannels(int channels)
{
	channels = qBound(1, channels, 64);
	if (channels == m_channels) {
		return;
	}
	m_channels = channels;
	if (m_cursor >= frames()) {
		m_cursor = qMax(0, frames() - 1);
	}
	updateScrollBars();
	invalidateBase();
	applyRequestedSelection();
}

void WaveformView::queryTableInfo()
{
	if (m_ud == nullptr || m_ud->perfThread == nullptr || m_ud->playMutex == nullptr) {
		return;
	}
	// Do not block the GUI thread while Csound is being torn down.
	if (!m_ud->playMutex->tryLock(1)) {
		return;
	}
	CsoundPerformanceThread *pt = m_ud->perfThread;
	if (pt != nullptr && pt->GetStatus() == 0) {
		const QByteArray channelCode =
				u"return(ftchnls(%1))"_s.arg(m_tabnum).toLatin1();
		const QByteArray sampleRateCode =
				u"return(ftsr(%1))"_s.arg(m_tabnum).toLatin1();
		m_tableInfoPending = true;
		pt->EvalCode(channelCode.constData(), &WaveformView::channelQueryCallback, this);
		pt->EvalCode(sampleRateCode.constData(), &WaveformView::sampleRateQueryCallback, this);
	}
	m_ud->playMutex->unlock();
}

void WaveformView::channelQueryCallback(cs_float out, void *userdata)
{
	// Runs on the performance thread; only touch atomics here.
	auto *view = static_cast<WaveformView *>(userdata);
	if (view == nullptr) {
		return;
	}
	view->m_detectedChannels.store(int(out), std::memory_order_relaxed);
	view->m_tableInfoReadyCount.fetch_add(1, std::memory_order_release);
}

void WaveformView::sampleRateQueryCallback(cs_float out, void *userdata)
{
	// Runs on the performance thread; only touch atomics here.
	auto *view = static_cast<WaveformView *>(userdata);
	if (view == nullptr) {
		return;
	}
	view->m_detectedSampleRate.store(int(out), std::memory_order_relaxed);
	view->m_tableInfoReadyCount.fetch_add(1, std::memory_order_release);
}

void WaveformView::setCursor(int pos)
{
	const int maxPos = frames() > 0 ? frames() - 1 : 0;
	m_cursor = qBound(0, pos, maxPos);
	// If the cursor lies outside the visible range, scroll so that it sits at
	// the left edge of the view (clamped at the end of the table).
	const int vis = visibleFrames();
	if (m_cursor < m_viewStart || m_cursor >= m_viewStart + vis) {
		setViewStart(m_cursor);
	}
	viewport()->update();
}

void WaveformView::setZoom(double zoom)
{
	m_zoom = qBound(1.0, zoom, 1.0e6);
	updateScrollBars();
	invalidateBase();
}

void WaveformView::zoomAtCursor(double zoom)
{
	const int before = visibleFrames();
	// Keep the cursor at the same position within the visible range. If it is
	// currently outside the view, anchor to the nearer edge instead of jumping.
	const int anchor = qBound(m_viewStart, m_cursor, m_viewStart + before - 1);
	const double fraction = double(anchor - m_viewStart) / double(before);

	m_zoom = qBound(1.0, zoom, 1.0e6);
	m_viewStart = anchor - qRound(fraction * double(visibleFrames()));
	updateScrollBars();
	invalidateBase();
}

void WaveformView::setViewStart(int start)
{
	horizontalScrollBar()->setValue(start);
}

void WaveformView::persistTable(CSOUND *cs)
{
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
}

void WaveformView::showSnapshot()
{
	if (m_snapshot.isEmpty()) {
		if (m_data != nullptr || m_tabsize != 0 || m_forceRedraw) {
			m_data = nullptr;
			m_tabsize = 0;
			m_forceRedraw = false;
			updateScrollBars();
			invalidateBase();
		}
		return;
	}
	if (m_data != m_snapshot.data() || m_tabsize != m_snapshot.size()) {
		m_data = m_snapshot.data();
		m_tabsize = m_snapshot.size();
		if (m_cursor >= frames()) {
			m_cursor = qMax(0, frames() - 1);
		}
		m_forceRedraw = false;
		updateScrollBars();
		invalidateBase();
	}
	applyRequestedSelection();
}

void WaveformView::reset()
{
	setRunning(false);
	m_tabnum = 0;
	m_selecting = false;
	m_selStart = -1;
	m_selEnd = -1;
	// Keep m_selectionRequested: the orchestra's selection must survive a stop
	// and be re-applied to the next performance's table.
	m_tableInfoTable = -1;
	m_tableInfoAttempt = 0;
	m_tableInfoPending = false;
	m_detectedChannels.store(0);
	m_detectedSampleRate.store(0);
	m_tableInfoReadyCount.store(0);
	// Keep m_channels and m_tableSampleRate so the persisted snapshot keeps
	// rendering with the same layout and time axis.
	showSnapshot();
}

int WaveformView::frameAtX(int x) const
{
	const int vis = visibleFrames();
	return m_viewStart + int(double(x - waveLeft()) * vis / double(waveWidth()));
}

void WaveformView::setSelection(int start, int end)
{
	// A manual selection supersedes a range requested from Csound.
	m_selectionRequested = false;
	commitSelection(start, end);
}

void WaveformView::commitSelection(int start, int end)
{
	if (m_selStart == start && m_selEnd == end)
		return;
	m_selStart = start;
	m_selEnd = end;
	viewport()->update();
	emit selectionChanged();
}

void WaveformView::clearSelection()
{
	m_selectionRequested = false;
	if (m_selStart < 0 && m_selEnd < 0 && !m_selecting)
		return;
	m_selecting = false;
	commitSelection(-1, -1);
}

QString WaveformView::selectionString() const
{
	const double rate = sampleRate();
	const auto seconds = [rate](int frame) {
		return rate > 0.0 ? QString::number(double(frame) / rate, 'f', 6)
		                  : QString::number(0.0, 'f', 6);
	};
	if (!hasSelection())
		return seconds(0) + u":"_s + seconds(0);
	return seconds(m_selStart) + u":"_s + seconds(m_selEnd);
}

bool WaveformView::selectionTimes(double *start, double *end) const
{
	*start = 0.0;
	*end = 0.0;
	if (!hasSelection())
		return true;
	const double rate = sampleRate();
	if (rate <= 0.0)
		return false;
	*start = double(m_selStart) / rate;
	*end = double(m_selEnd) / rate;
	return true;
}

void WaveformView::setSelectionTimes(double start, double end)
{
	// Keep the request: the table (or its sample rate) may not be readable yet,
	// and the frames must be recomputed when the geometry becomes known.
	m_selectionRequested = true;
	m_requestedSelectionStart = start;
	m_requestedSelectionEnd = end;
	applyRequestedSelection();
}

void WaveformView::applyRequestedSelection()
{
	if (!m_selectionRequested)
		return;
	const double rate = sampleRate();
	if (rate <= 0.0 || frames() <= 0)
		return; // wait until the table can be read
	const int first = qMin(qRound(m_requestedSelectionStart * rate),
						   qRound(m_requestedSelectionEnd * rate));
	const int last = qMax(qRound(m_requestedSelectionStart * rate),
						  qRound(m_requestedSelectionEnd * rate));
	if (last <= first) {
		// An empty range is an explicit "clear", not a range to keep.
		m_selectionRequested = false;
		commitSelection(-1, -1);
		return;
	}
	const int maxFrame = frames() - 1;
	const int begin = qBound(0, first, maxFrame);
	const int finish = qBound(0, last, maxFrame);
	if (finish <= begin)
		return; // the table is shorter than the range right now; keep it
	commitSelection(begin, finish);
}

void WaveformView::refresh()
{
	if (!m_running || m_tabnum <= 0 || m_ud == nullptr || m_ud->csound == nullptr) {
		// Not running (or no live table): keep showing the persisted snapshot.
		showSnapshot();
		return;
	}
	// Give Csound time to finish (possibly asynchronous) table loading before
	// reading any property from it.
	if (!m_tableTimer.hasExpired(tableQueryBaseDelayMs)) {
		viewport()->update();
		return;
	}
	// Query ftchnls()/ftsr() until the table exposes them, retrying with a
	// growing, bounded delay (a table may never expose them).
	if (m_tableInfoTable != m_tabnum) {
		if (m_tableInfoReadyCount.load(std::memory_order_acquire) >= 2) {
			m_tableInfoReadyCount.store(0, std::memory_order_relaxed);
			m_tableInfoPending = false;
			const int detected = m_detectedChannels.load(std::memory_order_relaxed);
			const int tableSr = m_detectedSampleRate.load(std::memory_order_relaxed);
			if (detected >= 0) {
				m_tableInfoTable = m_tabnum;
				applyTableSampleRate(tableSr);
				if (m_channelsProperty == 0) {
					applyChannels(detected > 0 ? detected : 1);
				}
			} else {
				++m_tableInfoAttempt;
				if (m_tableInfoAttempt >= tableInfoQueryMaxAttempts) {
					// No channel information available; stop retrying.
					m_tableInfoTable = m_tabnum;
					applyTableSampleRate(tableSr);
					if (m_channelsProperty == 0) {
						applyChannels(1);
					}
				}
			}
		}
		if (!m_tableInfoPending && m_tableInfoAttempt < tableInfoQueryMaxAttempts
				&& m_tableTimer.elapsed() >= tableInfoQueryDelayMs(m_tableInfoAttempt)) {
			queryTableInfo();
		}
	}
	const int len = csoundTableLength(m_ud->csound, m_tabnum);
	cs_float *data = nullptr;
	int result = 0;
	if (len > 0) {
		result = csoundGetTable(m_ud->csound, &data, m_tabnum);
	}
	if (len <= 0 || result <= 0 || data == nullptr) {
		// Live table not ready yet: keep the persisted snapshot (if any).
		showSnapshot();
		return;
	}
	// Repainting scans the whole visible table, which is expensive. Only do it
	// when the table changed or a redraw was explicitly requested; in-place
	// table changes are redrawn by sending a negative value to the table
	// channel.
	const bool dataChanged = (m_data != data) || (m_tabsize != len);
	m_data = data;
	m_tabsize = len;
	if (m_cursor >= frames()) {
		m_cursor = qMax(0, frames() - 1);
	}
	if (dataChanged || m_forceRedraw) {
		m_forceRedraw = false;
		updateScrollBars();
		invalidateBase();
	}
	// The table length (and possibly its rate) is known now, so a selection
	// requested before the first waveform can be shown.
	applyRequestedSelection();
}

void WaveformView::forceRedraw()
{
	m_forceRedraw = true;
	invalidateBase();
}

void WaveformView::resizeEvent(QResizeEvent *event)
{
	QAbstractScrollArea::resizeEvent(event);
	updateScrollBars();
	invalidateBase();
}

QRect WaveformView::channelRect(const QRect &waveRect, int channel) const
{
	if (m_channels <= 1) {
		return waveRect;
	}
	const int gap = 3;
	const int laneHeight =
			qMax(1, (waveRect.height() - gap * (m_channels - 1)) / m_channels);
	const int top = waveRect.top() + channel * (laneHeight + gap);
	return QRect(waveRect.left(), top, waveRect.width(), laneHeight);
}

void WaveformView::computeAmplitudes(QVector<double> &miny, QVector<double> &maxy) const
{
	const int n = qMax(1, m_channels);
	miny.resize(n);
	maxy.resize(n);
	if (!m_autoRange) {
		double lo = -m_range;
		double hi = m_range;
		if (hi - lo < 1.0e-9) {
			lo = -1.0;
			hi = 1.0;
		}
		miny.fill(lo);
		maxy.fill(hi);
		return;
	}
	const int vis = visibleFrames();
	const int first = m_viewStart;
	const int last = qMin(frames(), first + vis);
	for (int c = 0; c < n; ++c) {
		double lo = 1.0e30;
		double hi = -1.0e30;
		for (int f = first; f < last; ++f) {
			const double v = double(m_data[dataIndex(f, c)]);
			if (v < lo) lo = v;
			if (v > hi) hi = v;
		}
		if (lo > hi) {
			lo = -1.0;
			hi = 1.0;
		}
		if (hi - lo < 1.0e-9) {
			lo -= 0.5;
			hi += 0.5;
		}
		miny[c] = lo;
		maxy[c] = hi;
	}
}

int WaveformView::amplitudeLabelWidth(const QVector<double> &miny,
									  const QVector<double> &maxy) const
{
	const QFontMetrics fm(axisFont(font()));
	int width = 0;
	for (int c = 0; c < m_channels; ++c) {
		const double amp = maxy[c] - miny[c];
		if (amp < 1.0e-12)
			continue;
		const double astep = niceStep(amp, 4);
		for (double a = std::ceil(miny[c] / astep) * astep;
			 a <= maxy[c] + 1e-9; a += astep) {
			width = qMax(width, fm.horizontalAdvance(QString::number(a, 'g', 3)));
		}
	}
	return width;
}

void WaveformView::drawAxes(QPainter &painter, const QRect &widgetRect, const QRect &waveRect,
							const QVector<double> &miny, const QVector<double> &maxy)
{
	const QFont originalFont = painter.font();
	painter.setFont(axisFont(originalFont));
	const QFontMetrics axisMetrics(painter.font());
	const int lineHeight = qMax(1, axisMetrics.height());
	const qreal scale = WidgetUi::unitScale(this);
	const int labelGap = qRound(4 * scale);

	QColor grid = m_color;
	grid.setAlpha(60);
	const QColor axis = m_color;
	const QColor textColor = m_bgcolor.lightness() < 128 ? QColor(210, 210, 210)
														: QColor(50, 50, 50);
	auto xOfFrame = [&](double frame) {
		return waveRect.left() + (frame - m_viewStart) * double(waveRect.width())
				/ double(visibleFrames());
	};

	// --- Amplitude (vertical) axes: one per stacked channel ---
	QColor ac = axis;
	ac.setAlpha(90);
	for (int c = 0; c < m_channels; ++c) {
		const QRect lane = channelRect(waveRect, c);
		const double amp = maxy[c] - miny[c];
		if (amp < 1.0e-12) {
			continue;
		}
		auto yOf = [&](double v) {
			return lane.top() + (maxy[c] - v) / amp * (lane.height() - 1);
		};
		painter.setPen(QPen(ac, 0));
		painter.drawLine(lane.topLeft(), lane.bottomLeft());
		const double astep = niceStep(amp, 4);
		for (double a = std::ceil(miny[c] / astep) * astep; a <= maxy[c] + 1e-9; a += astep) {
			const double y = yOf(a);
			if (m_showGrid) {
				painter.setPen(QPen(grid, 0));
				painter.drawLine(QPointF(lane.left(), y), QPointF(lane.right(), y));
			}
			painter.setPen(textColor);
			const QString label = QString::number(a, 'g', 3);
			painter.drawText(QRectF(0, y - lineHeight / 2.0,
			                        qMax(0, lane.left() - labelGap), lineHeight),
							 Qt::AlignRight | Qt::AlignVCenter, label);
		}
	}

	// --- Time (horizontal) axis, shared by all channels ---
	painter.setPen(QPen(ac, 0));
	painter.drawLine(waveRect.bottomLeft(), waveRect.bottomRight());
	const double sr = sampleRate();
	const bool timeMode = sr > 0.0;
	const int vis = visibleFrames();
	const double tStart = timeMode ? double(m_viewStart) / sr : double(m_viewStart);
	const double tEnd = timeMode ? double(m_viewStart + vis) / sr : double(m_viewStart + vis);
	const double tstep = niceStep(tEnd - tStart, 6);
	int decimals = 0;
	if (timeMode) {
		decimals = tstep < 0.001 ? 4 : tstep < 0.01 ? 3 : tstep < 0.1 ? 2 : tstep < 1.0 ? 2 : 1;
	}
	for (double t = std::ceil(tStart / tstep) * tstep; t <= tEnd + 1e-9; t += tstep) {
		const double frame = timeMode ? t * sr : t;
		const double x = xOfFrame(frame);
		if (m_showGrid) {
			painter.setPen(QPen(grid, 0));
			painter.drawLine(QPointF(x, waveRect.top()), QPointF(x, waveRect.bottom()));
		}
		painter.setPen(textColor);
		const QString label = timeMode ? QString::number(t, 'f', decimals) + "s"
									   : QString::number(qRound(t));
		painter.drawText(QRectF(x - qRound(40 * scale),
								waveRect.bottom() + qRound(2 * scale),
								qRound(80 * scale),
								widgetRect.bottom() - waveRect.bottom() - 1),
						 Qt::AlignHCenter | Qt::AlignTop, label);
	}
	painter.setFont(originalFont);
}

void WaveformView::drawWaveform(QPainter &painter, const QRect &waveRect,
								const QVector<double> &miny, const QVector<double> &maxy)
{
	const int vis = visibleFrames();
	const int first = m_viewStart;
	const int last = qMin(frames(), first + vis + 1);

	for (int c = 0; c < m_channels; ++c) {
		const QRect lane = channelRect(waveRect, c);
		const double amp = maxy[c] - miny[c];
		if (amp < 1.0e-12) {
			continue;
		}
		const double xscale = double(lane.width()) / double(vis);
		auto yOf = [&](double v) {
			return lane.top() + (maxy[c] - v) / amp * (lane.height() - 1);
		};
		const QColor color = channelColor(c);
		QColor stroke = color;
		QColor fill = color;
		fill.setAlpha(110);
		if (vis <= lane.width()) {
			QPainterPath path;
			for (int f = first; f < last; ++f) {
				const double x = lane.left() + (f - first) * xscale;
				const double y = yOf(double(m_data[dataIndex(f, c)]));
				if (f == first) {
					path.moveTo(x, y);
				} else {
					path.lineTo(x, y);
				}
			}
			painter.setPen(QPen(stroke, 0));
			painter.setBrush(Qt::NoBrush);
			painter.drawPath(path);
		} else {
			QPolygonF top;
			QPolygonF bottom;
			for (int px = 0; px < lane.width(); ++px) {
				int f0 = first + int(double(px) * vis / lane.width());
				int f1 = first + int(double(px + 1) * vis / lane.width());
				if (f1 <= f0) {
					f1 = f0 + 1;
				}
				if (f1 > frames()) {
					f1 = frames();
				}
				if (f0 >= frames()) {
					break;
				}
				double cmin = 1.0e30, cmax = -1.0e30;
				for (int f = f0; f < f1; ++f) {
					const double v = double(m_data[dataIndex(f, c)]);
					if (v < cmin) cmin = v;
					if (v > cmax) cmax = v;
				}
				top.append(QPointF(lane.left() + px + 0.5, yOf(cmax)));
				bottom.prepend(QPointF(lane.left() + px + 0.5, yOf(cmin)));
			}
			QPolygonF envelope = top;
			envelope += bottom;
			painter.setPen(QPen(stroke, 0));
			painter.setBrush(fill);
			painter.drawPolygon(envelope);
		}
	}
}

void WaveformView::invalidateBase()
{
	m_baseDirty = true;
	viewport()->update();
}

void WaveformView::ensureBase()
{
	const qreal dpr = devicePixelRatioF();
	if (!m_baseDirty && !m_base.isNull() && m_baseSize == viewport()->size()
			&& m_baseDpr == dpr) {
		return;
	}
	rebuildBase();
}

void WaveformView::rebuildBase()
{
	m_baseDirty = false;
	m_baseSize = viewport()->size();
	m_baseDpr = devicePixelRatioF();
	if (m_baseSize.isEmpty()) {
		m_base = QPixmap();
		return;
	}
	// Render at the device pixel ratio so text stays sharp on HiDPI screens.
	const int w = qMax(1, qCeil(m_baseSize.width() * m_baseDpr));
	const int h = qMax(1, qCeil(m_baseSize.height() * m_baseDpr));
	m_base = QPixmap(w, h);
	m_base.setDevicePixelRatio(m_baseDpr);
	m_base.fill(m_bgcolor);

	QPainter painter(&m_base);
	// QPainter on a pixmap starts with the application default font; the axes
	// are drawn relative to the view font, which is kept in panel points.
	painter.setFont(font());
	drawBase(painter);
}

void WaveformView::drawBase(QPainter &painter)
{
	const QRect r(QPoint(0, 0), m_baseSize);
	if (m_data == nullptr || m_tabsize <= 0) {
		// A persisted snapshot is kept after stop, so only show a message when
		// there is nothing at all to draw.
		const QColor statusColor = m_bgcolor.lightness() < 128
				? QColor(220, 220, 220) : QColor(40, 40, 40);
		painter.setPen(statusColor);
		painter.drawText(r, Qt::AlignCenter,
						 m_running ? tr("Table not set") : tr("Stopped"));
		return;
	}

	QVector<double> miny;
	QVector<double> maxy;
	computeAmplitudes(miny, maxy);

	// Fit the left margin to the amplitude labels instead of wasting a fixed
	// 52 px on them.
	const qreal scale = WidgetUi::unitScale(this);
	m_waveLeft = m_showAxes ? amplitudeLabelWidth(miny, maxy) + qRound(8 * scale)
	                        : 0;

	const QFontMetrics axisMetrics(axisFont(font()));
	const int bottomMargin = m_showAxes
			? axisMetrics.height() + qRound(6 * scale) : 0;
	const QRect waveRect(waveLeft(), 4, waveWidth(),
						 qMax(1, r.height() - 4 - bottomMargin));
	if (waveRect.width() < 4 || waveRect.height() < 4) {
		return;
	}
	painter.setRenderHint(QPainter::Antialiasing, true);

	if (m_showAxes) {
		drawAxes(painter, r, waveRect, miny, maxy);
	}
	drawWaveform(painter, waveRect, miny, maxy);

	// Channel labels for stacked multichannel tables.
	if (m_channels > 1) {
		painter.setFont(axisFont(painter.font()));
		const QFontMetrics channelMetrics(painter.font());
		const int channelLineHeight = qMax(1, channelMetrics.height());
		for (int c = 0; c < m_channels; ++c) {
			const QRect lane = channelRect(waveRect, c);
			painter.setPen(channelColor(c));
			painter.drawText(QRect(lane.left() + qRound(4 * scale),
								   lane.top() + qRound(2 * scale),
								   qRound(40 * scale), channelLineHeight),
							 Qt::AlignLeft | Qt::AlignTop, QString::number(c + 1));
		}
	}
}

void WaveformView::paintEvent(QPaintEvent *)
{
	QPainter painter(viewport());
	const QRect r = viewport()->rect();
	if (r.isEmpty()) {
		return;
	}

	// The waveform, grid, axes and labels are cached: a cursor or selection
	// update only blits this pixmap and draws the overlay on top.
	ensureBase();
	if (m_base.isNull()) {
		return;
	}
	painter.drawPixmap(0, 0, m_base);

	if (m_data == nullptr || m_tabsize <= 0) {
		if (!isEnabled()) {
			QuteWidget::paintDisabledOverlay(painter, r);
		}
		return;
	}

	const int bottomMargin = m_showAxes ? 20 : 0;
	const QRect waveRect(waveLeft(), 4, waveWidth(),
						 qMax(1, r.height() - 4 - bottomMargin));
	if (waveRect.width() < 4 || waveRect.height() < 4) {
		return;
	}

	const int vis = visibleFrames();
	const double xscale = double(waveRect.width()) / double(vis);

	// Selection range (Shift+drag), drawn over the waveform: a translucent
	// rectangle with opaque 1 px edges.
	int selStart = -1;
	int selEnd = -1;
	if (m_selecting) {
		selStart = qMin(m_selectFrame, m_selectCurrent);
		selEnd = qMax(m_selectFrame, m_selectCurrent);
	} else if (hasSelection()) {
		selStart = m_selStart;
		selEnd = m_selEnd;
	}
	if (selEnd > selStart) {
		const int x1 = waveRect.left()
				+ qRound(double(selStart - m_viewStart) * xscale);
		const int x2 = waveRect.left()
				+ qRound(double(selEnd - m_viewStart) * xscale);
		const int left = qMax(x1, waveRect.left());
		const int right = qMin(x2, waveRect.right() + 1);
		if (right > left) {
			painter.save();
			painter.setRenderHint(QPainter::Antialiasing, false);
			painter.setClipRect(waveRect);
			painter.fillRect(QRect(left, waveRect.top(),
			                       right - left, waveRect.height()),
			                 m_selectionColor);
			QColor edge = m_selectionColor;
			edge.setAlpha(255);
			painter.setPen(QPen(edge, 0));
			if (x1 >= waveRect.left() && x1 <= waveRect.right() + 1)
				painter.drawLine(x1, waveRect.top(), x1, waveRect.bottom());
			if (x2 >= waveRect.left() && x2 <= waveRect.right() + 1)
				painter.drawLine(x2, waveRect.top(), x2, waveRect.bottom());

			// Start/end/duration labels, each only when it fits in the
			// overlay.
			const double rate = sampleRate();
			if (rate > 0.0) {
				painter.setFont(axisFont(painter.font()));
				const QFontMetrics fm(painter.font());
				const int pad = qRound(3 * WidgetUi::unitScale(this));
				const QRect inner = QRect(left, waveRect.top(), right - left,
										  waveRect.height())
						.adjusted(pad, pad, -pad, -pad);
				const QString startText = selectionTimeLabel(double(selStart) / rate);
				const QString endText = selectionTimeLabel(double(selEnd) / rate);
				const QString durationText = selectionTimeLabel(
							double(selEnd - selStart) / rate);
				painter.setPen(edge);
				const bool fitsHeight = inner.height() >= fm.height();
				if (fitsHeight
						&& fm.horizontalAdvance(startText) <= inner.width())
					painter.drawText(inner, Qt::AlignLeft | Qt::AlignTop,
									 startText);
				if (fitsHeight
						&& fm.horizontalAdvance(endText) <= inner.width())
					painter.drawText(inner, Qt::AlignRight | Qt::AlignBottom,
									 endText);
				if (fm.horizontalAdvance(durationText) <= inner.width()
						&& inner.height() >= 3 * fm.height())
					painter.drawText(inner, Qt::AlignCenter, durationText);
			}
			painter.restore();
		}
	}

	// Cursor (in frames), spanning all channels.
	const double cx = waveRect.left() + double(m_cursor - m_viewStart) * xscale;
	if (cx >= waveRect.left() && cx <= waveRect.right()) {
		painter.setPen(QPen(m_cursorColor, 0));
		painter.drawLine(QPointF(cx, waveRect.top()), QPointF(cx, waveRect.bottom()));
	}

	// Disabled: dim the whole view.
	if (!isEnabled()) {
		QuteWidget::paintDisabledOverlay(painter, r);
	}
}

void WaveformView::mousePressEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		setFocus(Qt::MouseFocusReason);
		if (event->modifiers() & Qt::ShiftModifier) {
			// Shift + drag marks a selection; a plain Shift+click clears it.
			const int maxFrame = qMax(0, frames() - 1);
			m_selecting = true;
			m_selectFrame = qBound(0, frameAtX(event->pos().x()), maxFrame);
			m_selectCurrent = m_selectFrame;
			m_selStart = -1;
			m_selEnd = -1;
			viewport()->update();
		} else if (event->modifiers() & Qt::ControlModifier) {
			// Ctrl + drag scrolls the view.
			m_panning = true;
			m_pressPos = event->pos();
			m_pressViewStart = m_viewStart;
		} else {
			// A plain click sets the cursor immediately.
			setCursor(frameAtX(event->pos().x()));
			emit cursorChanged(m_cursor);
		}
		event->accept();
		return;
	}
	QAbstractScrollArea::mousePressEvent(event);
}

void WaveformView::mouseMoveEvent(QMouseEvent *event)
{
	if (m_selecting && (event->buttons() & Qt::LeftButton)) {
		const int maxFrame = qMax(0, frames() - 1);
		m_selectCurrent = qBound(0, frameAtX(event->pos().x()), maxFrame);
		viewport()->update();
		event->accept();
		return;
	}
	if (m_panning && (event->buttons() & Qt::LeftButton)) {
		const int dx = event->pos().x() - m_pressPos.x();
		const double xscale = double(visibleFrames()) / double(waveWidth());
		horizontalScrollBar()->setValue(m_pressViewStart - int(dx * xscale));
		event->accept();
		return;
	}
	QAbstractScrollArea::mouseMoveEvent(event);
}

void WaveformView::mouseReleaseEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton && m_selecting) {
		m_selecting = false;
		const int start = qMin(m_selectFrame, m_selectCurrent);
		const int end = qMax(m_selectFrame, m_selectCurrent);
		// A Shift+click without dragging clears the selection.
		if (end > start)
			setSelection(start, end);
		else
			setSelection(-1, -1);
		event->accept();
		return;
	}
	if (event->button() == Qt::LeftButton && m_panning) {
		m_panning = false;
		event->accept();
		return;
	}
	QAbstractScrollArea::mouseReleaseEvent(event);
}

void WaveformView::keyPressEvent(QKeyEvent *event)
{
	switch (event->key()) {
	case Qt::Key_Plus:
	case Qt::Key_Equal:
		zoomAtCursor(m_zoom * 1.25);
		event->accept();
		return;
	case Qt::Key_Minus:
	case Qt::Key_Underscore:
		zoomAtCursor(m_zoom / 1.25);
		event->accept();
		return;
	case Qt::Key_Escape:
		if (hasSelection() || m_selecting) {
			clearSelection();
			event->accept();
			return;
		}
		break;
	default:
		break;
	}
	QAbstractScrollArea::keyPressEvent(event);
}

void WaveformView::wheelEvent(QWheelEvent *event)
{
	const int delta = event->angleDelta().y();
	if (delta == 0) {
		QAbstractScrollArea::wheelEvent(event);
		return;
	}
	if (event->modifiers() & Qt::ShiftModifier) {
		const int step = qMax(1, visibleFrames() / 10);
		horizontalScrollBar()->setValue(m_viewStart - (delta > 0 ? step : -step));
		event->accept();
		return;
	}
	// Zoom around the frame under the mouse.
	const int x = int(event->position().x());
	const int frameUnderMouse = frameAtX(x);
	const double factor = delta > 0 ? 1.25 : 1.0 / 1.25;
	m_zoom = qBound(1.0, m_zoom * factor, 1.0e6);
	const int vis = visibleFrames();
	const int newStart = frameUnderMouse - int(double(x - waveLeft()) * vis / double(waveWidth()));
	m_viewStart = newStart;
	updateScrollBars();
	invalidateBase();
	event->accept();
}

// ---------------------------------------------------------------------------
//  QuteWaveform
// ---------------------------------------------------------------------------

QuteWaveform::QuteWaveform(QWidget *parent) : QuteWidget(parent)
{
	auto *view = new WaveformView(this);
	m_widget = view;
	m_widget->setContextMenuPolicy(Qt::NoContextMenu);
	connect(view, &WaveformView::cursorChanged, this, &QuteWaveform::cursorMoved);
	connect(view, &WaveformView::selectionChanged,
			this, &QuteWaveform::notifySelectionChanged);

	m_value = 0.0;   // table number
	m_value2 = 0.0;  // cursor position (frames)

	setProperty("CSQT_color", QColor(80, 200, 255));
	setProperty("CSQT_bgcolor", QColor(24, 24, 24));
	setProperty("CSQT_cursorcolor", QColor(255, 150, 0));
	setProperty("CSQT_selectioncolor", QColor(255, 255, 255, 70));
	// Transitory method: "selection" reads/writes the range as "<start>:<end>".
	setProperty("CSQT_selection", QString());
	setProperty("CSQT_selectionchangedinstr", QString());
	setProperty("CSQT_selectionchangeddur", selectionDurationCycle);
	setProperty("CSQT_showGrid", false);
	setProperty("CSQT_showAxes", true);
	setProperty("CSQT_autoRange", true);
	setProperty("CSQT_channels", 0);
	setProperty("CSQT_range", 1.0);
	setProperty("CSQT_zoom", 1.0);
	setProperty("CSQT_offset", 0);
	setProperty("CSQT_value", 0.0);
	setProperty("CSQT_cursor", 0.0);
	setProperty("CSQT_randomizable", false);
}

QuteWaveform::~QuteWaveform()
{
	if (m_registeredEngine) {
		m_registeredEngine->removeBeforeCleanupCallback(m_widget);
	}
}

void QuteWaveform::setCsoundUserData(CsoundUserData *ud)
{
	if (ud == nullptr) {
		qDebug() << "CsoundUserData is null";
		return;
	}
	m_csoundUserData = ud;
	auto *view = static_cast<WaveformView *>(m_widget);
	view->setUserData(ud);
	if (ud->csEngine) {
		connect(ud->csEngine, SIGNAL(stopSignal()), this, SLOT(onStop()), Qt::UniqueConnection);
		// Copy the table out of Csound just before the instance is destroyed so
		// the waveform survives the stop.
		if (m_registeredEngine != ud->csEngine) {
			if (m_registeredEngine) {
				m_registeredEngine->removeBeforeCleanupCallback(m_widget);
			}
			m_registeredEngine = ud->csEngine;
			ud->csEngine->addBeforeCleanupCallback(m_widget, [view](CSOUND *cs) {
				view->persistTable(cs);
			});
		}
	}
}

void QuteWaveform::setValue(double value)
{
	// Mirrors QuteTable: >0 sets the table, <0 forces a redraw, 0 is a no-op.
	if (value == 0.0) {
		m_value = m_tabnum;
		return;
	}
	if (value < 0.0) {
		m_forceRefresh = true;
		return;
	}
	const int tab = int(value);
	m_value = value;
	if (tab != m_tabnum) {
		m_tabnum = tab;
		m_valueChanged = true;
	}
}

void QuteWaveform::setValue2(double value)
{
	m_value2 = value;
	m_value2Changed = true;
}

void QuteWaveform::setValue(QString s)
{
	const auto parts = QStringView(s).split(' ', SKIP_EMPTY_PARTS);
	if (parts.isEmpty()) {
		return;
	}
	if (parts[0] == "@set"_L1 && parts.size() == 2) {
		setValue(parts[1].toDouble());
	} else if (parts[0] == "@cursor"_L1 && parts.size() == 2) {
		setValue2(parts[1].toDouble());
	} else if (parts[0] == "@zoom"_L1 && parts.size() == 2) {
		setProperty("CSQT_zoom", parts[1].toDouble());
		applyProperty("CSQT_zoom");
	} else if (parts[0] == "@update"_L1) {
		setValue(-1.0);
	} else {
		qWarning() << "Waveform: message not understood:" << s;
	}
}

void QuteWaveform::cursorMoved(int pos)
{
	m_value2 = pos;
	emit newValue(QPair<QString, double>(m_channel2, double(pos)));
}

void QuteWaveform::onStop()
{
	auto *view = static_cast<WaveformView *>(m_widget);
	view->reset();
}

void QuteWaveform::updateSelectionInstrumentValidity()
{
    if (selectionChangedInstrLineEdit == nullptr)
        return;
    const QString text = selectionChangedInstrLineEdit->text().trimmed();
    auto *layout = qobject_cast<WidgetLayout *>(parent());
    // An empty field is fine; without a layout we cannot validate.
    const bool invalid = !text.isEmpty() && layout != nullptr
            && !layout->hasInstrument(text);
    selectionChangedInstrLineEdit->setStyleSheet(invalid
            ? u"QLineEdit { border: 1px solid #d9534f; "
              "background-color: rgba(217, 83, 79, 40); }"_s
            : QString());
    const QString baseTip = selectionChangedInstrLineEdit
            ->property("baseTip").toString();
    selectionChangedInstrLineEdit->setToolTip(invalid
            ? baseTip + u"\n\n"_s
              + tr("Unknown instrument. It will still be used as entered.")
            : baseTip);
}

void QuteWaveform::notifySelectionChanged()
{
	const QString instrument = property("CSQT_selectionchangedinstr")
			.toString().trimmed();
	if (instrument.isEmpty() || m_csoundUserData == nullptr
			|| m_csoundUserData->csEngine == nullptr
			|| !m_csoundUserData->csEngine->isRunning())
		return;
	auto *view = static_cast<WaveformView *>(m_widget);
	if (view == nullptr || view->tableNumber() <= 0)
		return;
	double start = 0.0;
	double end = 0.0;
	if (!view->selectionTimes(&start, &end))
		return;

	// Instrument numbers go through as they are; names must be quoted in a
	// score event. An already quoted name is kept.
	QString target = instrument;
	if (!target.startsWith('"'_L1) && !target.startsWith('\''_L1)) {
		bool numeric = false;
		target.toDouble(&numeric);
		if (!numeric)
			target = u'"' + target + u'"';
	}
	double duration = property("CSQT_selectionchangeddur").toDouble();
	if (duration == selectionDurationCycle) {
		// "1 cycle": resolve ksmps/sr for the running engine now.
		const double sr = csoundGetSr(m_csoundUserData->csound);
		duration = sr > 0.0
				? double(csoundGetKsmps(m_csoundUserData->csound)) / sr
				: 0.0;
	}
	const QString event = u"i %1 0 %2 %3 %4 %5"_s
			.arg(target)
			.arg(duration, 0, 'f', 6)
			.arg(view->tableNumber())
			.arg(start, 0, 'f', 6)
			.arg(end, 0, 'f', 6);
	// Same path as the button widget's event line: WidgetLayout forwards this
	// to the document, which queues it with the Csound engine.
	emit queueEventSignal(event);
}

QHash<QString, QString> QuteWaveform::propertyDescriptions() const
{
	return {
		{ u"selectionchangedinstr"_s,
		  tr("Instrument called when the selection changes (name or number). "
		     "It receives p4 = table number, p5 = start and p6 = end in "
		     "seconds.") },
		{ u"selectionchangeddur"_s,
		  tr("Duration of the selection change event: -1 = indefinite, "
		     "0 = one init pass, -2 = one control cycle (ksmps/sr).") },
		{ u"selection"_s,
		  tr("Read/write the selection as \"<start>:<end>\" in seconds. "
		     "An empty string clears it.") }
	};
}

QString QuteWaveform::selectionString() const
{
	auto *view = static_cast<WaveformView *>(m_widget);
	return view != nullptr ? view->selectionString() : u"0:0"_s;
}

QString QuteWaveform::selectionValue() const
{
	auto *view = static_cast<WaveformView *>(m_widget);
	return view != nullptr && view->hasSelection()
			? view->selectionString() : QString();
}

QStringList QuteWaveform::transitoryProperties() const
{
	// Selection access: "getselection" is read-only and returns
	// "<start>:<end>" in seconds; "selection" is read/write and returns an
	// empty string when no selection is set.
	return {u"getselection"_s, u"selection"_s};
}

void QuteWaveform::refreshWidget()
{
	auto *view = static_cast<WaveformView *>(m_widget);
	const bool running = m_csoundUserData && m_csoundUserData->csound
			&& m_csoundUserData->csEngine && m_csoundUserData->csEngine->isRunning();
	view->setRunning(running);
	if (m_valueChanged) {
		m_valueChanged = false;
		const int tab = int(m_value);
		if (tab > 0) {
			view->setTableNumber(tab);
		}
	}
	if (m_value2Changed) {
		m_value2Changed = false;
		view->setCursor(int(m_value2));
	}
	// Make sure the table is applied even if only the cursor changed (or the
	// table was retained from a previous run).
	if (running && m_tabnum > 0 && view->tableNumber() != m_tabnum) {
		view->setTableNumber(m_tabnum);
	}
	if (m_forceRefresh) {
		m_forceRefresh = false;
		view->forceRedraw();
	}
	view->refresh();
}

void QuteWaveform::updateData()
{
	auto *view = static_cast<WaveformView *>(m_widget);
	const bool running = m_csoundUserData && m_csoundUserData->csound
			&& m_csoundUserData->csEngine && m_csoundUserData->csEngine->isRunning();
	view->setRunning(running);
	// On a (re)start the channel value may be unchanged from the previous run,
	// so no value-change event reaches the widget and the view (reset when the
	// performance stopped) would stay empty. Re-apply the last table number.
	if (running && m_tabnum > 0 && view->tableNumber() != m_tabnum) {
		view->setTableNumber(m_tabnum);
	}
	if (m_forceRefresh) {
		m_forceRefresh = false;
		view->forceRedraw();
	}
	view->refresh();
}

bool QuteWaveform::applyProperty(const QString &name)
{
	auto *view = static_cast<WaveformView *>(m_widget);
	const QByteArray key = name.toLatin1();
	if (name == "CSQT_color") {
		view->setColor(property(key.constData()).value<QColor>());
		return true;
	}
	if (name == "CSQT_bgcolor") {
		view->setBgColor(property(key.constData()).value<QColor>());
		return true;
	}
	if (name == "CSQT_cursorcolor") {
		view->setCursorColor(property(key.constData()).value<QColor>());
		return true;
	}
	if (name == "CSQT_selectioncolor") {
		view->setSelectionColor(
					WidgetUi::colorFromProperty(property(key.constData())));
		return true;
	}
	if (name == "CSQT_selectionchangedinstr"
			|| name == "CSQT_selectionchangeddur") {
		// Read when the selection changes; nothing to refresh now.
		return true;
	}
	if (name == "CSQT_selection") {
		const QString value = property(key.constData()).toString().trimmed();
		if (value.isEmpty()) {
			view->clearSelection();
			return true;
		}
		const QStringList parts = value.split(':');
		bool okStart = false;
		bool okEnd = false;
		const double start = parts.size() > 0 ? parts.at(0).trimmed().toDouble(&okStart) : 0.0;
		const double end = parts.size() > 1 ? parts.at(1).trimmed().toDouble(&okEnd) : 0.0;
		if (parts.size() == 2 && okStart && okEnd
				&& qIsFinite(start) && qIsFinite(end)) {
			view->setSelectionTimes(start, end);
		} else {
			emit logMessage(tr("Waveform: invalid selection \"%1\". "
			                   "Expected \"<start>:<end>\" in seconds.\n")
			                .arg(value), (int) MessageRole::Error);
		}
		return true;
	}
	if (name == "CSQT_showGrid") {
		view->setShowGrid(property(key.constData()).toBool());
		return true;
	}
	if (name == "CSQT_showAxes") {
		view->setShowAxes(property(key.constData()).toBool());
		return true;
	}
	if (name == "CSQT_autoRange") {
		view->setAutoRange(property(key.constData()).toBool());
		return true;
	}
	if (name == "CSQT_channels") {
		view->setChannels(property(key.constData()).toInt());
		return true;
	}
	if (name == "CSQT_range") {
		view->setRange(property(key.constData()).toDouble());
		return true;
	}
	if (name == "CSQT_zoom") {
		view->setZoom(property(key.constData()).toDouble());
		return true;
	}
	if (name == "CSQT_offset") {
		view->setViewStart(property(key.constData()).toInt());
		return true;
	}
	if (name == "CSQT_value") {
		setValue(property(key.constData()).toDouble());
		return true;
	}
	if (name == "CSQT_cursor") {
		setValue2(property(key.constData()).toDouble());
		return true;
	}
	return QuteWidget::applyProperty(name);
}

void QuteWaveform::applyInternalProperties()
{
	QuteWidget::applyInternalProperties();
	auto *view = static_cast<WaveformView *>(m_widget);

	const double table = property("CSQT_value").toDouble();
	if (table > 0.0) {
		m_value = table;
		m_tabnum = int(table);
	}
	m_value2 = property("CSQT_cursor").toDouble();

	view->setPanelFont(WidgetUi::scaledPaintedFont(this, QApplication::font()));
	view->setColor(property("CSQT_color").value<QColor>());
	view->setBgColor(property("CSQT_bgcolor").value<QColor>());
	view->setCursorColor(property("CSQT_cursorcolor").value<QColor>());
	view->setSelectionColor(
				WidgetUi::colorFromProperty(property("CSQT_selectioncolor")));
	view->setShowGrid(property("CSQT_showGrid").toBool());
	view->setShowAxes(property("CSQT_showAxes").toBool());
	view->setAutoRange(property("CSQT_autoRange").toBool());
	view->setChannels(property("CSQT_channels").toInt());
	view->setRange(property("CSQT_range").toDouble());
	view->setZoom(property("CSQT_zoom").toDouble());
	view->setViewStart(property("CSQT_offset").toInt());
	view->setTableNumber(int(m_value));
	view->setCursor(int(m_value2));
}

QString QuteWaveform::getWidgetXmlText()
{
	xmlText = "";
	QXmlStreamWriter s(&xmlText);
	createXmlWriter(s);

	s.writeTextElement("value", QString::number(m_value, 'f', 0));
	s.writeTextElement("objectName2", m_channel2);
	s.writeTextElement("cursor", QString::number(m_value2, 'f', 0));
	writeColorElement(s, "color", property("CSQT_color").value<QColor>());
	writeColorElement(s, "bgcolor", property("CSQT_bgcolor").value<QColor>());
	writeColorElement(s, "cursorcolor", property("CSQT_cursorcolor").value<QColor>());
	// Keep the alpha channel of the translucent selection overlay.
	{
		QColor selection = WidgetUi::colorFromProperty(
					property("CSQT_selectioncolor"));
		if (!selection.isValid())
			selection = QColor(255, 255, 255, 70);
		s.writeTextElement("selectioncolor", selection.name(QColor::HexArgb));
	}
	s.writeTextElement("selectionchangedinstr",
					   property("CSQT_selectionchangedinstr").toString());
	s.writeTextElement("selectionchangeddur",
					   QString::number(property("CSQT_selectionchangeddur").toDouble(),
									   'f', 6));
	s.writeTextElement("showGrid", property("CSQT_showGrid").toBool() ? "true" : "false");
	s.writeTextElement("showAxes", property("CSQT_showAxes").toBool() ? "true" : "false");
	s.writeTextElement("autoRange", property("CSQT_autoRange").toBool() ? "true" : "false");
	s.writeTextElement("channels", QString::number(property("CSQT_channels").toInt()));
	s.writeTextElement("range", QString::number(property("CSQT_range").toDouble(), 'f', 6));
	s.writeTextElement("zoom", QString::number(property("CSQT_zoom").toDouble(), 'f', 6));
	s.writeTextElement("offset", QString::number(property("CSQT_offset").toInt()));

	s.writeEndElement();
	return xmlText;
}

void QuteWaveform::createPropertiesDialog()
{
	QuteWidget::createPropertiesDialog();
	dialog->setWindowTitle("Waveform");

	int row = 4;
	channelLabel->setText(tr("Table Channel"));
	channelLabel->setToolTip(
				tr("Channel that selects the table to display. Send the table "
				   "number to this channel."));
	nameLineEdit->setToolTip(channelLabel->toolTip());

	QLabel *label = nullptr;
	const auto setTip = [](QWidget *labelWidget, QWidget *control,
	                       const QString &text) {
		if (labelWidget != nullptr)
			labelWidget->setToolTip(text);
		if (control != nullptr)
			control->setToolTip(text);
	};
	// Put the cursor channel in the shared Widget group, between the table
	// channel and the description.
	if (widgetGroup != nullptr) {
		auto *grid = qobject_cast<QGridLayout *>(widgetGroup->layout());
		if (grid != nullptr) {
			grid->removeWidget(descriptionLabel);
			grid->removeWidget(descriptionLineEdit);
			grid->removeWidget(enabledCheckBox);

			label = new QLabel(tr("Cursor Channel"), widgetGroup);
			grid->addWidget(label, 1, 0, Qt::AlignRight | Qt::AlignVCenter);

			name2LineEdit = new QLineEdit(widgetGroup);
			name2LineEdit->setText(getChannel2Name());
			name2LineEdit->setFixedWidth(160);
			grid->addWidget(name2LineEdit, 1, 1, 1, 4,
                            Qt::AlignLeft | Qt::AlignVCenter);
			setTip(label, name2LineEdit,
			       tr("Channel that reads and sets the cursor position, in "
			          "frames. Clicking the waveform moves the cursor."));

            label = new QLabel(tr("Selection Changed Instr"), widgetGroup);
            label->setToolTip(tr("Instrument called whenever the selection changes. "
	                             "It receives p4 = table number, p5 = selection start "
	                             "and p6 = selection end, both in seconds (0/0 when the "
	                             "selection is cleared)."));

            grid->addWidget(label, 2, 0, Qt::AlignRight|Qt::AlignVCenter);

            auto *selectionRow = new QWidget(widgetGroup);
            auto *selectionLayout = new QHBoxLayout(selectionRow);
            selectionLayout->setContentsMargins(0, 0, 0, 0);
            selectionLayout->setSpacing(6);

            selectionChangedInstrLineEdit = new QLineEdit(selectionRow);
            selectionChangedInstrLineEdit->setText(property("CSQT_selectionchangedinstr").toString());
            selectionChangedInstrLineEdit->setFixedWidth(160);
            selectionChangedInstrLineEdit->setToolTip(label->toolTip());
            selectionChangedInstrLineEdit->setProperty("baseTip", label->toolTip());
            if (auto *layout = qobject_cast<WidgetLayout *>(parent())) {
                auto *completer = new QCompleter(
                            layout->instrumentIdentifiers(),
                            selectionChangedInstrLineEdit);
                completer->setCaseSensitivity(Qt::CaseInsensitive);
                completer->setFilterMode(Qt::MatchContains);
                selectionChangedInstrLineEdit->setCompleter(completer);
            }
            connect(selectionChangedInstrLineEdit, &QLineEdit::textChanged,
                    this, [this] { updateSelectionInstrumentValidity(); });
            selectionLayout->addWidget(selectionChangedInstrLineEdit);
            updateSelectionInstrumentValidity();

            selectionChangedDurComboBox = new QComboBox(selectionRow);
            selectionChangedDurComboBox->addItem(tr("-1 (infinite)"), -1.0);
            selectionChangedDurComboBox->addItem(tr("0 (init only)"), 0.0);
            selectionChangedDurComboBox->addItem(tr("1 cycle"), selectionDurationCycle);
            const double currentDuration =
                        property("CSQT_selectionchangeddur").toDouble();
            int durationIndex =
                        selectionChangedDurComboBox->findData(currentDuration);
            if (durationIndex < 0) {
                // Keep a duration set from Csound or an older document.
                selectionChangedDurComboBox->addItem(
                            tr("%1 s").arg(currentDuration), currentDuration);
                durationIndex = selectionChangedDurComboBox->count() - 1;
            }
            selectionChangedDurComboBox->setCurrentIndex(durationIndex);
            selectionChangedDurComboBox->setToolTip(
                        tr("Duration of the selection change event.\n"
                           "-1 = indefinite, 0 = one init pass,\n"
                           "1 cycle = ksmps / sr."));
            selectionLayout->addWidget(selectionChangedDurComboBox);
            selectionLayout->addStretch(1);

            grid->addWidget(selectionRow, 2, 1, 1, 4,
                            Qt::AlignLeft | Qt::AlignVCenter);

			grid->addWidget(descriptionLabel, 3, 0,
			                Qt::AlignRight | Qt::AlignVCenter);
			grid->addWidget(descriptionLineEdit, 3, 1, 1, 4,
			                Qt::AlignVCenter);
			grid->addWidget(enabledCheckBox, 4, 1, 1, 4,
			                Qt::AlignLeft | Qt::AlignVCenter);
		}
	}

	label = new QLabel("Table number", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
	tableSpinBox = new QSpinBox(dialog);
	tableSpinBox->unsetLocale();
	tableSpinBox->setRange(0, 1000000);
	tableSpinBox->setValue(int(m_value));
	layout->addWidget(tableSpinBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, tableSpinBox,
	       tr("Number of the function table to display."));

	label = new QLabel("Channels", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);
	channelsSpinBox = new QSpinBox(dialog);
	channelsSpinBox->unsetLocale();
	channelsSpinBox->setRange(0, 64);
	channelsSpinBox->setSpecialValueText(tr("Auto"));
	channelsSpinBox->setToolTip(tr("Number of interleaved channels in the table.\n"
								   "Soundfile tables (gen 1) are interleaved; 0 auto-detects\n"
								   "the count with ftchnls()."));
	channelsSpinBox->setValue(qMax(0, property("CSQT_channels").toInt()));
	layout->addWidget(channelsSpinBox, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, channelsSpinBox, channelsSpinBox->toolTip());
	++row;

	// label = new QLabel("Selection Changed Instr", dialog);
	// label->setToolTip(tr("Instrument called whenever the selection changes. "
	//                      "It receives p4 = table number, p5 = selection start "
	//                      "and p6 = selection end, both in seconds (0/0 when the "
	//                      "selection is cleared)."));
	// layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
	// selectionChangedInstrLineEdit = new QLineEdit(dialog);
	// selectionChangedInstrLineEdit->setText(
	// 			property("CSQT_selectionchangedinstr").toString());
	// selectionChangedInstrLineEdit->setFixedWidth(160);
	// selectionChangedInstrLineEdit->setToolTip(label->toolTip());
	// layout->addWidget(selectionChangedInstrLineEdit, row, 1, 1, 3,
	//                   Qt::AlignLeft | Qt::AlignVCenter);
	// ++row;

	// Colours in two columns: the waveform and its background on the first
	// row, the cursor and the selection on the second.
	label = new QLabel("Waveform", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
	colorButton = new SelectColorButton(dialog);
	colorButton->setColor(property("CSQT_color").value<QColor>());
	layout->addWidget(colorButton, row, 1, Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, colorButton, tr("Colour of the waveform trace."));

	label = new QLabel("Background", dialog);
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);
	bgColorButton = new SelectColorButton(dialog);
	bgColorButton->setColor(property("CSQT_bgcolor").value<QColor>());
	layout->addWidget(bgColorButton, row, 3, Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, bgColorButton, tr("Background colour of the waveform."));
	++row;

	label = new QLabel("Cursor", dialog);
	layout->addWidget(label, row, 0, Qt::AlignRight | Qt::AlignVCenter);
	cursorColorButton = new SelectColorButton(dialog);
	cursorColorButton->setColor(property("CSQT_cursorcolor").value<QColor>());
	layout->addWidget(cursorColorButton, row, 1, Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, cursorColorButton, tr("Colour of the cursor line."));

	label = new QLabel("Selection", dialog);
	label->setToolTip(tr("Fill colour of a Shift+drag selection. Its alpha is "
	                     "used for the fill; the left and right edges are "
	                     "drawn opaque."));
	layout->addWidget(label, row, 2, Qt::AlignRight | Qt::AlignVCenter);
	selectionColorButton = new SelectColorButton(dialog);
	selectionColorButton->setAlphaEnabled(true);
	selectionColorButton->setColor(WidgetUi::colorFromProperty(
	                                   property("CSQT_selectioncolor")));
	layout->addWidget(selectionColorButton, row, 3,
	                  Qt::AlignLeft | Qt::AlignVCenter);
	setTip(label, selectionColorButton, label->toolTip());
	++row;

	showGridCheckBox = new QCheckBox("Show grid", dialog);
	showGridCheckBox->setChecked(property("CSQT_showGrid").toBool());
	showGridCheckBox->setToolTip(tr("Draw horizontal and vertical grid lines."));
	layout->addWidget(showGridCheckBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	showAxesCheckBox = new QCheckBox("Show axes", dialog);
	showAxesCheckBox->setChecked(property("CSQT_showAxes").toBool());
	showAxesCheckBox->setToolTip(
	            tr("Show the time and amplitude axes and labels."));
	layout->addWidget(showAxesCheckBox, row, 2, Qt::AlignLeft | Qt::AlignVCenter);
	++row;

	autoRangeCheckBox = new QCheckBox("Autoscale", dialog);
	autoRangeCheckBox->setChecked(property("CSQT_autoRange").toBool());
	autoRangeCheckBox->setToolTip(
	            tr("Adjust the amplitude range to the visible samples."));
	layout->addWidget(autoRangeCheckBox, row, 1, Qt::AlignLeft | Qt::AlignVCenter);

	rangeSpinBox = new QDoubleSpinBox(dialog);
	rangeSpinBox->unsetLocale();
	rangeSpinBox->setRange(0.00001, 100.0);
	rangeSpinBox->setDecimals(5);
	rangeSpinBox->setValue(property("CSQT_range").toDouble() > 0.0
						   ? property("CSQT_range").toDouble() : 1.0);
	rangeSpinBox->setEnabled(!autoRangeCheckBox->isChecked());
	rangeSpinBox->setToolTip(
	            tr("Fixed amplitude range, used when Autoscale is off."));
	layout->addWidget(rangeSpinBox, row, 2, Qt::AlignLeft | Qt::AlignVCenter);
	++row;
	connect(autoRangeCheckBox, &QCheckBox::toggled, rangeSpinBox, [this](bool on) {
		rangeSpinBox->setEnabled(!on);
	});
}

void QuteWaveform::applyProperties()
{
	setProperty("CSQT_objectName2", name2LineEdit->text());
	setProperty("CSQT_value", double(tableSpinBox->value()));
	setProperty("CSQT_channels", channelsSpinBox->value());
	setProperty("CSQT_color", colorButton->getColor());
	setProperty("CSQT_cursorcolor", cursorColorButton->getColor());
	setProperty("CSQT_selectioncolor", selectionColorButton->getColor());
	setProperty("CSQT_selectionchangedinstr",
	            selectionChangedInstrLineEdit->text().trimmed());
	setProperty("CSQT_selectionchangeddur",
	            selectionChangedDurComboBox->currentData().toDouble());
	setProperty("CSQT_bgcolor", bgColorButton->getColor());
	setProperty("CSQT_showGrid", showGridCheckBox->isChecked());
	setProperty("CSQT_showAxes", showAxesCheckBox->isChecked());
	setProperty("CSQT_autoRange", autoRangeCheckBox->isChecked());
	setProperty("CSQT_range", rangeSpinBox->value());

	m_value = double(tableSpinBox->value());
	m_tabnum = tableSpinBox->value();

	QuteWidget::applyProperties();
}
