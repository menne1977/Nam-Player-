#include "ColourWindow.h"
#include "UiSettings.h"
#include "LookAndFeel.h"

namespace dtm
{
namespace
{
juce::Component::SafePointer<ColourWindow> openWin;

class ColourPanel : public juce::Component, private juce::ChangeListener
{
public:
    explicit ColourPanel (std::function<void()> cb) : onChange (std::move (cb)),
        selector (juce::ColourSelector::showColourAtTop | juce::ColourSelector::editableColour
                  | juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace)
    {
        const auto& slots = UiSettings::colourSlots();
        for (int i = 0; i < (int) slots.size(); ++i)
        {
            auto* b = targets.add (new juce::TextButton (juce::String::fromUTF8 (slots[(size_t) i].name)));
            b->setClickingTogglesState (true);
            b->setRadioGroupId (77);
            b->onClick = [this, i] { select (i); };
            addAndMakeVisible (b);
        }
        const std::pair<const char*, juce::uint32> presets[] = {
            { "Orange", 0xffff8a3d }, { "Blau", 0xff3aa0ff }, { "Cyan", 0xff35d0c8 }, { juce::CharPointer_UTF8 ("Grün"), 0xff4ade80 },
            { "Rot", 0xffef4444 }, { "Pink", 0xffe056b5 }, { "Lila", 0xffa078ef }, { "Gold", 0xffe9c83d },
            { juce::CharPointer_UTF8 ("Weiß"), 0xffe8ebef }, { "Schwarz", 0xff0f1114 }, { "Dunkelblau", 0xff0c1424 }, { "Dunkelrot", 0xff1a0d0f } };
        for (auto& [name, argb] : presets)
        {
            auto* b = swatches.add (new juce::TextButton (juce::String::fromUTF8 (name)));
            const juce::Colour col (argb);
            b->setColour (juce::TextButton::buttonColourId, col);
            b->setColour (juce::TextButton::textColourOffId, col.getPerceivedBrightness() > 0.5f ? juce::Colours::black : juce::Colours::white);
            b->onClick = [this, col] { selector.setCurrentColour (col, juce::sendNotification); };
            addAndMakeVisible (b);
        }
        reset.setButtonText (juce::String::fromUTF8 ("Alle Farben zurücksetzen"));
        reset.onClick = [this] { UiSettings::resetColours(); select (current); if (onChange) onChange(); };
        addAndMakeVisible (reset);
        hint.setText (juce::String::fromUTF8 ("Links wählen, was gefärbt wird. Rechts mit den R-, G-, B-Reglern oder im Farbfeld einstellen.\n"
                                              "Ein paar Beschriftungen übernehmen die neue Farbe erst nach einem Neustart."), juce::dontSendNotification);
        hint.setFont (Fonts::body (13.0f));
        addAndMakeVisible (hint);
        selector.addChangeListener (this);
        addAndMakeVisible (selector);
        targets[0]->setToggleState (true, juce::dontSendNotification);
        select (0);
        setSize (760, 520);
    }
    ~ColourPanel() override { selector.removeChangeListener (this); }

    void paint (juce::Graphics& g) override { g.fillAll (Theme::bg); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        hint.setBounds (r.removeFromBottom (40));
        auto left = r.removeFromLeft (230);
        for (auto* b : targets) { b->setBounds (left.removeFromTop (34).reduced (0, 2)); }
        left.removeFromTop (12);
        reset.setBounds (left.removeFromBottom (34).reduced (0, 2));
        r.removeFromLeft (12);
        auto sw = r.removeFromBottom (68);
        const int cols = 6, w = sw.getWidth() / cols;
        for (int i = 0; i < swatches.size(); ++i)
            swatches[i]->setBounds (sw.getX() + (i % cols) * w, sw.getY() + (i / cols) * 34, w - 4, 30);
        selector.setBounds (r.reduced (0, 4));
    }

private:
    void select (int i)
    {
        current = i;
        settingUp = true;
        selector.setCurrentColour (UiSettings::getColour (UiSettings::colourSlots()[(size_t) i].key), juce::dontSendNotification);
        settingUp = false;
    }
    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (settingUp) return;
        UiSettings::setColour (UiSettings::colourSlots()[(size_t) current].key, selector.getCurrentColour());
        if (onChange) onChange();
    }

    std::function<void()> onChange;
    juce::ColourSelector selector;
    juce::OwnedArray<juce::TextButton> targets, swatches;
    juce::TextButton reset;
    juce::Label hint;
    int current = 0;
    bool settingUp = false;
};
}

ColourWindow::ColourWindow (std::function<void()> onChange)
    : juce::DocumentWindow (juce::String::fromUTF8 ("NAM Player – Farben (RGB)"), Theme::bg, juce::DocumentWindow::closeButton)
{
    setUsingNativeTitleBar (true);
    setContentOwned (new ColourPanel (std::move (onChange)), true);
    setResizable (true, false);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);
    toFront (true);
}

void ColourWindow::show (std::function<void()> onChange)
{
    if (openWin != nullptr) { openWin->toFront (true); return; }
    openWin = new ColourWindow (std::move (onChange));
}
}
