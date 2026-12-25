#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "BlockEditor.h"
#include "LookAndFeel.h"
#include "SplitPatchBay.h"

namespace dtm
{
// Oberflaeche des Split-Rack: oben Schalter, Position und eine Skizze der Verdrahtung,
// darunter drei Spalten (Spur A, B, C) mit NAM-Modell, Verdrahtung, Mixer und IR-Loader (4 Boxen).
class SplitPanel : public juce::Component, private juce::Timer
{
public:
    explicit SplitPanel (TitanProcessor& p);
    ~SplitPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                       // Namen/Status aktualisieren
    void visibilityChanged() override;
    std::function<void (IrPadOverlay::Target)> onOpenIrPad;
    static constexpr int preferredHeight = 1010;   // passt komplett hinein, sonst wird gescrollt

private:
    struct ToggleCtl
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::ParameterAttachment> attach;
    };
    struct BoxUi
    {
        juce::TextButton load, clear { "X" }, prev { "<" }, next { ">" };
        juce::Label name;
        juce::Slider level, pan;
        std::unique_ptr<juce::SliderParameterAttachment> levelAttach, panAttach;
    };
    struct LaneUi
    {
        juce::TextButton namLoad, namClear { "X" }, namPrev { "<" }, namNext { ">" };
        juce::Label namStatus, irStatus;
        juce::OwnedArray<ParamControl> namKnobs, wireKnobs, irKnobs;
        std::unique_ptr<ToggleCtl> on, oon, ophase, iron, norm, mlevel;
        juce::ComboBox irMode;
        juce::TextButton irPad { "4 ECKEN" };
        std::unique_ptr<juce::ParameterAttachment> irModeAttach;
        std::array<BoxUi, IrBank::kSlots> boxes;
        juce::Rectangle<int> area, header, cardNam, cardWire, cardIr;
    };

    void timerCallback() override;
    void buildLane (int lane);
    std::unique_ptr<ToggleCtl> makeToggle (const juce::String& id, const juce::String& text, juce::Colour accent, bool alsoCall = false);
    ParamControl* addKnob (juce::OwnedArray<ParamControl>& list, const juce::String& id, juce::Colour accent);
    void loadNam (int lane);
    void loadIr (int lane, int slot);
    void stepNam (int lane, int dir);
    void stepIr (int lane, int slot, int dir);
    float real (const juce::String& id) const;
    static juce::Colour laneColour (int lane);

    TitanProcessor& proc;
    std::array<LaneUi, SplitRack::kLanes> lanes;
    std::unique_ptr<ToggleCtl> splitOn, autoLevel;
    juce::OwnedArray<ParamControl> topKnobs;
    juce::Rectangle<int> topArea;
    SplitPatchBay patchBay;
    juce::TextButton templates { juce::String::fromUTF8 ("VORLAGEN ▾") };
    juce::Label latencyLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastNamStatus[SplitRack::kLanes];
    juce::Label hint;
};
} // namespace dtm

namespace dtm
{
// Rahmen mit Bildlauf: zeigt das Split-Rack immer vollstaendig (bei kleinem Fenster mit Scrollbalken)
class SplitView : public juce::Component
{
public:
    explicit SplitView (TitanProcessor& p) : panel (p)
    {
        view.setViewedComponent (&panel, false);
        view.setScrollBarsShown (true, false);
        view.setScrollBarThickness (12);
        addAndMakeVisible (view);
    }
    void resized() override
    {
        view.setBounds (getLocalBounds());
        const int w = getWidth() - (getHeight() < SplitPanel::preferredHeight ? view.getScrollBarThickness() : 0);
        panel.setSize (w, juce::jmax (getHeight(), SplitPanel::preferredHeight));
    }
    void refresh() { panel.refresh(); }
    SplitPanel panel;
private:
    juce::Viewport view;
};
}
