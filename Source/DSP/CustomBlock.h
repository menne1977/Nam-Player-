#pragma once
#include "Block.h"
#include "../Core/EffectScript.h"
#include <juce_dsp/juce_dsp.h>

namespace dtm
{
// Eigener Effekt aus einer .dtmeff-Datei: Bausteine laufen nacheinander (mono).
class CustomBlock : public MonoBlock
{
public:
    CustomBlock();
    ~CustomBlock() override;

    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void processMono (float* x, int n) noexcept override;
    bool hasTrails() const override { return true; }

    // Message-Thread (vor dem Einsetzen in die Kette)
    bool loadEffect (const juce::File& f, juce::String& error);
    bool loadEffectText (const juce::String& json, juce::String& error);
    const EffectDef& getDef() const { return def; }
    bool isResourceLoaded() const override { return loaded; }
    juce::File getEffectFile() const { return file; }

    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::String getStatusText() const override;

    static constexpr int pMix = EffectDef::maxParams, pOut = EffectDef::maxParams + 1;

protected:
    void paramsChanged() override;
    void perBlockUpdate() override;

private:
    struct Node;
    void build();
    void updateValues (bool force) noexcept;

    EffectDef def;
    juce::String sourceText; // im Preset gespeichert -> Preset bleibt auch ohne Datei spielbar
    juce::File file;
    juce::String error;
    bool loaded = false;
    std::vector<std::unique_ptr<Node>> nodes;
    std::array<float, EffectDef::maxParams + 3> vars {};
    std::array<float, EffectDef::maxParams + 3> lastVars {};
    bool varsDirty = true;
    std::vector<float> dry;
    Smoother mix, outGain;
};
} // namespace dtm
