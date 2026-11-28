#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include "../DSP/MatchEqBlock.h"

namespace dtm
{
// Platz-Assistent: misst aus zwei gemeinsam gespielten Spuren (z. B. Gitarre + Bass), wo sie sich im Frequenzbereich
// gegenseitig verdecken, und berechnet pro Spur eine feste Korrekturkurve (1/6-Oktav-Baender wie der Ton-Abgleich-EQ)
// sowie einen Pegelabgleich. Die Kurven werden als Ton-Abgleich-EQ in die Kette gesetzt.
struct SpaceResult
{
    bool ok = false;
    juce::String report;
    std::vector<float> ltasA, ltasB;   // gemittelte Spektren in dB (nur gleichzeitig gespielte Stellen)
    std::vector<float> curveA, curveB; // Korrektur in dB (meist <= 0)
    float trimA = 0.0f, trimB = 0.0f;  // Pegelabgleich in dB
    float levelA = 0.0f, levelB = 0.0f;
    double seconds = 0.0;              // ausgewertete Dauer
};

class SpaceAssistant
{
public:
    enum Role { Guitar = 0, Bass = 1 };

    // strength 0..1, bassBias in dB (positiv: Bass lauter als Gitarre)
    static SpaceResult analyse (const float* a, int na, const float* b, int nb, double sr, Role roleA, Role roleB,
                                float strength, float bassBias)
    {
        SpaceResult r;
        const int n = juce::jmin (na, nb);
        constexpr int order = 13, N = 1 << order, hop = N / 2;
        const auto& bf = MatchEQBlock::bandFreqs();
        const int nb2 = (int) bf.size();
        if (n < N * 3) { r.report = juce::String::fromUTF8 ("Zu wenig Material: bitte mindestens ein paar Sekunden gemeinsam spielen."); return r; }

        juce::dsp::FFT fft (order);
        std::vector<float> win ((size_t) N);
        for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) N);
        const int frames = (n - N) / hop + 1;
        const int bins = N / 2;
        const double binHz = sr / N;
        const int k80 = (int) (80.0 / binHz), k5k = (int) (5000.0 / binHz);

        std::vector<float> sa ((size_t) frames, 0.0f), sb ((size_t) frames, 0.0f);   // Rahmenenergie im Hauptbereich
        std::vector<float> specA ((size_t) frames * bins), specB ((size_t) frames * bins);
        std::vector<float> buf ((size_t) N * 2);
        auto doFrame = [&] (const float* x, int f, std::vector<float>& spec, float& energy)
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            for (int i = 0; i < N; ++i) buf[(size_t) i] = x[f * hop + i] * win[(size_t) i];
            fft.performRealOnlyForwardTransform (buf.data());
            double e = 0;
            for (int k = 0; k < bins; ++k)
            {
                const float re = buf[(size_t) (2 * k)], im = buf[(size_t) (2 * k + 1)];
                const float p = re * re + im * im;
                spec[(size_t) f * bins + k] = p;
                if (k >= k80 && k <= k5k) e += p;
            }
            energy = (float) e;
        };
        for (int f = 0; f < frames; ++f) { doFrame (a, f, specA, sa[(size_t) f]); doFrame (b, f, specB, sb[(size_t) f]); }
        const float maxA = *std::max_element (sa.begin(), sa.end()), maxB = *std::max_element (sb.begin(), sb.end());
        if (maxA <= 0.0f || maxB <= 0.0f) { r.report = juce::String::fromUTF8 ("Eine der beiden Spuren ist leer."); return r; }

        std::vector<double> pa ((size_t) bins, 0.0), pb ((size_t) bins, 0.0);
        double ea = 0, eb = 0; int cnt = 0;
        for (int f = 0; f < frames; ++f)
        {
            if (sa[(size_t) f] < maxA * 1.0e-4f || sb[(size_t) f] < maxB * 1.0e-4f) continue;   // beide muessen spielen (-40 dB)
            ++cnt;
            ea += sa[(size_t) f]; eb += sb[(size_t) f];
            for (int k = 0; k < bins; ++k) { pa[(size_t) k] += specA[(size_t) f * bins + k]; pb[(size_t) k] += specB[(size_t) f * bins + k]; }
        }
        r.seconds = (double) cnt * hop / sr;
        if (cnt < 4) { r.report = juce::String::fromUTF8 ("Die beiden Spuren spielen kaum gleichzeitig. Bitte einen Abschnitt aufnehmen, in dem beide spielen."); return r; }

        auto toBands = [&] (const std::vector<double>& p)
        {
            std::vector<float> o ((size_t) nb2);
            for (int i = 0; i < nb2; ++i)
            {
                const double lo = bf[(size_t) i] / std::pow (2.0, 1.0 / 12.0), hi = bf[(size_t) i] * std::pow (2.0, 1.0 / 12.0);
                int k0 = (int) std::ceil (lo / binHz), k1 = (int) std::floor (hi / binHz);
                k0 = juce::jlimit (1, bins - 1, k0); k1 = juce::jlimit (1, bins - 1, k1);
                double s = 0; int c = 0;
                if (k1 >= k0) { for (int k = k0; k <= k1; ++k) { s += p[(size_t) k]; ++c; } s /= c; }
                else s = p[(size_t) juce::jlimit (1, bins - 1, (int) std::round (bf[(size_t) i] / binHz))];
                o[(size_t) i] = (float) (10.0 * std::log10 (s / cnt + 1.0e-20));
            }
            return o;
        };
        r.ltasA = toBands (pa);
        r.ltasB = toBands (pb);
        r.levelA = (float) (10.0 * std::log10 (ea / cnt + 1.0e-20));
        r.levelB = (float) (10.0 * std::log10 (eb / cnt + 1.0e-20));

        // Vorrang je Rolle: Bass in den Tiefen, Gitarre in den Mitten/Hoehen (dB-Vorsprung)
        auto priority = [&] (Role role, double f)
        {
            const double t = juce::jlimit (0.0, 1.0, std::log (f / 150.0) / std::log (700.0 / 150.0));
            const double s = t * t * (3.0 - 2.0 * t);   // 0 in den Tiefen, 1 oberhalb 700 Hz
            return role == Bass ? 6.0 * (1.0 - s) : 6.0 * s;
        };
        const bool sameRole = roleA == roleB;
        float peakA = -200.0f, peakB = -200.0f;
        for (int i = 0; i < nb2; ++i) { peakA = std::max (peakA, r.ltasA[(size_t) i]); peakB = std::max (peakB, r.ltasB[(size_t) i]); }

        const float maxCut = 10.0f;
        r.curveA.assign ((size_t) nb2, 0.0f);
        r.curveB.assign ((size_t) nb2, 0.0f);
        for (int i = 0; i < nb2; ++i)
        {
            const double f = bf[(size_t) i];
            if (f < 40.0 || f > 12000.0) continue;
            const bool sigA = r.ltasA[(size_t) i] > peakA - 45.0f, sigB = r.ltasB[(size_t) i] > peakB - 45.0f;
            if (! (sigA && sigB)) continue;   // nur dort eingreifen, wo beide wirklich Energie haben
            const double pA = sameRole ? 0.0 : priority (roleA, f), pB = sameRole ? 0.0 : priority (roleB, f);
            const double d = ((double) r.ltasB[(size_t) i] + pB) - ((double) r.ltasA[(size_t) i] + pA);   // > 0: B dominiert
            // jede Spur bekommt Platz, wo die andere vorne liegt; bei Gleichstand kleine, gleichmaessige Rücknahme
            const double cutA = d > 0 ? d * 0.5 : 0.0, cutB = d < 0 ? -d * 0.5 : 0.0;
            r.curveA[(size_t) i] = (float) -juce::jmin ((double) maxCut, cutA * strength);
            r.curveB[(size_t) i] = (float) -juce::jmin ((double) maxCut, cutB * strength);
        }
        auto smooth = [&] (std::vector<float>& c)
        {
            for (int pass = 0; pass < 2; ++pass)
            {
                auto o = c;
                for (int i = 1; i + 1 < nb2; ++i) o[(size_t) i] = 0.25f * c[(size_t) i - 1] + 0.5f * c[(size_t) i] + 0.25f * c[(size_t) i + 1];
                c = o;
            }
        };
        smooth (r.curveA); smooth (r.curveB);

        // Pegelabgleich: beide auf den Mittelwert, Bass auf Wunsch lauter/leiser
        const float la = r.levelA, lb = r.levelB, mean = 0.5f * (la + lb);
        float biasA = 0.0f, biasB = 0.0f;
        if (roleA == Bass && roleB != Bass) { biasA = bassBias * 0.5f; biasB = -bassBias * 0.5f; }
        else if (roleB == Bass && roleA != Bass) { biasB = bassBias * 0.5f; biasA = -bassBias * 0.5f; }
        r.trimA = juce::jlimit (-9.0f, 9.0f, mean - la + biasA);
        r.trimB = juce::jlimit (-9.0f, 9.0f, mean - lb + biasB);

        auto describe = [&] (const std::vector<float>& c, const juce::String& nm)
        {
            float mn = 0; int im = -1; int lo = -1, hi = -1;
            for (int i = 0; i < nb2; ++i)
            {
                if (c[(size_t) i] < mn) { mn = c[(size_t) i]; im = i; }
                if (c[(size_t) i] <= -2.0f) { if (lo < 0) lo = i; hi = i; }
            }
            if (im < 0 || mn > -1.0f) return nm + ": keine Korrektur noetig.\n";
            auto fmt = [] (float f) { return f >= 1000 ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String ((int) f) + " Hz"; };
            juce::String s = nm + ": bis " + juce::String (mn, 1) + " dB bei " + fmt (bf[(size_t) im]);
            if (lo >= 0) s += ", Bereich " + fmt (bf[(size_t) lo]) + " bis " + fmt (bf[(size_t) hi]);
            return s + "\n";
        };
        r.report = juce::String::fromUTF8 ("Ausgewertet: ") + juce::String (r.seconds, 0) + juce::String::fromUTF8 (" s gemeinsames Spielen.\n")
                   + describe (r.curveA, "Spur A") + describe (r.curveB, "Spur B")
                   + juce::String::fromUTF8 ("Pegel: Spur A ") + juce::String (r.trimA, 1) + " dB, Spur B " + juce::String (r.trimB, 1) + " dB";
        r.ok = true;
        return r;
    }
};
} // namespace dtm
