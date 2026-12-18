#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace dtm
{
// Auto-Klang: hoert 10 Sekunden lang zu, was am Ausgang herauskommt, vergleicht das mit einer "CD-aehnlichen" Zielkurve
// fuer E-Gitarre/Bass und stellt daraus einen kleinen 8-Band-Ausgleich ein (max. +-6 dB).
class AutoTone
{
public:
    static constexpr int kBands = 8;
    static constexpr int kFft = 2048;

    AutoTone() : fft (11), window ((size_t) kFft, juce::dsp::WindowingFunction<float>::hann) { fifo.assign (kFft, 0.0f); work.assign (2 * kFft, 0.0f); }

    void prepare (double sr) { sampleRate = sr; dirty = true; reset(); }
    void startMeasure (float seconds = 10.0f)
    {
        accum.fill (0.0);
        frames = 0;
        framesNeeded = juce::jmax (8, (int) (seconds * sampleRate / kFft));
        fill = 0;
        measuring = true;
    }
    bool isMeasuring() const { return measuring.load(); }
    int progressPercent() const { return framesNeeded > 0 ? juce::jmin (100, 100 * frames / framesNeeded) : 0; }
    bool consumeDone() { return doneFlag.exchange (false); }
    bool isEnabled() const { return enabled.load(); }
    void setEnabled (bool e) { enabled.store (e); }
    void clear() { for (auto& g : gains) g.store (0.0f); enabled.store (false); dirty = true; }

    juce::String toString() const
    {
        juce::StringArray a;
        for (auto& g : gains) a.add (juce::String (g.load(), 2));
        return (enabled.load() ? "1;" : "0;") + a.joinIntoString (",");
    }
    void fromString (const juce::String& s)
    {
        const auto parts = juce::StringArray::fromTokens (s, ";", "");
        if (parts.size() != 2) return;
        enabled.store (parts[0] == "1");
        const auto v = juce::StringArray::fromTokens (parts[1], ",", "");
        for (int i = 0; i < kBands && i < v.size(); ++i) gains[(size_t) i].store (v[i].getFloatValue());
        dirty = true;
    }

    // Audio-Thread
    void process (float* l, float* r, int n)
    {
        if (measuring.load (std::memory_order_relaxed)) analyse (l, r, n);
        if (! enabled.load (std::memory_order_relaxed)) { wasOn = false; return; }
        if (! wasOn) { wasOn = true; reset(); dirty = true; }
        if (dirty) { design(); dirty = false; }
        for (int b = 0; b < kBands; ++b)
        {
            const auto& c = co[(size_t) b];
            for (int ch = 0; ch < 2; ++ch)
            {
                float* x = ch == 0 ? l : r;
                if (x == nullptr) continue;
                auto& s = st[(size_t) b][(size_t) ch];
                for (int i = 0; i < n; ++i)
                {
                    const float in = x[i];
                    const float out = c.b0 * in + s.z1;
                    s.z1 = c.b1 * in - c.a1 * out + s.z2;
                    s.z2 = c.b2 * in - c.a2 * out;
                    x[i] = out;
                }
            }
        }
    }

private:
    struct Coef { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
    struct State { float z1 = 0, z2 = 0; };

    static float centreHz (int b) { static const float f[kBands] = { 100, 200, 400, 800, 1600, 3200, 6400, 10000 }; return f[b]; }

    // Zielkurve in dB je Oktavband (Energie): so verteilt sich eine gut gemischte CD-Gitarre ungefaehr
    static float targetDb (float f)
    {
        if (f < 60.0f) return -14.0f;
        if (f < 90.0f) return -6.0f;
        if (f < 140.0f) return -2.0f;
        if (f < 450.0f) return 0.0f;
        if (f < 1100.0f) return -0.5f;
        if (f < 2600.0f) return -1.5f;
        if (f < 4500.0f) return -4.0f;
        if (f < 7500.0f) return -9.0f;
        if (f < 11000.0f) return -15.0f;
        return -22.0f;
    }

    void analyse (const float* l, const float* r, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            fifo[(size_t) fill++] = 0.5f * (l[i] + (r != nullptr ? r[i] : l[i]));
            if (fill >= kFft)
            {
                fill = 0;
                float e = 0.0f;
                for (int k = 0; k < kFft; ++k) e += fifo[(size_t) k] * fifo[(size_t) k];
                if (e / kFft < 1.0e-7f) continue;                    // Stille zaehlt nicht (unter ca. -70 dBFS)
                std::copy (fifo.begin(), fifo.end(), work.begin());
                std::fill (work.begin() + kFft, work.end(), 0.0f);
                window.multiplyWithWindowingTable (work.data(), (size_t) kFft);
                fft.performFrequencyOnlyForwardTransform (work.data());
                for (int k = 1; k < kFft / 2; ++k)
                {
                    const float f = (float) (k * sampleRate / kFft);
                    if (f < 50.0f || f > 14000.0f) continue;
                    const double p = (double) work[(size_t) k] * work[(size_t) k];
                    const int band = juce::jlimit (0, kBands - 1, (int) std::floor (std::log2 (f / 100.0f) + 0.5f));
                    accum[(size_t) band] += p;
                }
                if (++frames >= framesNeeded) { finish(); return; }
            }
        }
    }

    void finish()
    {
        std::array<float, kBands> meas {};
        for (int b = 0; b < kBands; ++b) meas[(size_t) b] = 10.0f * std::log10 ((float) accum[(size_t) b] + 1.0e-20f);
        // Gewichtung: Band mit mehr Frequenzbreite sammelt mehr Bins -> auf gleiche Breite beziehen (je Oktave doppelt so viele Bins)
        for (int b = 0; b < kBands; ++b) meas[(size_t) b] -= 10.0f * std::log10 (std::pow (2.0f, (float) b));
        std::array<float, kBands> diff {};
        float mean = 0.0f;
        for (int b = 1; b <= 5; ++b) { diff[(size_t) b] = targetDb (centreHz (b)) - meas[(size_t) b]; mean += diff[(size_t) b]; }
        mean /= 5.0f;                                                // Gesamtpegel egal, nur die Form zaehlt
        for (int b = 0; b < kBands; ++b)
        {
            const float d = (b >= 1 && b <= 5 ? diff[(size_t) b] : targetDb (centreHz (b)) - meas[(size_t) b]) - mean;
            gains[(size_t) b].store (juce::jlimit (-6.0f, 6.0f, 0.7f * d));
        }
        enabled.store (true);
        dirty = true;
        measuring.store (false);
        doneFlag.store (true);
    }

    void design()
    {
        for (int b = 0; b < kBands; ++b)
        {
            const double A = std::pow (10.0, (double) gains[(size_t) b].load() / 40.0);
            const double w0 = juce::MathConstants<double>::twoPi * juce::jmin ((double) centreHz (b), 0.45 * sampleRate) / sampleRate;
            const double alpha = std::sin (w0) / (2.0 * 0.9), cw = std::cos (w0);
            const double b0 = 1 + alpha * A, b1 = -2 * cw, b2 = 1 - alpha * A, a0 = 1 + alpha / A, a1 = -2 * cw, a2 = 1 - alpha / A;
            Coef c;
            c.b0 = (float) (b0 / a0); c.b1 = (float) (b1 / a0); c.b2 = (float) (b2 / a0); c.a1 = (float) (a1 / a0); c.a2 = (float) (a2 / a0);
            co[(size_t) b] = c;
        }
    }

    void reset() { for (auto& b : st) for (auto& s : b) s = State(); }

    double sampleRate = 48000.0;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::vector<float> fifo, work;
    int fill = 0, frames = 0, framesNeeded = 1;
    std::array<double, kBands> accum {};
    std::array<std::atomic<float>, kBands> gains {};
    std::atomic<bool> enabled { false }, measuring { false }, doneFlag { false };
    bool dirty = true, wasOn = false;
    std::array<Coef, kBands> co {};
    std::array<std::array<State, 2>, kBands> st {};
};
}
