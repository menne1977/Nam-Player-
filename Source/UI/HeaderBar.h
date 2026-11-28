#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include "BlockEditor.h"

namespace dtm
{
class LevelMeter : public juce::Component
{
public:
    void setLevel (float peak);
    void paint (juce::Graphics&) override;
private:
    float level = 0, hold = 0;
    int holdFrames = 0;
};

class HeaderBar : public juce::Component
{
public:
    explicit HeaderBar (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void tick(); // ~30 Hz

    std::function<void()> onSaveAs, onMidi, onPresetChanged, onBacking, onTools;

private:
    void showPresetMenu();
    void step (int d);

    TitanProcessor& proc;
    juce::TextButton prev { "<" }, next { ">" }, presetButton, save { "Speichern" }, saveAs { "Speichern als" };
    juce::TextButton bandButton { "Band" };
    juce::TextButton tunerButton { juce::String::fromUTF8 ("Stimmgerät") }, midiButton { "MIDI" }, backingButton { "Backing / YouTube" }, toolsButton { "Werkzeuge" };
    Knob inKnob, outKnob;
    std::unique_ptr<juce::SliderParameterAttachment> inAttach, outAttach;
    std::unique_ptr<juce::ParameterAttachment> tunerAttach, bandAttach;
    LevelMeter inMeter, outMeter;
    bool midiLed = false, clipLed = false;
    int lastClip = 0, clipFrames = 0;
};
} // namespace dtm
