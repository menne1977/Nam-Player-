#pragma once
#include "Block.h"
#include <juce_dsp/juce_dsp.h>
#include <functional>

namespace dtm
{
// Hilfsfunktion: minimalphasige Impulsantwort aus Betragsverlauf (dB-Funktion), Laenge in Sekunden
juce::AudioBuffer<float> minPhaseIRFromDb (const std::function<double (double)>& dbAt, double sampleRate, double lengthSec);

// Platz-Weiche: EQ-Kurve (1/6 Oktave) als Faltung
class MatchEQBlock : public MonoBlock
{
public:
    MatchEQBlock();
    enum P { pAmount, pLowCut, pHighCut, pLevel };
    static const std::vector<float>& bandFreqs();  // 1/6 Oktave, 25 Hz .. 16 kHz
    void prepare (double sampleRate, int maxBlock) override;
    void reset() override { conv.reset(); lowCut.reset(); highCut.reset(); }
    void processMono (float* x, int n) noexcept override;
    void messageThreadTick() override;
    void saveExtra (juce::ValueTree&) const override;
    void loadExtra (const juce::ValueTree&) override;
    juce::String getStatusText() const override { return source; }
    void setCurve (const std::vector<float>& db, const juce::String& src);  // Message-Thread
    double curveDb (double f) const;
    void getResponse (std::vector<float>& freqs, std::vector<float>& db);
private:
    void paramsChanged() override;
    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 256 } };
    Biquad lowCut, highCut;
    Smoother level;
    std::vector<float> curve;
    juce::String source;
    float lastAmount = -1;
    bool have = false;
    std::atomic<bool> dirty { true };
};
} // namespace dtm
