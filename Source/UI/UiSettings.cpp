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
