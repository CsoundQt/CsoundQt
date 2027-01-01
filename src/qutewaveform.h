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

#ifndef QUTEWAVEFORM_H
#define QUTEWAVEFORM_H

#include "qutewidget.h"

#include <QElapsedTimer>
#include <QPixmap>
#include <QPointer>
#include <QVector>
#include <atomic>

class SelectColorButton;

// The actual drawing/zooming/scrolling widget. It lives inside a QuteWaveform
// (m_widget) and reads the samples of a Csound f-table directly.
//
// A Csound table is a flat array of cs_float, but soundfile tables (gen 1) are
// interleaved. The number of interleaved channels is either set explicitly
// with setChannels(> 0) or auto-detected with the ftchnls opcode when
// setChannels(0) is used; channels > 1 are drawn stacked in distinct colours,
// sharing the time axis but each with its own amplitude axis.
// The cursor and the horizontal axis are in frames (samples per channel).
class WaveformView : public QAbstractScrollArea
{
	Q_OBJECT
public:
	explicit WaveformView(QWidget *parent = nullptr);

	void setRuntime(CsoundRuntime *runtime) {
		QPointer<CsoundRuntime> old = m_runtime;
		m_runtime = runtime;
		if (old != runtime)
			m_liveIdentity = 0;
	}
	// The axes and labels are drawn with the view font; keep it in panel points
	// and drop the cached base image when it changes.
	void setPanelFont(const QFont &font) { setFont(font); invalidateBase(); }
	void setRunning(bool running) {
		if (m_running == running)
			return;
		m_running = running;
		invalidateBase();
	}

	void setTableNumber(int tabnum);
	int tableNumber() const { return m_tabnum; }

	// channels == 0 requests auto-detection via ftchnls(), otherwise the given
	// number of interleaved channels is used.
	void setChannels(int channels);
	int channels() const { return m_channels; }

	void setCursor(int pos);
	int cursor() const { return m_cursor; }

	// Selection range (Shift+drag). Frames, start < end, -1 when empty.
	void setSelectionColor(const QColor &c) { m_selectionColor = c; viewport()->update(); }
	void clearSelection();
	bool hasSelection() const { return m_selStart >= 0 && m_selEnd > m_selStart; }
	void selectionRange(int *start, int *end) const {
		*start = m_selStart;
		*end = m_selEnd;
	}
	// "<start>:<end>" in seconds, for the getselection method.
	QString selectionString() const;
	// Selection end points in seconds (0/0 when there is no selection).
	// Returns false when the times cannot be computed (no sample rate).
	bool selectionTimes(double *start, double *end) const;
	// Set the selection from seconds; start/end may be in either order.
	// The request is kept and re-applied whenever the table's sample rate,
	// channel count or length changes, so it is honoured even if it arrives
	// before the table is readable. An empty range clears the selection.
	void setSelectionTimes(double start, double end);

	void setColor(const QColor &c) { m_color = c; invalidateBase(); }
	void setBgColor(const QColor &c) { m_bgcolor = c; invalidateBase(); }
	void setCursorColor(const QColor &c) { m_cursorColor = c; viewport()->update(); }
	void setShowGrid(bool show) { m_showGrid = show; invalidateBase(); }
	void setShowAxes(bool show) { m_showAxes = show; invalidateBase(); }
	void setAutoRange(bool on) { m_autoRange = on; invalidateBase(); }
	void setRange(double range) { m_range = range; invalidateBase(); }

	void setZoom(double zoom);
	double zoom() const { return m_zoom; }
	// Zoom while keeping the cursor at the same place in the visible view.
	void zoomAtCursor(double zoom);
	void setViewStart(int start);
	int viewStart() const { return m_viewStart; }

	// Re-read the table pointer/length from Csound and repaint.
	void refresh();
	// Force a repaint on the next refresh (used for in-place table changes).
	void forceRedraw();
	// Called by the engine just before the Csound instance is destroyed, while
	// the table is still valid, to copy it so the waveform can persist after
	// the performance stops.
	void persistTable(const StoppedCsoundView &cs);
	// Stop displaying live data, falling back to the persisted snapshot.
	void reset();

	int frameAtX(int x) const;

signals:
	void cursorChanged(int pos);
	// Emitted when a committed selection is set, replaced or cleared.
	void selectionChanged();

protected:
	void paintEvent(QPaintEvent *event) override;
	void resizeEvent(QResizeEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void wheelEvent(QWheelEvent *event) override;
	void keyPressEvent(QKeyEvent *event) override;

private:
	int frames() const;
	int visibleFrames() const;
	int waveLeft() const;
	int waveWidth() const;
	int dataIndex(int frame, int channel) const;
	QColor channelColor(int channel) const;
	double sampleRate() const;
	void updateScrollBars();
	void applyChannels(int channels);
	void applyTableSampleRate(int sampleRate);
	void showSnapshot();
	void queryTableInfo();
	static void channelQueryCallback(cs_float out, void *userdata);
	static void sampleRateQueryCallback(cs_float out, void *userdata);
	// Vertical lane occupied by the given channel when channels are stacked.
	QRect channelRect(const QRect &waveRect, int channel) const;
	void computeAmplitudes(QVector<double> &miny, QVector<double> &maxy) const;
	// Width needed by the current amplitude labels, using the axis font.
	int amplitudeLabelWidth(const QVector<double> &miny,
							const QVector<double> &maxy) const;
	void drawAxes(QPainter &painter, const QRect &widgetRect, const QRect &waveRect,
				  const QVector<double> &miny, const QVector<double> &maxy);
	void drawWaveform(QPainter &painter, const QRect &waveRect,
					  const QVector<double> &miny, const QVector<double> &maxy);
	// Update the committed selection; emits selectionChanged() on a change.
	// This is a manual selection and supersedes a requested one.
	void setSelection(int start, int end);
	// Commit a selection without dropping the requested range.
	void commitSelection(int start, int end);
	// Recompute the committed selection from the requested range, e.g. after
	// the table's sample rate, channel count or length became known.
	void applyRequestedSelection();

	// The waveform, axes and labels are expensive to draw because they scan
	// the whole visible table. Keep them in a pixmap and repaint only the
	// cursor/selection on top; only invalidate this cache when the view or the
	// data itself changes.
	void invalidateBase();
	void ensureBase();
	void rebuildBase();
	void drawBase(QPainter &painter);

	QPointer<CsoundRuntime> m_runtime;
	quintptr m_liveIdentity = 0;          // opaque table storage token from the runtime
	QVector<cs_float> m_liveTable;        // live table copy read from the runtime
	bool m_running = false;
	int m_tabnum = 0;
	const cs_float *m_data = nullptr;
	int m_tabsize = 0;    // raw number of cs_float values
	int m_channelsProperty = 0; // requested channels, 0 = auto-detect
	int m_channels = 1;   // effective interleaved channels used for drawing
	int m_tableInfoTable = -1; // table whose properties have been resolved
	int m_tableInfoAttempt = 0;
	bool m_tableInfoPending = false;
	std::atomic<int> m_detectedChannels{0};
	std::atomic<int> m_detectedSampleRate{0};
	std::atomic<int> m_tableInfoReadyCount{0};
	double m_tableSampleRate = 0.0;
	bool m_forceRedraw = true;
	QVector<cs_float> m_snapshot;          // table copy kept after stop
	std::atomic<int> m_snapshotTabnum{0};
	QElapsedTimer m_tableTimer;
	int m_cursor = 0;     // frame
	double m_zoom = 1.0;
	int m_viewStart = 0;  // frame
	int m_waveLeft = 52;  // left margin, fitted to the amplitude labels
	// Selection requested from Csound (outvalue "<name>/selection"), kept in
	// seconds. It is re-applied whenever the table geometry changes, so the
	// overlay is placed correctly even when the request arrives before the
	// table (or its sample rate) is readable.
	bool m_selectionRequested = false;
	double m_requestedSelectionStart = 0.0;
	double m_requestedSelectionEnd = 0.0;

	QColor m_color = QColor(80, 200, 255);
	QColor m_bgcolor = QColor(24, 24, 24);
	QColor m_cursorColor = QColor(255, 150, 0);
	bool m_showGrid = false;
	bool m_showAxes = true;
	bool m_autoRange = true;
	double m_range = 1.0;

	QPixmap m_base;          // cached waveform + axes + labels
	QSize m_baseSize;
	qreal m_baseDpr = 0.0;
	bool m_baseDirty = true;

	bool m_panning = false;    // Ctrl + drag to scroll
	QPoint m_pressPos;
	int m_pressViewStart = 0;

	// Shift+drag selection.
	QColor m_selectionColor = QColor(255, 255, 255, 70);
	bool m_selecting = false;
	int m_selectFrame = 0;      // frame where the drag started
	int m_selectCurrent = 0;    // frame under the pointer during the drag
	int m_selStart = -1;        // committed selection, frames
	int m_selEnd = -1;
};

// The panel widget wrapper. Channel (objectName) sets the table number,
// channel2 (objectName2) sets/reads the cursor position (in frames).
class QuteWaveform : public QuteWidget
{
	Q_OBJECT
public:
	QuteWaveform(QWidget *parent);
	~QuteWaveform() override;

	QString getWidgetXmlText() override;
	QString getWidgetType() override { return QString("BSBWaveform"); }
	QuteWidgetType getWidgetTypeID() override { return QuteWidgetType::WAVEFORM; }

	void setCsoundRuntime(CsoundRuntime *runtime) override;
	void setValue(double value) override;   // table number
	void setValue2(double value) override;  // cursor position (frames)
	void setValue(QString s) override;
	// "<start>:<end>" of the waveform selection, in seconds.
	QString selectionString() const;
	// Selection as exposed by the "selection" method; empty when none.
	QString selectionValue() const;
	QStringList transitoryProperties() const override;
	QHash<QString, QString> propertyDescriptions() const override;
	void refreshWidget() override;
	void applyInternalProperties() override;
	bool applyProperty(const QString &name) override;

signals:
	// Score event, wired to WidgetLayout::queueEvent() like the button
	// widget's event line.
	void queueEventSignal(QString eventLine);

public slots:
	void onStop();
	void updateData();       // periodic refresh while running
	void cursorMoved(int pos);

private:
	int m_tabnum = 0;
	bool m_forceRefresh = false;  // negative value requests a redraw
	// Instrument called whenever the selection changes.
	void notifySelectionChanged();
	// Red-border the instrument field when the entered name/number is not in
	// the document scan (the value is still accepted).
	void updateSelectionInstrumentValidity();
	QPointer<CsoundRuntime> m_registeredRuntime;  // runtime the snapshot callback is registered with
	QLineEdit *name2LineEdit = nullptr;
	QLineEdit *selectionChangedInstrLineEdit = nullptr;
	QComboBox *selectionChangedDurComboBox = nullptr;
	SelectColorButton *colorButton = nullptr;
	SelectColorButton *bgColorButton = nullptr;
	SelectColorButton *cursorColorButton = nullptr;
	SelectColorButton *selectionColorButton = nullptr;
	QCheckBox *showGridCheckBox = nullptr;
	QCheckBox *showAxesCheckBox = nullptr;
	QCheckBox *autoRangeCheckBox = nullptr;
	QSpinBox *tableSpinBox = nullptr;
	QSpinBox *channelsSpinBox = nullptr;
	QDoubleSpinBox *rangeSpinBox = nullptr;

protected:
	void createPropertiesDialog() override;
	void applyProperties() override;
};

#endif // QUTEWAVEFORM_H
