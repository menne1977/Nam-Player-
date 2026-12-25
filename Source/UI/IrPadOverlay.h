#pragma once
#include "Overlays.h"
#include "../DSP/IrBank.h"

namespace dtm
{
// Vier-Ecken-Feld: die vier Boxen (IRs) liegen in den Ecken, ein Punkt mischt sie stufenlos.
// Leere und ausgeschaltete Boxen zaehlen nicht mit. Gehoert zum IR-Loader-Block oder zu einer Split-Spur.
class IrPadOverlay : public Overlay, private juce::Timer
{
public:
    struct Target
    {
        juce::String title;
        juce::Colour colour;
        juce::File folder;                                                     // Startordner beim Laden
        std::function<IrBank*()> bank;                                         // nullptr = Baustein gibt es nicht mehr
        std::function<juce::RangedAudioParameter* (int)> param;                // Index siehe IrBank::P
        std::function<bool (int, const juce::File&, juce::String&)> load;
        std::function<void (int)> clear;
    };

    IrPadOverlay() : Overlay (1000, 640)
    {
        using namespace juce;
        addAndMakeVisible (onButton);
        onButton.setButtonText (String::fromUTF8 ("Vier-Ecken-Mischung an"));
        onButton.setTooltip (String::fromUTF8 ("An: der Punkt im Feld mischt die Boxen. Aus: alle Boxen laufen parallel wie im Mischer."));
        onButton.onClick = [this] { set (IrBank::pMode, onButton.getToggleState() ? 1.0f : 0.0f); repaint(); };
        addAndMakeVisible (centre);
        centre.setButtonText ("Punkt in die Mitte");
        centre.setTooltip (String::fromUTF8 ("Alle eingeschalteten Boxen gleich stark"));
        centre.onClick = [this] { movePuck (0.5f, 0.5f); };
        addAndMakeVisible (close);
        close.setButtonText (String::fromUTF8 ("Schließen"));
        close.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (message);
        message.setFont (Fonts::body (13.5f));
        message.setJustificationType (Justification::centredLeft);

        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            auto& c = cards[(size_t) i];
            c.active.setButtonText ("aktiv");
            c.active.setTooltip (String::fromUTF8 ("Diese Box mitmischen oder stumm schalten (zum Vergleichen)"));
            c.active.onClick = [this, i] { setActive (i, cards[(size_t) i].active.getToggleState()); };
            c.load.setButtonText (String::fromUTF8 ("Laden …"));
            c.load.setTooltip (String::fromUTF8 ("Impulsantwort für diese Ecke laden"));
            c.load.onClick = [this, i] { choose (i); };
            c.prev.setButtonText ("<");
            c.next.setButtonText (">");
            c.prev.setTooltip (String::fromUTF8 ("Vorherige Box aus demselben Ordner"));
            c.next.setTooltip (String::fromUTF8 ("Nächste Box aus demselben Ordner"));
            c.prev.onClick = [this, i] { step (i, -1); };
            c.next.onClick = [this, i] { step (i, 1); };
            c.clear.setButtonText ("X");
            c.clear.setTooltip ("Box entfernen");
            c.clear.onClick = [this, i] { target.clear (i); update(); };
            c.only.setButtonText ("Nur diese Box");
            c.only.setTooltip (String::fromUTF8 ("Setzt den Punkt ganz in diese Ecke"));
            c.only.onClick = [this, i] { movePuck ((i & 1) ? 1.0f : 0.0f, (i & 2) ? 1.0f : 0.0f); };
            c.level.setSliderStyle (Slider::LinearHorizontal);
            c.level.setTextBoxStyle (Slider::TextBoxRight, false, 62, 22);
            c.level.setTooltip (String::fromUTF8 ("Lautstärke dieser Box, zum Angleichen (Doppelklick = 0 dB)"));
            for (auto* k : std::initializer_list<Component*> { &c.active, &c.load, &c.prev, &c.next, &c.clear, &c.only, &c.level }) addAndMakeVisible (k);
        }
    }

    void open (Target t)
    {
        target = std::move (t);
        title = target.title;
        saved.fill (0.0f);
        message.setText ({}, juce::dontSendNotification);
        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            auto& c = cards[(size_t) i];
            c.attach = std::make_unique<juce::SliderParameterAttachment> (*target.param (IrBank::lvlIndex (i)), c.level);
            c.level.textFromValueFunction = [i] (double v) { const float r = spec (IrBank::lvlIndex (i)).toReal ((float) v); return r <= -59.5f ? juce::String ("aus") : juce::String (r, 1) + " dB"; };
            c.level.valueFromTextFunction = [i] (const juce::String& s) { return (double) spec (IrBank::lvlIndex (i)).toNorm (s.replaceCharacter (',', '.').getFloatValue()); };
            c.level.setDoubleClickReturnValue (true, spec (IrBank::lvlIndex (i)).toNorm (0.0f));
            c.level.updateText();
            c.level.getProperties().set ("accent", (juce::int64) target.colour.getARGB());
        }
        update();
        setVisible (true);
        toFront (false);
    }

    void visibilityChanged() override { if (isVisible()) startTimerHz (20); else { stopTimer(); chooser.reset(); } }

    void resized() override
    {
        auto p = panel().reduced (24, 16);
        p.removeFromTop (62);
        auto foot = p.removeFromBottom (36);
        close.setBounds (foot.removeFromRight (130));
        foot.removeFromRight (10);
        centre.setBounds (foot.removeFromRight (180));
        onButton.setBounds (foot.removeFromLeft (230));
        message.setBounds (foot.reduced (8, 0));
        p.removeFromBottom (14);
        pad = p.withSizeKeepingCentre (juce::jmin (420, p.getHeight()), p.getHeight());
        const int w = pad.getX() - p.getX() - 18, h = (p.getHeight() - 24) / 2;
        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            auto& c = cards[(size_t) i];
            c.area = { (i & 1) ? p.getRight() - w : p.getX(), (i & 2) ? p.getBottom() - h : p.getY(), w, h };
            auto a = c.area.reduced (14, 10);
            c.active.setBounds (a.removeFromTop (30).removeFromRight (92));
            a.removeFromTop (44);   // Name (wird gemalt)
            auto row = a.removeFromTop (30);
            c.clear.setBounds (row.removeFromRight (34));
            row.removeFromRight (4);
            c.next.setBounds (row.removeFromRight (34));
            c.prev.setBounds (row.removeFromRight (34));
            row.removeFromRight (4);
            c.load.setBounds (row);
            a.removeFromTop (8);
            c.level.setBounds (a.removeFromTop (28));
            a.removeFromTop (8);
            c.only.setBounds (a.removeFromTop (30));
        }
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        Overlay::paint (g);
        auto* bank = target.bank ? target.bank() : nullptr;
        if (bank == nullptr) return;
        const bool on = morphOn();
        g.setColour (Theme::textDim);
        g.setFont (Fonts::body (14.0f));
        g.drawText (String::fromUTF8 ("Punkt ziehen und hören: je näher an einer Ecke, desto mehr von dieser Box."),
                    panel().reduced (24, 0).withTrimmedTop (46).withHeight (22), Justification::centredLeft);

        float w[IrBank::kSlots];
        weights (*bank, w);
        const auto f = pad.toFloat();
        const auto puck = puckPos();

        g.setColour (Theme::bgDeep);
        g.fillRoundedRectangle (f, 12.0f);
        {
            Graphics::ScopedSaveState s (g);
            Path clip; clip.addRoundedRectangle (f, 12.0f);
            g.reduceClipRegion (clip);
            for (int i = 0; i < IrBank::kSlots; ++i)   // Ecken leuchten nach Anteil
            {
                const auto c = corner (i);
                const float a = on ? 0.06f + 0.5f * w[i] : 0.05f;
                g.setGradientFill (ColourGradient (target.colour.withAlpha (usable (*bank, i) ? a : 0.0f), c, target.colour.withAlpha (0.0f), c + Point<float> (f.getWidth() * 0.62f, 0.0f), true));
                g.fillRect (f);
            }
            g.setColour (Theme::line);
            g.drawLine (f.getCentreX(), f.getY(), f.getCentreX(), f.getBottom(), 1.0f);
            g.drawLine (f.getX(), f.getCentreY(), f.getRight(), f.getCentreY(), 1.0f);
            for (int i = 0; i < IrBank::kSlots; ++i)
                if (on && usable (*bank, i))
                {
                    g.setColour (target.colour.withAlpha (0.2f + 0.7f * w[i]));
                    g.drawLine (Line<float> (puck, corner (i)), 1.0f + 4.0f * w[i]);
                }
        }
        g.setColour (Theme::lineHi);
        g.drawRoundedRectangle (f.reduced (0.5f), 12.0f, 1.0f);
        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            const auto r = Rectangle<float> (46.0f, 34.0f).withCentre (corner (i) + Point<float> ((i & 1) ? -34.0f : 34.0f, (i & 2) ? -28.0f : 28.0f));
            g.setColour (usable (*bank, i) ? Theme::text : Theme::textFaint);
            g.setFont (Fonts::title (26.0f));
            g.drawText (String (i + 1), r, Justification::centred);
        }
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (Rectangle<float> (34.0f, 34.0f).withCentre (puck.translated (0.0f, 2.0f)));
        g.setColour (on ? target.colour : Theme::textFaint);
        g.fillEllipse (Rectangle<float> (28.0f, 28.0f).withCentre (puck));
        g.setColour (Theme::text);
        g.drawEllipse (Rectangle<float> (28.0f, 28.0f).withCentre (puck), 2.0f);

        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            const auto& c = cards[(size_t) i];
            const bool use = usable (*bank, i);
            const auto a = c.area.toFloat();
            g.setColour (Theme::panelLo);
            g.fillRoundedRectangle (a, 10.0f);
            g.setColour (use ? target.colour.withAlpha (on ? 0.35f + 0.65f * w[i] : 0.5f) : Theme::line);
            g.drawRoundedRectangle (a.reduced (0.75f), 10.0f, 1.5f);
            auto t = c.area.reduced (14, 10);
            auto head = t.removeFromTop (30);
            g.setColour (use ? Theme::text : Theme::textFaint);
            g.setFont (Fonts::title (22.0f));
            g.drawText ("BOX " + String (i + 1) + (use && on ? "   " + String (roundToInt (100.0f * w[i])) + " %" : String()), head, Justification::centredLeft);
            const auto n = bank->getName (i);
            g.setColour (n.isEmpty() ? Theme::textFaint : Theme::textDim);
            g.setFont (Fonts::body (13.5f));
            g.drawFittedText (n.isEmpty() ? String ("leer") : n, t.removeFromTop (38), Justification::centredLeft, 2, 0.9f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragging = pad.contains (e.getPosition()) && target.bank && target.bank() != nullptr;
        if (! dragging) { Overlay::mouseDown (e); return; }
        for (int i : { (int) IrBank::pOpenClosed, (int) IrBank::pNearFar }) target.param (i)->beginChangeGesture();
        dragTo (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (dragging) dragTo (e.position); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (! dragging) return;
        dragging = false;
        for (int i : { (int) IrBank::pOpenClosed, (int) IrBank::pNearFar }) target.param (i)->endChangeGesture();
    }

private:
    struct Card
    {
        juce::ToggleButton active;
        juce::TextButton load, prev, next, clear, only;
        juce::Slider level;
        std::unique_ptr<juce::SliderParameterAttachment> attach;
        juce::Rectangle<int> area;
    };

    static const ParamSpec& spec (int p) { return BlockRegistry::get().info (BlockType::IrLoader).params[(size_t) p]; }
    float real (int p) const { return spec (p).toReal (target.param (p)->getValue()); }
    void set (int p, float v) { target.param (p)->beginChangeGesture(); target.param (p)->setValueNotifyingHost (spec (p).toNorm (v)); target.param (p)->endChangeGesture(); }
    bool morphOn() const { return real (IrBank::pMode) >= 0.5f; }
    bool usable (const IrBank& b, int i) const { return b.isLoaded (i) && real (IrBank::lvlIndex (i)) > -59.5f; }

    void weights (const IrBank& b, float* w) const
    {
        bool act[IrBank::kSlots];
        for (int i = 0; i < IrBank::kSlots; ++i) act[i] = usable (b, i);
        IrBank::morphWeights (real (IrBank::pOpenClosed), real (IrBank::pNearFar), act, w);
    }

    juce::Rectangle<float> inner() const { return pad.toFloat().reduced (22.0f); }
    juce::Point<float> puckPos() const
    {
        const auto r = inner();
        return { r.getX() + r.getWidth() * (real (IrBank::pOpenClosed) + 100.0f) / 200.0f, r.getY() + r.getHeight() * (real (IrBank::pNearFar) + 100.0f) / 200.0f };
    }
    juce::Point<float> corner (int i) const
    {
        const auto r = pad.toFloat();
        return { (i & 1) ? r.getRight() : r.getX(), (i & 2) ? r.getBottom() : r.getY() };
    }

    void dragTo (juce::Point<float> p)
    {
        if (! morphOn()) set (IrBank::pMode, 1.0f);     // Ziehen schaltet das Feld ein
        const auto r = inner();
        const float x = juce::jlimit (0.0f, 1.0f, (p.x - r.getX()) / r.getWidth()), y = juce::jlimit (0.0f, 1.0f, (p.y - r.getY()) / r.getHeight());
        target.param (IrBank::pOpenClosed)->setValueNotifyingHost (spec (IrBank::pOpenClosed).toNorm (x * 200.0f - 100.0f));
        target.param (IrBank::pNearFar)->setValueNotifyingHost (spec (IrBank::pNearFar).toNorm (y * 200.0f - 100.0f));
        repaint();
    }
    void movePuck (float x, float y)
    {
        if (! morphOn()) set (IrBank::pMode, 1.0f);
        set (IrBank::pOpenClosed, x * 200.0f - 100.0f);
        set (IrBank::pNearFar, y * 200.0f - 100.0f);
        repaint();
    }
    void setActive (int i, bool on)
    {
        const int p = IrBank::lvlIndex (i);
        if (! on) saved[(size_t) i] = real (p) > -59.5f ? real (p) : 0.0f;
        set (p, on ? saved[(size_t) i] : -60.0f);
        repaint();
    }
    void loadInto (int i, const juce::File& f)
    {
        auto* b = target.bank();
        if (b == nullptr) return;
        juce::String err;
        const bool ok = target.load (i, f, err);
        message.setColour (juce::Label::textColourId, ok ? Theme::textDim : Theme::bad);
        message.setText (ok ? "Box " + juce::String (i + 1) + ": " + f.getFileName() : err, juce::dontSendNotification);
        if (ok && real (IrBank::lvlIndex (i)) <= -59.5f) set (IrBank::lvlIndex (i), 0.0f);
        update();
    }
    void choose (int i)
    {
        chooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Impulsantwort für Box ") + juce::String (i + 1), target.folder, IrBank::filePatterns());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, i] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f != juce::File()) loadInto (i, f);
        });
    }
    void step (int i, int dir);

    void update()
    {
        auto* b = target.bank ? target.bank() : nullptr;
        if (b == nullptr) { if (onClose) juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<IrPadOverlay> (this)] { if (safe != nullptr && safe->onClose) safe->onClose(); }); return; }
        onButton.setToggleState (morphOn(), juce::dontSendNotification);
        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            auto& c = cards[(size_t) i];
            const bool l = b->isLoaded (i);
            c.active.setToggleState (usable (*b, i), juce::dontSendNotification);
            for (auto* k : std::initializer_list<juce::Component*> { &c.active, &c.clear, &c.only, &c.level }) k->setEnabled (l);
        }
        repaint();
    }
    void timerCallback() override { update(); }

    Target target;
    std::array<Card, IrBank::kSlots> cards;
    std::array<float, IrBank::kSlots> saved {};
    juce::ToggleButton onButton;
    juce::TextButton centre, close;
    juce::Label message;
    juce::Rectangle<int> pad;
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragging = false;
};
} // namespace dtm

#include "FileStep.h"
inline void dtm::IrPadOverlay::step (int i, int dir)
{
    auto* b = target.bank();
    if (b == nullptr) return;
    const auto f = stepFile (b->getFile (i), target.folder, IrBank::filePatterns (true), dir);
    if (f == juce::File()) { message.setText (juce::String::fromUTF8 ("Keine IR-Dateien in diesem Ordner"), juce::dontSendNotification); return; }
    loadInto (i, f);
}
