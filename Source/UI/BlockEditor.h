#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include "IrPadOverlay.h"

namespace dtm
{
// Regler mit Rechtsklick-Abfang (MIDI-Learn-Menue)
class Knob : public juce::Slider
{
public:
    std::function<void()> onRightClick;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; } Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Slider::mouseUp (e); }
};

class ParamControl : public juce::Component
{
public:
    ParamControl (TitanProcessor& p, juce::RangedAudioParameter* param, const ParamSpec& spec, juce::Colour accent, bool large);
    ~ParamControl() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    PType getKind() const { return spec.type; }
    void updateMidiBadge();

private:
    void showMidiMenu();
    void updateValueText();

    TitanProcessor& proc;
    juce::RangedAudioParameter* param;
    ParamSpec spec;
    juce::Colour accent;
    bool large;
    Knob knob;
    juce::ComboBox combo;
    juce::ToggleButton toggle;
    std::unique_ptr<juce::SliderParameterAttachment> sliderAttach;
    std::unique_ptr<juce::ParameterAttachment> attach;
    juce::String valueText;
    int midiCC = -1;
};

// Frequenzgang / Kennlinie des gewaehlten Blocks
class GraphPanel : public juce::Component, private juce::Timer
{
public:
    explicit GraphPanel (TitanProcessor& p) : proc (p) { startTimerHz (12); }
    void setSlot (int s) { slot = s; repaint(); }
    void paint (juce::Graphics&) override;
    static bool hasGraph (BlockType t);
private:
    void timerCallback() override { if (isShowing()) repaint(); }
    void drawCurve (juce::Graphics&, juce::Rectangle<float>, const std::vector<float>& f, const std::vector<float>& db, float range, juce::Colour);
    TitanProcessor& proc;
    int slot = 0;
};

class BlockEditor : public juce::Component, private juce::Timer
{
public:
    explicit BlockEditor (TitanProcessor& p);
    void setSlot (int slot);
    void rebuild (bool force = false);
    void openPluginWindow();
    void openIrPad();        // Vier-Ecken-Feld des IR-Loaders
    std::function<void (IrPadOverlay::Target)> onOpenIrPad;
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onChanged;
private:
    void timerCallback() override;
    void loadFile();
    bool pluginFileMode = false;
    std::array<int, kNumSlots> variantIdx { [] { std::array<int, kNumSlots> a {}; a.fill (-1); return a; }() };
    int irBox = 0;           // IR-Loader-Block: Box, auf die Laden/Vor/Zurueck wirken
    void stepIR (int dir);   // Cab: naechste/vorherige IR aus dem Ordner "IRs"
    void showTypeMenu();

    TitanProcessor& proc;
    int slot = 0;
    BlockType shownType = BlockType::None;
    Block* shownBlock = nullptr;
    juce::OwnedArray<ParamControl> controls;
    GraphPanel graph;
    juce::TextButton typeButton { "Typ" }, loadButton { juce::String::fromUTF8 ("Laden …") }, windowButton { "Plugin-Fenster" }, addButton { "+  Block einsetzen" };
    juce::TextButton irPrev { "<" }, irNext { ">" }, padButton { "VIER-ECKEN-FELD" };
    juce::ToggleButton powerButton;
    std::unique_ptr<juce::ParameterAttachment> powerAttach;
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastStatus;
    bool learnWasActive = false;
};
} // namespace dtm
