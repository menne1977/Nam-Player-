#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

namespace dtm
{
// Abhoer-Korrektur am Ausgang: gleicht die Wiedergabe an Box oder Kopfhoerer an (Schaetzwerte, keine Messung).
class MonitorEq
{
public:
    static constexpr int numProfiles = 7;

    static const char* profileName (int id)
    {
        static const char* n[numProfiles] = { "Aus (neutral)", "JBL 104 (Monitor)", "beyerdynamic DT 880 (Kopfhörer)", "Blackstar ID:Core 10",
                                              "Studio-Monitor allgemein", "Kopfhörer allgemein", "Laptop-Lautsprecher" };
        return n[juce::jlimit (0, numProfiles - 1, id)];
    }

    void prepare (double sr) { sampleRate = sr; dirty = true; reset(); }

    void process (float* l, float* r, int n, int id, float strength)
    {
        id = juce::jlimit (0, numProfiles - 1, id);
        if (id == 0) { active = false; return; }
        if (id != curId || std::abs (strength - curStrength) > 0.001f || dirty) { curId = id; curStrength = strength; dirty = false; update(); }
        if (! active) { reset(); active = true; }
        for (int b = 0; b < numBands; ++b)
        {
            auto& c = co[(size_t) b];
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
    struct Band { int type; float f, q, gainDb; };   // 0 Glocke, 1 Tiefen-Shelf, 2 Hoehen-Shelf, 3 Hochpass, 4 Tiefpass
    struct Coef { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
    struct State { float z1 = 0, z2 = 0; };
    static constexpr int numBands = 5;

    static std::vector<Band> bands (int id)
    {
        switch (id)
        {
            case 1:  return { { 3, 48.0f, 0.7f, 0 }, { 1, 90.0f, 0.7f, 2.0f }, { 0, 2800.0f, 1.0f, -1.5f }, { 0, 9000.0f, 1.2f, 1.0f } };
            case 2:  return { { 1, 80.0f, 0.7f, 2.5f }, { 0, 3000.0f, 1.0f, 1.0f }, { 0, 6300.0f, 2.2f, -4.0f }, { 0, 10000.0f, 2.5f, -3.0f } };
            case 3:  return { { 3, 70.0f, 0.8f, 0 }, { 0, 2000.0f, 1.0f, -2.5f }, { 2, 8000.0f, 0.7f, -2.0f }, { 4, 12000.0f, 0.7f, 0 } };
            case 4:  return { { 3, 35.0f, 0.7f, 0 }, { 0, 3500.0f, 1.0f, -1.0f } };
            case 5:  return { { 1, 100.0f, 0.7f, 1.5f }, { 0, 7000.0f, 1.5f, -3.0f } };
            default: return { { 3, 150.0f, 0.7f, 0 }, { 0, 1500.0f, 1.0f, -2.0f }, { 2, 9000.0f, 0.7f, 1.0f } };
        }
    }

    void update()
    {
        for (auto& c : co) c = Coef();
        auto bs = bands (curId);
        for (size_t i = 0; i < bs.size() && i < (size_t) numBands; ++i)
            co[i] = design (bs[i], curStrength);
    }

    Coef design (const Band& b, float strength) const
    {
        const double fs = sampleRate;
        const double f = juce::jlimit (20.0, 0.45 * fs, (double) b.f);
        const double w0 = juce::MathConstants<double>::twoPi * f / fs;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double q = b.q;
        const double A = std::pow (10.0, (double) b.gainDb * strength / 40.0);
        const double alpha = sw / (2.0 * q);
        double b0, b1, b2, a0, a1, a2;
        switch (b.type)
        {
            case 0:
                b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A; a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A; break;
            case 1:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b0 = A * ((A + 1) - (A - 1) * cw + s); b1 = 2 * A * ((A - 1) - (A + 1) * cw); b2 = A * ((A + 1) - (A - 1) * cw - s);
                a0 = (A + 1) + (A - 1) * cw + s; a1 = -2 * ((A - 1) + (A + 1) * cw); a2 = (A + 1) + (A - 1) * cw - s; break;
            }
            case 2:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b0 = A * ((A + 1) + (A - 1) * cw + s); b1 = -2 * A * ((A - 1) + (A + 1) * cw); b2 = A * ((A + 1) + (A - 1) * cw - s);
                a0 = (A + 1) - (A - 1) * cw + s; a1 = 2 * ((A - 1) - (A + 1) * cw); a2 = (A + 1) - (A - 1) * cw - s; break;
            }
            case 3:
                b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            default:
                b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
        }
        Coef c;
        c.b0 = (float) (b0 / a0); c.b1 = (float) (b1 / a0); c.b2 = (float) (b2 / a0); c.a1 = (float) (a1 / a0); c.a2 = (float) (a2 / a0);
        return c;
    }

    void reset() { for (auto& b : st) for (auto& s : b) s = State(); }

    double sampleRate = 48000.0;
    int curId = -1;
    float curStrength = -1.0f;
    bool dirty = true, active = false;
    std::array<Coef, numBands> co {};
    std::array<std::array<State, 2>, numBands> st {};
};
}
