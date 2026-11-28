#pragma once
#include "DriveBlocks.h"   // OversampledMono (4x Oversampling)
#include "DspUtil.h"

namespace dtm
{
// DTM Titan Zerre: eigener Verzerrer, bewusst trocken (kein Hall).
//  - Tiefen-Schnitt vor der Verzerrung (matschige Bässe raus), Mitten-Anhebung vor dem Clipping (Definition).
//  - Drei Bänder mit eigener Härte: Bass weich (Fülle), Mitte und Höhen folgen dem Anschlag.
//  - Anschlagsabhängige Härte: harter Anschlag klippt steiler, sanfter Anschlag bleibt weicher (Dynamik bleibt).
//  - Bass nach der Verzerrung wieder dazumischen, Höhen-Regler gegen Fizz.
class TitanZerreBlock : public OversampledMono
{
public:
    TitanZerreBlock() : OversampledMono (BlockType::TitanZerre, 2) {}
    enum P { pDrive, pMid, pHigh, pTight, pDyn, pBassAdd, pLevel, pPlek, pSag, pRes };

protected:
    void prepareInternal() override
    {
        env = fastEnv = 0.0f;
        fA = (float) std::exp (-1.0 / (osRate * 0.0001));
        fR = (float) std::exp (-1.0 / (osRate * 0.003));
        atkC = (float) std::exp (-1.0 / (osRate * 0.002));
        relC = (float) std::exp (-1.0 / (osRate * 0.060));
        levelS.prepare (sr, 20.0f, 1.0f);
        sagAtk = (float) std::exp (-1.0 / (sr * 0.005));
        sagRel = (float) std::exp (-1.0 / (sr * 0.120));
        resetInternal();
        paramsChanged();
    }
    void resetInternal() override
    {
        for (auto* b : { &preHp, &preMid, &postLp, &resLo, &resHi }) b->reset();
        sagEnv = 0.0f;
        for (auto* b : { &lowLp, &hiHp }) b->reset();
        env = fastEnv = 0.0f;
    }
    void paramsChanged() override
    {
        const float drive = param (pDrive) / 10.0f;            // 0..1
        const float dDb = drive * 36.0f;                       // 0..36 dB Verstaerkung
        lowG  = dbToGain (dDb - 6.0f);                         // Bass: weicher, mehr Fuelle
        midG  = dbToGain (dDb);
        highG = dbToGain (dDb - 3.0f);
        dyn = param (pDyn) / 10.0f;
        bassAdd = param (pBassAdd) / 10.0f * 0.8f;
        plek = param (pPlek) / 10.0f;
        cas = juce::jlimit (0.0f, 1.0f, (param (pDrive) - 5.0f) / 3.0f);   // zweite Verzerrungsstufe ab Druck 5
        cascG = dbToGain (juce::jmax (0.0f, param (pDrive) - 5.0f) * 2.5f);
        cas3 = juce::jlimit (0.0f, 1.0f, (param (pDrive) - 6.0f) / 4.0f);   // dritte Stufe ab Druck 6
        cas3G = dbToGain (juce::jmax (0.0f, param (pDrive) - 6.0f) * 2.0f);
        cas4 = juce::jlimit (0.0f, 1.0f, (param (pDrive) - 8.0f) / 3.0f);   // vierte Stufe ab Druck 8
        cas4G = dbToGain (juce::jmax (0.0f, param (pDrive) - 8.0f) * 2.0f);
        cas5 = juce::jlimit (0.0f, 1.0f, (param (pDrive) - 10.0f) / 2.0f);  // fuenfte Stufe ab Druck 10
        cas5G = dbToGain (juce::jmax (0.0f, param (pDrive) - 10.0f) * 2.0f);
        makeup = dbToGain (juce::jmax (0.0f, param (pDrive) - 8.0f) * 1.0f);  // bis +6 dB lauter
        levelS.set (dbToGain (param (pLevel)) * 0.5f);

        const double tight = juce::jlimit (60.0, 260.0, (double) param (pTight));
        preHp.highPass (tight, 0.707, sr);
        preMid.peak (900.0, 0.9, (param (pMid) - 5.0) * 0.9, sr);   // +/- 4.5 dB
        postLp.lowPass (2500.0 + param (pHigh) * 1000.0, 0.707, sr); // Hoehen-Kontrolle nach dem Clipping
        const double resAmt = param (pRes) / 10.0;                   // Lautsprecher-Resonanz: Fuelle bei 100 Hz, Praesenz bei 3.5 kHz
        resLo.peak (100.0, 0.8, 4.0 * resAmt, sr);
        resHi.peak (3500.0, 1.0, 3.0 * resAmt, sr);
        sagAmt = param (pSag) / 10.0f;                              // Endstufen-Sag: Pegel sinkt bei dichtem Spiel
        lowLp.lowPass (260.0, 0.707, osRate);
        hiHp.highPass (2200.0, 0.707, osRate);
    }

    void preProcess (float* x, int n) noexcept override
    {
        for (int i = 0; i < n; ++i) x[i] = preMid.process (preHp.process (x[i]));
    }

    void processOS (float* y, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float x = y[i];
            // Anschlag: Huellkurve, 0..1 bei kraeftigem Anschlag
            const float a = std::abs (x);
            env = a > env ? atkC * env + (1.0f - atkC) * a : relC * env + (1.0f - relC) * a;
            fastEnv = a > fastEnv ? fA * fastEnv + (1.0f - fA) * a : fR * fastEnv + (1.0f - fR) * a;
            const float trN = juce::jlimit (0.0f, 1.0f, (fastEnv - env) * 8.0f);   // Anschlag-Transient (Plek)
            const float att = juce::jlimit (0.0f, 1.0f, env * 6.0f);
            const float hard = dyn * att + (1.0f - dyn) * 0.5f;   // Haerte 0 (weich) .. 1 (hart)

            // komplementaere Bandteilung: Summe bleibt exakt x
            const float low = lowLp.process (x);
            const float rest = x - low;
            const float high = hiHp.process (rest);
            const float mid = rest - high;

            const float yl = shape (low * lowG, 0.0f);
            float ym = shape (mid * midG, hard);
            if (cas > 0.0f) ym = (1.0f - cas) * ym + cas * shape (ym * cascG, 1.0f);   // zweite Stufe: mehr Verzerrung
            const float yh = shape (high * highG * (1.0f + 3.0f * plek * trN), 0.5f * hard);   // Plek-Kratzen vor dem Clipping
            const float sum = yl + ym + yh + bassAdd * low;
            // dritte Stufe ab hohem Druck: schleift das Gesamtsignal nochmal hart
            const float s3 = cas3 > 0.0f ? (1.0f - cas3) * sum + cas3 * shape (sum * cas3G, 1.0f) : sum;
            // vierte und fuenfte Stufe ab Druck 8 und 10, dazu Ausgangs-Anhebung; die Begrenzung haelt alles unter 0 dBFS
            const float s4 = cas4 > 0.0f ? (1.0f - cas4) * s3 + cas4 * shape (s3 * cas4G, 1.0f) : s3;
            const float s5 = cas5 > 0.0f ? (1.0f - cas5) * s4 + cas5 * shape (s4 * cas5G, 1.0f) : s4;
            y[i] = fastTanh (0.8f * makeup * s5);
        }
    }

    void postProcess (float* x, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            float v = resHi.process (resLo.process (postLp.process (x[i])));
            const float a = std::abs (v);
            sagEnv = a > sagEnv ? sagAtk * sagEnv + (1.0f - sagAtk) * a : sagRel * sagEnv + (1.0f - sagRel) * a;
            v *= 1.0f / (1.0f + sagAmt * 0.5f * sagEnv);
            x[i] = v * levelS.next();
        }
    }

private:
    // weich (tanh) gemischt mit hartem Abschneiden: h = 0 weich, h = 1 hart
    static float shape (float v, float h) noexcept
    {
        const float soft = fastTanh (v);
        const float hardC = juce::jlimit (-1.0f, 1.0f, v);
        return (1.0f - h) * soft + h * hardC;
    }

    Biquad preHp, preMid, postLp, lowLp, hiHp, resLo, resHi;
    float sagAmt = 0.0f, sagEnv = 0.0f, sagAtk = 0.0f, sagRel = 0.0f;
    float lowG = 1.0f, midG = 1.0f, highG = 1.0f;
    float dyn = 0.5f, bassAdd = 0.0f, env = 0.0f, atkC = 0.0f, relC = 0.0f;
    float plek = 0.0f, cas = 0.0f, cas3 = 0.0f, cas3G = 1.0f, cas4 = 0.0f, cas4G = 1.0f, cas5 = 0.0f, cas5G = 1.0f, makeup = 1.0f, cascG = 1.0f, fastEnv = 0.0f, fA = 0.0f, fR = 0.0f;
    Smoother levelS;
};
} // namespace dtm
