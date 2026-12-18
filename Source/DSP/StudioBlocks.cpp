#include "StudioBlocks.h"

namespace dtm
{
StudioFinishBlock::StudioFinishBlock() : MonoBlock (BlockType::StudioFinish) {}

void StudioFinishBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; maxBlockSize = maxBlock;
    mix.prepare (sr, 20.0f, 1.0f);
    level.prepare (sr, 20.0f, 1.0f);
    attack = (float) std::exp (-1.0 / (sr * 0.012));
    release = (float) std::exp (-1.0 / (sr * 0.160));
    gainSm = 1.0f;
    env = 0;
    firstUpdate = true;
    paramsChanged();
    mix.snap (mix.target);
    level.snap (level.target);
}

void StudioFinishBlock::reset()
{
    hp.reset(); mud.reset(); presence.reset(); warm.reset(); air.reset(); lpTop.reset();
    env = 0; gainSm = 1;
}

void StudioFinishBlock::paramsChanged()
{
    const int style = (int) param (pStyle);     // 0 Clean, 1 Crunch, 2 Lead
    const float pres = param (pPresence) / 10.0f, wrm = param (pWarm) / 10.0f, glue = param (pGlue) / 10.0f;
    loud = param (pLoud) / 10.0f;
    airDb = (param (pAir) / 10.0f - 0.5f) * 10.0f;   // +-5 dB (vorher +-3 dB bei 9 kHz: kaum hoerbar)

    hp.highPass (85.0, 0.707, sr);
    mud.peak (260.0, 1.1, -3.0 - 2.0 * wrm, sr);                   // Mulmigkeit raus
    presence.highShelf (3200.0, 0.7, (pres - 0.3f) * 6.0f, sr);      // Präsenz / Durchsetzung
    warm.lowShelf (120.0, 0.7, (wrm - 0.5f) * 4.0f, sr);            // Wärme
    air.highShelf (6500.0, 0.7, airDb, sr);
    lpTop.lowPass (14000.0, 0.7, sr);

    // Glue-Kompressor: je mehr Glue, desto früher und härter
    ratio = 1.0f + 3.5f * glue;
    thresh = -14.0f - 12.0f * glue;
    makeup = dbToGain (2.5f * glue);

    drive = style == 0 ? 1.1f : style == 1 ? 2.4f : 4.0f;
    ceiling = dbToGain (-1.0f);
    mix.set (juce::jlimit (0.0f, 1.0f, param (pMix) / 100.0f));
    level.set (dbToGain (param (pLevel)));
}

void StudioFinishBlock::processMono (float* x, int n) noexcept
{
    const float dl = dbToGain (loud * 6.0f);   // Lautheit vor dem Begrenzer
    for (int i = 0; i < n; ++i)
    {
        const float dry = x[i];
        float w = hp.process (dry);
        w = warm.process (mud.process (w));
        w = presence.process (w);

        // Glue: Huellkurve und Gain-Reduktion (in dB, weiche Kennlinie)
        const float a = std::abs (w);
        env = a > env ? a + (env - a) * attack : a + (env - a) * release;
        const float over = gainToDb (env + 1.0e-6f) - thresh;
        const float grDb = over > 0.0f ? over * (1.0f - 1.0f / ratio) : 0.0f;
        const float target = dbToGain (-grDb) * makeup;
        gainSm += (target - gainSm) * 0.2f;
        w *= gainSm;

        // Sättigung (Röhren-/Band-Färbung) und Begrenzer
        w = fastTanh (w * drive * dl) / std::sqrt (drive);
        w = ceiling * fastTanh (w / ceiling);
        w = lpTop.process (air.process (w));

        const float m = mix.next();
        x[i] = (dry * (1.0f - m) + w * m) * level.next();
    }
}
} // namespace dtm
