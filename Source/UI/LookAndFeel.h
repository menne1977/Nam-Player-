#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
namespace Theme
{
    const juce::Colour bg        { 0xff0f1114 };
    const juce::Colour bgDeep    { 0xff0a0b0d };
    const juce::Colour panel     { 0xff171a1f };
    const juce::Colour panelHi   { 0xff1f242a };
    const juce::Colour panelLo   { 0xff13161a };
    const juce::Colour line      { 0xff2b3139 };
    const juce::Colour lineHi    { 0xff3a424c };
    const juce::Colour text      { 0xffe8ebef };
    const juce::Colour textDim   { 0xff9aa3ad };
    const juce::Colour textFaint { 0xff66707b };
    const juce::Colour accent    { 0xffff8a3d };
    const juce::Colour good      { 0xff4ade80 };
    const juce::Colour warn      { 0xfffbbf24 };
    const juce::Colour bad       { 0xffef4444 };
}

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
