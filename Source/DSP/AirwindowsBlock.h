#pragma once
#include "Block.h"

class AudioEffect;
namespace dtm
{
struct AwEntry
{
    const char* id;
    const char* group;
    int numParams;
    AudioEffect* (*make) (void*);
};
const std::vector<AwEntry>& airwindowsEntries();
juce::String airwindowsPrettyName (const juce::String& id);

// Hostet einen Airwindows-Effekt (MIT-Lizenz, Chris Johnson) ueber eine kleine VST2-Nachbildung.
class AirwindowsBlock : public Block
{
public:
    AirwindowsBlock();
    ~AirwindowsBlock() override;

    void prepare (double sampleRate, int maxBlock) override;
    void process (float* L, float* R, int n, bool& stereo) noexcept override;
    bool hasTrails() const override { return true; }

    bool setEffect (int index);                   // Message-Thread, vor dem Einsetzen in die Kette
    bool setEffectById (const juce::String& id);
    int getEffectIndex() const { return fxIndex; }
    int numParams() const { return nParams; }
    juce::String paramName (int i) const { return (size_t) i < names.size() ? names[(size_t) i] : juce::String(); }
    float paramDefault (int i) const { return (size_t) i < defaults.size() ? defaults[(size_t) i] : 0.5f; }
    juce::String effectName() const;

    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::String getStatusText() const override;
    bool isResourceLoaded() const override { return fx != nullptr; }

protected:
    void paramsChanged() override;

private:
    std::unique_ptr<AudioEffect> fx;
    int fxIndex = -1, nParams = 0;
    std::vector<juce::String> names;
    std::vector<float> defaults;
};
} // namespace dtm
