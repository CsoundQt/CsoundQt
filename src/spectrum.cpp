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

#include "spectrum.h"

#include <QHash>
#include <QMutex>
#include <QMutexLocker>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

constexpr double kPi = 3.14159265358979323846;

// Twiddle tables are cached per FFT size. They remove one complex
// multiplication per butterfly from the inner loop.
std::shared_ptr<const QVector<std::complex<double>>>
fftTwiddles(int size)
{
    static QMutex mutex;
    static QHash<int, std::shared_ptr<const QVector<std::complex<double>>>>
            cache;

    QMutexLocker locker(&mutex);
    const auto existing = cache.constFind(size);
    if (existing != cache.constEnd())
        return existing.value();

    auto table = std::make_shared<QVector<std::complex<double>>>(size / 2);
    for (int k = 0; k < size / 2; ++k) {
        const double angle = -2.0 * kPi * k / size;
        (*table)[k] = std::complex<double>(
                    std::cos(angle), std::sin(angle));
    }
    cache.insert(size, table);
    return table;
}

struct FloatFftTables {
    QVector<float> cosTable;
    QVector<float> sinTable;
    QVector<int> bitReverse;
};

// Single-precision tables for the real-input FFT used by the widgets.
std::shared_ptr<const FloatFftTables> fftFloatTables(int size)
{
    static QMutex mutex;
    static QHash<int, std::shared_ptr<const FloatFftTables>> cache;

    QMutexLocker locker(&mutex);
    const auto existing = cache.constFind(size);
    if (existing != cache.constEnd())
        return existing.value();

    auto tables = std::make_shared<FloatFftTables>();
    tables->cosTable.resize(size / 2);
    tables->sinTable.resize(size / 2);
    for (int k = 0; k < size / 2; ++k) {
        const double angle = -2.0 * kPi * k / size;
        tables->cosTable[k] = float(std::cos(angle));
        tables->sinTable[k] = float(std::sin(angle));
    }

    int bits = 0;
    while ((1 << bits) < size)
        ++bits;
    tables->bitReverse.resize(size);
    for (int i = 0; i < size; ++i) {
        unsigned value = unsigned(i);
        unsigned reversed = 0;
        for (int bit = 0; bit < bits; ++bit) {
            reversed = (reversed << 1) | (value & 1u);
            value >>= 1;
        }
        tables->bitReverse[i] = int(reversed);
    }

    cache.insert(size, tables);
    return tables;
}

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

    const auto twiddles = fftTwiddles(n);
    for (int length = 2; length <= n; length <<= 1) {
        const int half = length / 2;
        const int stride = n / length;
        for (int start = 0; start < n; start += length) {
            for (int j = 0; j < half; ++j) {
                const std::complex<double> w =
                        (*twiddles)[j * stride];
                const std::complex<double> even = data[start + j];
                const std::complex<double> odd =
                        data[start + j + half] * w;
                data[start + j] = even + odd;
                data[start + j + half] = even - odd;
            }
        }
    }
}

namespace {

// Single-precision complex FFT used by the real-input transform below.
void fftFloat(QVector<float> &real, QVector<float> &imaginary)
{
    const int n = real.size();
    if (n <= 1 || (n & (n - 1)) != 0)
        return;

    const auto tables = fftFloatTables(n);
    for (int i = 0; i < n; ++i) {
        const int j = tables->bitReverse[i];
        if (i < j) {
            std::swap(real[i], real[j]);
            std::swap(imaginary[i], imaginary[j]);
        }
    }

    for (int length = 2; length <= n; length <<= 1) {
        const int half = length / 2;
        const int stride = n / length;
        for (int start = 0; start < n; start += length) {
            for (int j = 0; j < half; ++j) {
                const int twiddle = j * stride;
                const float wr = tables->cosTable[twiddle];
                const float wi = tables->sinTable[twiddle];
                const int a = start + j;
                const int b = a + half;
                const float ar = real[a];
                const float ai = imaginary[a];
                const float br = real[b];
                const float bi = imaginary[b];
                const float tr = br * wr - bi * wi;
                const float ti = br * wi + bi * wr;
                real[a] = ar + tr;
                imaginary[a] = ai + ti;
                real[b] = ar - tr;
                imaginary[b] = ai - ti;
            }
        }
    }
}

// Real-input FFT: pack pairs of samples into a complex FFT of half the size,
// then reconstruct the non-negative frequencies.
void realFftMagnitudes(const QVector<double> &samples,
                       const QVector<double> &window,
                       int fftSize,
                       QVector<double> &magnitudes,
                       FftScratch &scratch)
{
    const int half = fftSize / 2;
    if (scratch.real.size() != half) {
        scratch.real.resize(half);
        scratch.imaginary.resize(half);
    }

    double windowSum = 0.0;
    for (int j = 0; j < half; ++j) {
        const int even = 2 * j;
        const int odd = even + 1;
        scratch.real[j] = float(samples[even] * window[even]);
        scratch.imaginary[j] = float(samples[odd] * window[odd]);
        windowSum += window[even] + window[odd];
    }
    fftFloat(scratch.real, scratch.imaginary);

    const int bins = half + 1;
    magnitudes.resize(bins);
    const double normalization = windowSum > 0.0 ? windowSum : 1.0;

    // DC and Nyquist come directly from the packed first bin.
    const double dc = std::abs(
                double(scratch.real[0] + scratch.imaginary[0]));
    const double nyquist = std::abs(
                double(scratch.real[0] - scratch.imaginary[0]));
    magnitudes[0] = dc / normalization;
    magnitudes[half] = nyquist / normalization;

    const auto twiddles = fftFloatTables(fftSize);
    for (int k = 1; k < half; ++k) {
        const float zr = scratch.real[k];
        const float zi = scratch.imaginary[k];
        const float mr = scratch.real[half - k];
        const float mi = -scratch.imaginary[half - k];

        const float evenReal = 0.5f * (zr + mr);
        const float evenImag = 0.5f * (zi + mi);
        const float diffReal = zr - mr;
        const float diffImag = zi - mi;
        // -0.5i * (diffReal + i*diffImag)
        const float oddReal = 0.5f * diffImag;
        const float oddImag = -0.5f * diffReal;

        const float wr = twiddles->cosTable[k];
        const float wi = twiddles->sinTable[k];
        const float xr = evenReal + wr * oddReal - wi * oddImag;
        const float xi = evenImag + wr * oddImag + wi * oddReal;
        // One-sided spectrum: double all bins except DC and Nyquist.
        magnitudes[k] = 2.0 * std::sqrt(double(xr * xr + xi * xi))
                / normalization;
    }
}

} // namespace

void analyze(const QVector<double> &samples,
             const QVector<double> &window,
             int fftSize,
             QVector<double> &spectrumOut,
             FftScratch &scratch,
             bool decibels)
{
    if (fftSize < 2 || samples.size() < fftSize || window.size() < fftSize) {
        spectrumOut.resize(0);
        return;
    }

    realFftMagnitudes(samples, window, fftSize, spectrumOut, scratch);
    if (!decibels)
        return;

    for (double &magnitude : spectrumOut) {
        magnitude = magnitude > 1e-12
                ? 20.0 * std::log10(magnitude) : -120.0;
    }
}

QVector<double> analyze(const QVector<double> &samples,
                        const QVector<double> &window,
                        int fftSize)
{
    QVector<double> spectrum;
    FftScratch scratch;
    analyze(samples, window, fftSize, spectrum, scratch);
    return spectrum;
}

namespace {

template <typename AmplitudeAt>
int nearestPeakIndexImpl(int curveSize, double nyquist,
                         double clickFreq, double windowHz, int step,
                         AmplitudeAt amplitudeAt)
{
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
        double bestAmp = amplitudeAt(colStart);
        for (int i = colStart + 1; i < colEnd; ++i) {
            const double amp = amplitudeAt(i);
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

} // namespace

int nearestPeakIndex(const QVector<double> &spectrumDb,
                     double nyquist, double clickFreq,
                     double windowHz, int step)
{
    return nearestPeakIndexImpl(
                spectrumDb.size(), nyquist, clickFreq, windowHz, step,
                [&](int index) { return amplitudeAt(spectrumDb, index); });
}

int nearestPeakIndexLinear(const QVector<double> &magnitudes,
                           double nyquist, double clickFreq,
                           double windowHz, int step)
{
    return nearestPeakIndexImpl(
                magnitudes.size(), nyquist, clickFreq, windowHz, step,
                [&](int index) { return magnitudes.at(index); });
}

QString formatFrequency(double hz, double klimit)
{
    if (hz >= klimit) {
        QString number = QString::number(hz / 1000.0, 'f', 1);
        if (number.endsWith(u".0"_s))
            number.chop(2);
        return number + u"k"_s;
    }
    if (hz >= 100.) { 
        return QString::number(static_cast<int>(hz)) + u" Hz"_s;
    }

    QString number = QString::number(hz, 'f', 1);
    if (number.endsWith(u".0"_s))
        number.chop(2);
    return number + u" Hz"_s;
}

QString noteLabel(double hz, double a4)
{
    if (hz <= 10.0 || !std::isfinite(a4) || a4 <= 0.0)
        return u"LOW"_s;

    // Same note spelling as the Graph widget's marker, but round to the
    // nearest semitone first so floating-point noise cannot produce "-0".
    const double midinote = 12.0 * std::log2(hz / a4) + 69.0;
    const int semitone = int(std::lround(midinote));
    int cents = int(std::lround((midinote - semitone) * 100.0));
    int sign = 0;
    if (cents > 0) {
        sign = 1;
    } else if (cents < 0) {
        sign = -1;
        cents = -cents;
    }

    static const int pitchClassToLetter[] = {2, 2, 3, 3, 4, 5, 5, 6, 6, 0, 1, 1};
    static const int pitchClassToAccidental[] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 2, 0};
    static const char accidentals[] = " #b";

    int octave = semitone / 12 - 1;
    int pitchClass = semitone % 12;
    if (pitchClass < 0) {
        pitchClass += 12;
        --octave;
    }

    QString result;
    if (octave >= 0) {
        result.append(QChar('0' + octave));
    } else {
        result.append(u'-');
        result.append(QChar('0' - octave));
    }
    result.append(QChar('A' + pitchClassToLetter[pitchClass]));
    const int accidental = pitchClassToAccidental[pitchClass];
    if (accidental > 0)
        result.append(QChar(accidentals[accidental]));
    if (sign != 0) {
        result.append(sign > 0 ? u'+' : u'-');
        result += QString::number(cents);
    }
    return result;
}

} // namespace Spectrum
