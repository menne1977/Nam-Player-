#include "BlockRegistry.h"
#include "../DSP/AirwindowsBlock.h"

namespace dtm
{
// ------------------------------------------------------------------ ParamSpec
float ParamSpec::toReal (float n) const
{
    n = juce::jlimit (0.0f, 1.0f, n);
    switch (type)
    {
        case PType::Bool: return n >= 0.5f ? 1.0f : 0.0f;
        case PType::Choice: return (float) juce::roundToInt (n * (float) juce::jmax (1, choices.size() - 1));
        case PType::Float:
        default:
            if (centre > 0.0f && centre > min && centre < max)
            {
                // Potenz-Skalierung, so dass n = 0.5 -> centre
                const float skew = std::log (0.5f) / std::log ((centre - min) / (max - min));
                return min + (max - min) * std::exp (std::log (std::max (n, 1.0e-9f)) / skew);
            }
            return min + (max - min) * n;
    }
}

float ParamSpec::toNorm (float r) const
{
    switch (type)
    {
        case PType::Bool: return r >= 0.5f ? 1.0f : 0.0f;
        case PType::Choice:
        {
            const int n = juce::jmax (1, choices.size() - 1);
            return juce::jlimit (0.0f, 1.0f, (float) juce::roundToInt (r) / (float) n);
        }
        case PType::Float:
        default:
        {
            r = juce::jlimit (min, max, r);
            const float p = (r - min) / (max - min);
            if (centre > 0.0f && centre > min && centre < max)
            {
                const float skew = std::log (0.5f) / std::log ((centre - min) / (max - min));
                return std::pow (std::max (p, 0.0f), skew);
            }
            return p;
        }
    }
}

juce::String ParamSpec::format (float r) const
{
    switch (type)
    {
        case PType::Bool: return r >= 0.5f ? "An" : "Aus";
        case PType::Choice: return choices[juce::jlimit (0, choices.size() - 1, juce::roundToInt (r))];
        case PType::Float:
        default:
        {
            juce::String u = unit;
            float v = r;
            if (unit == "Hz" && std::abs (r) >= 1000.0f) { v = r / 1000.0f; u = "kHz"; }
            if (unit == "ms" && std::abs (r) >= 1000.0f) { v = r / 1000.0f; u = "s"; }
            int d = decimals;
            if (u == "kHz" || u == "s") d = 2;
            juce::String s = juce::String (v, d);
            if (u.isNotEmpty()) s << " " << u;
            return s;
        }
    }
}

int BlockInfo::indexOf (const juce::String& k) const
{
    for (size_t i = 0; i < params.size(); ++i)
        if (params[i].key == k) return (int) i;
    return -1;
}

// ------------------------------------------------------------------ Builder
static ParamSpec F (const char* key, const char* name, float mn, float mx, float def, const char* unit = "", float centre = 0, int dec = 1)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Float;
    p.min = mn; p.max = mx; p.def = def; p.unit = juce::String::fromUTF8 (unit); p.centre = centre; p.decimals = dec;
    return p;
}
static ParamSpec K (const char* key, const char* name, float def = 5.0f) // Poti 0..10
{
    return F (key, name, 0.0f, 10.0f, def, "", 0, 1);
}
static ParamSpec C (const char* key, const char* name, std::initializer_list<const char*> items, int def = 0)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Choice;
    for (auto* s : items) p.choices.add (juce::String::fromUTF8 (s));
    p.min = 0; p.max = (float) (p.choices.size() - 1); p.def = (float) def;
    return p;
}
static ParamSpec B (const char* key, const char* name, bool def = false)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Bool; p.min = 0; p.max = 1; p.def = def ? 1.0f : 0.0f;
    return p;
}

const BlockRegistry& BlockRegistry::get()
{
    static BlockRegistry r;
    return r;
}

const BlockInfo& BlockRegistry::info (BlockType t) const
{
    const int i = (int) t;
    if (i > 0 && i < (int) infos.size()) return infos[(size_t) i];
    return infos[0];
}

const BlockInfo* BlockRegistry::findById (const juce::String& id) const
{
    for (auto& i : infos)
        if (i.id == id) return &i;
    return nullptr;
}

juce::Colour BlockRegistry::categoryColour (Category c)
{
    switch (c)
    {
        case Category::Utility:    return juce::Colour (0xffb8c2cc);
        case Category::Dynamics:   return juce::Colour (0xffe9c83d);
        case Category::Drive:      return juce::Colour (0xfff28a2e);
        case Category::Amp:        return juce::Colour (0xffe5484d);
        case Category::Cab:        return juce::Colour (0xffc28a56);
        case Category::Nam:        return juce::Colour (0xffe056b5);
        case Category::Filter:     return juce::Colour (0xff5ccf72);
        case Category::Modulation: return juce::Colour (0xff4c9bef);
        case Category::Delay:      return juce::Colour (0xff35d0c8);
        case Category::Reverb:     return juce::Colour (0xffa078ef);
        case Category::External:   return juce::Colour (0xff8fa6bd);
        case Category::Pitch:      return juce::Colour (0xffff7aa8);
    }
    return juce::Colours::grey;
}

juce::String BlockRegistry::categoryName (Category c)
{
    switch (c)
    {
        case Category::Utility:    return "Werkzeug";
        case Category::Dynamics:   return "Dynamik";
        case Category::Drive:      return "Drive";
        case Category::Amp:        return "Amp";
        case Category::Cab:        return "Box";
        case Category::Nam:        return "NAM";
        case Category::Filter:     return "Filter / EQ";
        case Category::Modulation: return "Modulation";
        case Category::Delay:      return "Delay";
        case Category::Reverb:     return "Hall";
        case Category::External:   return "Extern";
        case Category::Pitch:      return "Pitch / Synth";
    }
    return {};
}

// ------------------------------------------------------------------ Definitionen
BlockRegistry::BlockRegistry()
{
    infos.resize ((size_t) BlockType::Count);
    auto def = [this] (BlockType t, const char* id, const char* name, const char* shortName, Category c,
                       const char* desc, std::vector<ParamSpec> params, bool stereo = false, bool hasFile = false)
    {
        auto& i = infos[(size_t) t];
        i.type = t; i.id = id; i.name = juce::String::fromUTF8 (name); i.shortName = juce::String::fromUTF8 (shortName);
        i.category = c; i.description = juce::String::fromUTF8 (desc); i.params = std::move (params);
        i.stereo = stereo; i.hasFile = hasFile;
        jassert ((int) i.params.size() <= kParamsPerSlot);
    };

    infos[0].type = BlockType::None; infos[0].id = "none"; infos[0].name = "Leer"; infos[0].shortName = "Leer";

    // 0..11
    def (BlockType::Pickup, "pickup", "Pickup & Kabel", "PICKUP", Category::Utility,
         "Simuliert Tonabnehmer (Induktivität, Widerstand, Kapazität), Kabellänge, Volume-/Tone-Poti und Eingangsimpedanz. "
         "Wirkt relativ zu deinem echten Aufbau (3 m Kabel, Potis auf 10): Standardwerte = neutral.",
         { F ("induct", "Induktivität", 1.5f, 10.0f, 4.4f, "H", 0, 2),
           F ("resist", "Spulen-Widerstand", 3.0f, 18.0f, 8.2f, "kΩ", 0, 1),
           F ("pucap", "Pickup-Kapazität", 50.0f, 300.0f, 120.0f, "pF", 0, 0),
           F ("cable", "Kabellänge", 0.5f, 30.0f, 3.0f, "m", 6.0f, 1),
           F ("cablepf", "Kabel-Kapazität", 50.0f, 250.0f, 100.0f, "pF/m", 0, 0),
           K ("vol", "Volume-Poti", 10.0f),
           K ("tone", "Tone-Poti", 10.0f),
           C ("tonecap", "Tone-Kondensator", { "22 nF", "47 nF", "10 nF" }, 0),
           C ("potval", "Poti-Wert", { "250 kΩ", "500 kΩ", "1 MΩ" }, 1),
           C ("load", "Eingangsimpedanz", { "1 MΩ (Amp)", "470 kΩ", "220 kΩ (Fuzz/Wah)", "100 kΩ" }, 0),
           B ("buffer", "Buffer (Kabel neutral)", false),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::Gate, "gate", "Noise Gate", "GATE", Category::Dynamics,
         "Rauschsperre mit Hysterese und Haltezeit.",
         { F ("thresh", "Schwelle", -96.0f, -20.0f, -62.0f, "dB"),
           F ("hyst", "Hysterese", 0.0f, 20.0f, 6.0f, "dB"),
           F ("attack", "Ansprechzeit", 0.05f, 20.0f, 0.5f, "ms", 2.0f, 2),
           F ("hold", "Haltezeit", 0.0f, 500.0f, 40.0f, "ms", 80.0f, 0),
           F ("release", "Abklingzeit", 5.0f, 1000.0f, 90.0f, "ms", 100.0f, 0),
           F ("depth", "Absenkung", -96.0f, 0.0f, -80.0f, "dB") });

    def (BlockType::Compressor, "comp", "Kompressor", "COMP", Category::Dynamics,
         "Optischer, Studio- (VCA) oder Pedal-Kompressor (Sustainer).",
         { C ("ctype", "Typ", { "Optisch", "Studio VCA", "Pedal (Sustain)" }, 0),
           F ("thresh", "Schwelle", -50.0f, 0.0f, -22.0f, "dB"),
           F ("ratio", "Verhältnis", 1.0f, 20.0f, 4.0f, ":1", 4.0f, 1),
           F ("attack", "Attack", 0.1f, 100.0f, 8.0f, "ms", 10.0f, 1),
           F ("release", "Release", 20.0f, 1500.0f, 180.0f, "ms", 200.0f, 0),
           F ("knee", "Knie", 0.0f, 18.0f, 6.0f, "dB"),
           F ("makeup", "Ausgleich", -12.0f, 24.0f, 4.0f, "dB"),
           F ("mix", "Mix (parallel)", 0.0f, 100.0f, 100.0f, "%", 0, 0) });

    def (BlockType::Boost, "boost", "Booster", "BOOST", Category::Drive,
         "Clean-, Treble-, Mid- oder Röhren-Booster vor dem Amp.",
         { C ("btype", "Typ", { "Clean Boost", "Treble Booster", "Mid Boost", "Röhren-Boost" }, 0),
           F ("gain", "Boost", 0.0f, 30.0f, 10.0f, "dB"),
           K ("tone", "Klang", 5.0f),
           F ("level", "Pegel", -20.0f, 10.0f, 0.0f, "dB"),
           F ("lowcut", "Tiefenschnitt", 20.0f, 600.0f, 40.0f, "Hz", 100.0f, 0) });

    def (BlockType::Drive, "drive", "Verzerrer", "DRIVE", Category::Drive,
         "Schaltungsnahe Op-Amp-Verzerrer-Simulation mit wählbaren Dioden, Diodenanzahl, Clipping-Ort und Widerständen.",
         { C ("mode", "Schaltung", { "Screamer", "Transparent", "Blues Drive", "Ratte", "Distortion+", "Metal", "Fat Rat" }, 0),
           K ("drive", "Drive", 5.0f),
           K ("tone", "Tone", 5.0f),
           F ("level", "Level", -24.0f, 12.0f, 0.0f, "dB"),
           C ("diode", "Dioden", { "Silizium 1N4148", "Germanium 1N34A", "LED rot", "LED blau", "MOSFET", "Schottky 1N5817", "Asym. Si/Ge", "Keine (Op-Amp)" }, 0),
           C ("dcount", "Dioden in Serie", { "1", "2", "3" }, 0),
           C ("clip", "Clipping-Ort", { "Rückkopplung (weich)", "Gegen Masse (hart)", "Beides" }, 0),
           F ("rgain", "Gain-Poti", 50.0f, 1000.0f, 500.0f, "kΩ", 250.0f, 0),
           F ("rseries", "Serienwiderstand", 0.1f, 10.0f, 1.0f, "kΩ", 1.5f, 2),
           F ("lowcut", "Tiefen vor Clipping", 20.0f, 1200.0f, 720.0f, "Hz", 200.0f, 0),
           F ("mix", "Clean-Mix", 0.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("supply", "Versorgung", 9.0f, 18.0f, 9.0f, "V", 0, 0),
           B ("fat", "Fat (Bass+, Höhen-)", false),
           C ("attack", "Anschlag", { "A – wie bisher", "B – heller", "C – rauer Anschlag" }, 0) });

    def (BlockType::TitanZerre, "titanzerre", "Titan Zerre", "TZERRE", Category::Drive,
         "Eigener Verzerrer: Tiefen-Schnitt und Mitten-Anhebung vor dem Clipping, drei Baender mit eigener Haerte, Haerte folgt dem Anschlag. Trocken, ohne Hall.",
         { F ("drive", "Druck", 0.0f, 14.0f, 5.0f, "", 0, 1),
           K ("mid", "Mitten", 6.0f),
           K ("high", "Hoehen-Kontrolle", 5.0f),
           F ("tight", "Tiefen-Schnitt", 60.0f, 260.0f, 110.0f, "Hz", 0, 0),
           K ("dyn", "Anschlags-Haerte", 6.0f),
           K ("bassadd", "Bass nach Verzerrung", 3.0f),
           F ("level", "Pegel", -24.0f, 12.0f, 0.0f, "dB"),
           K ("plek", "Plek-Kratzen", 0.0f),
           K ("sag", "Endstufen-Sag", 0.0f),
           K ("res", "Lautsprecher-Resonanz", 0.0f) });

    def (BlockType::Fuzz, "fuzz", "Fuzz", "FUZZ", Category::Drive,
         "Vintage-Germanium-, Silizium-, Sustain- (Muff-Art) und Oktav-Fuzz.",
         { C ("ftype", "Typ", { "Vintage Germanium", "Silizium", "Sustain (Muff-Art)", "Octave Fuzz" }, 0),
           K ("fuzz", "Fuzz", 7.0f),
           K ("bias", "Bias", 5.0f),
           K ("tone", "Tone", 5.0f),
           F ("level", "Level", -24.0f, 12.0f, 0.0f, "dB"),
           F ("lowcut", "Tiefenschnitt", 20.0f, 600.0f, 60.0f, "Hz", 120.0f, 0) });

    def (BlockType::Wah, "wah", "Wah", "WAH", Category::Filter,
         "Wah-Wah über Expression-Pedal (z. B. FCB1010), Hüllkurve (Auto-Wah), LFO oder manuell.",
         { C ("ctrl", "Steuerung", { "Expression 1", "Expression 2", "Auto (Hüllkurve)", "LFO", "Manuell" }, 0),
           K ("pos", "Pedal (manuell)", 5.0f),
           F ("fmin", "Frequenz min", 200.0f, 900.0f, 400.0f, "Hz", 0, 0),
           F ("fmax", "Frequenz max", 1000.0f, 4000.0f, 2200.0f, "Hz", 0, 0),
           F ("q", "Resonanz", 1.0f, 15.0f, 5.5f, "", 5.0f, 1),
           K ("sens", "Empfindlichkeit", 5.0f),
           F ("rate", "LFO-Rate", 0.05f, 10.0f, 1.0f, "Hz", 1.0f, 2),
           C ("wtype", "Charakter", { "Klassisch", "Vintage", "Breit" }, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::IrLoader, "irloader", "IR-Loader (4 Boxen)", "IR 4x", Category::Cab,
         "Bis zu 4 Boxen (WAV-Impulsantworten) gleichzeitig. Mischer: alle parallel, mit Bauweise (Offen/Geschlossen) und Mikro-Abstand (Nah/Fern) als Klangformung. Morph: die 4 Boxen liegen in den Ecken (1 offen+nah, 2 geschlossen+nah, 3 offen+fern, 4 geschlossen+fern) und werden stufenlos überblendet.",
         { C ("mode", "Betrieb", { "Mischer (parallel)", "Morph 2x2" }, 0),
           F ("oc", "Offen ↔ Geschlossen", -100.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("nf", "Nah ↔ Fern", -100.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("lowcut", "Tiefenschnitt", 20.0f, 400.0f, 20.0f, "Hz", 80.0f, 0),
           F ("highcut", "Höhenschnitt", 2000.0f, 20000.0f, 20000.0f, "Hz", 7000.0f, 0),
           F ("level", "Pegel", -24.0f, 12.0f, 0.0f, "dB"),
           F ("lvl1", "Box 1 Pegel", -60.0f, 12.0f, 0.0f, "dB"), F ("pan1", "Box 1 Pan", -100.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("lvl2", "Box 2 Pegel", -60.0f, 12.0f, 0.0f, "dB"), F ("pan2", "Box 2 Pan", -100.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("lvl3", "Box 3 Pegel", -60.0f, 12.0f, 0.0f, "dB"), F ("pan3", "Box 3 Pan", -100.0f, 100.0f, 0.0f, "%", 0, 0),
           F ("lvl4", "Box 4 Pegel", -60.0f, 12.0f, 0.0f, "dB"), F ("pan4", "Box 4 Pan", -100.0f, 100.0f, 0.0f, "%", 0, 0) },
         true, true);

    def (BlockType::MatchEQ, "matcheq", "Ton-Abgleich-EQ", "MATCH EQ", Category::Filter,
         "Wird vom Platz-Assistenten erzeugt: Korrekturkurve, damit sich Gitarre und Bass im Mix nicht verdecken. Stärke stufenlos, über 100 % übertreibt.",
         { F ("amount", "Stärke", 0.0f, 150.0f, 100.0f, "%", 0, 0),
           F ("lowcut", "Tiefenschnitt", 10.0f, 300.0f, 20.0f, "Hz", 60.0f, 0),
           F ("highcut", "Höhenschnitt", 2000.0f, 20000.0f, 20000.0f, "Hz", 7000.0f, 0),
           F ("level", "Pegel", -24.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::StudioFinish, "studiofinish", "Studio-Finish (Dry/Wet)", "STUDIO", Category::Drive,
         "Klingt wie fertig abgemischt: Tiefen-Filter, Mitten-Politur, Glue-Kompression, Sättigung und Begrenzer. Mix-Regler: 0 % = trocken, 100 % = nur das bearbeitete Signal.",
         { F ("mix", "Mix (0 = trocken, 100 = nur bearbeitet)", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           C ("style", "Charakter", { "Clean (fertig)", "Crunch (Rock)", "Lead (Mix)" }, 0),
           K ("presence", "Präsenz", 5.0f),
           K ("warm", "Wärme", 5.0f),
           K ("glue", "Glue (Kompression)", 4.0f),
           K ("loud", "Lautheit", 4.0f),
           K ("air", "Luft (Höhen)", 5.0f),
           F ("level", "Pegel", -24.0f, 12.0f, 0.0f, "dB") });

    const std::vector<ParamSpec> namParams = {
        F ("input", "Eingang", -24.0f, 24.0f, 0.0f, "dB"),
        F ("output", "Ausgang", -24.0f, 24.0f, 0.0f, "dB"),
        F ("bass", "Bass", -12.0f, 12.0f, 0.0f, "dB"),
        F ("mid", "Mitten", -12.0f, 12.0f, 0.0f, "dB"),
        F ("treble", "Höhen", -12.0f, 12.0f, 0.0f, "dB"),
        B ("normalize", "Lautheit angleichen", true),
        B ("modellevel", "Pegel aus Modell", true) };

    def (BlockType::NamPedal, "nampedal", "NAM Pedal", "NAM PDL", Category::Nam,
         "Neural Amp Modeler: Pedal-Profil (.nam, Standard-WaveNet, LSTM und A2/NAM 2).", namParams, false, true);
    def (BlockType::NamAmp, "namamp", "NAM Amp", "NAM AMP", Category::Nam,
         "Neural Amp Modeler: Amp-Profil (.nam, Standard-WaveNet, LSTM und A2/NAM 2).", namParams, false, true);
    def (BlockType::NamCab, "namcab", "NAM Cab / Full Rig", "NAM CAB", Category::Nam,
         "Neural Amp Modeler: Box- oder Full-Rig-Profil (.nam) bzw. WAV-IR.", namParams, false, true);

    {
        auto setParams = namParams;
        setParams.push_back (K ("pos", "Regler (Gain/Stufe)", 5.0f));
        def (BlockType::NamSet, "namset", "NAM Regler-Set", "NAM SET", Category::Nam,
             "Mehrere NAM-Modelle desselben Geräts in einer Datei (.dtmset). Der Regler blendet zwischen den Stufen, z. B. Gain 2 bis 8. Erstellen: Werkzeuge → Rig-Profile → Regler-Set erstellen.",
             setParams, false, true);
    }

    def (BlockType::ParamEQ, "peq", "Parametrischer EQ", "P-EQ", Category::Filter,
         "Low-/High-Shelf, zwei parametrische Mitten, Tiefen- und Höhenschnitt.",
         { F ("lowcut", "Tiefenschnitt", 20.0f, 500.0f, 20.0f, "Hz", 80.0f, 0),
           F ("lowf", "Bass Freq.", 50.0f, 500.0f, 120.0f, "Hz", 150.0f, 0),
           F ("lowg", "Bass", -15.0f, 15.0f, 0.0f, "dB"),
           F ("m1f", "Mitte 1 Freq.", 100.0f, 3000.0f, 500.0f, "Hz", 600.0f, 0),
           F ("m1g", "Mitte 1", -15.0f, 15.0f, 0.0f, "dB"),
           F ("m1q", "Mitte 1 Q", 0.3f, 8.0f, 1.0f, "", 1.2f, 2),
           F ("m2f", "Mitte 2 Freq.", 500.0f, 8000.0f, 2000.0f, "Hz", 2000.0f, 0),
           F ("m2g", "Mitte 2", -15.0f, 15.0f, 0.0f, "dB"),
           F ("m2q", "Mitte 2 Q", 0.3f, 8.0f, 1.0f, "", 1.2f, 2),
           F ("highf", "Höhen Freq.", 1000.0f, 12000.0f, 5000.0f, "Hz", 4000.0f, 0),
           F ("highg", "Höhen", -15.0f, 15.0f, 0.0f, "dB"),
           F ("highcut", "Höhenschnitt", 2000.0f, 20000.0f, 20000.0f, "Hz", 8000.0f, 0),
           F ("level", "Pegel", -15.0f, 15.0f, 0.0f, "dB") });

    def (BlockType::GraphicEQ, "geq", "Grafik-EQ", "G-EQ", Category::Filter,
         "7-Band-Gitarren-EQ (100 Hz bis 6,4 kHz).",
         { F ("b100", "100", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b200", "200", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b400", "400", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b800", "800", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b1k6", "1,6k", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b3k2", "3,2k", -15.0f, 15.0f, 0.0f, "dB"),
           F ("b6k4", "6,4k", -15.0f, 15.0f, 0.0f, "dB"),
           F ("level", "Pegel", -15.0f, 15.0f, 0.0f, "dB") });

    def (BlockType::Chorus, "chorus", "Chorus / Vibrato", "CHORUS", Category::Modulation,
         "Stereo-Chorus, Vibrato (nur Effekt) oder Dimension (breit, ruhig).",
         { C ("cmode", "Modus", { "Chorus", "Vibrato", "Dimension" }, 0),
           F ("rate", "Rate", 0.05f, 10.0f, 0.8f, "Hz", 1.0f, 2),
           K ("depth", "Tiefe", 5.0f),
           F ("delay", "Verzögerung", 1.0f, 30.0f, 8.0f, "ms", 8.0f, 1),
           F ("fb", "Feedback", 0.0f, 90.0f, 0.0f, "%", 0, 0),
           F ("tone", "Höhen", 1000.0f, 20000.0f, 9000.0f, "Hz", 6000.0f, 0),
           F ("width", "Stereobreite", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 50.0f, "%", 0, 0) },
         true);

    def (BlockType::Flanger, "flanger", "Flanger", "FLANGER", Category::Modulation,
         "Klassischer Stereo-Flanger mit positivem oder negativem Feedback.",
         { F ("rate", "Rate", 0.02f, 8.0f, 0.3f, "Hz", 0.5f, 2),
           K ("depth", "Tiefe", 6.0f),
           F ("manual", "Manual", 0.3f, 10.0f, 1.5f, "ms", 2.0f, 2),
           F ("fb", "Feedback", -95.0f, 95.0f, 55.0f, "%", 0, 0),
           F ("width", "Stereobreite", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 50.0f, "%", 0, 0) },
         true);

    def (BlockType::Phaser, "phaser", "Phaser / Vibe", "PHASER", Category::Modulation,
         "4- bis 12-stufiger Phaser oder Uni-Vibe-artiger Fotozellen-Phaser.",
         { C ("pmode", "Modus", { "4 Stufen", "6 Stufen", "8 Stufen", "12 Stufen", "Vibe" }, 0),
           F ("rate", "Rate", 0.05f, 10.0f, 0.5f, "Hz", 1.0f, 2),
           K ("depth", "Tiefe", 7.0f),
           F ("center", "Mitte", 150.0f, 3000.0f, 700.0f, "Hz", 700.0f, 0),
           F ("fb", "Feedback", 0.0f, 95.0f, 35.0f, "%", 0, 0),
           F ("width", "Stereobreite", 0.0f, 100.0f, 60.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 50.0f, "%", 0, 0) },
         true);

    def (BlockType::Tremolo, "tremolo", "Tremolo / Pan", "TREM", Category::Modulation,
         "Amp-Tremolo (Sinus, Dreieck, Rechteck), harmonisches Tremolo oder Stereo-Autopan.",
         { C ("wave", "Wellenform", { "Sinus", "Dreieck", "Rechteck", "Harmonisch" }, 0),
           F ("rate", "Rate", 0.3f, 15.0f, 5.0f, "Hz", 4.0f, 2),
           F ("depth", "Tiefe", 0.0f, 100.0f, 55.0f, "%", 0, 0),
           B ("pan", "Stereo-Pan", false),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") },
         true);

    def (BlockType::Rotary, "rotary", "Rotary", "ROTARY", Category::Modulation,
         "Rotierender Lautsprecher (Horn und Trommel) mit Beschleunigung.",
         { B ("fast", "Schnell", false),
           F ("accel", "Beschleunigung", 0.2f, 5.0f, 1.2f, "s", 1.0f, 2),
           F ("horn", "Horn-Pegel", -12.0f, 6.0f, 0.0f, "dB"),
           F ("drum", "Trommel-Pegel", -12.0f, 6.0f, 0.0f, "dB"),
           K ("drive", "Drive", 2.0f),
           F ("width", "Stereobreite", 0.0f, 100.0f, 80.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0) },
         true);

    def (BlockType::Delay, "delay", "Delay", "DELAY", Category::Delay,
         "Digital-, Analog- (BBD), Band-, Ping-Pong- und Reverse-Echo mit Tempo-Sync und Ducking.",
         { C ("dtype", "Typ", { "Digital", "Analog (BBD)", "Tape Echo", "Ping-Pong", "Reverse" }, 0),
           F ("time", "Zeit", 20.0f, 2000.0f, 420.0f, "ms", 400.0f, 0),
           C ("sync", "Tempo-Sync", { "Aus", "1/2", "1/4", "1/4 punk.", "1/4 Triole", "1/8", "1/8 punk.", "1/8 Triole", "1/16" }, 0),
           F ("fb", "Feedback", 0.0f, 100.0f, 32.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 25.0f, "%", 0, 0),
           F ("lowcut", "Tiefenschnitt", 20.0f, 1000.0f, 120.0f, "Hz", 150.0f, 0),
           F ("highcut", "Höhenschnitt", 1000.0f, 20000.0f, 7000.0f, "Hz", 5000.0f, 0),
           K ("mod", "Modulation", 2.0f),
           F ("modrate", "Mod.-Rate", 0.1f, 5.0f, 0.6f, "Hz", 0.8f, 2),
           K ("age", "Alterung / Sättigung", 3.0f),
           K ("duck", "Ducking", 0.0f),
           F ("width", "Stereobreite", 0.0f, 100.0f, 60.0f, "%", 0, 0) },
         true);

    def (BlockType::Reverb, "reverb", "Hall", "REVERB", Category::Reverb,
         "Raum, Halle, Plate, Spring (Feder) und Shimmer (Oktave im Hall) mit Modulation.",
         { C ("rtype", "Typ", { "Raum", "Halle", "Plate", "Spring", "Shimmer" }, 1),
           F ("decay", "Nachhall", 0.2f, 20.0f, 2.2f, "s", 2.5f, 2),
           F ("predelay", "Vorverzögerung", 0.0f, 250.0f, 18.0f, "ms", 40.0f, 0),
           K ("size", "Größe", 5.0f),
           F ("damp", "Höhendämpfung", 1000.0f, 18000.0f, 6500.0f, "Hz", 6000.0f, 0),
           F ("lowcut", "Tiefenschnitt", 20.0f, 800.0f, 120.0f, "Hz", 150.0f, 0),
           K ("mod", "Modulation", 3.0f),
           K ("diff", "Diffusion", 7.0f),
           F ("width", "Stereobreite", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 22.0f, "%", 0, 0),
           F ("shimmer", "Shimmer (nur Typ Shimmer)", 0.0f, 100.0f, 50.0f, "%", 0, 0) },
         true);

    def (BlockType::Volume, "volume", "Volume / Expression", "VOLUME", Category::Utility,
         "Lautstärke-Pedal über Expression 1/2 (z. B. FCB1010) oder fester Pegel.",
         { C ("src", "Steuerung", { "Expression 2", "Expression 1", "Fest" }, 0),
           F ("level", "Pegel", -40.0f, 12.0f, 0.0f, "dB"),
           F ("min", "Minimum (Pedal zu)", 0.0f, 100.0f, 0.0f, "%", 0, 0),
           C ("curve", "Kurve", { "Logarithmisch", "Linear" }, 0) });

    def (BlockType::SpeakerBand, "speakerband", "Lautsprecher-Band", "SPK BAND", Category::Cab,
         "Begrenzt alles, was durchläuft, auf den Frequenzbereich eines Gitarrenlautsprechers: Tiefen unter ca. 70 Hz und Höhen über ca. 6 kHz werden entfernt. Steile Flanken wie bei einem echten Chassis, einstellbar.",
         { F ("low", "Untere Grenze", 40.0f, 200.0f, 70.0f, "Hz", 80.0f, 0),
           F ("high", "Obere Grenze", 3000.0f, 12000.0f, 6000.0f, "Hz", 6000.0f, 0),
           C ("slope", "Flankensteilheit", { "12 dB/Okt (sanft)", "24 dB/Okt", "48 dB/Okt (steil)" }, 1),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::Plugin, "plugin", "Externes Plugin", "PLUGIN", Category::External,
         "Lädt ein VST3- (oder AU-) Plugin als Block – z. B. deine eigenen Effekte.",
         { F ("input", "Eingang", -24.0f, 24.0f, 0.0f, "dB"),
           F ("output", "Ausgang", -24.0f, 24.0f, 0.0f, "dB"),
           F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0) },
         true, true);

    {   // Eigener Effekt aus .dtmeff-Datei: 8 frei belegbare Regler (Namen/Bereiche kommen aus der Datei)
        std::vector<ParamSpec> cp;
        for (int i = 1; i <= 8; ++i)
            cp.push_back (F (("p" + juce::String (i)).toRawUTF8(), ("Regler " + juce::String (i)).toRawUTF8(), 0.0f, 1.0f, 0.5f, "", 0, 2));
        cp.push_back (F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0));
        cp.push_back (F ("out", "Ausgang", -24.0f, 12.0f, 0.0f, "dB"));
        def (BlockType::Custom, "custom", "Eigener Effekt", "EIGEN", Category::External,
             "Lädt einen selbst erstellten Effekt (.dtmeff) aus dem Ordner „Effekte“ – ohne neues Update.",
             cp, false, true);
    }

    {
        std::vector<ParamSpec> ap;
        for (int i = 0; i < kParamsPerSlot; ++i)
            ap.push_back (F (("p" + juce::String (i)).toRawUTF8(), ("Regler " + juce::String (i + 1)).toRawUTF8(), 0.0f, 1.0f, 0.5f, "", 0, 2));
        def (BlockType::Airwindows, "airwindows", "Airwindows-Effekt", "AIRWIN", Category::Filter,
             "Effekt aus der Airwindows-Sammlung (MIT-Lizenz, Chris Johnson). Regler-Namen und Wirkung hängen vom gewählten Effekt ab.",
             ap, true, false);
    }

    // ------------------------------------------------------------------ Erweiterung v1.2
    static const char* intervals[] = { "Oktave tief", "Sexte tief", "Quinte tief", "Quarte tief", "Terz tief", "Terz hoch", "Quarte hoch", "Quinte hoch", "Sexte hoch", "Oktave hoch" };
    auto IV = [&] (const char* key, const char* name, int def)
    {
        ParamSpec p; p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Choice;
        for (auto* s : intervals) p.choices.add (juce::String::fromUTF8 (s));
        p.min = 0; p.max = 9; p.def = (float) def; return p;
    };
    def (BlockType::Pitch, "pitch", "Pitch / Harmonist", "PITCH", Category::Pitch,
         "Octaver (-1/-2/+1 Oktave), Pitch-Shifter, tonartgenauer Harmonist (Dur/Moll) und Detune-Doppler.",
         { C ("pmode", "Modus", { "Octaver", "Pitch-Shifter", "Harmonist", "Detune" }, 0),
           F ("shift1", "Stimme 1", -24.0f, 24.0f, -12.0f, "HT", 0, 0),
           F ("shift2", "Stimme 2", -24.0f, 24.0f, 7.0f, "HT", 0, 0),
           F ("fine", "Feinstimmung / Detune", 0.0f, 50.0f, 8.0f, "Cent", 0, 0),
           C ("key", "Tonart", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" }, 4),
           C ("scale", "Tonleiter", { "Dur", "Moll" }, 1),
           IV ("harm1", "Harmonie 1", 5),
           IV ("harm2", "Harmonie 2", 7),
           F ("dry", "Original", -60.0f, 6.0f, 0.0f, "dB"),
           F ("lvl1", "Pegel 1 (-1 Okt.)", -60.0f, 6.0f, -3.0f, "dB"),
           F ("lvl2", "Pegel 2 (-2 Okt.)", -60.0f, 6.0f, -60.0f, "dB"),
           F ("octup", "Oktave hoch", -60.0f, 6.0f, -60.0f, "dB"),
           F ("tone", "Höhen", 1000.0f, 20000.0f, 9000.0f, "Hz", 5000.0f, 0) },
         true);

    def (BlockType::SlowGear, "slowgear", "Slow Gear", "SLOW G", Category::Dynamics,
         "Blendet jeden angeschlagenen Ton weich ein (Violinen-Effekt).",
         { F ("sens", "Empfindlichkeit", -70.0f, -10.0f, -42.0f, "dB"),
           F ("rise", "Anstiegszeit", 30.0f, 3000.0f, 450.0f, "ms", 400.0f, 0),
           C ("curve", "Kurve", { "Weich", "Linear", "Exponentiell" }, 0),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::RingMod, "ringmod", "Ring-Modulator", "RING", Category::Pitch,
         "Multipliziert das Signal mit einer Trägerfrequenz – metallisch, glockig, schräg.",
         { F ("freq", "Frequenz", 20.0f, 3000.0f, 440.0f, "Hz", 300.0f, 0),
           F ("lrate", "LFO-Rate", 0.05f, 10.0f, 0.5f, "Hz", 1.0f, 2),
           K ("ldepth", "LFO-Tiefe", 0.0f),
           F ("tone", "Höhen", 1000.0f, 20000.0f, 8000.0f, "Hz", 5000.0f, 0),
           F ("mix", "Mix", 0.0f, 100.0f, 70.0f, "%", 0, 0),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::Acoustic, "acoustic", "Akustik-Simulator", "ACOUSTIC", Category::Filter,
         "Macht aus dem E-Gitarren-Tonabnehmer einen Akustikgitarren-Klang (Korpus-Resonanzen, Glanz).",
         { C ("body", "Korpus", { "Dreadnought", "Jumbo", "Konzert (klein)", "Nylon" }, 0),
           K ("bodyamt", "Korpus-Anteil", 6.0f),
           F ("top", "Glanz", -12.0f, 12.0f, 3.0f, "dB"),
           F ("bass", "Bass", -12.0f, 12.0f, 0.0f, "dB"),
           F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    static const char* vowels[] = { "A", "E", "I", "O", "U" };
    auto VW = [&] (const char* key, const char* name, int def)
    {
        ParamSpec p; p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Choice;
        for (auto* s : vowels) p.choices.add (s);
        p.min = 0; p.max = 4; p.def = (float) def; return p;
    };
    def (BlockType::Humanizer, "humanizer", "Humanizer / Talk-Wah", "HUMAN", Category::Filter,
         "Vokalfilter, der zwischen zwei Vokalen überblendet – per LFO, Anschlag oder Expression-Pedal.",
         { VW ("v1", "Vokal 1", 0),
           VW ("v2", "Vokal 2", 4),
           C ("ctrl", "Steuerung", { "LFO", "Anschlag (Hüllkurve)", "Expression 1", "Expression 2", "Manuell" }, 1),
           F ("rate", "Rate", 0.05f, 10.0f, 1.0f, "Hz", 1.0f, 2),
           K ("sens", "Empfindlichkeit", 5.0f),
           K ("pos", "Position (manuell)", 5.0f),
           F ("q", "Resonanz", 2.0f, 20.0f, 8.0f, "", 7.0f, 1),
           F ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0, 0),
           F ("level", "Pegel", -12.0f, 12.0f, 0.0f, "dB") });

    def (BlockType::ModernPre, "modernpre", "Modern Preamp (Lila/Rot)", "MODERN", Category::Drive,
         "Op-Amp-Nachbildung der Kanaele eines modernen High-Gain-Roehrenamps nach dem Schaltplan: Lila (G3-Art, Dioden + LEDs, vier Stufen) und Rot (G4-Art, mehr Bass, drei Stufen), Aggression-Schalter, passiver Bass/Treble und Mitten-Netzwerk.",
         { C ("model", "Kanal", { "Lila (G3-Art)", "Rot (G4-Art)" }, 0),
           K ("gain", "Gain", 6.0f),
           K ("bass", "Bass", 5.0f),
           K ("mid", "Mid", 6.0f),
           K ("treble", "Treble", 5.0f),
           C ("aggr", "Aggression", { "Weich", "Normal", "Aggressiv" }, 1),
           F ("level", "Volume", -24.0f, 12.0f, 0.0f, "dB"),
           B ("bright", "Bright", false),
           B ("fat", "Fat", false) });

    def (BlockType::MetalZone, "metalzone", "Metal Zone (MT-2-Art)", "METAL Z", Category::Drive,
         "Nach der Schaltung des BOSS MT-2: Mitten-Höcker vor zwei Gain-Stufen, Siliziumdioden, Gyrator-Filter und 3-Band-EQ mit durchstimmbaren Mitten.",
         { K ("dist", "Distortion", 6.0f),
           F ("low", "Low", -15.0f, 15.0f, 0.0f, "dB"),
           F ("mid", "Middle", -15.0f, 15.0f, 0.0f, "dB"),
           F ("midf", "Mid Freq", 200.0f, 5000.0f, 1000.0f, "Hz", 1000.0f, 0),
           F ("high", "High", -15.0f, 15.0f, 0.0f, "dB"),
           F ("level", "Level", -24.0f, 12.0f, 0.0f, "dB") });

    static const char* elems[] = { "Keine", "Silizium 1N4148", "Germanium 1N34A", "LED rot", "LED blau", "MOSFET", "Schottky 1N5817", "Asym. Si/Ge" };
    auto EL = [&] (const char* key, const char* name, int def)
    {
        ParamSpec p; p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Choice;
        for (auto* s : elems) p.choices.add (juce::String::fromUTF8 (s));
        p.min = 0; p.max = 7; p.def = (float) def; return p;
    };
    def (BlockType::PedalLab, "pedallab", "Pedal-Werkstatt", "PEDAL LAB", Category::Drive,
         "Bau deinen eigenen Verzerrer: Op-Amp-Typ, Transistor-Vorstufe, Clipping-Elemente in Rückkopplung und gegen Masse, Anzahl, Asymmetrie, Widerstände, Kondensatoren, Klangregelung und Versorgungsspannung.",
         { C ("opamp", "Op-Amp", { "JRC4558 (TS)", "LM308 (RAT)", "TL072 (modern)", "uA741 (Dist+)", "Diskret / schnell" }, 0),
           C ("pre", "Vorstufe", { "Keine", "Si-Transistor", "Ge-Transistor", "JFET", "MOSFET" }, 0),
           EL ("fbclip", "Rückkopplung: Element", 1),
           C ("fbcount", "Rückkopplung: Anzahl", { "1", "2", "3" }, 0),
           EL ("gndclip", "Gegen Masse: Element", 0),
           C ("gndcount", "Gegen Masse: Anzahl", { "1", "2", "3" }, 0),
           B ("asym", "Asymmetrisch (+1 Diode)", false),
           K ("drive", "Drive", 5.0f),
           F ("rgain", "Gain-Poti", 10.0f, 2000.0f, 500.0f, "kΩ", 250.0f, 0),
           F ("rseries", "Serienwiderstand", 0.1f, 22.0f, 1.0f, "kΩ", 2.0f, 2),
           F ("fbcap", "Rückkoppl.-Kondensator", 0.0f, 1000.0f, 51.0f, "pF", 100.0f, 0),
           F ("lowcut", "Eingangs-Kondensator (Bass)", 20.0f, 1200.0f, 300.0f, "Hz", 200.0f, 0),
           C ("tonetype", "Klangregelung", { "TS-Tone", "RAT-Filter", "Big-Muff", "Baxandall", "Keine" }, 0),
           K ("tone", "Tone", 5.0f),
           F ("supply", "Versorgung", 9.0f, 18.0f, 9.0f, "V", 0, 0),
           F ("level", "Level", -24.0f, 12.0f, 0.0f, "dB") });

    // ------------------------------------------------------------------ Menue-Varianten
    auto V = [this] (const char* name, BlockType t, std::map<juce::String, float> vals = {})
    { variantList.push_back ({ juce::String::fromUTF8 (name), t, std::move (vals) }); };

    V ("Noise Gate", BlockType::Gate);
    V ("Slow Gear", BlockType::SlowGear);
    V ("Kompressor (optisch)", BlockType::Compressor, { { "ctype", 0 } });
    V ("Kompressor (Studio)", BlockType::Compressor, { { "ctype", 1 }, { "attack", 3 }, { "release", 120 }, { "knee", 3 } });
    V ("Sustainer (Pedal)", BlockType::Compressor, { { "ctype", 2 }, { "thresh", -32 }, { "ratio", 10 }, { "attack", 20 }, { "makeup", 10 } });

    V ("Clean Boost", BlockType::Boost, { { "btype", 0 } });
    V ("Treble Booster", BlockType::Boost, { { "btype", 1 }, { "gain", 14 } });
    V ("Mid Boost", BlockType::Boost, { { "btype", 2 } });
    V ("Röhren-Boost", BlockType::Boost, { { "btype", 3 }, { "gain", 12 } });
    V ("Titan Zerre (Standard)", BlockType::TitanZerre, { { "drive", 5 }, { "mid", 6 }, { "high", 5 }, { "tight", 110 }, { "dyn", 6 }, { "bassadd", 3 } });
    V ("Titan Zerre (Death Metal 1)", BlockType::TitanZerre, { { "drive", 7 }, { "mid", 6 }, { "high", 5 }, { "tight", 130 }, { "dyn", 7 }, { "bassadd", 3 }, { "plek", 4 } });
    V ("Titan Zerre (Death Metal 2)", BlockType::TitanZerre, { { "drive", 9 }, { "mid", 7 }, { "high", 6 }, { "tight", 150 }, { "dyn", 8 }, { "bassadd", 2.5f }, { "plek", 6 } });
    V ("Titan Zerre (Death Metal 3)", BlockType::TitanZerre, { { "drive", 10 }, { "mid", 8 }, { "high", 7 }, { "tight", 170 }, { "dyn", 9 }, { "bassadd", 2 }, { "plek", 9 } });
    V ("Titan Zerre (Death Metal 4)", BlockType::TitanZerre, { { "drive", 11.5f }, { "mid", 8 }, { "high", 7 }, { "tight", 180 }, { "dyn", 10 }, { "bassadd", 1.5f }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 5)", BlockType::TitanZerre, { { "drive", 12.5f }, { "mid", 9 }, { "high", 7.5f }, { "tight", 190 }, { "dyn", 10 }, { "bassadd", 1.5f }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 6)", BlockType::TitanZerre, { { "drive", 13.5f }, { "mid", 9 }, { "high", 8 }, { "tight", 200 }, { "dyn", 10 }, { "bassadd", 1 }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 7, Maximum)", BlockType::TitanZerre, { { "drive", 14 }, { "mid", 10 }, { "high", 8.5f }, { "tight", 210 }, { "dyn", 10 }, { "bassadd", 1 }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 8, 3. Stufe)", BlockType::TitanZerre, { { "drive", 12 }, { "mid", 8 }, { "high", 7 }, { "tight", 180 }, { "dyn", 10 }, { "bassadd", 1.5f }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 9, Maximum)", BlockType::TitanZerre, { { "drive", 14 }, { "mid", 9 }, { "high", 7.5f }, { "tight", 200 }, { "dyn", 10 }, { "bassadd", 1 }, { "plek", 10 } });
    V ("Titan Zerre (Death Metal 10, Studio-Lautstaerke+)", BlockType::TitanZerre, { { "drive", 14 }, { "mid", 10 }, { "high", 8.5f }, { "tight", 210 }, { "dyn", 10 }, { "bassadd", 1 }, { "plek", 10 }, { "level", 6 } });
    V ("Titan Zerre (Amp-Charakter)", BlockType::TitanZerre, { { "drive", 12 }, { "mid", 8 }, { "high", 7 }, { "tight", 170 }, { "dyn", 9 }, { "bassadd", 2 }, { "plek", 8 }, { "sag", 7 }, { "res", 7 }, { "level", 3 } });
    V ("Titan Zerre (Metal, tief)", BlockType::TitanZerre, { { "drive", 8 }, { "mid", 7 }, { "high", 4 }, { "tight", 140 }, { "dyn", 8 }, { "bassadd", 2 } });
    V ("Screamer (TS)", BlockType::Drive, { { "mode", 0 }, { "diode", 0 }, { "clip", 0 }, { "rgain", 500 }, { "lowcut", 720 }, { "drive", 4 } });
    V ("Transparent (Klon-Art)", BlockType::Drive, { { "mode", 1 }, { "diode", 1 }, { "clip", 1 }, { "rgain", 100 }, { "rseries", 1.0f }, { "lowcut", 160 }, { "mix", 45 }, { "supply", 18 } });
    V ("Blues Drive", BlockType::Drive, { { "mode", 2 }, { "diode", 0 }, { "clip", 2 }, { "rgain", 250 }, { "rseries", 2.2f }, { "lowcut", 260 } });
    V ("Ratte (Distortion)", BlockType::Drive, { { "mode", 3 }, { "diode", 0 }, { "clip", 1 }, { "rgain", 100 }, { "rseries", 1.0f }, { "lowcut", 60 }, { "drive", 6 } });
    V ("Distortion+", BlockType::Drive, { { "mode", 4 }, { "diode", 1 }, { "clip", 1 }, { "rgain", 1000 }, { "rseries", 10.0f }, { "lowcut", 110 } });
    V ("Metal Drive", BlockType::Drive, { { "mode", 5 }, { "diode", 0 }, { "dcount", 0 }, { "clip", 2 }, { "rgain", 1000 }, { "lowcut", 180 }, { "drive", 7 } });
    V ("Fat Rat (Silizium)", BlockType::Drive, { { "mode", 6 }, { "diode", 0 }, { "clip", 1 }, { "rgain", 100 }, { "rseries", 1.0f }, { "lowcut", 60 }, { "drive", 6 }, { "fat", 0 } });
    V ("Fat Rat (MOSFET/Ge, Fat)", BlockType::Drive, { { "mode", 6 }, { "diode", 4 }, { "clip", 1 }, { "rgain", 100 }, { "rseries", 1.0f }, { "lowcut", 60 }, { "drive", 6 }, { "fat", 1 } });
    V ("Metal Zone (MT-2-Art)", BlockType::MetalZone);
    V ("Modern Lila (G3-Art)", BlockType::ModernPre, { { "model", 0 } });
    V ("Modern Rot (G4-Art)", BlockType::ModernPre, { { "model", 1 }, { "gain", 6.5f } });
    V ("Pedal-Werkstatt (eigener Verzerrer)", BlockType::PedalLab);
    V ("Fuzz Vintage (Ge)", BlockType::Fuzz, { { "ftype", 0 } });
    V ("Fuzz Silizium", BlockType::Fuzz, { { "ftype", 1 } });
    V ("Sustain Fuzz (Muff-Art)", BlockType::Fuzz, { { "ftype", 2 }, { "lowcut", 40 } });
    V ("Octave Fuzz", BlockType::Fuzz, { { "ftype", 3 } });

    V ("Studio-Finish: Clean (fertig gemischt)", BlockType::StudioFinish, { { "style", 0 } });
    V ("Studio-Finish: Crunch (Rock-Mix)", BlockType::StudioFinish, { { "style", 1 }, { "glue", 6 }, { "loud", 6 } });
    V ("Studio-Finish: Lead (Mix)", BlockType::StudioFinish, { { "style", 2 }, { "presence", 6 }, { "glue", 5 } });
    V ("Studio-Finish: nur 50 % (Dry/Wet)", BlockType::StudioFinish, { { "mix", 50 }, { "style", 0 } });
    V ("Bass: Kompressor (Finger/Slap)", BlockType::Compressor, { { "ctype", 0 }, { "thresh", -26 }, { "ratio", 4 }, { "attack", 15 }, { "release", 220 }, { "makeup", 5 } });
    V ("Bass: Overdrive mit Clean-Mix", BlockType::Drive, { { "mode", 2 }, { "drive", 6 }, { "lowcut", 60 }, { "mix", 45 }, { "tone", 5.5f } });
    V ("Bass: Fuzz mit Clean-Mix (Fat Rat)", BlockType::Drive, { { "mode", 6 }, { "drive", 6 }, { "lowcut", 80 }, { "mix", 40 }, { "fat", 1 } });
    V ("Bass: Hüllkurvenfilter (Envelope)", BlockType::Wah, { { "ctrl", 2 }, { "fmin", 250 }, { "fmax", 1800 }, { "q", 7 }, { "sens", 6 }, { "wtype", 2 } });
    V ("Bass: Octaver (-1 Okt.)", BlockType::Pitch, { { "pmode", 0 }, { "dry", 0 }, { "lvl1", -2 }, { "lvl2", -60 }, { "tone", 3000 } });
    V ("Bass: Chorus", BlockType::Chorus, { { "cmode", 0 }, { "rate", 0.6f }, { "depth", 4 }, { "tone", 6000 }, { "mix", 40 } });
    V ("NAM Pedal", BlockType::NamPedal);
    V ("NAM Amp", BlockType::NamAmp);
    V ("NAM Cab / Full Rig", BlockType::NamCab);
    V ("NAM Regler-Set (mehrere Modelle, ein Regler)", BlockType::NamSet);

    V ("Wah (Expression 1)", BlockType::Wah, { { "ctrl", 0 } });
    V ("Auto-Wah", BlockType::Wah, { { "ctrl", 2 }, { "q", 4 } });
    V ("Parametrischer EQ", BlockType::ParamEQ);
    V ("Grafik-EQ", BlockType::GraphicEQ);
    V ("Pickup: Humbucker", BlockType::Pickup, { { "induct", 4.4f }, { "resist", 8.2f }, { "pucap", 150 } });
    V ("Pickup: Single Coil", BlockType::Pickup, { { "induct", 2.5f }, { "resist", 6.0f }, { "pucap", 90 }, { "potval", 0 } });
    V ("Pickup: P90", BlockType::Pickup, { { "induct", 7.0f }, { "resist", 8.0f }, { "pucap", 120 } });
    V ("Pickup: Vintage-Humbucker (PAF)", BlockType::Pickup, { { "induct", 4.0f }, { "resist", 7.5f }, { "pucap", 110 }, { "tonecap", 1 } });
    V ("Pickup: Hot-Humbucker", BlockType::Pickup, { { "induct", 5.8f }, { "resist", 12.0f }, { "pucap", 150 }, { "potval", 2 } });
    V ("Pickup: Aktiv (gepuffert)", BlockType::Pickup, { { "induct", 3.0f }, { "resist", 8.0f }, { "pucap", 80 }, { "buffer", 1 }, { "load", 3 } });
    V ("Pickup: Bass Split-Coil", BlockType::Pickup, { { "induct", 3.5f }, { "resist", 10.0f }, { "pucap", 200 }, { "potval", 2 } });
    V ("Volume-Pedal", BlockType::Volume);
    V ("IR-Loader (4 Boxen, Mischer)", BlockType::IrLoader);
    V ("IR-Loader Morph (Offen/Zu x Nah/Fern)", BlockType::IrLoader, { { "mode", 1 } });
    V ("Lautsprecher-Band (70 Hz – 6 kHz)", BlockType::SpeakerBand);
    V ("Akustik-Simulator", BlockType::Acoustic);

    V ("Chorus", BlockType::Chorus, { { "cmode", 0 } });
    V ("Vibrato", BlockType::Chorus, { { "cmode", 1 }, { "rate", 5 }, { "depth", 3 }, { "delay", 3 }, { "mix", 100 } });
    V ("Dimension", BlockType::Chorus, { { "cmode", 2 }, { "rate", 0.25f }, { "depth", 3 }, { "mix", 60 } });
    V ("Flanger", BlockType::Flanger);
    V ("Phaser", BlockType::Phaser, { { "pmode", 0 } });
    V ("Uni-Vibe", BlockType::Phaser, { { "pmode", 4 }, { "rate", 1.5f }, { "fb", 15 }, { "center", 900 } });
    V ("Tremolo", BlockType::Tremolo);
    V ("Octaver", BlockType::Pitch, { { "pmode", 0 } });
    V ("Pitch-Shifter", BlockType::Pitch, { { "pmode", 1 }, { "shift1", 12 }, { "lvl1", -3 }, { "lvl2", -60 } });
    V ("Harmonist", BlockType::Pitch, { { "pmode", 2 }, { "lvl1", -4 }, { "lvl2", -60 } });
    V ("Detune / Doppler", BlockType::Pitch, { { "pmode", 3 }, { "lvl1", -4 }, { "lvl2", -4 } });
    V ("Ring-Modulator", BlockType::RingMod);
    V ("Humanizer / Talk-Wah", BlockType::Humanizer);
    V ("Auto-Pan", BlockType::Tremolo, { { "pan", 1 }, { "rate", 1.5f }, { "depth", 70 } });
    V ("Rotary", BlockType::Rotary);

    V ("Digital Delay", BlockType::Delay, { { "dtype", 0 } });
    V ("Analog Delay", BlockType::Delay, { { "dtype", 1 }, { "highcut", 3200 }, { "mod", 3 } });
    V ("Tape Echo", BlockType::Delay, { { "dtype", 2 }, { "highcut", 4500 }, { "mod", 3 }, { "age", 4 } });
    V ("Ping-Pong", BlockType::Delay, { { "dtype", 3 }, { "width", 100 } });
    V ("Slapback", BlockType::Delay, { { "dtype", 2 }, { "time", 110 }, { "fb", 8 }, { "mix", 30 } });
    V ("Reverse Delay", BlockType::Delay, { { "dtype", 4 }, { "time", 600 }, { "fb", 25 }, { "mix", 35 } });

    V ("Hall: Raum", BlockType::Reverb, { { "rtype", 0 }, { "decay", 0.9f }, { "size", 3 } });
    V ("Hall: Halle", BlockType::Reverb, { { "rtype", 1 } });
    V ("Hall: Plate", BlockType::Reverb, { { "rtype", 2 }, { "decay", 2.6f }, { "damp", 9000 } });
    V ("Hall: Spring", BlockType::Reverb, { { "rtype", 3 }, { "decay", 2.0f }, { "mix", 25 }, { "damp", 4500 } });
    V ("Hall: Shimmer", BlockType::Reverb, { { "rtype", 4 }, { "decay", 6.0f }, { "size", 8 }, { "mix", 35 }, { "damp", 9000 }, { "shimmer", 55 } });

    {
        const auto& aw = airwindowsEntries();
        for (size_t i = 0; i < aw.size(); ++i)
            V ((juce::String (aw[i].group) + "/" + airwindowsPrettyName (aw[i].id)).toRawUTF8(), BlockType::Airwindows, { { "fx", (float) i } });
    }
    V ("Externes Plugin (VST3/AU)", BlockType::Plugin);
    V ("Eigener Effekt (.dtmeff)", BlockType::Custom);
}
} // namespace dtm
