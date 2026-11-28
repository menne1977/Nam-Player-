#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>

namespace dtm
{
// Stimmungen als MIDI-Noten je Saite (tief → hoch). 60 = C4, 40 = E2, 28 = E1.
struct Tuning
{
    const char* name;
    std::vector<int> strings;   // leer = chromatisch
    bool eReference = false;    // nur E-Referenz (jede Oktave)
};

inline const std::vector<Tuning>& tuningList()
{
    static const std::vector<Tuning> t = {
        { "Chromatisch (jeder Ton)", {} },
        { "Nur E-Referenz (E auf jeder Oktave)", {}, true },
        // Gitarre 6-saitig
        { "Gitarre: Standard E", { 40, 45, 50, 55, 59, 64 } },
        { "Gitarre: Halbton tiefer (Es)", { 39, 44, 49, 54, 58, 63 } },
        { "Gitarre: Ganzton tiefer (D)", { 38, 43, 48, 53, 57, 62 } },
        { "Gitarre: Drop D", { 38, 45, 50, 55, 59, 64 } },
        { "Gitarre: Drop C", { 36, 43, 48, 53, 57, 62 } },
        { "Gitarre: Drop B", { 35, 42, 47, 52, 56, 61 } },
        { "Gitarre: Drop A", { 33, 40, 45, 50, 54, 59 } },
        { "Gitarre: Bariton B (B E A D F# B)", { 35, 40, 45, 50, 54, 59 } },
        { "Gitarre: Open G", { 38, 43, 50, 55, 59, 62 } },
        { "Gitarre: Open D", { 38, 45, 50, 54, 57, 62 } },
        { "Gitarre: DADGAD", { 38, 45, 50, 55, 57, 62 } },
        // Bass 4-saitig
        { "Bass 4: Standard (E A D G)", { 28, 33, 38, 43 } },
        { "Bass 4: Halbton tiefer", { 27, 32, 37, 42 } },
        { "Bass 4: Ganzton tiefer", { 26, 31, 36, 41 } },
        { "Bass 4: Drop D", { 26, 33, 38, 43 } },
        // Bass 5-saitig
        { "Bass 5: Standard (B E A D G)", { 23, 28, 33, 38, 43 } },
        { "Bass 5: Ganzton tiefer", { 21, 26, 31, 36, 41 } },
        // Bass 6-saitig
        { "Bass 6: Standard (B E A D G C)", { 23, 28, 33, 38, 43, 48 } },
    };
    return t;
}

inline juce::String midiNoteName (int midi)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
    return juce::String (names[((midi % 12) + 12) % 12]) + juce::String (midi / 12 - 1);
}

// Nächste Saite (oder E-Referenz) zu einer Frequenz; liefert Saitenindex (-1 = chromatisch) und Ziel in MIDI
struct StringMatch { int index = -1; double targetMidi = 0; double cents = 0; };
inline StringMatch matchString (const Tuning& t, double freq)
{
    StringMatch r;
    const double m = 69.0 + 12.0 * std::log2 (freq / 440.0);
    if (t.eReference)
    {
        const int e = (int) std::round ((m - 4.0) / 12.0) * 12 + 4;
        r.targetMidi = e; r.cents = (m - e) * 100.0; return r;
    }
    if (t.strings.empty())
    {
        r.targetMidi = std::round (m); r.cents = (m - r.targetMidi) * 100.0; return r;
    }
    double best = 1e9;
    for (size_t i = 0; i < t.strings.size(); ++i)
        if (std::abs (m - t.strings[i]) < best) { best = std::abs (m - t.strings[i]); r.index = (int) i; r.targetMidi = t.strings[i]; }
    r.cents = (m - r.targetMidi) * 100.0;
    return r;
}
} // namespace dtm
