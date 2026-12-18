#pragma once
#include "Block.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
// Hostet ein externes VST3/AU-Plugin als Block (z. B. eigene Effekte).
class PluginHostBlock : public Block
{
public:
    explicit PluginHostBlock (juce::AudioPluginFormatManager* fm);
    ~PluginHostBlock() override;

    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void process (float* L, float* R, int n, bool& stereo) noexcept override;
    bool hasTrails() const override { return true; }

    bool loadPlugin (const juce::File& file, juce::String& error);                         // Message-Thread
    bool loadFromDescription (const juce::PluginDescription& d, juce::String& error);      // Message-Thread
    void showEditor();
    void closeEditor();
    bool isEditorShowing() const { return window != nullptr && window->isVisible(); }
    bool hasPlugin() const { return instance != nullptr; }
    const juce::PluginDescription& getDescription() const { return description; }
    juce::String getPluginName() const { return instance ? instance->getName() : juce::String(); }

    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::String getStatusText() const override;
    bool isResourceLoaded() const override { return instance != nullptr; }
    int getLatency() const override { return instance ? instance->getLatencySamples() : 0; }

protected:
    void paramsChanged() override;

private:
    juce::AudioPluginFormatManager* formatManager = nullptr;
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription description;
    std::unique_ptr<juce::DocumentWindow> window;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    std::vector<float> dryL, dryR;
    Smoother inG, outG, mix;
    juce::String error;
    bool prepared = false;
};
} // namespace dtm
