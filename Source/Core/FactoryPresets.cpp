#include "PresetManager.h"
#include "BlockRegistry.h"
#include "SplitRack.h"

namespace dtm
{
namespace
{
struct S
{
    const char* type;
    std::initializer_list<std::pair<const char*, float>> values;
    bool on = true;
};

// Split-Rack-Einstellung eines Presets: Parameter-ID und realer Wert (z. B. { "sp0_olvl", -3 })
struct SP { const char* id; float real; };

juce::ValueTree makeSplit (std::initializer_list<SP> sp)
{
    juce::ValueTree t ("Split");
    std::map<juce::String, float> given;
    for (auto& e : sp) given[e.id] = e.real;
    for (const auto& d : splitParamDefs())
    {
        const auto it = given.find (d.id);
        if (it == given.end()) continue;
        juce::ValueTree pv ("P");
        pv.setProperty ("id", d.id, nullptr);
        pv.setProperty ("v", d.spec.type == PType::Bool ? (it->second >= 0.5f ? 1.0f : 0.0f) : d.spec.toNorm (it->second), nullptr);
        t.appendChild (pv, nullptr);
    }
    return t;
}

juce::ValueTree preset (const char* name, std::initializer_list<S> slots, std::initializer_list<SP> split = {},
                        float inGain = 0.0f, float outGain = 0.0f)
{
    juce::ValueTree t ("DTMPreset");
    t.setProperty ("name", juce::String::fromUTF8 (name), nullptr);
    t.setProperty ("version", 2, nullptr);
    juce::ValueTree g ("Global");
    g.setProperty ("ingain", inGain, nullptr);
    g.setProperty ("outgain", outGain, nullptr);
    t.appendChild (g, nullptr);
    int idx = 0;
    for (auto& s : slots)
    {
        juce::ValueTree st ("Slot");
        st.setProperty ("index", idx++, nullptr);
        st.setProperty ("type", s.type, nullptr);
        st.setProperty ("on", s.on, nullptr);
        for (auto& kv : s.values)
        {
            juce::ValueTree p ("P");
            p.setProperty ("k", kv.first, nullptr);
            p.setProperty ("v", kv.second, nullptr);
            st.appendChild (p, nullptr);
        }
        t.appendChild (st, nullptr);
    }
    if (split.size() > 0) t.appendChild (makeSplit (split), nullptr);
    return t;
}
} // namespace

std::vector<juce::ValueTree> makeFactoryPresets()
{
    std::vector<juce::ValueTree> v;

    // ---------------------------------------------------------------- Grundlagen
    v.push_back (preset ("Init (leer)", {}));

    v.push_back (preset ("1 Spur: NAM + Box", {
        { "gate", { { "thresh", -68 } } },
        { "comp", { { "ctype", 0 }, { "thresh", -26 }, { "ratio", 3 }, { "makeup", 3 }, { "mix", 70 } }, false },
        { "boost", { { "btype", 0 }, { "gain", 6 } }, false },
        { "peq", { { "lowcut", 80 }, { "highcut", 9000 } } },
        { "delay", { { "dtype", 0 }, { "time", 380 }, { "fb", 22 }, { "mix", 14 } }, false },
        { "reverb", { { "rtype", 2 }, { "decay", 1.8f }, { "mix", 14 } } } },
        { { "sp_on", 1 }, { "sp_pos", 3 },
          { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    // ---------------------------------------------------------------- Split-Verdrahtungen
    v.push_back (preset ("Dual: A | B parallel (breit)", {
        { "gate", { { "thresh", -66 } } },
        { "reverb", { { "rtype", 0 }, { "decay", 1.0f }, { "size", 3 }, { "mix", 10 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 }, { "sp0_olvl", -3 }, { "sp0_opan", -65 },
          { "sp1_on", 1 }, { "sp1_iron", 1 }, { "sp1_fi", 100 }, { "sp1_oon", 1 }, { "sp1_olvl", -3 }, { "sp1_opan", 65 } }));

    v.push_back (preset ("Dreifach: A | B | C parallel", {
        { "gate", { { "thresh", -66 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 }, { "sp0_olvl", -4.5f }, { "sp0_opan", -70 },
          { "sp1_on", 1 }, { "sp1_iron", 1 }, { "sp1_fi", 100 }, { "sp1_oon", 1 }, { "sp1_olvl", -4.5f }, { "sp1_opan", 0 },
          { "sp2_on", 1 }, { "sp2_iron", 1 }, { "sp2_fi", 100 }, { "sp2_oon", 1 }, { "sp2_olvl", -4.5f }, { "sp2_opan", 70 } }));

    v.push_back (preset ("Reihe: A (Effekt) > B (Amp) > C (Full Amp)", {
        { "gate", { { "thresh", -68 } } },
        { "delay", { { "dtype", 1 }, { "time", 420 }, { "fb", 25 }, { "mix", 16 }, { "highcut", 3200 } }, false },
        { "reverb", { { "rtype", 2 }, { "decay", 1.8f }, { "mix", 12 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 0 }, { "sp0_fi", 100 }, { "sp0_oon", 0 },
          { "sp1_on", 1 }, { "sp1_iron", 0 }, { "sp1_fi", 0 }, { "sp1_f0", 100 }, { "sp1_oon", 0 },
          { "sp2_on", 1 }, { "sp2_iron", 1 }, { "sp2_fi", 0 }, { "sp2_f1", 100 }, { "sp2_oon", 1 } }));

    v.push_back (preset ("Split: (A > B) | C", {
        { "gate", { { "thresh", -66 } } },
        { "reverb", { { "rtype", 1 }, { "decay", 1.6f }, { "mix", 12 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 0 }, { "sp0_fi", 100 }, { "sp0_oon", 0 },
          { "sp1_on", 1 }, { "sp1_iron", 1 }, { "sp1_fi", 0 }, { "sp1_f0", 100 }, { "sp1_oon", 1 }, { "sp1_olvl", -2 }, { "sp1_opan", -45 },
          { "sp2_on", 1 }, { "sp2_iron", 1 }, { "sp2_fi", 100 }, { "sp2_oon", 1 }, { "sp2_olvl", -2 }, { "sp2_opan", 45 } }));

    v.push_back (preset ("Layer: A + B in Reihe, C daneben (Mix)", {
        { "gate", { { "thresh", -66 } } },
        { "peq", { { "lowcut", 90 }, { "highcut", 9500 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 0 }, { "sp0_fi", 100 }, { "sp0_oon", 1 }, { "sp0_olvl", -9 },
          { "sp1_on", 1 }, { "sp1_iron", 1 }, { "sp1_fi", 100 }, { "sp1_f0", 60 }, { "sp1_oon", 1 },
          { "sp2_on", 1 }, { "sp2_iron", 1 }, { "sp2_fi", 100 }, { "sp2_oon", 1 }, { "sp2_olvl", -6 }, { "sp2_opan", 30 } }));

    // ---------------------------------------------------------------- IR-Loader
    v.push_back (preset ("IR-Morph: Offen/Zu x Nah/Fern", {
        { "gate", { { "thresh", -68 } } },
        { "reverb", { { "rtype", 2 }, { "decay", 1.4f }, { "mix", 8 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 },
          { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 }, { "sp0_ir_mode", 1 } }));

    v.push_back (preset ("IR-Loader in der Kette (Einzel-NAM)", {
        { "gate", { { "thresh", -68 } } },
        { "nampedal", {} },
        { "namamp", {} },
        { "irloader", { { "mode", 0 }, { "oc", 20 }, { "nf", -10 } } },
        { "reverb", { { "rtype", 2 }, { "decay", 1.6f }, { "mix", 12 } } } }));

    // ---------------------------------------------------------------- Effekt-Ketten (NAM kommt aus deinen Dateien)
    v.push_back (preset ("Clean: Chorus + Delay + Hall", {
        { "gate", { { "thresh", -72 } } },
        { "comp", { { "ctype", 0 }, { "thresh", -26 }, { "ratio", 3 }, { "makeup", 4 }, { "mix", 80 } } },
        { "chorus", { { "cmode", 0 }, { "rate", 0.7f }, { "depth", 4 }, { "mix", 35 } } },
        { "delay", { { "dtype", 0 }, { "time", 380 }, { "fb", 25 }, { "mix", 18 } } },
        { "reverb", { { "rtype", 2 }, { "decay", 2.2f }, { "mix", 20 } } } },
        { { "sp_on", 1 }, { "sp_pos", 2 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Blues: Screamer vor NAM", {
        { "gate", { { "thresh", -68 } } },
        { "drive", { { "mode", 0 }, { "diode", 0 }, { "clip", 0 }, { "rgain", 500 }, { "lowcut", 720 }, { "drive", 3.5f }, { "level", 2 } } },
        { "reverb", { { "rtype", 3 }, { "decay", 2.0f }, { "mix", 20 }, { "damp", 4500 } } } },
        { { "sp_on", 1 }, { "sp_pos", 2 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Metal: Tight-Boost + Gate", {
        { "gate", { { "thresh", -58 }, { "hyst", 4 } } },
        { "boost", { { "btype", 2 }, { "gain", 10 } } },
        { "titanzerre", { { "drive", 5 }, { "mid", 6 }, { "high", 5 }, { "tight", 110 }, { "dyn", 6 }, { "bassadd", 3 } } },
        { "peq", { { "lowcut", 90 }, { "highcut", 8000 } } } },
        { { "sp_on", 1 }, { "sp_pos", 3 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Fuzz Blues", {
        { "fuzz", { { "ftype", 0 }, { "fuzz", 6 }, { "tone", 5 }, { "level", -3 } } },
        { "reverb", { { "rtype", 3 }, { "decay", 2.0f }, { "mix", 22 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Funk Wah", {
        { "comp", { { "ctype", 0 }, { "thresh", -26 }, { "ratio", 4 }, { "makeup", 4 } } },
        { "wah", { { "ctrl", 2 }, { "q", 5 }, { "sens", 6 } } } },
        { { "sp_on", 1 }, { "sp_pos", 2 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Ambient: Shimmer-Hall", {
        { "comp", { { "ctype", 0 }, { "thresh", -28 }, { "ratio", 3 }, { "makeup", 4 } } },
        { "delay", { { "dtype", 2 }, { "time", 520 }, { "fb", 35 }, { "mix", 28 }, { "highcut", 4500 } } },
        { "reverb", { { "rtype", 4 }, { "decay", 6.0f }, { "size", 8 }, { "mix", 38 }, { "damp", 9000 }, { "shimmer", 55 } } } },
        { { "sp_on", 1 }, { "sp_pos", 1 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Octave Riff", {
        { "pitch", { { "pmode", 0 }, { "dry", 0 }, { "lvl1", -3 }, { "tone", 3000 } } },
        { "drive", { { "mode", 3 }, { "diode", 0 }, { "clip", 1 }, { "rgain", 100 }, { "rseries", 1.0f }, { "lowcut", 60 }, { "drive", 5 } } } },
        { { "sp_on", 1 }, { "sp_pos", 2 }, { "sp0_on", 1 }, { "sp0_iron", 1 }, { "sp0_fi", 100 }, { "sp0_oon", 1 } }));

    v.push_back (preset ("Nur Effekte (ohne NAM)", {
        { "gate", { { "thresh", -70 } } },
        { "comp", { { "ctype", 0 }, { "thresh", -26 }, { "ratio", 3 }, { "makeup", 3 } } },
        { "peq", { { "lowcut", 80 }, { "highcut", 12000 } } },
        { "chorus", { { "cmode", 0 }, { "mix", 30 } }, false },
        { "delay", { { "dtype", 1 }, { "time", 400 }, { "fb", 25 }, { "mix", 18 } } },
        { "reverb", { { "rtype", 2 }, { "decay", 2.0f }, { "mix", 18 } } } }));

    return v;
}
} // namespace dtm
