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

#ifndef SPECTRUM_H
#define SPECTRUM_H

#include <QString>
#include <QVector>

#include <complex>

// Small, GUI-thread spectrum analysis helpers used by the Spectrogram and
// Spectrograph widgets. Keeping this independent of QuteWidget makes it
// testable without a Csound runtime.
namespace Spectrum {

enum class WindowType {
    Hann,      // periodic Hann (good for FFT analysis)
    Hanning,   // symmetric Hann
    Kaiser
};

// Resolve a window name ("hann", "hanning", "kaiser"). Unknown names fall back
// to Hann, so a damaged document does not break the widget.
WindowType windowTypeFromName(const QString &name);
QString windowTypeName(WindowType type);

// Window of `size` coefficients. For Kaiser, `beta` controls the trade-off
// between main-lobe width and side-lobe level.
QVector<double> makeWindow(WindowType type, int size, double beta = 8.6);

// In-place iterative radix-2 FFT. `data.size()` must be a power of two.
void fftInPlace(QVector<std::complex<double>> &data);

// Analyze one block of samples. Returns fftSize / 2 + 1 magnitudes in dBFS.
// A full-scale sine after applying the window has its peak at about 0 dB.
QVector<double> analyze(const QVector<double> &samples,
                        const QVector<double> &window,
                        int fftSize);

// Reusable buffers for the real-input FFT.
struct FftScratch {
    QVector<float> real;
    QVector<float> imaginary;
};

// In-place variant that reuses the caller's output and FFT scratch buffers.
// This avoids allocating new buffers on every update. When decibels is false,
// spectrumOut receives normalized linear magnitudes instead of dB. This lets
// the Spectrograph convert only the points it draws.
void analyze(const QVector<double> &samples,
             const QVector<double> &window,
             int fftSize,
             QVector<double> &spectrumOut,
             FftScratch &scratch,
             bool decibels = true);

// Find the local peak nearest to clickFreq. `spectrumDb` is the result of
// analyze(); `nyquist` is the Nyquist frequency in Hz. The search is limited to
// `windowHz` around the click. `step` is the number of FFT bins per displayed
// pixel: when several bins share a pixel column only the loudest bin of that
// column is a candidate, matching the Graph widget's peak selection.
//
// Returns the bin index, or -1 if the spectrum is empty.
int nearestPeakIndex(const QVector<double> &spectrumDb,
                     double nyquist, double clickFreq,
                     double windowHz, int step);

// Same as nearestPeakIndex(), but for a spectrum stored as linear magnitudes
// instead of dB. Used by the Spectrograph to avoid converting every bin to dB.
int nearestPeakIndexLinear(const QVector<double> &magnitudes,
                           double nyquist, double clickFreq,
                           double windowHz, int step);

// Format a frequency display, e.g. "500 Hz", 1500 Hz", "10k".
// if klimit is set to 1000 it is suitable for plot axis, results in "1.5k", "1k".
QString formatFrequency(double hz, double klimit = 10000.0);

// Note name and cent deviation for a frequency, e.g. "4A+3". `a4` is the
// reference frequency. This matches the Graph widget's marker spelling.
QString noteLabel(double hz, double a4 = 440.0);

} // namespace Spectrum

#endif // SPECTRUM_H
