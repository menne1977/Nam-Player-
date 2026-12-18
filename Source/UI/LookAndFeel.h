#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
namespace Theme
{
    // Farben sind veraenderbar (Einstellung "Farben (RGB)"), siehe UiSettings::applyTheme()
    inline juce::Colour bg        { 0xff0f1114 };
    inline juce::Colour bgDeep    { 0xff0a0b0d };
    inline juce::Colour panel     { 0xff171a1f };
    inline juce::Colour panelHi   { 0xff1f242a };
    inline juce::Colour panelLo   { 0xff13161a };
    inline juce::Colour line      { 0xff2b3139 };
    inline juce::Colour lineHi    { 0xff3a424c };
    inline juce::Colour text      { 0xffe8ebef };
    inline juce::Colour textDim   { 0xff9aa3ad };
    inline juce::Colour textFaint { 0xff66707b };
    inline juce::Colour accent    { 0xffff8a3d };
    inline juce::Colour good      { 0xff4ade80 };
    inline juce::Colour warn      { 0xfffbbf24 };
    inline juce::Colour bad       { 0xffef4444 };
    inline juce::Colour laneA     { 0xffff8a3d };
    inline juce::Colour laneB     { 0xff4c9bef };
    inline juce::Colour laneC     { 0xff5ccf72 };
}

// Grafiken eines Designs (.dtmskin mit Bildern). Leer = normale Zeichnung.
namespace SkinImages
{
    inline juce::Image background;   // ganzes Fenster, 1280 x 920
    inline juce::Image header;       // Kopfleiste, 1280 x 64
    inline juce::Image chain;        // Signalkette, 1280 x 230
    inline juce::Image panel;        // Bedienfeld unten, 1280 x 596
    inline juce::Image knob;         // Drehregler-Kappe, quadratisch, Zeiger nach oben (wird gedreht)
    inline juce::Image logo;         // Logo links in der Kopfleiste, ca. 380 x 110
    inline float panelOpacity = 0.80f;   // wie stark die Flaechen ueber dem Bild abgedunkelt werden
    inline bool any() { return background.isValid() || header.isValid() || chain.isValid() || panel.isValid() || knob.isValid() || logo.isValid(); }
}

// Zeichnet das Bild "img" (oder sonst das Hintergrundbild) passend zur Lage von "c" im 1280 x 920 grossen Fenster.
// Rueckgabe: true, wenn ein Bild gezeichnet wurde.
bool drawSkinArea (juce::Graphics& g, juce::Component& c, const juce::Image& specific);

namespace Fonts
{
    juce::Font title (float h);    // Barlow Condensed Bold
    juce::Font label (float h);    // Barlow Condensed SemiBold
    juce::Font body (float h);     // Barlow Regular
    juce::Font bodyBold (float h); // Barlow SemiBold
}

class TitanLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TitanLookAndFeel();
    void applyColours();   // nach einer Farbaenderung erneut aufrufen

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawDocumentWindowTitleBar (juce::DocumentWindow&, juce::Graphics&, int w, int h, int titleSpaceX, int titleSpaceW,
                                     const juce::Image* icon, bool drawTitleTextOnLeft) override;

    juce::Typeface::Ptr condensedSemi, condensedBold, regular, semibold;
};

// Farbe des Reglerrings pro Komponente (Property "accent")
inline juce::Colour accentOf (const juce::Component& c, juce::Colour fallback = Theme::accent)
{
    if (auto* v = c.getProperties().getVarPointer ("accent")) return juce::Colour ((juce::uint32) (juce::int64) *v);
    return fallback;
}
} // namespace dtm
