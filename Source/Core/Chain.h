#pragma once
#include "../DSP/Block.h"
#include <atomic>

namespace dtm
{
// Serielle Kette aus kNumSlots Bloecken.
// Struktur-Aenderungen (Message-Thread) werden als unveraenderliche Snapshots veroeffentlicht;
// alte Bloecke werden erst geloescht, wenn kein Audio-Callback sie mehr benutzen kann.
class Chain
{
public:
    Chain();
    ~Chain();

    void prepare (double sampleRate, int maxBlock);               // Audio gestoppt
    bool isPrepared() const { return prepared; }
    double getSampleRate() const { return sr; }
    int getMaxBlock() const { return maxBlock; }

    // Message-Thread
    void setBlock (int slot, std::unique_ptr<Block> b);
    void setAll (std::array<std::unique_ptr<Block>, kNumSlots>&& blocks, bool prepareBlocks = false);
    std::unique_ptr<Block> takeBlock (int slot);                    // entfernt (fuer Verschieben)
    Block* getBlock (int slot) const { return owned[(size_t) slot].get(); }
    void collectGarbage();
    void messageThreadTick();

    // Audio-Thread
    struct SlotParams
    {
        std::array<std::atomic<float>*, kParamsPerSlot> p {};
        std::atomic<float>* on = nullptr;
        std::atomic<bool> ready { true };
    };
    // Einschub zwischen zwei Plaetzen (Split-Rack): wird vor Platz "hookPos" aufgerufen (0..kNumSlots)
    struct InsertHook
    {
        virtual ~InsertHook() = default;
        virtual void process (float* L, float* R, int n, bool& stereo, const BlockContext& ctx) noexcept = 0;
    };
    void process (float* L, float* R, int n, std::array<SlotParams, kNumSlots>& params, const BlockContext& ctx,
                  InsertHook* hook = nullptr, int hookPos = 0) noexcept;

private:
    struct Snapshot { std::array<Block*, kNumSlots> blocks {}; };
    void publish();

    std::array<std::unique_ptr<Block>, kNumSlots> owned;
    std::atomic<Snapshot*> current { nullptr };
    struct Garbage { std::unique_ptr<Block> block; std::unique_ptr<Snapshot> snap; juce::uint64 fence; };
    std::vector<Garbage> garbage;
    std::atomic<juce::uint64> started { 0 }, finished { 0 };

    // Audio-Thread-Zustand
    std::array<float, kNumSlots> fade {};
    std::array<Block*, kNumSlots> lastBlock {};
    std::array<int, kNumSlots> trailQuiet {};
    std::vector<float> dryL, dryR, tL, tR;
    double sr = 48000;
    int maxBlock = 512;
    bool prepared = false;
};
} // namespace dtm
