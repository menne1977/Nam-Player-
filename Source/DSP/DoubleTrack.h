#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace dtm
{
// Doppel-Spur: macht aus einer Gitarre eine "zweimal eingespielte" breite Stereo-Spur.
// Links und rechts bekommen je eine leicht verzoegerte, ganz leicht in der Tonhoehe schwankende Kopie (wie zwei Takes).
class DoubleTrack
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = (int) (0.13 * sr) + 8;          // bis 100 ms (rechts 1.15x = 115 ms)
        smoothCoef = std::exp (-1.0 / (0.08 * sr));
        first = true;
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        pos = 0; phaseL = 0.0; phaseR = 0.37;
    }

    // timeMs: Grundverzoegerung (links ca. 0.75x, rechts 1.15x), amount: 0 = mono/trocken, 1 = nur Kopien, detune: 0 = Klang steht still, 1 = max. Schwanken
    void process (float* l, float* r, int n, float timeMs, float amount, float detune)
    {
        if (size == 0) return;
        if (first) { curTime = timeMs; curAmount = amount; curDetune = detune; first = false; }
        const double incL = 2.0 * juce::MathConstants<double>::pi * 0.31 / sampleRate;
        const double incR = 2.0 * juce::MathConstants<double>::pi * 0.43 / sampleRate;
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * (l[i] + (r != nullptr ? r[i] : l[i]));
            buf[0][(size_t) pos] = x;
            // Reglerbewegungen weich nachziehen, sonst knackt es beim Drehen
            curTime = timeMs + (curTime - timeMs) * smoothCoef;
            curAmount = amount + (curAmount - amount) * smoothCoef;
            curDetune = detune + (curDetune - detune) * smoothCoef;
            const double depthMs = 0.9 * curDetune;
            const double dL = std::max (0.0, (0.75 * curTime + depthMs * std::sin (phaseL)) * 0.001 * sampleRate);
            const double dR = std::max (0.0, (1.15 * curTime + depthMs * std::sin (phaseR)) * 0.001 * sampleRate);
            const float yL = read (dL), yR = read (dR);
            phaseL += incL; phaseR += incR;
            if (phaseL > juce::MathConstants<double>::twoPi) phaseL -= juce::MathConstants<double>::twoPi;
            if (phaseR > juce::MathConstants<double>::twoPi) phaseR -= juce::MathConstants<double>::twoPi;
            if (++pos >= size) pos = 0;
            const float a = (float) curAmount;
            l[i] = (1.0f - a) * x + a * yL;
            if (r != nullptr) r[i] = (1.0f - a) * x + a * yR;
        }
    }

private:
    float read (double delaySamples) const
    {
        double p = (double) pos - delaySamples;
        while (p < 0.0) p += (double) size;
        int i0 = (int) p;
        const float f = (float) (p - i0);
        if (i0 >= size) i0 -= size;
        const int i1 = (i0 + 1) % size;
        return buf[0][(size_t) i0] * (1.0f - f) + buf[0][(size_t) i1] * f;
    }

    double sampleRate = 48000.0, phaseL = 0.0, phaseR = 0.0;
    int size = 0, pos = 0;
    double smoothCoef = 0.0, curTime = 12.0, curAmount = 0.7, curDetune = 0.0;
    bool first = true;
    std::vector<float> buf[1];
};
}
