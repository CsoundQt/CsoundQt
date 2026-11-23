/*
    Copyright (C) 2026 CsoundQt contributors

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

#include "spectrum.h"

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

constexpr double kPi = 3.14159265358979323846;

// Modified Bessel function of the first kind, order 0, for the Kaiser window.
double besselI0(double x)
{
    const double half = x * 0.5;
    double sum = 1.0;
    double term = 1.0;
    for (int k = 1; k < 64; ++k) {
        term *= (half / k) * (half / k);
        sum += term;
        if (term < 1e-15 * sum)
            break;
    }
    return sum;
}

double amplitudeAt(const QVector<double> &spectrumDb, int index)
{
    return std::pow(10.0, spectrumDb.at(index) / 20.0);
}

} // namespace

namespace Spectrum {

WindowType windowTypeFromName(const QString &name)
{
    const QString value = name.trimmed().toLower();
    if (value == "hanning"_L1)
        return WindowType::Hanning;
    if (value == "kaiser"_L1)
        return WindowType::Kaiser;
    return WindowType::Hann;
}

QString windowTypeName(WindowType type)
{
    switch (type) {
    case WindowType::Hanning:
        return u"hanning"_s;
    case WindowType::Kaiser:
        return u"kaiser"_s;
    case WindowType::Hann:
        break;
    }
    return u"hann"_s;
}

QVector<double> makeWindow(WindowType type, int size, double beta)
{
    QVector<double> window;
    if (size <= 0)
        return window;
    window.resize(size);
    if (size == 1) {
        window[0] = 1.0;
        return window;
    }

    switch (type) {
    case WindowType::Hanning:
        for (int n = 0; n < size; ++n) {
            window[n] = 0.5 - 0.5 * std::cos(2.0 * kPi * n / (size - 1));
        }
        break;
    case WindowType::Kaiser: {
        const double safeBeta = std::max(0.0, beta);
        const double denominator = besselI0(safeBeta);
        const double half = (size - 1) * 0.5;
        for (int n = 0; n < size; ++n) {
            const double x = (n - half) / half;
            const double argument =
                    safeBeta * std::sqrt(std::max(0.0, 1.0 - x * x));
            window[n] = besselI0(argument) / denominator;
        }
        break;
    }
    case WindowType::Hann:
        for (int n = 0; n < size; ++n) {
            window[n] = 0.5 - 0.5 * std::cos(2.0 * kPi * n / size);
        }
        break;
    }
    return window;
}

void fftInPlace(QVector<std::complex<double>> &data)
{
    const int n = data.size();
    if (n <= 1 || (n & (n - 1)) != 0)
        return;

    // Bit-reversal permutation.
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(data[i], data[j]);
    }

    for (int length = 2; length <= n; length <<= 1) {
        const double angle = -2.0 * kPi / length;
        const std::complex<double> step(std::cos(angle), std::sin(angle));
        for (int start = 0; start < n; start += length) {
            std::complex<double> w(1.0, 0.0);
            const int half = length / 2;
            for (int j = 0; j < half; ++j) {
                const std::complex<double> even = data[start + j];
                const std::complex<double> odd = data[start + j + half] * w;
                data[start + j] = even + odd;
                data[start + j + half] = even - odd;
                w *= step;
            }
        }
    }
}

QVector<double> analyze(const QVector<double> &samples,
                        const QVector<double> &window,
                        int fftSize)
{
    QVector<double> spectrum;
    if (fftSize < 2 || samples.size() < fftSize || window.size() < fftSize)
        return spectrum;

    QVector<std::complex<double>> data(fftSize);
    double windowSum = 0.0;
    for (int i = 0; i < fftSize; ++i) {
        data[i] = std::complex<double>(samples[i] * window[i], 0.0);
        windowSum += window[i];
    }
    fftInPlace(data);

    const int bins = fftSize / 2 + 1;
    spectrum.resize(bins);
    const double normalization = windowSum > 0.0 ? windowSum : 1.0;
    for (int bin = 0; bin < bins; ++bin) {
        double magnitude = std::abs(data[bin]);
        // One-sided spectrum: double all bins except DC and Nyquist.
        if (bin > 0 && bin < fftSize / 2)
            magnitude *= 2.0;
        magnitude /= normalization;
        spectrum[bin] = magnitude > 1e-12
                ? 20.0 * std::log10(magnitude) : -120.0;
    }
    return spectrum;
}

int nearestPeakIndex(const QVector<double> &spectrumDb,
                     double nyquist, double clickFreq,
                     double windowHz, int step)
{
    const int curveSize = spectrumDb.size();
    if (curveSize < 3 || nyquist <= 0.0)
        return -1;

    step = std::clamp(step, 1, curveSize);
    const double clickBin = std::clamp(
                clickFreq / nyquist * curveSize, 0.0, double(curveSize - 1));
    const double halfWindowHz = std::max(windowHz * 0.5, nyquist / curveSize);
    const double halfWindowBins = halfWindowHz / nyquist * curveSize;

    const int firstBin = std::max(
                1, int(std::floor(clickBin - halfWindowBins)));
    const int lastBin = std::min(
                curveSize - 2, int(std::ceil(clickBin + halfWindowBins)));
    if (firstBin > lastBin)
        return std::clamp(int(std::lround(clickBin)), 0, curveSize - 1);

    struct Column {
        int colStart = 0;
        int bin = 0;
        double amp = 0.0;
    };

    QVector<Column> columns;
    auto addColumn = [&](int colStart) {
        const int colEnd = std::min(colStart + step, curveSize);
        int bestBin = colStart;
        double bestAmp = amplitudeAt(spectrumDb, colStart);
        for (int i = colStart + 1; i < colEnd; ++i) {
            const double amp = amplitudeAt(spectrumDb, i);
            if (amp > bestAmp) {
                bestAmp = amp;
                bestBin = i;
            }
        }
        columns.append(Column{colStart, bestBin, bestAmp});
    };

    const int firstColumnStart = (firstBin / step) * step;
    const int lastColumnStart = (lastBin / step) * step;
    // Include one column on each side so a column at the window edge is only a
    // local maximum if it is also one in the full displayed envelope.
    const int scanStart = std::max(0, firstColumnStart - step);
    const int scanEnd = std::min(curveSize - 1, lastColumnStart + step);
    for (int colStart = scanStart; colStart <= scanEnd; colStart += step)
        addColumn(colStart);
    if (columns.isEmpty())
        return std::clamp(int(std::lround(clickBin)), 0, curveSize - 1);

    const int candidateFirst = (firstColumnStart - scanStart) / step;
    const int candidateLast = (lastColumnStart - scanStart) / step;

    // Weight a peak by its distance to the click: 1 at the click, 0 at the
    // window edge. The amplitude is linear.
    auto scoreOf = [&](const Column &column, double &distanceFactor) {
        const double binFreq = double(column.bin) / curveSize * nyquist;
        const double t = std::clamp(
                    std::abs(binFreq - clickFreq) / halfWindowHz, 0.0, 1.0);
        distanceFactor = 1.0 - t;
        return column.amp * distanceFactor;
    };

    constexpr double epsilon = 1e-12;
    double bestScore = -1.0;
    double bestDistanceFactor = 2.0;
    double bestAmp = -1.0;
    int bestBin = -1;

    auto consider = [&](const Column &column) {
        double distanceFactor = 0.0;
        const double score = scoreOf(column, distanceFactor);
        if (score > bestScore + epsilon
                || (std::abs(score - bestScore) <= epsilon
                    && distanceFactor > bestDistanceFactor + epsilon)
                || (std::abs(score - bestScore) <= epsilon
                    && std::abs(distanceFactor - bestDistanceFactor) <= epsilon
                    && column.amp > bestAmp)) {
            bestScore = score;
            bestDistanceFactor = distanceFactor;
            bestAmp = column.amp;
            bestBin = column.bin;
        }
    };

    // Prefer local maxima of the displayed envelope.
    int localMaxima = 0;
    const int columnCount = columns.size();
    for (int i = candidateFirst; i <= candidateLast; ++i) {
        const bool leftOk = i == 0 || columns[i].amp >= columns[i - 1].amp;
        const bool rightOk =
                i == columnCount - 1 || columns[i].amp > columns[i + 1].amp;
        if (leftOk && rightOk) {
            consider(columns[i]);
            ++localMaxima;
        }
    }

    // Clicking on a slope (or a window narrower than three columns) has no
    // local maximum: fall back to the best-scoring column in the window.
    if (localMaxima == 0) {
        for (int i = candidateFirst; i <= candidateLast; ++i)
            consider(columns[i]);
    }

    // All candidates were at the window edge (weight 0): use the nearest one.
    if (bestBin < 0 || bestScore <= 0.0) {
        int nearest = -1;
        double nearestDistance = 0.0;
        for (int i = candidateFirst; i <= candidateLast; ++i) {
            const double binFreq =
                    double(columns[i].bin) / curveSize * nyquist;
            const double distance = std::abs(binFreq - clickFreq);
            if (nearest < 0 || distance < nearestDistance - epsilon
                    || (std::abs(distance - nearestDistance) <= epsilon
                        && columns[i].amp > columns[nearest].amp)) {
                nearest = i;
                nearestDistance = distance;
            }
        }
        if (nearest >= 0)
            bestBin = columns[nearest].bin;
    }

    if (bestBin < 0)
        bestBin = std::clamp(int(std::lround(clickBin)), 0, curveSize - 1);
    return bestBin;
}

} // namespace Spectrum
