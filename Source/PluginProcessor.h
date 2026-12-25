#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/Chain.h"
#include "DSP/MonitorEq.h"
#include "DSP/AutoTone.h"
#include "DSP/DoubleTrack.h"
#include "Core/SplitRack.h"
#include "Core/MidiMapper.h"
#include "Core/PresetManager.h"
#include "Core/BackingPlayer.h"
#include "Core/TrackRecorder.h"
#include "DSP/UtilityBlocks.h"
#include "DSP/MatchEqBlock.h"

namespace dtm
{
class TitanProcessor : public juce::AudioProcessor,
                       public juce::ChangeBroadcaster,
                       private juce::Timer,
                       private juce::AsyncUpdater
{
public:
    explicit TitanProcessor (bool asChannelB = false);   // asChannelB: interner zweiter Kanal (Dual-Kanal), nicht vom Host gesehen
    ~TitanProcessor() override;

    // AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NAM Player"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return juce::jmax (1, presets.size()); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- Dual-Kanal
    // Kanal A = dieser Prozessor, Kanal B = vollstaendiger zweiter Prozessor im Inneren.
    // Bei "Dual" bekommt A den linken Eingang (Eingang A), B den rechten (Eingang B); "Cross" mischt beide Eingaenge.
    TitanProcessor* getChannelB() const { return channelB.get(); }
    bool isChannelBEngine() const { return isB; }
    AutoTone& getAutoTone() { return autoTone; }
    bool isDual() const { return dualP != nullptr && dualP->load() >= 0.5f; }

    // ---------------------------------------------------------------- Kette (Message-Thread)
    BlockType getSlotType (int slot) const { return slotTypes[(size_t) slot]; }
    Block* getSlotBlock (int slot) const { return chain.getBlock (slot); }
    void setSlotVariant (int slot, const BlockVariant& v);
    void setSlotType (int slot, BlockType t, const std::map<juce::String, float>& values = {}, bool on = true);
    void clearSlot (int slot);
    void moveSlot (int from, int to);
    void swapSlots (int a, int b);
    bool loadSlotFile (int slot, const juce::File& f, juce::String& error);
    bool loadSlotIr (int slot, int box, const juce::File& f, juce::String& error);   // IR-Loader-Block
    void clearSlotIr (int slot, int box);
    void setSlotOn (int slot, bool on);
    juce::ValueTree getSlotTree (int slot) const;
    void setSlotFromTree (int slot, const juce::ValueTree& t);
    bool isSlotOn (int slot) const;

    juce::RangedAudioParameter* getSlotParam (int slot, int p) const { return slotParamObjs[(size_t) slot][(size_t) p]; }
    juce::RangedAudioParameter* getSlotOnParam (int slot) const { return slotOnObjs[(size_t) slot]; }
    juce::AudioProcessorValueTreeState& getState() { return apvts; }
    int getParameterIndex (juce::AudioProcessorParameter* p) const { return p ? p->getParameterIndex() : -1; }

    // ---------------------------------------------------------------- Split-Rack (3 NAM-Spuren)
    SplitRack& getSplit() { return *split; }
    juce::RangedAudioParameter* splitParam (const juce::String& id) const { return apvts.getParameter (id); }
    bool loadSplitNam (int lane, const juce::File& f, juce::String& error);
    void clearSplitNam (int lane);
    bool loadSplitIr (int lane, int slot, const juce::File& f, juce::String& error);
    void reloadIrs();   // alle Boxen neu einlesen
    void clearSplitIr (int lane, int slot);
    juce::ValueTree createSplitTree() const;
    void applySplitTree (const juce::ValueTree& t);

    // ---------------------------------------------------------------- Presets
    PresetManager& getPresets() { return presets; }
    void loadPreset (int index);
    juce::ValueTree createPresetTree (const juce::String& name) const;
    void applyPresetTree (const juce::ValueTree& t);
    bool saveUserPreset (const juce::String& name);
    juce::String getCurrentPresetName() const { return currentPresetName; }
    int getCurrentPresetIndex() const { return currentPreset; }
    bool isPresetDirty() const { return presetDirty; }
    void markDirty() { presetDirty = true; }

    // ---------------------------------------------------------------- MIDI / Tuner / Meter
    MidiMapper& getMidi() { return midiMapper; }
    BackingPlayer& getBacking() { return backing; }
    TrackRecorder& getTracks() { return tracks; }

    // ---- Platz-Weiche: Kurve je Spur gespeichert, Eingang A und B bekommen je eine Kurve
    struct PlatzEntry { bool has = false; juce::String name; float trim = 0.0f; std::vector<float> curve; };
    const PlatzEntry& platzEntry (int track) const { return platzStore[(size_t) track]; }
    void setPlatzEntry (int track, const std::vector<float>& curve, float trimDb, const juce::String& name);   // Message-Thread
    void assignPlatzInput (int input, int track);   // input 0 = Eingang A (links), 1 = Eingang B (rechts); track -1 = keine Kurve
    int platzAssigned (int input) const { return platzAssign[(size_t) input]; }
    int readTunerSamples (float* dest, int maxN);
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    std::atomic<bool> tunerVisible { false };
    std::atomic<int> clipCount { 0 };
    double getCurrentSampleRate() const { return currentRate; }
    juce::String getAudioDiagnostics() const;

    juce::AudioPluginFormatManager& getFormatManager() { return formatManager; }
    // VST-Erweiterung: Liste der gefundenen Plugins (wird in plugins.xml im Benutzerordner gespeichert)
    juce::KnownPluginList& getKnownPlugins() { return knownPlugins; }
    juce::File getPluginListFile() const;
    void saveKnownPlugins();
    juce::Array<juce::PluginDescription> getEffectPlugins() const;   // nur Effekte, alphabetisch
    bool loadSlotPlugin (int slot, const juce::PluginDescription& d, juce::String& error);
    juce::RangedAudioParameter* globalParam (const juce::String& id) const { return apvts.getParameter (id); }

    // ---------------------------------------------------------------- Metronom / Testton / Pegel
    void setMetronome (bool on, float bpm, float volumeLin) { metroBpm.store (juce::jlimit (30.0f, 300.0f, bpm)); metroVol.store (volumeLin); metroOn.store (on); }
    bool isMetronomeOn() const { return metroOn.load(); }
    float getMetronomeBpm() const { return metroBpm.load(); }
    float getMetronomeVolume() const { return metroVol.load(); }
    void setMetronomeBeats (int n) { metroBeats.store (juce::jlimit (2, 8, n)); }
    int getMetronomeBeats() const { return metroBeats.load(); }
    int getBeatInBar() const { return metroBarPos.load(); }   // Zaehlzeit des zuletzt gespielten Schlags (0 = Betonung)
    unsigned int getBeatCount() const { return beatCount.load (std::memory_order_acquire); }
    void setTestTone (bool on) { testToneOn.store (on); }
    bool isTestToneOn() const { return testToneOn.load(); }
    void resetPeaks() { inPeak.store (0); outPeak.store (0); clipCount.store (0); }

    // ---------------------------------------------------------------- Aufnahme (Ton-Abgleich)
    // rawStereo = false: trockenes Gitarrensignal (nach Eingangsregler, vor der Kette)
    // rawStereo = true:  beide Eingangskanaele unbearbeitet (z. B. Musik ueber Loopback/Kabel)
    void startCapture (double seconds, bool rawStereo);
    void stopCapture() { capActive.store (false); }
    bool isCapturing() const { return capActive.load(); }
    float getCaptureProgress() const { return capBuf.getNumSamples() > 0 ? (float) capPos.load() / (float) capBuf.getNumSamples() : 0.0f; }
    juce::AudioBuffer<float> getCapture() const;   // aufgenommene Laenge
    double getCaptureRate() const { return capRate; }

    static constexpr int kChunk = 512;
    void pumpMessageThread() { timerCallback(); } // fuer Offline-Tests

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (TitanProcessor* self);
    void timerCallback() override;
    void handleAsyncUpdate() override;
    void applySlotValues (int slot, BlockType t, const std::map<juce::String, float>& values, bool on);
    void markSlotReady (int slot, bool ready) { slotParams[(size_t) slot].ready.store (ready); }
    void restoreFromTree (const juce::ValueTree& root, bool fromPreset);
    void updateHostDisplay();
    void processEngine (juce::AudioBuffer<float>&, juce::MidiBuffer&);    // ein Kanal komplett (Eingang -> Kette -> Ausgang)
    void processDual (juce::AudioBuffer<float>&, juce::MidiBuffer&);      // A + B + Cross + Mischung

    juce::AudioProcessorValueTreeState apvts;
    Chain chain;
    std::unique_ptr<SplitRack> split;
    std::array<Chain::SlotParams, kNumSlots> slotParams;
    std::array<BlockType, kNumSlots> slotTypes {};
    std::array<std::atomic<int>, kNumSlots> slotTypeAtomic;
    std::array<std::array<juce::RangedAudioParameter*, kParamsPerSlot>, kNumSlots> slotParamObjs {};
    std::array<juce::RangedAudioParameter*, kNumSlots> slotOnObjs {};

    std::atomic<float>* inGainP = nullptr;
    std::atomic<float>* outGainP = nullptr;
    std::atomic<float>* outBandP = nullptr;   // Lautsprecher-Band am Ende der Kette
    SpeakerBandBlock outBand;
    MatchEQBlock platzA, platzB;
    std::atomic<float>* platzOnP = nullptr;
    std::atomic<float> platzGainA { 1.0f }, platzGainB { 1.0f };
    std::vector<float> platzBufA, platzBufB;
    std::array<PlatzEntry, TrackRecorder::kTracks> platzStore;
    std::array<int, 2> platzAssign { -1, -1 };
    void restorePlatz (const juce::ValueTree& root);
    void initMatchEq (MatchEQBlock& b);
    std::atomic<float>* inChanP = nullptr;
    // Dual-Kanal
    bool isB = false;
    std::unique_ptr<TitanProcessor> channelB;
    std::atomic<float>* dualP = nullptr;
    std::atomic<float>* dualCrossP = nullptr;
    std::atomic<float>* dualVolAP = nullptr;
    std::atomic<float>* dualVolBP = nullptr;
    std::atomic<float>* dualOutP = nullptr;
    int inputOverride = -1;       // >= 0: dieser Kanal benutzt fest Eingang 0/1 (Audio-Thread)
    int forceChannels = 0;        // > 0: Anzahl Kanaele des uebergebenen Puffers (statt Host-Bus)
    double extBpm = 0.0;          // Tempo vom Host (nur fuer Kanal B)
    bool extBpmValid = false;
    std::atomic<float>* monitorP = nullptr;
    std::atomic<float>* monStrP = nullptr;
    MonitorEq monitorEq;
    AutoTone autoTone;
    DoubleTrack doubleTrack;
    std::atomic<float>* dblP = nullptr;
    std::atomic<float>* dblAmtP = nullptr;
    std::atomic<float>* dblTimeP = nullptr;
    std::atomic<float>* dblDetP = nullptr;
    juce::AudioBuffer<float> dualBufA, dualBufB;
    juce::MidiBuffer emptyMidi;
    std::atomic<float>* exp1P = nullptr;
    std::atomic<float>* exp2P = nullptr;
    std::atomic<float>* tunerP = nullptr;
    std::atomic<float>* tunerMuteP = nullptr;

    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;
    BlockFactoryContext factoryCtx;
    MidiMapper midiMapper;
    BackingPlayer backing;
    TrackRecorder tracks;
    PresetManager presets;
    int currentPreset = 0;
    juce::String currentPresetName = "Init";
    bool presetDirty = false;

    // Audio-Zustand
    juce::AudioBuffer<float> work;
    juce::SmoothedValue<float> inGainS, outGainS;
    float muteGain = 1.0f;
    std::atomic<int> muteHoldSamples { 0 };
    double currentRate = 48000.0;
    int currentBlock = 512;
    bool everPrepared = false;

    // Metronom / Testton
    std::atomic<bool> metroOn { false }, testToneOn { false };
    std::atomic<float> metroBpm { 100.0f }, metroVol { 0.35f };
    std::atomic<unsigned int> beatCount { 0 };
    std::atomic<int> metroBeats { 4 }, metroBarPos { 0 };
    double metroSamplesPerBeat = 0, metroPhase = 0, clickPos = 1e9, tonePhase = 0;
    int metroBeatInBar = 0;
    double clickFreq = 1300.0;
    float clickAmp = 0.3f;

    // Aufnahme
    juce::AudioBuffer<float> capBuf;
    std::atomic<bool> capActive { false };
    std::atomic<int> capPos { 0 };
    bool capRaw = false;
    double capRate = 48000.0;

    // Tuner-FIFO
    juce::AbstractFifo tunerFifo { 1 << 15 };
    std::vector<float> tunerData;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TitanProcessor)
};
} // namespace dtm
