#include "UiSettings.h"
#include "LookAndFeel.h"

namespace dtm::UiSettings
{
juce::PropertiesFile& props()
{
    static juce::PropertiesFile pf (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                        .getChildFile ("NAM Player").getChildFile ("oberflaeche.xml"),
                                    []
                                    {
                                        juce::PropertiesFile::Options o;
                                        o.storageFormat = juce::PropertiesFile::storeAsXML;
                                        o.millisecondsBeforeSaving = 300;
                                        return o;
                                    }());
    return pf;
}

const std::vector<ColourSlot>& colourSlots()
{
    static const std::vector<ColourSlot> s = {
        { "c_accent", "Akzent (Knöpfe, Regler)", juce::Colour (0xffff8a3d) },
        { "c_bg",     "Hintergrund",             juce::Colour (0xff0f1114) },
        { "c_text",   "Schrift",                 juce::Colour (0xffe8ebef) },
        { "c_laneA",  "NAM 1 (Spur A)",          juce::Colour (0xffff8a3d) },
        { "c_laneB",  "NAM 2 (Spur B)",          juce::Colour (0xff4c9bef) },
        { "c_laneC",  "NAM 3 (Spur C)",          juce::Colour (0xff5ccf72) },
    };
    return s;
}

juce::Colour getColour (const juce::String& key)
{
    for (const auto& c : colourSlots())
        if (key == c.key)
        {
            const auto v = props().getValue (key);
            return v.isEmpty() ? c.def : juce::Colour::fromString (v);
        }
    return juce::Colours::grey;
}

void setColour (const juce::String& key, juce::Colour c)
{
    props().setValue (key, c.withAlpha (1.0f).toString());
    applyTheme();
}

void resetColours()
{
    for (const auto& c : colourSlots()) props().removeValue (c.key);
    applyTheme();
}

const std::vector<Skin>& builtinSkins()
{
    static const std::vector<Skin> s = {
        { "Titan Orange (Standard)", "ff8a3d", "0f1114", "e8ebef", "ff8a3d", "4c9bef", "5ccf72" },
        { "Studio Blau",             "3b9cff", "0b1220", "e6eefc", "3b9cff", "ff8a3d", "5ccf72" },
        { "Matrix Gruen",            "39e07a", "08110c", "dcf5e6", "39e07a", "4c9bef", "ffcf3d" },
        { "Rot Metal",               "ff3b3b", "120a0b", "f2e6e6", "ff3b3b", "ff9a3d", "4c9bef" },
        { "Violett Nacht",           "b678ff", "100c18", "ece6f7", "b678ff", "4cc9ef", "ff7ab8" },
    };
    return s;
}

void applySkin (const Skin& s)
{
    const char* keys[] = { "c_accent", "c_bg", "c_text", "c_laneA", "c_laneB", "c_laneC" };
    const char* vals[] = { s.accent, s.bg, s.text, s.laneA, s.laneB, s.laneC };
    for (int i = 0; i < 6; ++i) props().setValue (keys[i], juce::Colour::fromString ("ff" + juce::String (vals[i])).toString());
    applyTheme();
}

namespace
{
bool parseColour (const juce::var& v, juce::Colour& out)
{
    auto t = v.toString().trim().trimCharactersAtStart ("#");
    if (t.length() == 6 && t.containsOnly ("0123456789abcdefABCDEF")) { out = juce::Colour::fromString ("ff" + t); return true; }
    if (t.length() == 8 && t.containsOnly ("0123456789abcdefABCDEF")) { out = juce::Colour::fromString (t).withAlpha (1.0f); return true; }
    return false;
}
}

bool loadSkinFile (const juce::File& f, juce::String& error)
{
    const auto j = juce::JSON::parse (f);
    if (! j.isObject()) { error = juce::String::fromUTF8 ("Keine gültige Design-Datei (JSON)"); return false; }
    // Namen wie in der Datei: accent, background, text, laneA, laneB, laneC (auch "bg", "nam1" usw.)
    struct Map { const char* key; std::initializer_list<const char*> names; };
    const Map maps[] = {
        { "c_accent", { "accent", "akzent" } }, { "c_bg", { "background", "bg", "hintergrund" } }, { "c_text", { "text", "schrift" } },
        { "c_laneA", { "laneA", "nam1" } }, { "c_laneB", { "laneB", "nam2" } }, { "c_laneC", { "laneC", "nam3" } },
    };
    int found = 0;
    std::vector<std::pair<const char*, juce::Colour>> vals;
    for (auto& m : maps)
        for (auto n : m.names)
            if (j.hasProperty (n)) { juce::Colour c; if (parseColour (j[n], c)) { vals.emplace_back (m.key, c); ++found; } break; }
    if (found == 0) { error = "Keine Farben gefunden (erwartet: accent, background, text, laneA, laneB, laneC als #RRGGBB)"; return false; }
    for (auto& v : vals) props().setValue (v.first, v.second.withAlpha (1.0f).toString());
    applyTheme();
    return true;
}

bool saveSkinFile (const juce::File& f)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", f.getFileNameWithoutExtension());
    auto hex = [] (const char* key) { return "#" + getColour (key).toDisplayString (false).toLowerCase(); };
    o->setProperty ("accent", hex ("c_accent"));
    o->setProperty ("background", hex ("c_bg"));
    o->setProperty ("text", hex ("c_text"));
    o->setProperty ("laneA", hex ("c_laneA"));
    o->setProperty ("laneB", hex ("c_laneB"));
    o->setProperty ("laneC", hex ("c_laneC"));
    return f.replaceWithText (juce::JSON::toString (juce::var (o)));
}

namespace
{
juce::Colour offset (juce::Colour base, int d)
{
    auto ch = [d] (juce::uint8 v) { return (juce::uint8) juce::jlimit (0, 255, (int) v + d); };
    return juce::Colour (ch (base.getRed()), ch (base.getGreen()), ch (base.getBlue()));
}
}

void applyTheme()
{
    const auto bg = getColour ("c_bg");
    // Abstufungen wie beim Original (0f1114 -> 171a1f usw.)
    Theme::bg = bg;
    Theme::bgDeep = offset (bg, -5);
    Theme::panel = offset (bg, 8);
    Theme::panelHi = offset (bg, 16);
    Theme::panelLo = offset (bg, 4);
    Theme::line = offset (bg, 28);
    Theme::lineHi = offset (bg, 43);
    const auto tx = getColour ("c_text");
    Theme::text = tx;
    Theme::textDim = tx.interpolatedWith (bg, 0.38f);
    Theme::textFaint = tx.interpolatedWith (bg, 0.58f);
    Theme::accent = getColour ("c_accent");
    Theme::laneA = getColour ("c_laneA");
    Theme::laneB = getColour ("c_laneB");
    Theme::laneC = getColour ("c_laneC");
}

double getScale() { return juce::jlimit (0.4, 2.5, props().getDoubleValue ("viewScale", 1.0)); }
void setScale (double s) { props().setValue ("viewScale", s); }

bool splashEnabled() { return props().getBoolValue ("splash", true); }
void setSplashEnabled (bool on) { props().setValue ("splash", on); }
juce::File splashImageFile()
{
    const auto p = props().getValue ("splashImage");
    return p.isEmpty() ? juce::File() : juce::File (p);
}
void setSplashImageFile (const juce::File& f) { props().setValue ("splashImage", f == juce::File() ? juce::String() : f.getFullPathName()); }
}
