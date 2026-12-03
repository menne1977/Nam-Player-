#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "BlockEditor.h"
#include "LookAndFeel.h"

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
    void drawSchematic (juce::Graphics&, juce::Rectangle<float> r);
    // Tatsaechliche Verdrahtung je nach Modus (fuer die Skizze)
    float effFromIn (int lane) const;
    float effSend (int lane, int from) const;
    bool effAudible (int lane) const;
    int mode() const;

    TitanProcessor& proc;
    std::array<LaneUi, SplitRack::kLanes> lanes;
    std::unique_ptr<ToggleCtl> splitOn, autoLevel;
    juce::OwnedArray<ParamControl> topKnobs;
    juce::Rectangle<int> topArea, schematicArea;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastNamStatus[SplitRack::kLanes];
    juce::Label hint;
};
} // namespace dtm
