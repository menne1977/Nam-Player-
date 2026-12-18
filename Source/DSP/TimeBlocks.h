#pragma once
#include "Block.h"

namespace dtm
{
// ================================================================== Delay
class DelayBlock : public Block
{
public:
    DelayBlock() : Block (BlockType::Delay) {}
    enum P { pType, pTime, pSync, pFb, pMix, pLowCut, pHighCut, pMod, pModRate, pAge, pDuck, pWidth };
    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void process (float* L, float* R, int n, bool& stereo) noexcept override;
    bool hasTrails() const override { return true; }
    float currentTimeMs() const { return timeMs.target; }
protected:
    void paramsChanged() override;
    void perBlockUpdate() override;
private:
    std::array<DelayLine, 2> lines;
    std::array<Biquad, 2> hp, lp, lp2;
    Smoother timeMs;
    LFO wow, flutter;
    EnvFollower duckEnv;
    Rng rng { 7 };
    float drift = 0;
    int revPos = 0, revN = 24000;
};

// ================================================================== Hall
class ReverbBlock : public Block
{
public:
    ReverbBlock() : Block (BlockType::Reverb) {}
    enum P { pType, pDecay, pPre, pSize, pDamp, pLowCut, pMod, pDiff, pWidth, pMix, pShimmer };
    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void process (float* L, float* R, int n, bool& stereo) noexcept override;
    bool hasTrails() const override { return true; }
protected:
    void paramsChanged() override;
private:
    static constexpr int N = 8;
    std::array<DelayLine, N> lines;
    std::array<float, N> len {}, g {};
    std::array<OnePole, N> damp;
    std::array<LFO, N> mods;
    DelayLine pre;
    struct AP { DelayLine d; float len = 100, g = 0.6f; };
    std::array<AP, 4> diff;
    std::array<AP, N> loopAp;   // Allpass in jeder Rueckkopplung: macht den Nachhall dicht statt metallisch
    // Feder
    std::array<DelayLine, 2> springLine;
    std::array<std::array<float, 16>, 2> springAp {};
    std::array<OnePole, 2> springLp;
    std::array<Biquad, 2> springHp;
    float springG = 0.8f, springLen[2] { 1000, 1200 };
    std::array<Biquad, 2> outHp;
    int type = 1;
    float sizeScale = 1, modDepth = 0;
    PitchShifter shimmerPS;
    OnePole shimmerLp;
    float shimmerAmt = 0, shimmerFb = 0;
};
} // namespace dtm
