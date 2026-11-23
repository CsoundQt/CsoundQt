#include <QtTest>

#include <cmath>

#include "spectrum.h"

using namespace Qt::StringLiterals;

class TestSpectrum : public QObject
{
    Q_OBJECT

private slots:
    void windows();
    void analyzesSine();
    void findsNearestPeak();
};

void TestSpectrum::windows()
{
    const QVector<double> hann = Spectrum::makeWindow(
                Spectrum::WindowType::Hann, 2048);
    QCOMPARE(hann.size(), 2048);
    QVERIFY(std::abs(hann.first()) < 1e-12);
    QVERIFY(std::abs(hann.at(1024) - 1.0) < 1e-12);

    const QVector<double> hanning = Spectrum::makeWindow(
                Spectrum::WindowType::Hanning, 2048);
    QCOMPARE(hanning.size(), 2048);
    QVERIFY(std::abs(hanning.first()) < 1e-12);
    QVERIFY(std::abs(hanning.last()) < 1e-12);
    // The symmetric window's maximum is between the two central samples.
    QVERIFY(hanning.at(1023) > 0.999);
    QVERIFY(hanning.at(1024) > 0.999);

    const QVector<double> kaiser = Spectrum::makeWindow(
                Spectrum::WindowType::Kaiser, 2048, 0.0);
    QCOMPARE(kaiser.size(), 2048);
    for (double value : kaiser)
        QVERIFY(std::abs(value - 1.0) < 1e-12);
}

void TestSpectrum::analyzesSine()
{
    constexpr int fftSize = 2048;
    constexpr double sampleRate = 48000.0;
    constexpr double frequency = 1000.0;
    constexpr double kPi = 3.14159265358979323846;

    QVector<double> samples(fftSize);
    for (int i = 0; i < fftSize; ++i) {
        samples[i] = std::sin(
                    2.0 * kPi * frequency * i / sampleRate);
    }
    const QVector<double> window = Spectrum::makeWindow(
                Spectrum::WindowType::Hann, fftSize);
    const QVector<double> spectrum =
            Spectrum::analyze(samples, window, fftSize);

    QCOMPARE(spectrum.size(), fftSize / 2 + 1);
    const int expectedBin = int(std::lround(
                frequency / (sampleRate * 0.5) * (fftSize / 2 + 1)));
    QVERIFY(expectedBin > 0 && expectedBin < spectrum.size());

    int peakBin = 0;
    for (int i = 1; i < spectrum.size(); ++i) {
        if (spectrum.at(i) > spectrum.at(peakBin))
            peakBin = i;
    }
    QVERIFY2(std::abs(peakBin - expectedBin) <= 1,
             qPrintable(QString("peak bin %1, expected %2, peak dB %3")
                        .arg(peakBin).arg(expectedBin)
                        .arg(spectrum.at(peakBin))));
    // A full-scale sine windowed with Hann and normalized by the coherent
    // window gain peaks near 0 dBFS.
    QVERIFY(spectrum.at(peakBin) > -3.0);
    QVERIFY(spectrum.at(peakBin) < 1.0);
}

void TestSpectrum::findsNearestPeak()
{
    constexpr int bins = 1025;
    constexpr double nyquist = 24000.0;
    QVector<double> spectrum(bins, -90.0);

    const int firstPeak = 100;
    const int secondPeak = 220;
    spectrum[firstPeak - 1] = -60.0;
    spectrum[firstPeak] = -20.0;
    spectrum[firstPeak + 1] = -60.0;
    spectrum[secondPeak - 1] = -55.0;
    spectrum[secondPeak] = -25.0;
    spectrum[secondPeak + 1] = -55.0;

    const double firstFrequency = firstPeak * nyquist / (bins - 1);
    const double secondFrequency = secondPeak * nyquist / (bins - 1);

    QCOMPARE(Spectrum::nearestPeakIndex(
                 spectrum, nyquist, firstFrequency + 150.0, 600.0, 1),
             firstPeak);
    QCOMPARE(Spectrum::nearestPeakIndex(
                 spectrum, nyquist, secondFrequency - 150.0, 600.0, 1),
             secondPeak);
}

QTEST_GUILESS_MAIN(TestSpectrum)

#include "test_spectrum.moc"
