#include <QtTest>

#include <cmath>
#include <complex>

#include "spectrum.h"

using namespace Qt::StringLiterals;

class TestSpectrum : public QObject
{
    Q_OBJECT

private slots:
    void windows();
    void analyzesSine();
    void realFftMatchesDft();
    void findsNearestPeak();
    void formatsFrequencies();
    void formatsNotes();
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

void TestSpectrum::realFftMatchesDft()
{
    constexpr int fftSize = 64;
    constexpr double kPi = 3.14159265358979323846;

    QVector<double> samples(fftSize);
    for (int i = 0; i < fftSize; ++i) {
        samples[i] = std::sin(0.11 * i) + 0.5 * std::cos(0.27 * i + 0.3);
    }
    const QVector<double> window = Spectrum::makeWindow(
                Spectrum::WindowType::Hann, fftSize);
    const QVector<double> spectrum =
            Spectrum::analyze(samples, window, fftSize);

    double windowSum = 0.0;
    for (double value : window)
        windowSum += value;

    for (int k = 0; k <= fftSize / 2; ++k) {
        std::complex<double> sum(0.0, 0.0);
        for (int i = 0; i < fftSize; ++i) {
            const double angle = -2.0 * kPi * k * i / fftSize;
            sum += (samples[i] * window[i])
                    * std::complex<double>(std::cos(angle),
                                           std::sin(angle));
        }
        double magnitude = std::abs(sum) / windowSum;
        if (k > 0 && k < fftSize / 2)
            magnitude *= 2.0;
        const double expected = magnitude > 1e-12
                ? 20.0 * std::log10(magnitude) : -120.0;
        // Float FFT noise below the visible range is not meaningful here.
        if (expected < -90.0) {
            QVERIFY(spectrum.at(k) < -80.0);
            continue;
        }
        QVERIFY2(std::abs(spectrum.at(k) - expected) < 0.1,
                 qPrintable(QString("bin %1: %2 vs %3")
                            .arg(k).arg(spectrum.at(k)).arg(expected)));
    }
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

    QVector<double> magnitudes;
    magnitudes.reserve(spectrum.size());
    for (double db : spectrum)
        magnitudes.append(std::pow(10.0, db / 20.0));
    QCOMPARE(Spectrum::nearestPeakIndexLinear(
                 magnitudes, nyquist, firstFrequency + 150.0, 600.0, 1),
             firstPeak);
    QCOMPARE(Spectrum::nearestPeakIndexLinear(
                 magnitudes, nyquist, secondFrequency - 150.0, 600.0, 1),
             secondPeak);
}

void TestSpectrum::formatsFrequencies()
{
    QCOMPARE(Spectrum::formatFrequency(500.0), u"500 Hz"_s);
    QCOMPARE(Spectrum::formatFrequency(12.5), u"12.5 Hz"_s);
    QCOMPARE(Spectrum::formatFrequency(0.5), u"0.5 Hz"_s);
    QCOMPARE(Spectrum::formatFrequency(1000.0), u"1000 Hz"_s);
    QCOMPARE(Spectrum::formatFrequency(1500.0), u"1500 Hz"_s);
    QCOMPARE(Spectrum::formatFrequency(10000.0), u"10k"_s);
    QCOMPARE(Spectrum::formatFrequency(12345.0), u"12.3k"_s);
}

void TestSpectrum::formatsNotes()
{
    QCOMPARE(Spectrum::noteLabel(440.0, 440.0), u"4A"_s);
    QCOMPARE(Spectrum::noteLabel(220.0, 440.0), u"3A"_s);
    QCOMPARE(Spectrum::noteLabel(523.2511306, 440.0), u"5C"_s);
    QCOMPARE(Spectrum::noteLabel(440.0 * std::pow(2.0, 3.0 / 1200.0),
                                 440.0), u"4A+3"_s);
    QCOMPARE(Spectrum::noteLabel(5.0, 440.0), u"LOW"_s);
}

QTEST_GUILESS_MAIN(TestSpectrum)

#include "test_spectrum.moc"
