#pragma once
#include "Block.h"

namespace dtm
{
// ================================================================== Studio-Finish
// Fertig gemischter Klang: Der Block nimmt das Signal aus der Kette, formt es wie ein Studio-Mix
// (Tiefen-Filter, Mitten-Politur, Glue-Kompression, Sättigung, Begrenzer, Luft oben) und mischt
// trockenes und bearbeitetes Signal mit dem Regler "Mix". Mix = 100 % → nur das bearbeitete Signal.
class StudioFinishBlock : public MonoBlock
{
public:
    StudioFinishBlock();
    enum P { pMix, pStyle, pPresence, pWarm, pGlue, pLoud, pAir, pLevel };
    void prepare (double sampleRate, int maxBlock) override;
    void reset() override;
    void processMono (float* x, int n) noexcept override;

protected:
    void paramsChanged() override;

private:
    Biquad hp, mud, presence, warm, air, lpTop;
    Smoother mix, level;
    float env = 0, attack = 0, release = 0, thresh = -20, ratio = 2, makeup = 1, drive = 1, ceiling = 0.9f, loud = 1, airDb = 0;
    float gainSm = 1;
};
} // namespace dtm
