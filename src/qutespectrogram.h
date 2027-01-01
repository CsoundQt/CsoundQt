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

#ifndef QUTESPECTROGRAM_H
#define QUTESPECTROGRAM_H

#include "qutewidget.h"
#include "spectrum.h"

#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QStringList>
#include <QVector>

#include <deque>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;

// The painting and interaction part of the Spectrogram widget. It owns the
// scrolling time/frequency image and the display frequency range (zoom/pan).
class SpectrogramView : public QWidget
{
    Q_OBJECT
public:
    explicit SpectrogramView(QWidget *parent = nullptr);

    // The colormap maps the complete amplitude range to colours; there is no
    // separate background or foreground colour.
    void setColormap(const QString &name);
    // Amplitude range in dB mapped to the low and high ends of the colormap.
    void setAmplitudeRange(double minDb, double maxDb);
    // Reference frequency for the note names shown for a clicked peak.
    void setTuning(double a4);
    // Seconds represented by one FFT column, used for the time span label.
    // Time between two FFT analyses (seconds). The image column rate is
    // derived from this and the history duration.
    void setUpdatePeriod(double seconds);
    // Longest time span the widget can display: at maximum zoom-out the whole
    // history fills the widget width. Clamped to [1, 60] seconds.
    void setHistorySeconds(double seconds);
    double historySeconds() const { return m_historySeconds; }
    // Names accepted by setColormap().
    static QStringList colormapNames();
    static QString canonicalColormap(const QString &name);

    // Full (unzoomed) frequency range. Changing it resets the zoom.
    void setFrequencyBounds(double minFreq, double maxFreq);
    // Bins and Nyquist frequency of the current FFT analysis. Changing them
    // clears the visible history.
    void setSpectrumInfo(int bins, double nyquist);
    void addSpectrumColumn(const QVector<double> &spectrumDb);
    void setPeakFrequency(double frequency, bool visible);
    void clear();

    double displayMinFreq() const { return m_viewMinFreq; }
    double displayMaxFreq() const { return m_viewMaxFreq; }
    // Spectrum column at the given view x coordinate, or nullptr when the
    // click was in the not-yet-filled history area.
    const QVector<float> *columnAtX(int x) const;

signals:
    // Emitted for a left click that was not a pan drag. The frequency and the
    // column are the position under the cursor.
    void peakClicked(double frequency, int columnX);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void ensureImage();
    void trimHistory();
    void renderHistory();
    void updateRowMapping();
    void rebuildColorLut();
    void drawColumn(QImage &image, int x, const QVector<float> &spectrumDb);
    // The history is recoloured in small slices from the event loop, so a
    // colormap or range change never blocks the GUI (and the audio
    // performance) for the whole image.
    void scheduleRecolorStep();
    void recolorHistoryStep();
    void setViewRange(double minFreq, double maxFreq);
    void clampViewRange();
    double yToFrequency(int y) const;
    int frequencyToY(double frequency) const;

    // Time (x) axis. The view is described by a horizontal scale (pixels per
    // FFT column) and the absolute position of its right edge. Positions are
    // absolute column numbers, so trimming old history does not move the view.
    double columnPositionAtPixel(double x) const;
    int columnIndexAtPixel(int x) const;
    void clampTimeView();
    void zoomTime(double steps, int anchorX);
    double minTimeScale() const;
    int maxHistoryColumns() const;
    void updateTimeStep();
    double visibleColumnCount() const;
    double visibleTimeSpan() const;
    QColor contrastColor() const;
    QRgb backgroundRgb() const;

    QImage m_image;
    std::deque<QVector<float>> m_columns; // history, newest last
    quint64 m_firstColumn = 0; // absolute index of m_columns.front()
    quint64 m_totalColumns = 0; // total columns ever added
    double m_timeScale = 1.0; // pixels per column
    double m_viewEnd = 0.0; // absolute right edge of the time view
    bool m_followLatest = true;
    QVector<int> m_rowBinStart;
    QVector<int> m_rowBinEnd;
    QVector<QRgb> m_colorLut;

    int m_bins = 0;
    double m_nyquist = 24000.0;
    double m_fullMinFreq = 0.0;
    double m_fullMaxFreq = 24000.0;
    double m_viewMinFreq = 0.0;
    double m_viewMaxFreq = 24000.0;

    QString m_colormap = QStringLiteral("viridis");
    int m_recolorNextX = 0;
    bool m_recolorStepPending = false;
    double m_minDb = -90.0;
    double m_maxDb = 0.0;
    double m_a4 = 440.0;
    double m_timeStep = 0.05; // seconds represented by one image column
    double m_updatePeriod = 0.05; // seconds between two FFT analyses
    double m_historySeconds = 10.0; // longest displayed span
    double m_pendingColumns = 0.0; // fractional columns owed to the image

    bool m_hasPeak = false;
    double m_peakFrequency = 0.0;

    bool m_panning = false;
    QPoint m_pressPos;
    double m_pressViewMin = 0.0;
    double m_pressViewMax = 0.0;
    double m_pressViewEnd = 0.0;
};

class QuteSpectrogram : public QuteWidget
{
    Q_OBJECT
public:
    explicit QuteSpectrogram(QWidget *parent);
    ~QuteSpectrogram() override;

    QString getWidgetXmlText() override;
    QString getWidgetType() override;
    QuteWidgetType getWidgetTypeID() override;

    void setCsoundRuntime(CsoundRuntime *runtime) override;
    void applyInternalProperties() override;
    bool applyProperty(const QString &name) override;
    void setWidgetEnabled(bool enabled) override;

    // Called by the update timer. The FFT runs on the GUI thread; the audio
    // thread only fills the AudioChannelMonitor ring buffer.
    void updateData();

protected:
    void createPropertiesDialog() override;
    void applyProperties() override;
    QHash<QString, QString> propertyDescriptions() const override;

private slots:
    void onPeakClicked(double frequency, int columnX);

private:
    void updateMonitor();
    void releaseMonitor();
    void rebuildWindow();
    void clearSpectrum();
    void syncViewSettings();
    void updateTimerInterval();
    double sampleRate() const;
    double tuningA4() const;
    double nyquist() const;
    double effectiveMaxFreq() const;
    void findNearestPeak(double clickFrequency,
                         const QVector<double> &spectrum);
    static int clampFftSize(int value);

    SpectrogramView *m_view = nullptr;
    QElapsedTimer m_updateClock;
    double m_updateCreditMs = 0.0;

    AudioChannelMonitor *m_monitor = nullptr;
    QString m_activeMonitorName;

    int m_fftSize = 2048;
    int m_updateFreq = 20; // updates per second
    int m_historySeconds = 10; // longest displayed time span
    double m_period = 0.05; // derived from m_updateFreq
    Spectrum::WindowType m_windowType = Spectrum::WindowType::Hann;
    double m_beta = 8.6;
    double m_minFreq = 0.0;
    double m_maxFreq = 0.0; // <= 0 means automatic (Nyquist)
    QString m_colormap = QStringLiteral("viridis");
    double m_minAmp = -90.0;
    double m_maxAmp = 0.0;

    QVector<double> m_window;
    QVector<double> m_spectrumDb;
    bool m_hasPeak = false;
    double m_peakFrequency = 0.0;

    // Property dialog controls.
    QComboBox *m_fftSizeCombo = nullptr;
    QSpinBox *m_updateFreqSpin = nullptr;
    QSpinBox *m_historySpin = nullptr;
    QComboBox *m_windowCombo = nullptr;
    QDoubleSpinBox *m_betaSpin = nullptr;
    QLabel *m_betaLabel = nullptr;
    QSpinBox *m_minFreqSpin = nullptr;
    QSpinBox *m_maxFreqSpin = nullptr;
    QComboBox *m_colormapCombo = nullptr;
    QSpinBox *m_minAmpSpin = nullptr;
    QSpinBox *m_maxAmpSpin = nullptr;
};

#endif // QUTESPECTROGRAM_H
