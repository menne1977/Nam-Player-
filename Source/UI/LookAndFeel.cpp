#include "LookAndFeel.h"
#include "BinaryData.h"
#include "UiSettings.h"

namespace dtm
{
namespace
{
struct Faces
{
    juce::Typeface::Ptr condSemi, condBold, reg, semi;
    Faces()
    {
        condSemi = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        condBold = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize);
        reg = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowRegular_ttf, BinaryData::BarlowRegular_ttfSize);
        semi = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiBold_ttf, BinaryData::BarlowSemiBold_ttfSize);
    }
    static Faces& get() { static Faces f; return f; }
};

juce::Font make (juce::Typeface::Ptr t, float h)
{
    return juce::Font (juce::FontOptions (t).withHeight (h));
}
} // namespace

juce::Font Fonts::title (float h) { return make (Faces::get().condBold, h); }
juce::Font Fonts::label (float h) { return make (Faces::get().condSemi, h); }
juce::Font Fonts::body (float h) { return make (Faces::get().reg, h); }
juce::Font Fonts::bodyBold (float h) { return make (Faces::get().semi, h); }

TitanLookAndFeel::TitanLookAndFeel()
{
    using namespace juce;
    condensedSemi = Faces::get().condSemi;
    condensedBold = Faces::get().condBold;
    regular = Faces::get().reg;
    semibold = Faces::get().semi;
    UiSettings::applyTheme();
    UiSettings::loadSkinImages();   // Bilder des zuletzt geladenen Designs
    applyColours();
}

void TitanLookAndFeel::applyColours()
{
    using namespace juce;
    auto scheme = LookAndFeel_V4::ColourScheme (
        Theme::panel, Theme::bg, Theme::panelHi, Theme::line, Theme::text, Theme::panelHi,
        Theme::text, Theme::accent, Theme::text);
    setColourScheme (scheme);

    setColour (ResizableWindow::backgroundColourId, Theme::bg);
    setColour (DocumentWindow::textColourId, Theme::text);
    setColour (TextButton::buttonColourId, Theme::panelHi);
    setColour (TextButton::buttonOnColourId, Theme::accent);
    setColour (TextButton::textColourOffId, Theme::text);
    setColour (TextButton::textColourOnId, Colours::black);
    setColour (ToggleButton::textColourId, Theme::text);
    setColour (ToggleButton::tickColourId, Theme::accent);
    setColour (ToggleButton::tickDisabledColourId, Theme::textFaint);
    setColour (ComboBox::backgroundColourId, Theme::panelLo);
    setColour (ComboBox::textColourId, Theme::text);
    setColour (ComboBox::outlineColourId, Theme::line);
    setColour (ComboBox::arrowColourId, Theme::textDim);
    setColour (ComboBox::buttonColourId, Theme::panelHi);
    setColour (ComboBox::focusedOutlineColourId, Theme::accent);
    setColour (PopupMenu::backgroundColourId, Theme::panel);
    setColour (PopupMenu::textColourId, Theme::text);
    setColour (PopupMenu::headerTextColourId, Theme::textDim);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.85f));
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (Label::textColourId, Theme::text);
    setColour (Label::backgroundColourId, Colours::transparentBlack);
    setColour (Label::outlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, Theme::panelLo);
    setColour (TextEditor::textColourId, Theme::text);
    setColour (TextEditor::outlineColourId, Theme::line);
    setColour (TextEditor::focusedOutlineColourId, Theme::accent);
    setColour (TextEditor::highlightColourId, Theme::accent.withAlpha (0.4f));
    setColour (TextEditor::highlightedTextColourId, Theme::text);
    setColour (CaretComponent::caretColourId, Theme::accent);
    setColour (Slider::thumbColourId, Theme::accent);
    setColour (Slider::trackColourId, Theme::accent);
    setColour (Slider::backgroundColourId, Theme::panelLo);
    setColour (Slider::rotarySliderFillColourId, Theme::accent);
    setColour (Slider::rotarySliderOutlineColourId, Theme::line);
    setColour (Slider::textBoxTextColourId, Theme::text);
    setColour (Slider::textBoxBackgroundColourId, Theme::panelLo);
    setColour (Slider::textBoxOutlineColourId, Theme::line);
    setColour (Slider::textBoxHighlightColourId, Theme::accent.withAlpha (0.4f));
    setColour (ScrollBar::thumbColourId, Theme::lineHi);
    setColour (ListBox::backgroundColourId, Theme::panelLo);
    setColour (ListBox::textColourId, Theme::text);
    setColour (ListBox::outlineColourId, Theme::line);
    setColour (TooltipWindow::backgroundColourId, Theme::panelHi);
    setColour (TooltipWindow::textColourId, Theme::text);
    setColour (TooltipWindow::outlineColourId, Theme::lineHi);
    setColour (AlertWindow::backgroundColourId, Theme::panel);
    setColour (AlertWindow::textColourId, Theme::text);
    setColour (AlertWindow::outlineColourId, Theme::lineHi);
    setColour (GroupComponent::outlineColourId, Theme::line);
    setColour (GroupComponent::textColourId, Theme::textDim);
    setColour (TabbedButtonBar::tabTextColourId, Theme::textDim);
    setColour (TabbedButtonBar::frontTextColourId, Theme::text);
    setColour (TableHeaderComponent::backgroundColourId, Theme::panelHi);
    setColour (TableHeaderComponent::textColourId, Theme::text);
    setColour (HyperlinkButton::textColourId, Theme::accent);
    setColour (DirectoryContentsDisplayComponent::highlightColourId, Theme::accent.withAlpha (0.5f));
    setColour (DirectoryContentsDisplayComponent::textColourId, Theme::text);
    setColour (FileChooserDialogBox::titleTextColourId, Theme::text);
    setColour (FileBrowserComponent::currentPathBoxBackgroundColourId, Theme::panelLo);
    setColour (FileBrowserComponent::currentPathBoxTextColourId, Theme::text);
    setColour (FileBrowserComponent::currentPathBoxArrowColourId, Theme::textDim);
    setColour (FileBrowserComponent::filenameBoxBackgroundColourId, Theme::panelLo);
    setColour (FileBrowserComponent::filenameBoxTextColourId, Theme::text);
    setColour (DrawableButton::textColourId, Theme::text);
}

juce::Typeface::Ptr TitanLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    // Standardschrift der App: Barlow
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return f.isBold() ? semibold : regular;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

// ------------------------------------------------------------------ Drehregler
bool drawSkinArea (juce::Graphics& g, juce::Component& c, const juce::Image& specific)
{
    if (specific.isValid())
    {
        g.drawImage (specific, c.getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
        return true;
    }
    if (! SkinImages::background.isValid()) return false;
    // Lage im Hauptfenster (Komponente mit Eigenschaft "skinRoot", 1280 x 920) bestimmen
    juce::Point<int> pos;
    juce::Component* p = &c;
    while (p != nullptr && ! p->getProperties().contains ("skinRoot"))
    {
        pos += p->getPosition();
        p = p->getParentComponent();
    }
    if (p == nullptr) return false;
    g.drawImage (SkinImages::background, juce::Rectangle<float> (1280.0f, 920.0f).translated ((float) -pos.x, (float) -pos.y),
                 juce::RectanglePlacement::fillDestination);
    return true;
}

void TitanLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    using namespace juce;
    const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float r = jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const auto acc = accentOf (s);
    const bool enabled = s.isEnabled();
    const float angle = start + pos * (end - start);

    // Skala (Punkte)
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        const float rr = r * 0.98f;
        const auto p = c + Point<float> (std::sin (a), -std::cos (a)) * rr;
        g.setColour (i == 0 || i == 10 || i == 5 ? Theme::textFaint : Theme::line);
        g.fillEllipse (Rectangle<float> (2.2f, 2.2f).withCentre (p));
    }

    // Spur
    const float arcR = r * 0.86f, thick = jmax (2.5f, r * 0.085f);
    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (Theme::bgDeep);
    g.strokePath (track, PathStrokeType (thick + 1.5f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Theme::line);
    g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (start + end) * 0.5f : start;
    Path val;
    val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
    const auto vc = enabled ? acc : Theme::textFaint;
    g.setColour (vc.withAlpha (0.25f));
    g.strokePath (val, PathStrokeType (thick * 2.6f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (vc);
    g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    // Knopf
    const float kr = r * 0.66f;
    const auto knob = Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    if (SkinImages::knob.isValid())
    {
        // Regler-Bild aus dem Design: Zeiger zeigt im Bild nach oben, wird um den Reglerwinkel gedreht
        const auto& im = SkinImages::knob;
        const float side = kr * 2.3f;
        const float sc = side / (float) jmax (im.getWidth(), im.getHeight());
        g.saveState();
        g.addTransform (AffineTransform::translation (-im.getWidth() * 0.5f, -im.getHeight() * 0.5f).scaled (sc).rotated (angle).translated (c.x, c.y));
        g.setOpacity (enabled ? 1.0f : 0.5f);
        g.drawImageAt (im, 0, 0);
        g.restoreState();
        if (s.isMouseOverOrDragging() && enabled)
        {
            g.setColour (acc.withAlpha (0.18f));
            g.drawEllipse (knob.expanded (2.0f), 2.0f);
        }
        return;
    }
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (knob.translated (0, kr * 0.12f).expanded (kr * 0.06f));
    ColourGradient grad (Colour (0xff434a53), knob.getX(), knob.getY(), Colour (0xff121417), knob.getRight(), knob.getBottom(), false);
    g.setGradientFill (grad);
    g.fillEllipse (knob);
    // geriffelter Rand
    g.setColour (Colour (0xff0b0c0e));
    g.drawEllipse (knob, 1.2f);
    const auto cap = knob.reduced (kr * 0.18f);
    ColourGradient capG (Colour (0xff2e343b), cap.getX(), cap.getY(), Colour (0xff181b1f), cap.getRight(), cap.getBottom(), false);
    g.setGradientFill (capG);
    g.fillEllipse (cap);
    g.setColour (Colours::white.withAlpha (0.06f));
    g.drawEllipse (cap.reduced (0.5f), 1.0f);

    // Zeiger
    const auto dir = Point<float> (std::sin (angle), -std::cos (angle));
    const auto p1 = c + dir * (kr * 0.25f), p2 = c + dir * (kr * 0.92f);
    g.setColour (enabled ? Colour (0xfff4f5f7) : Theme::textFaint);
    g.drawLine ({ p1, p2 }, jmax (2.0f, r * 0.07f));
    if (s.isMouseOverOrDragging() && enabled)
    {
        g.setColour (acc.withAlpha (0.18f));
        g.drawEllipse (knob.expanded (2.0f), 2.0f);
    }
}

void TitanLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                         juce::Slider::SliderStyle style, juce::Slider& s)
{
    using namespace juce;
    const auto acc = accentOf (s);
    if (style == Slider::LinearVertical)
    {
        auto tr = Rectangle<float> ((float) x + w * 0.5f - 3.0f, (float) y, 6.0f, (float) h);
        g.setColour (Theme::bgDeep);
        g.fillRoundedRectangle (tr, 3.0f);
        auto fill = tr.withTop (pos);
        g.setColour (acc);
        g.fillRoundedRectangle (fill, 3.0f);
        auto thumb = Rectangle<float> ((float) w - 4.0f, 10.0f).withCentre ({ (float) x + w * 0.5f, pos });
        g.setColour (Colour (0xffe9ecef));
        g.fillRoundedRectangle (thumb, 3.0f);
        return;
    }
    auto tr = Rectangle<float> ((float) x, (float) y + h * 0.5f - 3.0f, (float) w, 6.0f);
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (tr, 3.0f);
    g.setColour (acc);
    g.fillRoundedRectangle (tr.withRight (pos), 3.0f);
    g.setColour (Colour (0xffe9ecef));
    g.fillEllipse (Rectangle<float> (14.0f, 14.0f).withCentre ({ pos, (float) y + h * 0.5f }));
}

// ------------------------------------------------------------------ Knoepfe
void TitanLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    using namespace juce;
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto acc = accentOf (b);
    Colour fill = on ? acc : Theme::panelHi;
    if (! on && over) fill = fill.brighter (0.12f);
    if (down) fill = fill.darker (0.15f);
    if (! b.isEnabled()) fill = Theme::panelLo;
    ColourGradient grad (fill.brighter (0.06f), r.getX(), r.getY(), fill.darker (0.12f), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? acc.brighter (0.2f) : (over ? Theme::lineHi : Theme::line));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

juce::Font TitanLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return Fonts::label (juce::jmin (16.0f, (float) h * 0.55f));
}

void TitanLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    g.setFont (getTextButtonFont (b, b.getHeight()));
    auto c = on ? juce::Colour (0xff111111) : Theme::text;
    if (! b.isEnabled()) c = Theme::textFaint;
    g.setColour (c);
    g.drawFittedText (b.getButtonText().toUpperCase(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

void TitanLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    using namespace juce;
    // Kippschalter-Optik
    auto r = b.getLocalBounds().toFloat();
    const auto acc = accentOf (b);
    const float sw = jmin (44.0f, r.getWidth()), sh = jmin (22.0f, r.getHeight());
    auto track = Rectangle<float> (sw, sh).withCentre ({ r.getCentreX(), r.getCentreY() });
    if (b.getButtonText().isNotEmpty())
        track.setX (r.getX() + 2);
    const bool on = b.getToggleState();
    g.setColour (on ? acc.withAlpha (0.9f) : Theme::bgDeep);
    g.fillRoundedRectangle (track, sh * 0.5f);
    g.setColour (over ? Theme::lineHi : Theme::line);
    g.drawRoundedRectangle (track, sh * 0.5f, 1.0f);
    const float d = sh - 6.0f;
    auto thumb = Rectangle<float> (d, d).withCentre ({ on ? track.getRight() - sh * 0.5f : track.getX() + sh * 0.5f, track.getCentreY() });
    g.setColour (on ? Colour (0xff111316) : Colour (0xffcfd5db));
    g.fillEllipse (thumb);
    if (b.getButtonText().isNotEmpty())
    {
        g.setColour (b.isEnabled() ? Theme::text : Theme::textFaint);
        g.setFont (Fonts::label (15.0f));
        g.drawText (b.getButtonText(), r.withLeft (track.getRight() + 8), Justification::centredLeft);
    }
}

// ------------------------------------------------------------------ Auswahlfelder & Menues
void TitanLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Theme::panelLo);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.hasKeyboardFocus (false) || box.isMouseOver (true) ? Theme::lineHi : Theme::line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    Path p;
    p.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (accentOf (box, Theme::textDim));
    g.fillPath (p);
}

juce::Font TitanLookAndFeel::getComboBoxFont (juce::ComboBox& b) { return Fonts::bodyBold (juce::jmin (15.0f, (float) b.getHeight() * 0.55f)); }

void TitanLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (8, 1, box.getWidth() - 28, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
}

juce::Font TitanLookAndFeel::getPopupMenuFont() { return Fonts::body (16.0f); }

void TitanLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (Theme::panel);
    g.setColour (Theme::lineHi);
    g.drawRect (0, 0, w, h, 1);
}

void TitanLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                                          bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcut,
                                          const juce::Drawable* icon, const juce::Colour* textColour)
{
    using namespace juce;
    if (isSeparator)
    {
        g.setColour (Theme::line);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (3, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (Theme::accent.withAlpha (0.9f));
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
    }
    auto tc = textColour != nullptr ? *textColour : Theme::text;
    if (isHighlighted && isActive) tc = Colours::black;
    if (! isActive) tc = Theme::textFaint;
    g.setColour (tc);
    g.setFont (getPopupMenuFont());
    auto tr = r.withTrimmedLeft (26).withTrimmedRight (20);
    if (isTicked)
    {
        Path tick;
        tick.startNewSubPath ((float) r.getX() + 8, (float) r.getCentreY());
        tick.lineTo ((float) r.getX() + 12, (float) r.getCentreY() + 4);
        tick.lineTo ((float) r.getX() + 19, (float) r.getCentreY() - 5);
        g.strokePath (tick, PathStrokeType (2.0f));
    }
    if (icon != nullptr) icon->drawWithin (g, Rectangle<float> ((float) r.getX() + 4, (float) r.getY() + 3, 16, (float) r.getHeight() - 6), RectanglePlacement::centred, 1.0f);
    g.drawFittedText (text, tr, Justification::centredLeft, 1);
    if (shortcut.isNotEmpty())
    {
        g.setColour (tc.withAlpha (0.6f));
        g.drawText (shortcut, tr, Justification::centredRight);
    }
    if (hasSubMenu)
    {
        const float ax = (float) r.getRight() - 10, ay = (float) r.getCentreY();
        Path p;
        p.addTriangle (ax - 3, ay - 5, ax - 3, ay + 5, ax + 3, ay);
        g.fillPath (p);
    }
}

void TitanLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& text)
{
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label (14.0f));
    g.drawText (text.toUpperCase(), area.reduced (10, 0), juce::Justification::bottomLeft);
}

juce::Font TitanLookAndFeel::getLabelFont (juce::Label& l)
{
    return Fonts::body (l.getFont().getHeight());
}

void TitanLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int ts, int tsz, bool over, bool)
{
    auto thumb = vertical ? juce::Rectangle<int> (x + 2, ts, w - 4, tsz) : juce::Rectangle<int> (ts, y + 2, tsz, h - 4);
    g.setColour (over ? Theme::lineHi.brighter (0.2f) : Theme::lineHi);
    g.fillRoundedRectangle (thumb.toFloat(), 3.0f);
}

void TitanLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (Theme::panelHi);
    g.setColour (Theme::lineHi);
    g.drawRect (0, 0, w, h);
    g.setColour (Theme::text);
    g.setFont (Fonts::body (14.0f));
    g.drawFittedText (text, juce::Rectangle<int> (w, h).reduced (8, 4), juce::Justification::centredLeft, 4);
}

juce::Rectangle<int> TitanLookAndFeel::getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const int w = juce::jmin (360, juce::GlyphArrangement::getStringWidthInt (Fonts::body (14.0f), tip) + 20);
    const int lines = 1 + juce::GlyphArrangement::getStringWidthInt (Fonts::body (14.0f), tip) / 340;
    const int h = 10 + lines * 18;
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                 pos.y > parent.getCentreY() ? pos.y - (h + 12) : pos.y + 18, w, h).constrainedWithin (parent);
}

void TitanLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (Theme::panelLo);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5.0f);
}

void TitanLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    g.setColour (t.hasKeyboardFocus (true) ? Theme::accent : Theme::line);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f, 1.0f);
}

void TitanLookAndFeel::drawDocumentWindowTitleBar (juce::DocumentWindow& win, juce::Graphics& g, int w, int h, int tx, int tw, const juce::Image*, bool)
{
    juce::ignoreUnused (tx, tw);
    g.fillAll (Theme::panel);
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label ((float) h * 0.62f));
    g.drawText (win.getName().toUpperCase(), 0, 0, w, h, juce::Justification::centred, true);
    g.setColour (Theme::line);
    g.fillRect (0, h - 1, w, 1);
}
} // namespace dtm
