#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "BlockRegistry.h"
#include "Chain.h"
#include "../DSP/NamBlock.h"
#include "../DSP/IrBank.h"
#include <array>
#include <atomic>
#include <memory>

namespace dtm
{
// ================================================================== Split-Rack
// Drei NAM-Spuren (A, B, C), frei verdrahtbar, mit je einem IR-Loader (4 Boxen) dahinter.
//   Eingang  -> Spur A/B/C   (jede Spur: "von Eingang" und "von den anderen Spuren" als Sende-Regler)
//   Spur     -> NAM-Modell (Effekt, Amp oder Full Amp, egal) -> IR-Loader (4 Boxen) -> Spur-Ausgang
//   Spur-Ausgang -> Mixer (Pegel, Panorama, Phase, an/aus) -> weiter in der Kette
// Reihenschaltung: B "von A" auf 100 %, "von Eingang" auf 0, nur B hoerbar. Parallel: alle von Eingang, alle hoerbar.
// Rueckkopplungen sind nicht moeglich: Schleifen werden automatisch aufgebrochen.
// Alle Regler sind normale Plugin-Parameter (0..1) und damit automatisierbar und per MIDI steuerbar.
struct SplitParamDef
{
    juce::String id;     // z. B. "sp1_in"
    juce::String name;   // Anzeigename fuer den Host
    ParamSpec spec;
};

const std::vector<SplitParamDef>& splitParamDefs();
juce::String splitLaneId (int lane, const juce::String& key);
juce::String splitLaneName (int lane);   // "A", "B", "C"

class SplitRack : public Chain::InsertHook
{
public:
    static constexpr int kLanes = 3;
    static constexpr int kNamParams = 7;

    explicit SplitRack (juce::AudioProcessorValueTreeState& apvts);
    ~SplitRack() override;

    void prepare (double sampleRate, int maxBlock);
    void process (float* L, float* R, int n, bool& stereo, const BlockContext& ctx) noexcept override;

    // Message-Thread
    bool loadNam (int lane, const juce::File& f, juce::String& error);
    void clearNam (int lane);
    NamBlock* getNam (int lane) const { return owned[(size_t) lane].get(); }
    IrBank& getIr (int lane) { return lanes[(size_t) lane].ir; }
    juce::String namStatus (int lane) const;
    void messageThreadTick();

    juce::ValueTree saveFiles() const;
    void loadFiles (const juce::ValueTree& t);

    // Eingangs-/Ausgangspegel je Spur fuer die Anzeige (Audio-Thread schreibt, UI liest)
    float getLaneLevel (int lane) const { return lanes[(size_t) lane].level.load(); }

    int getPosition() const;   // Anzahl Kettenplaetze VOR dem Split
    bool isOn() const;

private:
    struct Idx
    {
        int on = -1, irOn = -1, fromIn = -1, olvl = -1, opan = -1, ophase = -1, oon = -1;
        std::array<int, kNamParams> nam {};
        std::array<int, IrBank::kNumParams> ir {};
        std::array<int, kLanes> from {};
    };
    struct Lane
    {
        IrBank ir;
        std::atomic<NamBlock*> nam { nullptr };
        std::atomic<float> level { 0.0f };
        std::vector<float> x, oL, oR;
    };

    float real (int idx) const noexcept;
    bool boolean (int idx) const noexcept { return idx >= 0 && raw[(size_t) idx]->load (std::memory_order_relaxed) >= 0.5f; }
    void collectGarbage();

    juce::AudioProcessorValueTreeState& apvts;
    const std::vector<SplitParamDef>& defs;
    std::vector<std::atomic<float>*> raw;
    std::array<Idx, kLanes> idx;
    int idxOn = -1, idxPos = -1, idxLevel = -1;

    std::array<Lane, kLanes> lanes;
    std::array<std::unique_ptr<NamBlock>, kLanes> owned;
    struct Garbage { std::unique_ptr<NamBlock> block; juce::uint64 fence; };
    std::vector<Garbage> garbage;
    std::atomic<juce::uint64> started { 0 }, finished { 0 };

    std::array<std::vector<float>, kLanes> laneMono;
    std::vector<float> in0, accL, accR;
    double sr = 48000.0;
    int maxBlock = 512;
    bool prepared = false;
};
} // namespace dtm
