#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Core/BlockRegistry.h"
#include "DspUtil.h"

namespace dtm
{
// Wird pro Audio-Callback an alle Bloecke gereicht.
struct BlockContext
{
    float exp1 = 0.0f, exp2 = 0.0f; // Expression-Pedale 0..1
    double bpm = 120.0;
    bool bpmValid = false;
};

// Basis aller Effekt-Bloecke.
// Thread-Regeln: Konstruktor, prepare(), loadExtra(), messageThreadTick() und Destruktor
// laufen auf dem Message-Thread (bzw. bei gestopptem Audio). update()/process() laufen im Audio-Thread
// und duerfen nicht allozieren.
class Block
{
public:
    explicit Block (BlockType t) : type (t), info (BlockRegistry::get().info (t))
    {
        for (int i = 0; i < kParamsPerSlot; ++i) real[(size_t) i] = 0.0f;
        for (size_t i = 0; i < info.params.size(); ++i) real[i] = info.params[i].def;
    }
    virtual ~Block() = default;

    BlockType getType() const noexcept { return type; }
    const BlockInfo& getInfo() const noexcept { return info; }

    virtual void prepare (double sampleRate, int maxBlock) = 0;
    virtual void reset() {}
    void prepareIfNeeded (double sampleRate, int maxBlock)
    {
        if (preparedSr != sampleRate || preparedMax != maxBlock)
        {
            prepare (sampleRate, maxBlock);
            preparedSr = sampleRate;
            preparedMax = maxBlock;
        }
    }
    void forcePrepare (double sampleRate, int maxBlock) { preparedSr = 0; prepareIfNeeded (sampleRate, maxBlock); }

    // Normierte Parameter (0..1) -> reale Werte; ruft danach paramsChanged() falls noetig.
    void update (const float* norm, const BlockContext& ctx) noexcept
    {
        bool changed = false;
        for (size_t i = 0; i < info.params.size(); ++i)
        {
            const float r = info.params[i].toReal (norm[i]);
            if (r != real[i]) { real[i] = r; changed = true; }
        }
        context = ctx;
        if (changed || firstUpdate) { firstUpdate = false; paramsChanged(); }
        perBlockUpdate();
    }

    // L/R: Puffer; stereo: ist das Signal bereits stereo? (Bloecke setzen es ggf.)
    virtual void process (float* L, float* R, int n, bool& stereo) noexcept = 0;

    virtual bool hasTrails() const { return false; }
    virtual int getLatency() const { return 0; }

    // Message-Thread-Hooks
    virtual void messageThreadTick() {}
    virtual void saveExtra (juce::ValueTree&) const {}
    virtual void loadExtra (const juce::ValueTree&) {}
    virtual juce::String getStatusText() const { return {}; }
    virtual bool isResourceLoaded() const { return true; }

    float param (int i) const noexcept { return real[(size_t) i]; }

protected:
    virtual void paramsChanged() {}
    virtual void perBlockUpdate() {}

    const BlockType type;
    const BlockInfo& info;
    std::array<float, kParamsPerSlot> real {};
    BlockContext context;
    double sr = 48000.0;
    int maxBlockSize = 512;
    bool firstUpdate = true;
    double preparedSr = 0;
    int preparedMax = 0;
};

// Mono-Block: Stereo-Eingang wird summiert, Ausgang ist mono.
class MonoBlock : public Block
{
public:
    using Block::Block;
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        if (stereo)
            for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
        processMono (L, n);
        stereo = false;
    }
    virtual void processMono (float* x, int n) noexcept = 0;
};

// Ressourcen beim Erzeugen von Bloecken
struct BlockFactoryContext
{
    juce::AudioPluginFormatManager* formatManager = nullptr;
};

std::unique_ptr<Block> createBlock (BlockType type, BlockFactoryContext& ctx);
} // namespace dtm
