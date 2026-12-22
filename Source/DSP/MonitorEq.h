#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace dtm
{
// Abhoer-Korrektur am Ausgang: gleicht die Wiedergabe an Box oder Kopfhoerer an.
// DT 770 Pro und DT 880: gemessene Kurven (Messung oratory1990, Filter aus AutoEq, MIT-Lizenz,
// Copyright (c) 2018-2022 Jaakko Pasanen, https://github.com/jaakkopasanen/AutoEq), Ziel: Harman-Kurve.
// JBL 104: gemessene Kurve (Messung Audio Science Review, Filter von spinorama.org / Pierre Aubert), dazu ein
// Hochpass bei 40 Hz als Schutz fuer die kleinen Boxen.
// Alle anderen Profile sind Schaetzwerte.
// Der Pegel wird automatisch so weit gesenkt, dass keine Anhebung ueber 0 dB kommt (kein Uebersteuern).
class MonitorEq
{
public:
    static constexpr int numProfiles = 8;

    static const char* profileName (int id)
    {
        static const char* n[numProfiles] = { "Aus (neutral)", "JBL 104 (Monitor)", "beyerdynamic DT 880 (Kopfhörer)", "Blackstar ID:Core 10",
                                              "Studio-Monitor allgemein", "Kopfhörer allgemein", "Laptop-Lautsprecher",
                                              "beyerdynamic DT 770 Pro (Kopfhörer)" };
        return n[juce::jlimit (0, numProfiles - 1, id)];
    }

    // Reihenfolge im Menue (neue Profile haengen hinten an, damit gespeicherte Einstellungen gueltig bleiben)
    static std::array<int, numProfiles> menuOrder() { return { 0, 1, 7, 2, 3, 4, 5, 6 }; }

    void prepare (double sr) { sampleRate = sr; dirty = true; reset(); }

    void process (float* l, float* r, int n, int id, float strength)
    {
        id = juce::jlimit (0, numProfiles - 1, id);
        if (id == 0) { active = false; return; }
        if (id != curId || std::abs (strength - curStrength) > 0.001f || dirty) { curId = id; curStrength = strength; dirty = false; update(); }
        if (! active) { reset(); active = true; }
        for (int ch = 0; ch < 2; ++ch)
        {
            float* x = ch == 0 ? l : r;
            if (x == nullptr) continue;
            for (int i = 0; i < n; ++i)
            {
                double v = x[i] * preamp;
                for (int b = 0; b < used; ++b)
                {
                    const auto& c = co[(size_t) b];
                    auto& z = st[(size_t) b][(size_t) ch];
                    const double out = c.b0 * v + z.z1;
                    z.z1 = c.b1 * v - c.a1 * out + z.z2;
                    z.z2 = c.b2 * v - c.a2 * out;
                    v = out;
                }
                x[i] = (float) v;
            }
        }
    }

    // Gesamtverstaerkung in dB bei einer Frequenz (inkl. Pegelabsenkung), fuer Tests und Anzeige
    double responseDb (double f) const { return cascadeDb (f) + 20.0 * std::log10 (preamp); }
    double preampDb() const { return 20.0 * std::log10 (preamp); }

private:
    struct Band { int type; float f, q, gainDb; };   // 0 Glocke, 1 Tiefen-Shelf, 2 Hoehen-Shelf, 3 Hochpass, 4 Tiefpass
    struct Coef { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
    struct State { double z1 = 0, z2 = 0; };
    static constexpr int numBands = 10;

    struct Set { const Band* b; int n; };
    static Set bands (int id)
    {
        static const Band jbl[]    = { { 3, 40.0f, 0.7f, 0 }, { 0, 58.0f, 1.97f, 2.99f }, { 0, 155.0f, 0.85f, -2.28f }, { 0, 356.0f, 2.95f, 1.94f }, { 0, 579.0f, 1.42f, 1.05f },
                                       { 0, 3779.0f, 2.32f, 2.81f }, { 0, 4818.0f, 1.54f, -6.94f }, { 0, 15150.0f, 1.11f, -7.47f } };
        static const Band dt880[]  = { { 1, 105.0f, 0.70f, 7.4f }, { 0, 112.0f, 0.30f, -3.4f }, { 0, 1320.0f, 0.54f, 2.1f }, { 0, 5760.0f, 4.97f, -6.1f }, { 0, 4480.0f, 4.24f, 3.9f },
                                       { 2, 10000.0f, 0.70f, -3.1f }, { 0, 480.0f, 2.40f, 0.5f }, { 0, 234.0f, 2.41f, -0.4f }, { 0, 940.0f, 4.04f, -0.6f }, { 0, 2939.0f, 4.92f, -0.5f } };
        static const Band dt770[]  = { { 1, 105.0f, 0.70f, -3.0f }, { 0, 6430.0f, 0.97f, -4.2f }, { 0, 3684.0f, 2.88f, 6.8f }, { 0, 213.0f, 2.46f, 3.5f }, { 0, 139.0f, 4.92f, -3.9f },
                                       { 2, 10000.0f, 0.70f, -5.4f }, { 0, 93.0f, 3.00f, 3.5f }, { 0, 9561.0f, 1.86f, 2.3f }, { 0, 45.0f, 1.74f, -1.3f }, { 0, 119.0f, 5.83f, -2.1f } };
        static const Band black[]  = { { 3, 70.0f, 0.8f, 0 }, { 0, 2000.0f, 1.0f, -2.5f }, { 2, 8000.0f, 0.7f, -2.0f }, { 4, 12000.0f, 0.7f, 0 } };
        static const Band studio[] = { { 3, 35.0f, 0.7f, 0 }, { 0, 3500.0f, 1.0f, -1.0f } };
        static const Band phones[] = { { 1, 100.0f, 0.7f, 1.5f }, { 0, 7000.0f, 1.5f, -3.0f } };
        static const Band laptop[] = { { 3, 150.0f, 0.7f, 0 }, { 0, 1500.0f, 1.0f, -2.0f }, { 2, 9000.0f, 0.7f, 1.0f } };
        switch (id)
        {
            case 1:  return { jbl, 8 };
            case 2:  return { dt880, 10 };
            case 3:  return { black, 4 };
            case 4:  return { studio, 2 };
            case 5:  return { phones, 2 };
            case 6:  return { laptop, 3 };
            default: return { dt770, 10 };
        }
    }

    double cascadeDb (double f) const
    {
        const double w = juce::MathConstants<double>::twoPi * f / sampleRate;
        const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        double db = 0.0;
        for (int i = 0; i < used; ++i)
        {
            const auto& c = co[(size_t) i];
            const double nr = c.b0 + c.b1 * c1 + c.b2 * c2, ni = c.b1 * s1 + c.b2 * s2;
            const double dr = 1.0 + c.a1 * c1 + c.a2 * c2, di = c.a1 * s1 + c.a2 * s2;
            db += 10.0 * std::log10 (std::max (1.0e-20, nr * nr + ni * ni) / std::max (1.0e-20, dr * dr + di * di));
        }
        return db;
    }

    void update()
    {
        const auto set = bands (curId);
        used = set.n;
        for (int i = 0; i < used; ++i) co[(size_t) i] = design (set.b[i], curStrength);
        double peak = 0.0;
        for (double f = 20.0; f < std::min (20000.0, 0.45 * sampleRate); f *= 1.06) peak = std::max (peak, cascadeDb (f));
        preamp = std::pow (10.0, -peak / 20.0);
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
        c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0; c.a1 = a1 / a0; c.a2 = a2 / a0;
        return c;
    }

    void reset() { for (auto& b : st) for (auto& s : b) s = State(); }

    double sampleRate = 48000.0;
    int curId = -1, used = 0;
    double preamp = 1.0;
    float curStrength = -1.0f;
    bool dirty = true, active = false;
    std::array<Coef, numBands> co {};
    std::array<std::array<State, 2>, numBands> st {};
};
}
