#pragma once
#include "Block.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>

namespace dtm
{
// ================================================================== IR-Loader mit 4 Boxen
// Vier Impulsantworten (WAV/AIFF) gleichzeitig. Zwei Betriebsarten:
//  - Mischer: alle vier Boxen laufen parallel (je Pegel + Panorama). "Bauweise" (Offen <-> Geschlossen) und
//    "Mikro-Abstand" (Nah <-> Fern) formen den Klang zusaetzlich nach (Tiefbass-Resonanz, Naheffekt, Hoehenabfall, Raum).
//  - Morph 2x2: die vier Boxen sitzen in den Ecken eines Quadrats:
//        Box 1 = offen + nah, Box 2 = geschlossen + nah, Box 3 = offen + fern, Box 4 = geschlossen + fern.
//    "Bauweise" und "Mikro-Abstand" blenden stufenlos zwischen den echten Aufnahmen ueber.
class IrBank
{
public:
    static constexpr int kSlots = 4;
    static constexpr int kNumParams = 14;
    enum P { pMode, pOpenClosed, pNearFar, pLowCut, pHighCut, pLevel, pLvl0, pPan0, pLvl1, pPan1, pLvl2, pPan2, pLvl3, pPan3 };
    static int lvlIndex (int slot) { return pLvl0 + 2 * slot; }
    static int panIndex (int slot) { return pPan0 + 2 * slot; }

    IrBank();
    ~IrBank();

    void prepare (double sampleRate, int maxBlock);
    void reset();

    // Message-Thread
    bool loadIR (int slot, const juce::File& f, juce::String& error);
    void clearIR (int slot);
    juce::File getFile (int slot) const { return files[(size_t) slot]; }
    juce::String getName (int slot) const { return names[(size_t) slot]; }
    juce::String getInfo (int slot) const { return infos[(size_t) slot]; }
    bool isLoaded (int slot) const { return loaded[(size_t) slot].load(); }
    void reloadAll();                       // geladene Dateien neu einlesen (nach Umschalten von "Vorlauf entfernen")
    static juce::String filePatterns (bool onlyCertain = false);   // onlyCertain: nur Endungen, die sicher Audio sind (fuer < >)
    // Mischung im Vier-Ecken-Betrieb: Anteile der 4 Boxen (Summe 1), nur aktive zaehlen
    static void morphWeights (float oc, float nf, const bool* active, float* w) noexcept;
    // "Vorlauf entfernen": schneidet alles vor dem Einsatz der Impulsantwort ab
    static bool getTrimLead();
    static void setTrimLead (bool on);
    static int onsetIndex (const float* d, int n);
    bool hasAny() const;
    void saveState (juce::ValueTree& t) const;
    void loadState (const juce::ValueTree& t);
    juce::String statusText() const;

    // Audio-Thread: mono rein, stereo raus. "real" = die 14 realen Parameterwerte (siehe P).
    void process (const float* in, float* outL, float* outR, int n, const float* real) noexcept;

private:
    void updateShaping (float openClosed, float nearFar) noexcept;
    static void panGains (float pan, float& l, float& r) noexcept;

    std::array<std::unique_ptr<juce::dsp::Convolution>, kSlots> conv;
    std::array<std::atomic<bool>, kSlots> loaded;
    std::array<std::atomic<float>, kSlots> irEnergy, irRate;   // Energie der Impulsantwort -> automatischer Pegelausgleich
    std::array<juce::File, kSlots> files;
    std::array<juce::String, kSlots> names, infos;
    std::array<Smoother, kSlots> gainL, gainR;
    std::vector<float> tmp;
    double sr = 48000.0;
    int maxBlockSize = 512;

    // Klangformung (Mischer-Modus)
    std::array<Biquad, 2> fBuild, fBoxMid, fProx, fPres, fAir, hp, lp;
    juce::Reverb room;
    float lastOC = 1e9f, lastNF = 1e9f, lastLow = -1.0f, lastHigh = -1.0f;
    float roomMix = 0.0f;
    bool shapeActive = false, hpActive = false, lpActive = false;
    std::vector<float> roomL, roomR;
};

// Der IR-Loader als Block in der Signalkette
class IrLoaderBlock : public Block
{
public:
    IrLoaderBlock();
    void prepare (double sampleRate, int maxBlock) override;
    void reset() override { bank.reset(); }
    void process (float* L, float* R, int n, bool& stereo) noexcept override;

    IrBank& getBank() { return bank; }
    void saveExtra (juce::ValueTree& t) const override { bank.saveState (t); }
    void loadExtra (const juce::ValueTree& t) override { bank.loadState (t); }
    juce::String getStatusText() const override { return bank.statusText(); }
    bool isResourceLoaded() const override { return bank.hasAny(); }

private:
    IrBank bank;
    std::vector<float> mono;
};
} // namespace dtm
