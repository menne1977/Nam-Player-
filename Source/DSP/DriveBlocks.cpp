#include "DriveBlocks.h"

namespace dtm
{
// ================================================================== Dioden
void DiodePair::set (int type, int count)
{
    const double Vt = 0.02585;
    const double N = (double) juce::jlimit (1, 3, count);
    auto mk = [&] (double Is, double n) { DiodeModel m; m.Is = Is; m.nVt = n * Vt * N; return m; };
    none = false;
    switch (type)
    {
        case 0: pos = neg = mk (2.52e-9, 1.752); break;   // 1N4148
        case 1: pos = neg = mk (2.0e-7, 1.30); break;     // 1N34A Germanium
        case 2: pos = neg = mk (2.1e-18, 2.0); break;     // LED rot (~1,75 V)
        case 3: pos = neg = mk (1.6e-22, 2.5); break;     // LED blau (~2,8 V)
        case 4: pos = neg = mk (4.0e-9, 2.8); break;      // MOSFET (weiches Knie ~0,9 V)
        case 5: pos = neg = mk (2.5e-8, 1.10); break;     // Schottky 1N5817
        case 6: pos = mk (2.52e-9, 1.752); neg = mk (2.0e-7, 1.30); break; // asymmetrisch Si/Ge
        default: none = true; pos = neg = mk (1e-30, 1.0); break;
    }
}

void DiodePair::setCounts (int type, int nPos, int nNeg)
{
    DiodePair a, b;
    a.set (type, nPos);
    b.set (type, nNeg);
    pos = a.pos;
    neg = b.neg;
    none = a.none;
}

// ================================================================== Booster
enum BoostP { bType, bGain, bTone, bLevel, bLowCut };

void BoostBlock::prepareInternal()
{
    gain.prepare (osRate, 20.0f, 1.0f);
    level.prepare (sr, 20.0f, 1.0f);
    gridBias = 0;
}

void BoostBlock::paramsChanged()
{
    const int t = (int) param (bType);
    const float tone = param (bTone) / 10.0f;
    inHp.highPass1 (param (bLowCut), osRate);
    gain.set (dbToGain (param (bGain)));
    switch (t)
    {
        case 1: // Treble Booster: Rangemaster-artig
            shapeA.highPass1 (900.0 + 1600.0 * (1.0 - tone), osRate);
            shapeB.highShelf1 (3000.0, -3.0, osRate);
            break;
        case 2: // Mid Boost
            shapeA.peak (700.0 + 500.0 * tone, 0.8, 9.0, osRate);
            shapeB.highPass1 (120.0, osRate);
            break;
        case 3: // Roehren-Boost
            shapeA.lowShelf1 (120.0, -3.0, osRate);
            shapeB.highShelf1 (2500.0, (tone - 0.5) * 8.0, osRate);
            break;
        default: // Clean
            shapeA.setIdentity();
            shapeB.setIdentity();
            break;
    }
    toneLo.lowShelf (250.0, 0.7, (0.5 - tone) * 8.0, sr);
    toneHi.highShelf (2500.0, 0.7, (tone - 0.5) * 8.0, sr);
    level.set (dbToGain (param (bLevel)));
}

void BoostBlock::processOS (float* y, int n) noexcept
{
    const int t = (int) param (bType);
    for (int i = 0; i < n; ++i)
    {
        float v = inHp.process (y[i]);
        v = shapeB.process (shapeA.process (v)) * gain.next();
        switch (t)
        {
            case 1: // Germanium-Transistor: asymmetrisch, weich
                v = v > 0 ? 1.6f * fastTanh (v / 1.6f) : 2.4f * fastTanh (v / 2.4f);
                break;
            case 3: // Triode
            {
                float u = v + gridBias;
                if (u > 0.6f) gridBias -= (u - 0.6f) * 0.002f;
                gridBias *= 0.9997f;
                u = u + 0.12f * u * u / (1.0f + std::abs (u));
                v = u > 0 ? 1.2f * fastTanh (u / 1.2f) : softLimit (u, 2.8f, 3.0f);
                break;
            }
            default: // JFET: sehr weich, viel Headroom
                v = softLimit (v, 3.5f, 2.0f);
                break;
        }
        y[i] = v;
    }
}

void BoostBlock::postProcess (float* x, int n) noexcept
{
    const int t = (int) param (bType);
    for (int i = 0; i < n; ++i)
    {
        float v = x[i];
        if (t == 0 || t == 2) v = toneHi.process (toneLo.process (v));
        x[i] = v * level.next();
    }
}

// ================================================================== Drive
enum DriveP { dMode, dDrive, dTone, dLevel, dDiode, dCount, dClip, dRGain, dRSeries, dLowCut, dMix, dSupply, dFat, dAttack };

void DriveBlock::prepareInternal()
{
    rf.prepare (osRate, 25.0f, 51000.0f);
    atkFa = (float) std::exp (-1.0 / (sr * 0.0005)); atkFr = (float) std::exp (-1.0 / (sr * 0.03));
    atkSa = (float) std::exp (-1.0 / (sr * 0.03));   atkSr = (float) std::exp (-1.0 / (sr * 0.3));
    gainAmt.prepare (osRate, 25.0f, 1.0f);
    level.prepare (sr, 25.0f, 1.0f);
    mix.prepare (sr, 25.0f, 0.0f);
    dry.assign ((size_t) maxBlockSize, 0.0f);
    resetInternal();
}

void DriveBlock::preProcess (float* x, int n) noexcept
{
    std::copy (x, x + n, dry.begin());
    if (attackMode == 2)
    {
        // Rauer Anschlag: schnelle gegen langsame Huellkurve erkennt den Anschlag; in diesem Moment Hoehen (ab 1,2 kHz)
        // und etwas Pegel dazu, bevor das Signal ins Clipping geht. Der ausklingende Ton bleibt unveraendert.
        for (int i = 0; i < n; ++i)
        {
            const float v = x[i], a = std::abs (v);
            atkEnvF = a > atkEnvF ? a + (atkEnvF - a) * atkFa : a + (atkEnvF - a) * atkFr;
            atkEnvS = a > atkEnvS ? a + (atkEnvS - a) * atkSa : a + (atkEnvS - a) * atkSr;
            const float t = juce::jlimit (0.0f, 1.0f, (atkEnvF - atkEnvS) / (atkEnvF + 1.0e-6f));
            x[i] = v + t * (2.5f * atkHp.process (v) + 0.4f * v);
        }
    }
}

void DriveBlock::resetInternal()
{
    fb.v = fb2.v = 0;
    shunt.reset(); shunt2.reset();
    slewPrev = 0.0f;
    atkEnvF = atkEnvS = 0.0f;
}

void DriveBlock::paramsChanged()
{
    mode = (int) param (dMode);
    const int clip = (int) param (dClip);
    fbClip = clip == 0 || clip == 2;
    gndClip = clip == 1 || clip == 2;
    const int diode = (int) param (dDiode), cnt = (int) param (dCount) + 1;
    fb.d.set (diode, cnt);
    shunt.d.set (diode, cnt);
    fb2.d.set (0, 1);
    shunt2.d.set (diode, cnt);

    const float d = param (dDrive) / 10.0f;
    const double pot = std::pow ((double) d, 1.6); // Audio-Taper (etwas steiler als quadratisch: mehr Zerre schon in der Mitte)
    const double rgain = param (dRGain) * 1000.0;
    const double rs = param (dRSeries) * 1000.0;
    const float tone = param (dTone) / 10.0f;
    toneAmt = tone;
    rail = std::max (1.5f, param (dSupply) * 0.5f - 1.0f);
    const double lowcut = param (dLowCut);

    inHp.highPass1 (20.0, osRate);
    double Rf = 51000.0 + rgain * pot;
    double Gmid = 1.0;

    switch (mode)
    {
        case 0: // Screamer: Gain-Zweig hochpass-gefiltert, Dioden in Rueckkopplung, 51 pF
        default:
            R4 = 4700.0;
            gainHp.highPass1 (lowcut, osRate);
            capLp.lowPass1 (1.0 / (2 * kPi * Rf * 51e-12), osRate);
            Gmid = 1.0 + Rf / R4;
            gbwLp.lowPass1 (std::min (osRate * 0.45, 3.0e6 / Gmid), osRate);
            shunt.setup (rs, 47e-9, osRate);
            toneA.lowPass1 (723.0, sr);
            toneB.lowPass1 (6500.0 + 3000.0 * tone, sr);
            break;
        case 1: // Transparent (Klon-Art): Gain bis ca. 100-fach (40 dB) um 1 kHz, Germanium gegen Masse, Clean-Mischung
            R4 = 1000.0;
            Rf = rgain * pot;
            gainHp.highPass1 (lowcut, osRate);
            capLp.lowPass1 (1.0 / (2 * kPi * Rf * 3.9e-9 * 0.1), osRate);
            Gmid = 1.0 + Rf / R4;
            gbwLp.lowPass1 (std::min (osRate * 0.45, 3.0e6 / Gmid), osRate);
            shunt.setup (rs, 100e-9 * 0.05, osRate);
            cleanShape.peak (1000.0, 0.6, 3.0, sr);
            toneA.highShelf (1400.0, 0.7, (tone - 0.5) * 14.0, sr);
            break;
        case 2: // Blues Drive
            R4 = 2200.0;
            Rf = 22000.0 + rgain * pot;
            gainHp.highPass1 (lowcut, osRate);
            capLp.lowPass1 (1.0 / (2 * kPi * Rf * 100e-12), osRate);
            Gmid = 1.0 + Rf / R4;
            gbwLp.lowPass1 (std::min (osRate * 0.45, 3.0e6 / Gmid), osRate);
            shunt.setup (rs, 10e-9, osRate);
            toneA.highShelf (1200.0, 0.7, (tone - 0.5) * 16.0, sr);
            toneB.lowPass (9000.0, 0.7, sr);
            break;
        case 3: // Ratte: zwei Gain-Zweige (47 Ohm/2,2 uF und 560 Ohm/4,7 uF), langsamer Op-Amp
        case 6: // Fat Rat: wie Ratte, plus Fat-Schalter
        {
            Rf = 50.0 + rgain * pot;   // Distortion-Poti 0..100k: kleinste Verstaerkung ca. 0 dB wie im Original
            gainHp.highPass1 (std::max (20.0, lowcut), osRate);
            gainHp2.highPass1 (1540.0, osRate);
            const double G = 1.0 + Rf / 560.0 + Rf / 47.0;   // wie im Original (47 Ohm/2,2 uF voll)
            Gmid = G;
            gbwLp.lowPass1 (std::clamp (1.0e6 / G, 600.0, osRate * 0.45), osRate);
            capLp.lowPass1 (1.0 / (2 * kPi * Rf * 100e-12), osRate);
            shunt.setup (rs, 3.3e-9, osRate);
            const double rFilter = 1500.0 + 100000.0 * (1.0 - tone) * (1.0 - tone) * (1.0 - tone);   // Filter in der Mitte offener (heller)
            toneA.lowPass1 (1.0 / (2 * kPi * rFilter * 3.3e-9), sr);
            break;
        }
        case 4: // Distortion+: 741, Germanium gegen Masse
        {
            R4 = 4700.0;
            Rf = 1000.0 + rgain * pot;
            Gmid = 1.0 + Rf / R4;
            // Im Original liegt der 47-nF-Kondensator in Reihe mit 4,7k + Distortion-Poti: der Hochpass wandert mit dem Gain
            // (ca. 3 Hz bei wenig, 720 Hz bei voller Verzerrung). Gleichwertiger Widerstand aus der eingestellten Verstaerkung.
            const double req = 1.0e6 / std::max (0.5, Gmid - 1.0);
            gainHp.highPass1 (std::max (lowcut, 1.0 / (2.0 * kPi * req * 47e-9)), osRate);
            gbwLp.lowPass1 (std::clamp (1.0e6 / Gmid, 600.0, osRate * 0.45), osRate);
            capLp.setIdentity();
            shunt.setup (rs, 1e-9, osRate);
            toneA.lowPass1 (2000.0 + 18000.0 * tone * tone, sr);
            break;
        }
        case 5: // Metal: zwei Stufen, Mitten-Senke
            R4 = 2000.0;
            Rf = 10000.0 + rgain * pot;
            gainHp.highPass1 (lowcut, osRate);
            gainHp2.highPass1 (300.0, osRate);
            capLp.lowPass1 (1.0 / (2 * kPi * Rf * 47e-12), osRate);
            Gmid = 1.0 + Rf / R4;
            gbwLp.lowPass1 (std::min (osRate * 0.45, 3.0e6 / Gmid), osRate);
            interStage.peak (800.0, 0.7, -6.0, osRate);
            shunt.setup (rs, 4.7e-9, osRate);
            shunt2.setup (rs, 4.7e-9, osRate);
            toneA.peak (700.0, 0.6, -7.0 * (1.0 - 0.4 * tone), sr);
            toneB.highShelf (3500.0, 0.7, (tone - 0.5) * 12.0, sr);
            toneC.lowPass (10000.0, 0.7, sr);
            break;
    }
    rf.set ((float) Rf);
    gainAmt.set ((float) Gmid);
    // Anstiegsgeschwindigkeit der Op-Amps laut Datenblatt: LM308 (Ratte) 0,3 V/us, 741 (Distortion+) 0,5 V/us
    slewStep = (mode == 3 || mode == 6) ? (float) (0.3e6 / osRate) : mode == 4 ? (float) (0.5e6 / osRate) : 0.0f;
    mixScale = mode == 1 ? 1.0f - 0.65f * d : 1.0f;

    // Pegelausgleich je Schaltung (ca. gleiche Lautheit bei Level 0 dB)
    static const float trims[] = { 3.0f, 6.0f, 3.0f, 1.0f, 7.0f, 1.0f, 1.0f };   // +3 dB gegenueber frueher: Pedale fahren den Amp kraeftiger an
    level.set (dbToGain (param (dLevel) + trims[juce::jlimit (0, 6, mode)]));
    fat = param (dFat) > 0.5f;   // Fat geht jetzt bei allen Schaltungen (vorher nur Fat Rat)
    fatLow.lowShelf (110.0, 0.7, 7.0, sr);
    fatHigh.lowPass (4200.0, 0.6, sr);
    mix.set (param (dMix) / 100.0f * mixScale);
    attackMode = juce::jlimit (0, 2, (int) param (dAttack));
    atkHp.highPass (1200.0, 0.7, sr);
    brightPost.highShelf (3000.0, 0.7, 4.0, sr);
}

// Op-Amp an der Versorgungsspannung: deutlich haerteres Knie als tanh (echte Op-Amps kappen fast schlagartig),
// das bringt die oberen Obertoene, die einen Verzerrer kratzig klingen lassen.
static inline float opAmpClip (float v, float rail) noexcept
{
    const float x = v / rail;
    const float x2 = x * x;
    return rail * x / std::sqrt (std::sqrt (1.0f + x2 * x2));
}

void DriveBlock::processOS (float* y, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        const float x = inHp.process (y[i]);
        const double Rf = rf.next();
        float out = x;
        switch (mode)
        {
            default:
            case 0: // Screamer: Vout = Vin + Vfb
            case 2:
            {
                const double iin = capLp.process (gainHp.process (x)) / R4;
                double v = fbClip ? fb.solve (iin, Rf) : iin * Rf;
                v = gbwLp.process ((float) v);
                out = opAmpClip (x + (float) v, rail);
                if (gndClip) out = shunt.process (out);
                break;
            }
            case 1: // Transparent (nicht invertierender Verstaerker: Ausgang = Eingang + Rueckkopplungsanteil)
            {
                const double iin = gainHp.process (x) / R4;
                double v = fbClip && ! gndClip ? fb.solve (iin, Rf) : iin * Rf;
                v = gbwLp.process ((float) v);
                out = opAmpClip (x + (float) v, rail);
                if (gndClip) out = shunt.process (out);
                break;
            }
            case 3: // Ratte
            case 6: // Fat Rat
            {
                const float a = gainHp.process (x), b = gainHp2.process (x);
                double v = x + Rf / 560.0 * a + Rf / 47.0 * b;
                if (fbClip) v = fb.solve (v / 1000.0, 1000.0 * 40.0) * 3.0;
                v = gbwLp.process ((float) v);
                out = opAmpClip ((float) v, rail);
                out = slewPrev + juce::jlimit (-slewStep, slewStep, out - slewPrev); slewPrev = out;   // Op-Amp-Anstiegsbegrenzung
                if (gndClip) out = shunt.process (out);
                break;
            }
            case 4: // Distortion+
            {
                double v = x + gainHp.process (x) * (Rf / R4);
                if (fbClip) v = fb.solve (v / 4700.0, 4700.0 * 30.0) * 2.5;
                v = gbwLp.process ((float) v);
                out = opAmpClip ((float) v, rail);
                out = slewPrev + juce::jlimit (-slewStep, slewStep, out - slewPrev); slewPrev = out;   // Op-Amp-Anstiegsbegrenzung
                if (gndClip) out = shunt.process (out);
                break;
            }
            case 5: // Metal
            {
                const double iin = capLp.process (gainHp.process (x)) / R4;
                double v = fbClip ? fb.solve (iin, Rf) : iin * Rf;
                v = gbwLp.process ((float) (x + v));
                float s = opAmpClip ((float) v, rail);
                s = interStage.process (gainHp2.process (s)) * 25.0f;
                s = opAmpClip (s, rail);
                out = gndClip ? shunt2.process (s) : fb2.d.none ? s : (float) fb2.solve (s / 1000.0, 50000.0);
                break;
            }
        }
        y[i] = out;
    }
}

void DriveBlock::postProcess (float* x, int n) noexcept
{
    // x enthaelt den verzerrten Anteil; Clean-Anteil wird hier nicht separat gebraucht, ausser bei mode 1
    for (int i = 0; i < n; ++i)
    {
        float v = x[i];
        switch (mode)
        {
            case 0: // TS-Tonregelung: 723-Hz-Tiefpass + Hoehen-Mischung
            {
                // an Aufnahmen echter Tube Screamer gemessen (Tone in der Mitte): -8 dB bei 3,8 kHz, -12 dB bei 6 kHz, -15 dB bei 9,5 kHz.
                // Vorher blieb das Pedal bis 15 kHz fast gerade -> zu viel Fizz vor dem Amp.
                const float lp = toneA.process (v);
                v = toneB.process (lp + (v - lp) * (0.03f + 0.72f * toneAmt * toneAmt));
                break;
            }
            case 1: v = toneA.process (v); break;
            case 2: v = toneB.process (toneA.process (v)); break;
            case 3: v = toneA.process (v); break;
            case 6: v = toneA.process (v); break;
            case 4: v = toneA.process (v); break;
            case 5: v = toneC.process (toneB.process (toneA.process (v))); break;
            default: break;
        }
        if (fat) v = fatHigh.process (fatLow.process (v));   // mehr Bass, weniger Hoehen
        if (attackMode > 0) v = brightPost.process (v);   // B und C: hinter dem Clipping heller (+4 dB ab 3 kHz)
        const float m = mix.next();
        const float clean = (mode == 1 ? cleanShape.process (dry[(size_t) i]) : dry[(size_t) i]) * 1.4f;
        x[i] = (v * (1.0f - m) + clean * m) * level.next();
    }
}

// ================================================================== Fuzz
enum FuzzP { fType, fFuzz, fBias, fTone, fLevel, fLowCut };

void FuzzBlock::prepareInternal()
{
    level.prepare (sr, 25.0f, 1.0f);
    dc.prepare (sr, 15.0f);
    resetInternal();
}

void FuzzBlock::resetInternal() { dcState = 0; }

void FuzzBlock::paramsChanged()
{
    ftype = (int) param (fType);
    const float fz = param (fFuzz) / 10.0f;
    const float b = param (fBias) / 10.0f;
    const float tone = param (fTone) / 10.0f;
    inHp.highPass1 (param (fLowCut), osRate);
    switch (ftype)
    {
        case 0: g = 4.0f + 90.0f * fz * fz; bias = -0.35f + 0.6f * b; break;   // Germanium
        case 1: g = 8.0f + 260.0f * fz * fz; bias = -0.25f + 0.5f * b; break;  // Silizium
        case 2: g = 6.0f + 60.0f * fz * fz; bias = 0.0f; break;                 // Sustain (2 Stufen)
        default: g = 6.0f + 120.0f * fz * fz; bias = -0.2f + 0.4f * b; break;   // Oktave
    }
    lpA.lowPass1 (ftype == 0 ? 6500.0 : 9000.0, osRate);
    lpB.lowPass1 (7000.0, osRate);
    interHp.highPass1 (ftype == 2 ? 100.0 : 30.0, osRate);
    mid1.peak (900.0, 0.7, 0.0, osRate);
    // Muff-Tonregelung: Tiefpass/Hochpass-Ueberblendung mit Mittensenke
    toneLp.lowPass1 (700.0, sr);
    toneHp.highPass1 (1800.0, sr);
    toneMix = tone;
    outLp.lowPass1 (ftype == 2 ? 12000.0 : 1500.0 + 9000.0 * tone * tone, sr);
    static const float trims[] = { -2.0f, -4.0f, -3.0f, -3.0f };
    level.set (dbToGain (param (fLevel) + trims[juce::jlimit (0, 3, ftype)]));
}

void FuzzBlock::processOS (float* y, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        float x = inHp.process (y[i]);
        float out;
        switch (ftype)
        {
            case 0: // Germanium: weich, Bias-abhaengig asymmetrisch, "aussetzend" bei niedrigem Bias
            {
                float u = x * g + bias;
                u = u > 0 ? 1.0f * fastTanh (u) : 0.65f * fastTanh (u / 0.65f * 1.4f);
                out = lpA.process (u - 0.65f * fastTanh (bias / 0.65f));
                break;
            }
            case 1: // Silizium: haerter
            {
                float u = x * g + bias;
                u = u > 0 ? softLimit (u, 1.0f, 4.0f) : softLimit (u, 0.8f, 6.0f);
                out = lpA.process (u);
                break;
            }
            case 2: // Sustain: zwei Diodenstufen
            {
                float u = interHp.process (x) * g;
                u = 0.6f * fastTanh (u / 0.6f);
                u = interHp.process (u) * g * 0.5f;
                u = 0.6f * fastTanh (u / 0.6f);
                out = lpB.process (u);
                break;
            }
            default: // Oktave: Gleichrichtung vor dem Fuzz
            {
                const float r = std::abs (x) * 1.6f - 0.4f * x;
                float u = r * g + bias;
                u = softLimit (u, 1.0f, 3.0f);
                out = lpA.process (u);
                break;
            }
        }
        y[i] = out;
    }
}

void FuzzBlock::postProcess (float* x, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        float v = dc.process (x[i]);
        if (ftype == 2)
        {
            const float lo = toneLp.process (v), hi = toneHp.process (v);
            v = (lo * (1.0f - toneMix) + hi * toneMix) * 2.2f;
        }
        v = outLp.process (v);
        x[i] = v * level.next();
    }
}
} // namespace dtm
