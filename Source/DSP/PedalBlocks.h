#pragma once
#include "DriveBlocks.h"

namespace dtm
{
// ================================================================== Metal Zone (MT-2-Art)
// Stufen nach der Schaltungsanalyse von ElectricDruid: FET-Buffer, 106-Hz-Hochpass, Gyrator-Mittenhoecker (~1 kHz),
// Gain-Stufe x2..x252 mit 47-pF-Tiefpass, Siliziumdioden hinter 2,2 kOhm, Gyrator-Filter 4,9 kHz / 105 Hz,
// Low/High +-15 dB und durchstimmbare Mitten 240 Hz .. 4,7 kHz +-15 dB.
class MetalZoneBlock : public OversampledMono
{
public:
    MetalZoneBlock() : OversampledMono (BlockType::MetalZone, 2) {}
    double responseDb (double f) const;
protected:
    void prepareInternal() override;
    void resetInternal() override { clip.reset(); }
    void paramsChanged() override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    Biquad inHp, hump, lp72, tilt, hp48, lp13k, gbw, postShelf;
    Biquad gy49, gy105, eqLow, eqMid, eqHigh;
    ShuntClipper clip;
    Smoother gain, level;
};

// ================================================================== Modern Preamp (Lila G3-Art / Rot G4-Art)
// Kleines lineares Netzwerk (Widerstaende, Kondensatoren, eine Spannungsquelle), trapezfoermig pro Sample geloest.
struct LinearNet
{
    static constexpr int kMax = 10;
    int n = 0, src = 0;            // Knotenzahl, Knoten an dem die Quelle (ueber gSrc) haengt
    double gSrc = 1.0, T = 1.0 / 192000.0;
    struct Cap { int a, b; double g, v = 0, i = 0; };
    std::vector<Cap> caps;
    double G[kMax][kMax] {}, inv[kMax][kMax] {}, v[kMax] {};
    void begin (int nodes, int srcNode, double srcR, double fs) { n = nodes; src = srcNode; gSrc = 1.0 / srcR; T = 1.0 / fs; for (auto& r : G) for (auto& c : r) c = 0; keepCaps = caps; caps.clear(); G[src][src] += gSrc; }
    void R (int a, int b, double r) { const double g = 1.0 / std::max (r, 1.0e-3); stamp (a, b, g); }
    void C (int a, int b, double c) { Cap k { a, b, 2.0 * c / T }; stamp (a, b, k.g); caps.push_back (k); }
    void finish();                 // invertieren, Kondensatorzustaende uebernehmen
    double process (double vin, int outNode) noexcept;
    void reset() { for (auto& k : caps) k.v = k.i = 0; for (auto& x : v) x = 0; }
private:
    std::vector<Cap> keepCaps;
    void stamp (int a, int b, double g) { if (a >= 0) G[a][a] += g; if (b >= 0) G[b][b] += g; if (a >= 0 && b >= 0) { G[a][b] -= g; G[b][a] -= g; } }
};

class ModernPreBlock : public OversampledMono
{
public:
    ModernPreBlock() : OversampledMono (BlockType::ModernPre, 2) {}
    enum P { pModel, pGain, pBass, pMid, pTreble, pAggr, pLevel, pBright, pFat };
protected:
    void prepareInternal() override;
    void resetInternal() override;
    void paramsChanged() override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    Biquad swBright, swFat;            // Schalter Bright (Hoehen-Shelf) und Fat (Tiefen-Shelf), an Captures gemessen
    float satThr = 2.0f;
    int model = 0;
    double rLeg = 16500.0;
    Biquad inHp, cplHp, lp1, legHp, fbLp, s3Hp, s3Lp, s4Lp, ledHp, ic3bLp;
    Biquad pwLs, pwPk, pwHs;           // Endstufen-Klangformung (Resonanz, Praesenz), an Captures angepasst
    FeedbackClipper s3Clip;
    ShuntClipper led;
    LinearNet tone, mid;
    double midRa = 50000.0, midRb = 50000.0, ic3aGain = 1.15;
    Smoother rf, level;
};

// ================================================================== Pedal-Werkstatt
class PedalLabBlock : public OversampledMono
{
public:
    PedalLabBlock() : OversampledMono (BlockType::PedalLab, 2) {}
    enum P { pOpamp, pPre, pFbClip, pFbCount, pGndClip, pGndCount, pAsym, pDrive, pRGain, pRSeries, pFbCap, pLowCut, pToneType, pTone, pSupply, pLevel };
    static int elementToDiode (int e) { return e <= 0 ? 7 : e - 1; } // 0 = keine
protected:
    void prepareInternal() override;
    void resetInternal() override { fb.v = 0; shunt.reset(); preBias = 0; slewPrev = 0; }
    void paramsChanged() override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    FeedbackClipper fb;
    ShuntClipper shunt;
    bool useFb = true, useGnd = false;
    int pre = 0, toneType = 0;
    float rail = 3.5f, slewMax = 1.0f, slewPrev = 0, preBias = 0, outScale = 1.0f, toneAmt = 0.5f;
    Biquad inHp, preHp, fbLp, gbwLp, toneA, toneB, toneC;
    Smoother rf, level;
    double R4 = 4700.0;
};
} // namespace dtm
