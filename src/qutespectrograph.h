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

#ifndef QUTESPECTROGRAPH_H
#define QUTESPECTROGRAPH_H

#include "qutewidget.h"
#include "spectrum.h"

#include <QColor>
#include <QElapsedTimer>
#include <QPixmap>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTimer;
class QPainter;
class SelectColorButton;

// The painting and interaction part of the Spectrograph widget. It draws the
// current magnitude spectrum and reports the mouse position while the left
// button is held.
class SpectrographView : public QWidget
{
    Q_OBJECT
public:
    explicit SpectrographView(QWidget *parent = nullptr);

    void setColors(const QColor &background, const QColor &foreground);
    void setGridColor(const QColor &color);
    void setFrequencyBounds(double minFreq, double maxFreq);
    void setAmplitudeRange(double minDb, double maxDb);
    void setTuning(double a4);
    // The view owns the spectrum buffer (normalized linear magnitudes) so the
    // analyzer can fill it in place.
    QVector<double> &spectrumBuffer() { return m_magnitudes; }
    const QVector<double> &spectrum() const { return m_magnitudes; }
    // Optional per-bin frequencies. When non-empty (and the same size as the
    // spectrum), bins are plotted at these frequencies instead of uniform FFT
    // bin centers.
    QVector<double> &frequencyBuffer() { return m_frequencies; }
    const QVector<double> &frequencies() const { return m_frequencies; }
    void clearFrequencyData() { m_frequencies.clear(); }
    void spectrumUpdated(double nyquist);
    void setPeakFrequency(double frequency, bool visible);
    void setRenderMode(const QString &mode);
    QString renderMode() const { return m_renderMode; }
    // Adaptive curve decimation for dense spectra (at most one drawn point
    // per pixel column). Enabled by default; disabling draws every sampled
    // point.
    void setDecimate(bool enabled);
    bool decimate() const { return m_decimate; }
    void setPointRadius(int pixels);
    int pointRadius() const { return m_pointRadius; }
    void setPointOpacity(double opacity);
    double pointOpacity() const { return m_pointOpacity; }
    void setGaussianWidth(double hz);
    double gaussianWidth() const { return m_gaussWidthHz; }
    // Hull summation domain: false sums magnitudes (20*log10), true sums
    // powers (magnitude squared, 10*log10).
    void setGaussianPower(bool enabled);
    bool gaussianPower() const { return m_gaussPower; }
    static QStringList renderModeNames();
    static QString canonicalRenderMode(const QString &name);
    void clear();
    // Cancels an active press without emitting pointerReleased().
    void cancelPress();

    // Current (possibly zoomed) view range used by the peak search.
    double viewMinFreq() const { return m_minFreq; }
    double viewMaxFreq() const { return m_maxFreq; }
    int plotWidth() const;
    bool plotContains(const QPoint &pos) const;
    double frequencyAtX(int x) const;
    double dbAtY(int y) const;

signals:
    // Emitted on press and on each move while the left button is held. When
    // `valid` is false the pointer is outside the plot area.
    void pointerMoved(double frequency, bool valid);
    // Emitted when a press becomes a drag, so the peak selection must be
    // cleared and the peak channel reset.
    void pointerCancelled();
    void pointerReleased();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    QRect plotRect() const;
    int frequencyToX(double frequency) const;
    int dbToY(double db) const;
    // Colour for the clicked-peak marker: a desaturated foreground variant
    // chosen for contrast against the background.
    QColor peakColor() const;

    void zoomFrequency(double factor, double anchorFreq);
    void zoomAmplitude(double factor, double anchorDb);
    void panFrequency(double fraction);
    void panAmplitude(double fraction);
    void dragPan(const QPoint &delta);
    void resetView();
    void showDelayedPeak();
    void invalidateBackground();
    void ensureBackground();
    void rebuildBackground();
    void paintPoints(QPainter &painter, const QRect &plot,
                     bool explicitFrequencies, bool withHull) const;
    void paintExplicitSpectrum(QPainter &painter, const QRect &plot) const;

    QVector<double> m_magnitudes;
    QVector<double> m_frequencies;
    double m_nyquist = 24000.0;

    // Configured full ranges.
    double m_fullMinFreq = 0.0;
    double m_fullMaxFreq = 24000.0;
    double m_fullMinDb = -90.0;
    double m_fullMaxDb = 0.0;

    // Current zoomed view ranges.
    double m_minFreq = 0.0;
    double m_maxFreq = 24000.0;
    double m_minDb = -90.0;
    double m_maxDb = 0.0;
    double m_a4 = 440.0;
    QString m_renderMode = QStringLiteral("fill");
    bool m_decimate = true;
    int m_pointRadius = 3;
    double m_pointOpacity = 0.95;
    double m_gaussWidthHz = 25.0;
    bool m_gaussPower = false;

    QColor m_bgColor = QColor("#101010");
    QColor m_fgColor = QColor("#40ff40");
    QColor m_gridColor = QColor("#ffff7f");
    // Cached background (background, grid, labels and border). Only the curve
    // and peak marker are repainted on every spectrum update.
    QPixmap m_background;
    QSize m_backgroundSize;
    qreal m_backgroundDpr = 0.0;
    bool m_backgroundDirty = true;
    // Width of the amplitude-label margin, recomputed when the background is
    // rebuilt from the currently displayed dB labels.
    int m_leftMargin = 30;

    double m_peakFrequency = 0.0;
    bool m_hasPeak = false;
    bool m_pressed = false;
    bool m_panning = false;
    QPoint m_pressPos;
    QPoint m_currentPos;
    double m_pressMinFreq = 0.0;
    double m_pressMaxFreq = 0.0;
    double m_pressMinDb = 0.0;
    double m_pressMaxDb = 0.0;
    QTimer *m_peakDelayTimer = nullptr;
    bool m_peakDelayFired = false;
};

class QuteSpectrograph : public QuteWidget
{
    Q_OBJECT
public:
    explicit QuteSpectrograph(QWidget *parent);
    ~QuteSpectrograph() override;

    QString getWidgetXmlText() override;
    QString getWidgetType() override;
    QuteWidgetType getWidgetTypeID() override;

    void setCsoundUserData(CsoundUserData *ud) override;
    void applyInternalProperties() override;
    bool applyProperty(const QString &name) override;
    void setWidgetEnabled(bool enabled) override;

    void updateData();

protected:
    void createPropertiesDialog() override;
    void applyProperties() override;
    QHash<QString, QString> propertyDescriptions() const override;

private slots:
    void onPointerMoved(double frequency, bool valid);
    void onPointerCancelled();
    void onPointerReleased();

private:
    void updateMonitor();
    void releaseMonitor();
    void updatePvsData();
    void writePeakChannel(double value);
    void updatePeakFromPointer();
    int nearestPeakBin(double clickFrequency) const;
    double peakFrequencyForBin(int bin) const;
    void rebuildWindow();
    void clearSpectrum();
    void syncViewSettings();
    void updateTimerInterval();
    double sampleRate() const;
    double tuningA4() const;
    double nyquist() const;
    double effectiveMaxFreq() const;
    static int clampFftSize(int value);

    SpectrographView *m_view = nullptr;
    QElapsedTimer m_updateClock;
    double m_updateCreditMs = 0.0;

    AudioChannelMonitor *m_monitor = nullptr;
    QString m_activeMonitorName;

    QString m_peakChannel;

    int m_fftSize = 2048;
    int m_updateFreq = 20;
    double m_period = 0.05;
    Spectrum::WindowType m_windowType = Spectrum::WindowType::Hann;
    double m_beta = 8.6;
    double m_minFreq = 0.0;
    double m_maxFreq = 0.0; // <= 0 means automatic (Nyquist)
    double m_minAmp = -90.0;
    double m_maxAmp = 0.0;
    QString m_renderMode = QStringLiteral("fill");
    QString m_source = QStringLiteral("audio");
    bool m_useRealFreqs = true;
    bool m_decimate = true;
    double m_pointRadiusPoints = 3.0;
    double m_pointOpacity = 0.95;
    double m_gaussWidth = 25.0;
    bool m_gaussPower = false;
    QColor m_bgColor = QColor("#101010");
    QColor m_fgColor = QColor("#40ff40");
    QColor m_gridColor = QColor("#ffff7f");

    // PVS frame cache. The raw frame is copied while holding Csound's channel
    // lock, then converted to magnitudes/frequencies outside the lock.
    QString m_activePvsName;
    QVector<float> m_pvsFrameData;
    int m_pvsFftSize = 0;
    int m_pvsFormat = -1;
    quint32 m_pvsFrameCount = 0;
    bool m_pvsFrameValid = false;

    QVector<double> m_window;
    // Reused analysis buffers: the spectrum itself is owned by the view.
    QVector<double> m_samples;
    Spectrum::FftScratch m_fftScratch;

    bool m_mousePressed = false;
    bool m_pointerValid = false;
    double m_pointerFrequency = 0.0;
    bool m_wasRunning = false;

    // Property dialog controls.
    QComboBox *m_sourceCombo = nullptr;
    QCheckBox *m_useRealFreqCheck = nullptr;
    QComboBox *m_fftSizeCombo = nullptr;
    QSpinBox *m_updateFreqSpin = nullptr;
    QComboBox *m_windowCombo = nullptr;
    QDoubleSpinBox *m_betaSpin = nullptr;
    QLabel *m_betaLabel = nullptr;
    QSpinBox *m_minFreqSpin = nullptr;
    QSpinBox *m_maxFreqSpin = nullptr;
    QSpinBox *m_minAmpSpin = nullptr;
    QSpinBox *m_maxAmpSpin = nullptr;
    QComboBox *m_renderCombo = nullptr;
    QDoubleSpinBox *m_pointRadiusSpin = nullptr;
    QDoubleSpinBox *m_pointOpacitySpin = nullptr;
    QDoubleSpinBox *m_gaussWidthSpin = nullptr;
    QLineEdit *m_peakChannelEdit = nullptr;
    SelectColorButton *m_bgColorButton = nullptr;
    SelectColorButton *m_fgColorButton = nullptr;
    SelectColorButton *m_gridColorButton = nullptr;
};

#endif // QUTESPECTROGRAPH_H
