#pragma once
#include <vector>
#include <cmath>
#include <juce_core/juce_core.h>

namespace dtm
{
// YIN-Tonhoehenerkennung (laeuft im UI-Thread auf heruntergetakteten Daten)
class Tuner
{
public:
    void setSampleRate (double inputRate)
    {
        decim = juce::jmax (1, (int) std::round (inputRate / 12000.0));
        rate = inputRate / decim;
        buffer.assign (2048, 0.0f);
        diff.assign (1024, 0.0f);
    }

    // Eingangsdaten (volle Rate) anhaengen
    void push (const float* x, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            acc += x[i]; ++accN;
            if (accN >= decim)
            {
                const float v = acc / (float) accN;
                acc = 0; accN = 0;
                lp += 0.5f * (v - lp);
                buffer[(size_t) wpos] = lp;
                wpos = (wpos + 1) % (int) buffer.size();
                ++fresh;
            }
        }
    }

    struct Result { bool valid = false; float freq = 0; int note = 0; int octave = 0; float cents = 0; float level = 0; };

    Result analyse()
    {
        Result r;
        if (fresh < 256) return last;
        fresh = 0;
        const int W = 1024, N = (int) buffer.size();
        std::vector<float> x ((size_t) N);
        for (int i = 0; i < N; ++i) x[(size_t) i] = buffer[(size_t) ((wpos + i) % N)];
        float lvl = 0;
        for (auto v : x) lvl = std::max (lvl, std::abs (v));
        r.level = lvl;
        if (lvl < 0.003f) { last = r; return r; }

        const int maxTau = W - 1, minTau = (int) (rate / 1400.0);
        diff[0] = 1.0f;
        float running = 0;
        int best = -1;
        for (int tau = 1; tau < maxTau; ++tau)
        {
            float s = 0;
            for (int j = 0; j < W; ++j) { const float d = x[(size_t) j] - x[(size_t) (j + tau)]; s += d * d; }
            running += s;
            diff[(size_t) tau] = running > 0 ? s * (float) tau / running : 1.0f;
        }
        for (int tau = std::max (2, minTau); tau < maxTau - 1; ++tau)
            if (diff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < maxTau && diff[(size_t) (tau + 1)] < diff[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        if (best < 0) { last.valid = false; return last; }
        // parabolische Interpolation
        const float a = diff[(size_t) (best - 1)], b = diff[(size_t) best], c = diff[(size_t) (best + 1)];
        const float den = a + c - 2 * b;
        const float shift = std::abs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f;
        const float tauF = (float) best + shift;
        r.freq = (float) (rate / tauF);
        if (r.freq < 25.0f || r.freq > 1500.0f) { last.valid = false; return last; }
        const float midi = 69.0f + 12.0f * std::log2 (r.freq / reference);
        const int nearest = (int) std::round (midi);
        r.cents = (midi - (float) nearest) * 100.0f;
        r.note = ((nearest % 12) + 12) % 12;
        r.octave = nearest / 12 - 1;
        r.valid = true;
        // Glaettung
        if (last.valid && last.note == r.note) r.cents = 0.6f * last.cents + 0.4f * r.cents;
        last = r;
        return r;
    }

    static juce::String noteName (int n)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
        return names[n % 12];
    }

    float reference = 440.0f;

private:
    std::vector<float> buffer, diff;
    int wpos = 0, decim = 4, accN = 0, fresh = 0;
    float acc = 0, lp = 0;
    double rate = 12000;
    Result last;
};
} // namespace dtm
