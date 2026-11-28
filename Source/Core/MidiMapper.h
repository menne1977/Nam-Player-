#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace dtm
{
// MIDI-Steuerung, z. B. Behringer FCB1010:
//  - Program Change -> Preset (Bank-Liste)
//  - CC -> beliebiger Parameter (MIDI-Learn), Schalter toggeln Bloecke
//  - Expression A/B -> exp1/exp2 (Werkseinstellung CC 27 / CC 7)
class MidiMapper
{
public:
    MidiMapper();

    void setParameters (const juce::Array<juce::AudioProcessorParameter*>& params);

    // Audio-Thread
    void process (const juce::MidiBuffer& midi) noexcept;
    // Message-Thread: verschickt gesammelte Parameterwerte an den Host/Listener
    void flushToParameters();

    void startLearn (int paramIndex) { learnParam.store (paramIndex); }
    void cancelLearn() { learnParam.store (-1); }
    int getLearnParam() const { return learnParam.load(); }
    int getCCForParam (int paramIndex) const;
    void clearParam (int paramIndex);
    void setMapping (int cc, int paramIndex, bool toggle);
    void resetToDefaults (int exp1Index, int exp2Index);

    struct Entry { int cc; int param; bool toggle; };
    std::vector<Entry> getMappings() const;

    std::atomic<int> pendingProgram { -1 };
    std::atomic<int> lastCC { -1 }, lastValue { 0 }, lastProgram { -1 };
    std::atomic<juce::uint32> activityStamp { 0 };
    std::atomic<bool> programChangeEnabled { true };
    std::atomic<int> channel { 0 };         // 0 = Omni, sonst 1..16
    std::atomic<int> programOffset { 0 };   // FCB1010 sendet PC 0..99

    juce::ValueTree save() const;
    void load (const juce::ValueTree& t);

private:
    std::array<std::atomic<int>, 128> ccToParam;
    std::array<std::atomic<bool>, 128> toggleMode;
    std::array<int, 128> lastCCValue {};
    std::atomic<int> learnParam { -1 };
    juce::Array<juce::AudioProcessorParameter*> parameters;

    // Wertuebergabe Audio -> Message-Thread
    static constexpr int kMaxParams = 512;
    std::array<std::atomic<float>, kMaxParams> pendingValue;
    std::array<std::atomic<bool>, kMaxParams> pendingFlag;
};
} // namespace dtm
