#pragma once
#include "Block.h"

namespace nam { class DSP; }
namespace dsp { template <typename T, int NCHANS, size_t A> class ResamplingContainer; }


namespace dtm
{
// Neural Amp Modeler (.nam): WaveNet (Standard/Lite/Feather/Nano), LSTM, A2 (NAM 2) sowie WAV-IRs.
class NamBlock : public MonoBlock
{
public:
    explicit NamBlock (BlockType t);
    ~NamBlock() override;

    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void processMono (float* x, int n) noexcept override;

    bool loadModel (const juce::File& f, juce::String& error); // Message-Thread
    juce::File getModelFile() const { return modelFile; }

    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::String getStatusText() const override;
    int getLatency() const override;                          // Laufzeit durch Resampling (Samples der Host-Rate)
    bool isResourceLoaded() const override { return model != nullptr; }
    juce::String getModelInfo() const { return modelInfo; }
    bool isFullRig() const { return fullRig; }                // Modell enthaelt schon eine Box (Full Rig, Cab-IR)
    void setNote (const juce::String& s) { note = s; }        // Zusatzhinweis in der Statuszeile

    // Bezugspegel des Interfaces: so viel dBu liefert die Gitarre bei 0 dBFS. Wird in "Dokumente/NAM Player" gespeichert.
    static float getInterfaceRefDbu();
    static void setInterfaceRefDbu (float dbu);                // Message-Thread
    static void loadGlobalSettings();                          // Message-Thread, beim Start
    // Ausgangspegel des Interfaces bei 0 dBFS (fuer die Messung per Kabel Ausgang -> Eingang), z. B. MOTU M2: +16 dBu
    // Automatischer Pegel fuer alle Modelle: 0 = aus (nur Schalter am Baustein), 1 = wenn das Modell einen Pegel mitbringt, 2 = immer (sonst +12 dBu)
    static int getAutoLevelMode();
    static void setAutoLevelMode (int m);
    static float getInterfaceOutDbu();
    static void setInterfaceOutDbu (float dbu);

protected:
    void paramsChanged() override;

private:
    void prepareModel();

    std::unique_ptr<nam::DSP> model;
    std::unique_ptr<::dsp::ResamplingContainer<float, 1, 12>> resampler;
    std::vector<float> tmpOut2;
    int maxEncapsulated = 0;
    juce::File modelFile;
    juce::String modelInfo, error;
    double modelRate = 48000;
    float loudnessComp = 1.0f;
    bool hasLoudness = false;
    bool fullRig = false, hasInLevel = false;
    float inLevelDbu = 0.0f;
    int seenRefVersion = -1;
    juce::String note;
    std::vector<float> inBuf, outBuf;
    Smoother inGain, outGain;
    Biquad bass, mid, treble;
    bool eqActive = false;
};
} // namespace dtm
