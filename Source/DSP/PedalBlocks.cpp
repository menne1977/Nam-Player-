#include "PedalBlocks.h"

namespace dtm
{
// ================================================================== Metal Zone
enum MzP { mDist, mLow, mMid, mMidF, mHigh, mLevel };

void MetalZoneBlock::prepareInternal()
{
    gain.prepare (osRate, 25.0f, 10.0f);
    level.prepare (sr, 25.0f, 1.0f);
    inHp.highPass1 (106.0, osRate);
    hump.bandPass (1000.0, 0.7, osRate);
    lp72.lowPass1 (7200.0, osRate);
    tilt.highShelf1 (340.0, -6.0, osRate);
    hp48.highPass1 (48.0, osRate);
    lp13k.lowPass1 (13000.0, osRate);
    clip.d.set (0, 1);
    clip.setup (2200.0, 10e-9, osRate);
    postShelf.highShelf1 (2800.0, -8.0, osRate);
    resetInternal();
}

void MetalZoneBlock::paramsChanged()
{
    const float d = param (mDist) / 10.0f;
    const float pot = (std::pow (10.0f, 2.0f * d) - 1.0f) / 99.0f; // Audio-Taper
    const float G = 1.0f + (1000.0f + 250000.0f * pot) / 1000.0f;   // x2 .. x252
    gain.set (G);
    gbw.lowPass1 (std::clamp (3.0e6 / G, 2000.0, osRate * 0.45), osRate);
    gy49.peak (4898.0, 2.2, 2.5, sr);
    gy105.peak (105.0, 3.0, 2.5, sr);
    eqLow.peak (105.0, 0.8, param (mLow), sr);
    eqMid.peak (param (mMidF), 1.1, param (mMid), sr);
    eqHigh.highShelf1 (2500.0, param (mHigh), sr);
    level.set (dbToGain (param (mLevel) - 13.0f));
}

void MetalZoneBlock::processOS (float* y, int n) noexcept
{
    const float rail = 3.9f;
    for (int i = 0; i < n; ++i)
    {
        float v = inHp.process (y[i]);
        // Vorstufe: Mittenhoecker per Gyrator (~+36 dB Spitze), Op-Amp begrenzt an den Rails
        v = v + 60.0f * hump.process (v);
        v = rail * fastTanh (v / rail);
        v = tilt.process (lp72.process (v));
        // Gain-Stufe
        v = hp48.process (v);
        v = v * gain.next();
        v = gbw.process (lp13k.process (v));
        v = rail * fastTanh (v / rail);
        // Siliziumdioden hinter 2,2 kOhm
        v = clip.process (v);
        y[i] = postShelf.process (v);
    }
}

void MetalZoneBlock::postProcess (float* x, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        float v = gy105.process (gy49.process (x[i]));
        v = eqHigh.process (eqMid.process (eqLow.process (v)));
        x[i] = v * level.next();
    }
}

double MetalZoneBlock::responseDb (double f) const
{
    return gy49.magnitudeDb (f, sr) + gy105.magnitudeDb (f, sr) + eqLow.magnitudeDb (f, sr) + eqMid.magnitudeDb (f, sr) + eqHigh.magnitudeDb (f, sr);
}

// ================================================================== Pedal-Werkstatt
namespace
{
struct OpAmp { double gbw; double slew; float headroom; };
const OpAmp opamps[] = {
    { 3.0e6, 1.7, 1.5f },   // JRC4558
    { 0.6e6, 0.3, 1.0f },   // LM308
    { 3.0e6, 13.0, 1.5f },  // TL072
    { 1.0e6, 0.5, 2.0f },   // uA741
    { 20.0e6, 50.0, 0.4f }, // diskret / schnell
};
const float forwardV[] = { 0.0f, 0.6f, 0.3f, 1.75f, 2.8f, 0.9f, 0.3f, 0.45f }; // pro Element (0 = keine)
} // namespace

void PedalLabBlock::prepareInternal()
{
    rf.prepare (osRate, 25.0f, 51000.0f);
    level.prepare (sr, 25.0f, 1.0f);
    preHp.highPass1 (15.0, osRate);
    resetInternal();
}

void PedalLabBlock::paramsChanged()
{
    const auto& oa = opamps[juce::jlimit (0, 4, (int) param (pOpamp))];
    pre = (int) param (pPre);
    const int fbEl = (int) param (pFbClip), gndEl = (int) param (pGndClip);
    const int fbN = (int) param (pFbCount) + 1, gndN = (int) param (pGndCount) + 1;
    const bool asym = param (pAsym) > 0.5f;
    useFb = fbEl > 0;
    useGnd = gndEl > 0;
    fb.d.setCounts (elementToDiode (fbEl), fbN + (asym ? 1 : 0), fbN);
    shunt.d.setCounts (elementToDiode (gndEl), gndN + (asym ? 1 : 0), gndN);

    const float d = param (pDrive) / 10.0f;
    const double Rf = 1000.0 + param (pRGain) * 1000.0 * d * d;
    rf.set ((float) Rf);
    const double G = 1.0 + Rf / R4;
    gbwLp.lowPass1 (std::clamp (oa.gbw / G, 300.0, osRate * 0.45), osRate);
    const double cfb = param (pFbCap) * 1e-12;
    if (cfb > 1e-13) fbLp.lowPass1 (std::min (osRate * 0.45, 1.0 / (2 * kPi * Rf * cfb)), osRate);
    else fbLp.setIdentity();
    inHp.highPass1 (param (pLowCut), osRate);
    shunt.setup (param (pRSeries) * 1000.0, 10e-9, osRate);
    rail = std::max (1.0f, param (pSupply) * 0.5f - oa.headroom);
    slewMax = (float) (oa.slew * 1.0e6 / osRate);

    // Pegelausgleich nach Clipping-Spannung (teilweise, damit LEDs trotzdem lauter sind)
    float clipV = rail;
    if (useGnd) clipV = std::min (clipV, forwardV[gndEl] * (float) gndN);
    else if (useFb) clipV = std::min (clipV, forwardV[fbEl] * (float) fbN + 0.3f);
    outScale = 0.6f / std::pow (std::max (0.2f, clipV), 0.75f);

    toneType = (int) param (pToneType);
    toneAmt = param (pTone) / 10.0f;
    switch (toneType)
    {
        case 0: toneA.lowPass1 (723.0, sr); break;                                                         // TS
        case 1: toneA.lowPass1 (1.0 / (2 * kPi * (1500.0 + 100000.0 * (1.0 - toneAmt) * (1.0 - toneAmt)) * 3.3e-9), sr); break; // RAT
        case 2: toneA.lowPass1 (480.0, sr); toneB.highPass1 (1000.0, sr); break;                           // Big Muff
        case 3: toneA.lowShelf (200.0, 0.7, (0.5 - toneAmt) * 18.0, sr); toneB.highShelf (2500.0, 0.7, (toneAmt - 0.5) * 18.0, sr); break; // Baxandall
        default: break;
    }
    toneC.lowPass (12000.0, 0.7, sr);
    level.set (dbToGain (param (pLevel)) * outScale);
}

void PedalLabBlock::processOS (float* y, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        float x = inHp.process (y[i]);
        // Transistor-Vorstufe (eigener Charakter)
        switch (pre)
        {
            case 1: { float u = x * 8.0f; u = u + 0.15f * u * u / (1.0f + std::abs (u)); x = u > 0 ? 2.0f * fastTanh (u / 2.0f) : 3.5f * fastTanh (u / 3.5f); break; }
            case 2: { float u = x * 5.0f + preBias; preBias += 0.0005f * (0.12f - preBias); u = u > 0 ? 1.0f * fastTanh (u) : 2.0f * fastTanh (u / 2.0f); x = u - 0.12f; break; }
            case 3: { float u = x * 4.0f; u = u + 0.3f * u * std::abs (u) / (1.0f + u * u * 0.1f); x = 2.0f * fastTanh (u / 2.0f); break; }
            case 4: { float u = x * 6.0f; x = 2.5f * fastTanh (u / 2.5f); break; }
            default: break;
        }
        x = preHp.process (x);
        // Op-Amp nicht-invertierend: Vout = Vin + Vfb
        const double Rf = rf.next();
        const double iin = fbLp.process (x) / R4;
        double v = useFb ? fb.solve (iin, Rf) : iin * Rf;
        float out = gbwLp.process (x + (float) v);
        // Slew-Rate-Begrenzung (z. B. LM308 im RAT)
        const float dlt = std::clamp (out - slewPrev, -slewMax, slewMax);
        out = slewPrev + dlt;
        slewPrev = out;
        out = rail * fastTanh (out / rail);
        if (useGnd) out = shunt.process (out);
        y[i] = out;
    }
}

void PedalLabBlock::postProcess (float* x, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        float v = x[i];
        switch (toneType)
        {
            case 0: { const float lp = toneA.process (v); v = lp + (v - lp) * (0.15f + 0.85f * toneAmt * toneAmt); break; }
            case 1: v = toneA.process (v); break;
            case 2: { const float lo = toneA.process (v), hi = toneB.process (v); v = (lo * (1.0f - toneAmt) + hi * toneAmt) * 1.8f; break; }
            case 3: v = toneB.process (toneA.process (v)); break;
            default: break;
        }
        x[i] = toneC.process (v) * level.next();
    }
}

// ================================================================== Modern Preamp
void LinearNet::finish()
{
    // Kondensatorzustaende uebernehmen, wenn sich nur Werte geaendert haben (gleiche Anzahl)
    if (keepCaps.size() == caps.size())
        for (size_t k = 0; k < caps.size(); ++k) { caps[k].v = keepCaps[k].v; caps[k].i = keepCaps[k].i * caps[k].g / std::max (1.0e-30, keepCaps[k].g); }
    double a[kMax][2 * kMax] {};
    for (int r = 0; r < n; ++r) { for (int c = 0; c < n; ++c) a[r][c] = G[r][c]; a[r][n + r] = 1.0; }
    for (int c = 0; c < n; ++c)
    {
        int p = c;
        for (int r = c + 1; r < n; ++r) if (std::abs (a[r][c]) > std::abs (a[p][c])) p = r;
        if (p != c) for (int k = 0; k < 2 * n; ++k) std::swap (a[c][k], a[p][k]);
        const double d = a[c][c] != 0.0 ? a[c][c] : 1.0e-30;
        for (int k = 0; k < 2 * n; ++k) a[c][k] /= d;
        for (int r = 0; r < n; ++r)
            if (r != c && a[r][c] != 0.0) { const double f = a[r][c]; for (int k = 0; k < 2 * n; ++k) a[r][k] -= f * a[c][k]; }
    }
    for (int r = 0; r < n; ++r) for (int c = 0; c < n; ++c) inv[r][c] = a[r][n + c];
}

double LinearNet::process (double vin, int outNode) noexcept
{
    double b[kMax] {};
    b[src] += gSrc * vin;
    for (auto& k : caps)
    {
        const double ieq = k.g * k.v + k.i;   // Trapez-Ersatzstromquelle
        if (k.a >= 0) b[k.a] += ieq;
        if (k.b >= 0) b[k.b] -= ieq;
    }
    for (int r = 0; r < n; ++r) { double acc = 0; for (int c = 0; c < n; ++c) acc += inv[r][c] * b[c]; v[r] = acc; }
    for (auto& k : caps)
    {
        const double vn = (k.a >= 0 ? v[k.a] : 0.0) - (k.b >= 0 ? v[k.b] : 0.0);
        const double ieq = k.g * k.v + k.i;
        k.i = k.g * vn - ieq;
        k.v = vn;
    }
    return v[outNode];
}

static inline float mpClip (float v, float rail) noexcept
{
    const float x = v / rail, x2 = x * x;
    return rail * x / std::sqrt (std::sqrt (1.0f + x2 * x2));   // Op-Amp an der Versorgung (TL07x, 9 V)
}

// Endstufen-Klangformung je Kanal: Tiefen-Shelf {f,q,dB}, Mitten-Glocke {f,q,dB}, Hoehen-Shelf {f,q,dB}
static const double kIc3bFc = 9000.0;
static const double kPowerEq[2][9] = {
    { 144.0, 1.38, 15.0,  141.0, 3.0, -4.8,  4000.0, 0.64, 22.0 },   // Lila
    { 110.0, 1.50,  7.0,  246.0, 1.0, -3.6,  4000.0, 0.68, 12.0 } }; // Rot

static const double kPowerSat[2] = { 6.0, 3.5 };   // Schwelle der Endstufen-Saettigung (Lila, Rot)

static double audioTaper (double x) { return (std::pow (10.0, 2.0 * x) - 1.0) / 99.0; }

void ModernPreBlock::prepareInternal()
{
    rf.prepare (osRate, 25.0f, 556000.0f);
    level.prepare (sr, 25.0f, 1.0f);
    s3Clip.d.set (0, 2);                 // 2 x 1N4148 je Richtung (nur Lila)
    led.d.set (2, 1);                    // rote LEDs gegen Masse
    led.setup (4700.0, 10e-9, osRate);
    firstUpdate = true;
}

void ModernPreBlock::resetInternal()
{
    s3Clip.v = 0; led.reset(); tone.reset(); mid.reset(); pwLs.reset(); pwPk.reset(); pwHs.reset(); swBright.reset(); swFat.reset();
}

void ModernPreBlock::paramsChanged()
{
    model = (int) param (pModel);
    const bool lila = model == 0;
    const int aggr = juce::jlimit (0, 2, (int) param (pAggr));   // 0 weich (nur R10, nur C3), 1 normal (R8), 2 aggressiv (R9)
    // Masseleitung der Gain-Stufe: R10 33k parallel zu (R8 33k | R9 10k) in Reihe mit C6 220 nF
    rLeg = aggr == 0 ? 33000.0 : aggr == 1 ? 16500.0 : 1.0 / (1.0 / 33000.0 + 1.0 / 10000.0);
    const double gainPot = param (pGain) / 10.0;                 // B1M linear
    const double Rf = 56000.0 + 1.0e6 * gainPot;
    rf.set ((float) Rf);
    const double cCpl = lila ? 4.4e-9 : (aggr == 0 ? 4.7e-9 : 6.9e-9);   // C3 (+ C4 ueber den Schalter)

    inHp.highPass1 (15.0, osRate);
    cplHp.highPass1 (1.0 / (2.0 * kPi * 33000.0 * cCpl), osRate);
    lp1.lowPass1 (1.0 / (2.0 * kPi * 10000.0 * 1e-9), osRate);
    legHp.highPass1 (1.0 / (2.0 * kPi * rLeg * 220e-9), osRate);
    fbLp.lowPass1 (1.0 / (2.0 * kPi * Rf * 100e-12), osRate);
    if (lila) { s3Hp.highPass1 (1.0 / (2.0 * kPi * 22000.0 * 22e-9), osRate); s3Lp.lowPass1 (1.0 / (2.0 * kPi * 56000.0 * 100e-12), osRate); }
    else      { s3Hp.highPass1 (1.0 / (2.0 * kPi * 10000.0 * 4.7e-6), osRate); s3Lp.lowPass1 (1.0 / (2.0 * kPi * 150000.0 * 100e-12), osRate); }
    s4Lp.lowPass1 (1.0 / (2.0 * kPi * 82000.0 * 100e-12), osRate);
    ledHp.highPass1 (120.0, osRate);
    ic3bLp.lowPass1 (kIc3bFc, osRate);
    ic3aGain = lila ? 1.0 + 22.0 / 150.0 : 1.0 + 10.0 / 1000.0;

    // Passive Bass/Treble-Regelung (Knoten: 0 A, 1 n1, 2 O, 3 n2, 4 n3, 5 Wb, 6 n4, 7 P, 8 Q), Quelle ueber R16 56k an A
    const double t = audioTaper (param (pTreble) / 10.0), bs = audioTaper (param (pBass) / 10.0);
    tone.begin (9, 0, 56000.0, osRate);
    tone.C (0, -1, lila ? 4.7e-9 : 1e-9);                         // C13
    tone.C (0, 1, lila ? 4.7e-9 : 4.7e-9);                        // C16
    tone.R (1, 2, 50000.0 * (1.0 - t) + 1.0); tone.R (2, 3, 50000.0 * t + 1.0);   // Treble A50k
    tone.C (3, -1, 47e-9);                                        // C17
    tone.R (0, 4, lila ? 82000.0 : 100000.0);                     // R17
    tone.R (4, 5, 100000.0 * (1.0 - bs) + 1.0); tone.R (5, 6, 100000.0 * bs + 1.0);   // Bass A100k
    tone.C (4, 5, 47e-9); tone.C (5, 6, 100e-9);                  // C14, C15
    tone.R (6, -1, 2000.0);                                       // R18
    tone.R (5, 2, 4700.0);                                        // R20
    tone.R (2, 7, 100000.0);                                      // R21
    tone.C (7, 8, 47e-9); tone.R (8, -1, 470000.0);               // C18, R22
    tone.finish();

    // Mitten-Netzwerk hinter dem Puffer (Knoten 0 U, 1 K, 2 M): Mid-Poti B100k, C21/C22 10 nF, R26 10k
    const double m = param (pMid) / 10.0;
    midRa = 100000.0 * (1.0 - m) + 1.0; midRb = 100000.0 * m + 1.0;
    mid.begin (3, 0, 1.0, osRate);
    mid.R (0, 1, midRa + midRb);
    mid.C (1, 2, 10e-9); mid.C (0, 2, 10e-9); mid.R (2, -1, 10000.0);
    mid.finish();

    const double* q = kPowerEq[lila ? 0 : 1];
    pwLs.lowShelf (q[0], q[1], q[2], osRate);
    pwPk.peak (q[3], q[4], q[5], osRate);
    pwHs.highShelf (q[6], q[7], q[8], osRate);
    satThr = (float) kPowerSat[lila ? 0 : 1];
    swBright.highShelf (8000.0, 0.7, param (pBright) > 0.5f ? 8.0 : 0.0, sr);
    swFat.lowShelf (70.0, 0.7, param (pFat) > 0.5f ? 5.0 : 0.0, sr);
    // Ausgangspegel: auf die Captures des Originals abgeglichen (Lila/Rot unterscheiden sich in der Verstaerkung)
    level.set (dbToGain (param (pLevel) - 21.0f - (lila ? 8.7f : 2.0f)));
}

void ModernPreBlock::processOS (float* y, int n) noexcept
{
    const float rail = 3.5f;
    const bool lila = model == 0;
    for (int i = 0; i < n; ++i)
    {
        // Eingangsstufe (x 2,7)
        float v = mpClip (2.745f * inHp.process (y[i]), rail);
        // Kopplung (strafft den Bass) und HF-Filter
        v = lp1.process (cplHp.process (v));
        // Gain-Stufe: Ausgang = Eingang + Rf/Rleg * Hochpass(Eingang), Rf parallel 100 pF
        const double Rf = rf.next();
        const float boost = fbLp.process ((float) (Rf / rLeg) * legHp.process (v));
        v = mpClip (v + boost, rail);
        // Stufe 3 (invertierend)
        if (lila)
        {
            const double iin = s3Hp.process (v) / 22000.0;
            v = mpClip (-s3Lp.process ((float) s3Clip.solve (iin, 56000.0)), rail);
            v = mpClip (-s4Lp.process (17.45f * v), rail);           // Stufe 4: x 17,4
        }
        else
            v = mpClip (-s3Lp.process (15.0f * s3Hp.process (v)), rail);
        // LED-Clipping gegen Masse hinter 4,7k (mit 10 nF)
        v = led.process (ledHp.process (v));
        // Passive Klangregelung, Puffer, Mitten-Netzwerk, Endstufe x 48 mit 100 pF
        float tv = (float) tone.process (v, 2) * (float) ic3aGain;
        const double kNode = mid.process (tv, 1);
        const float w = (float) (tv - (tv - kNode) * midRa / (midRa + midRb));
        v = mpClip (w + ic3bLp.process (47.0f * w), rail);
        // Endstufe: Klangformung (Resonanz/Praesenz), danach weiche, leicht unsymmetrische Roehren-Saettigung
        v = pwHs.process (pwPk.process (pwLs.process (v)));
        v = v > 0.0f ? satThr * fastTanh (v / satThr) : 0.92f * satThr * fastTanh (v / (0.92f * satThr));
        y[i] = v;
    }
}

void ModernPreBlock::postProcess (float* x, int n) noexcept
{
    for (int i = 0; i < n; ++i) x[i] = swFat.process (swBright.process (x[i])) * level.next();
}
} // namespace dtm
