#pragma once
#include "Block.h"

namespace dtm
{
// Block, der Stereo erhaelt (beide Kanaele mit eigenem Zustand)
class StereoAware : public Block
{
public:
    using Block::Block;
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        processChannel (L, n, 0);
        if (stereo) processChannel (R, n, 1);
        afterBlock (n);
    }
    virtual void processChannel (float* x, int n, int ch) noexcept = 0;
    virtual void afterBlock (int) noexcept {}
};

// ================================================================== Pickup & Kabel
class PickupBlock : public MonoBlock
{
public:
    PickupBlock() : MonoBlock (BlockType::Pickup) {}
    enum P { pL, pR, pCp, pCable, pCablePf, pVol, pTone, pToneCap, pPot, pLoad, pBuffer, pLevel };

    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        level.prepare (sr, 20.0f, 1.0f);
        firstUpdate = true;
    }
    void reset() override { main.reset(); volLp.reset(); }

    void processMono (float* x, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
            x[i] = volLp.process (main.process (x[i])) * level.next();
    }

    // Uebertragungsfunktion des Pickups an seiner Last: 1 / (a2 s^2 + a1 s + a0)
    struct Poly { double a2, a1, a0; };
    static Poly pickupPoly (double L, double R, double C, double Rload)
    {
        return { L * C, L / Rload + R * C, 1.0 + R / Rload };
    }

    void computeFilter (double& f0Out)
    {
        const double L = param (pL), R = param (pR) * 1000.0, Cp = param (pCp) * 1e-12;
        const double cableC = param (pCable) * param (pCablePf) * 1e-12;
        static const double pots[] = { 250e3, 500e3, 1e6 };
        static const double loads[] = { 1e6, 470e3, 220e3, 100e3 };
        static const double toneCaps[] = { 22e-9, 47e-9, 10e-9 };
        const double Rpot = pots[juce::jlimit (0, 2, (int) param (pPot))];
        const double Rin = loads[juce::jlimit (0, 3, (int) param (pLoad))];
        const double Ct = toneCaps[juce::jlimit (0, 2, (int) param (pToneCap))];
        const bool buffered = param (pBuffer) > 0.5f;

        // Volume-Poti (Audio-Taper)
        const double vpos = param (pVol) / 10.0;
        const double a = vpos >= 0.999 ? 1.0 : (std::pow (10.0, 2.0 * vpos) - 1.0) / 99.0;
        // Tone-Poti als Rheostat in Serie mit dem Kondensator
        const double tpos = param (pTone) / 10.0;
        const double Rt = std::max (1000.0, Rpot * ((std::pow (10.0, 2.0 * tpos) - 1.0) / 99.0)) + (tpos >= 0.999 ? 1e7 : 0.0);

        // Ziel-Last: Volume-Poti || (Kabel + Eingang), Tone-Zweig naeherungsweise bei der Resonanz
        const double Cload = buffered ? 20e-12 : cableC * (a >= 0.999 ? 1.0 : 0.25);
        double Rl = 1.0 / (1.0 / Rpot + (a >= 0.999 && ! buffered ? 1.0 / Rin : 0.0) + (buffered ? 1.0 / 1e6 : 0.0));
        double f0 = 1.0 / (2 * kPi * std::sqrt (L * (Cp + Cload)));
        double CtEff = 0;
        for (int it = 0; it < 2; ++it)
        {
            const double w = 2 * kPi * f0;
            const double x = w * Rt * Ct;
            CtEff = Ct / (1.0 + x * x);                  // Parallel-Ersatzkapazitaet des RC-Zweigs
            const double Rpar = Rt * (1.0 + 1.0 / (x * x)); // Parallel-Ersatzwiderstand
            Rl = 1.0 / (1.0 / Rpot + (a >= 0.999 && ! buffered ? 1.0 / Rin : 0.0) + 1.0 / Rpar);
            f0 = 1.0 / (2 * kPi * std::sqrt (L * (Cp + Cload + CtEff)));
        }
        const Poly target = pickupPoly (L, R, Cp + Cload + CtEff, Rl);

        // Referenz: derselbe Pickup, 3 m Standardkabel, Potis voll auf
        const double refC = Cp + 3.0 * 100e-12;
        const double refRl = 1.0 / (1.0 / Rpot + 1.0 / 1e6);
        const Poly ref = pickupPoly (L, R, refC, refRl);

        // H = ref(s)/target(s) normiert auf DC = 1
        const double norm = target.a0 / ref.a0;
        const double w0 = 2 * kPi * std::min (f0, sr * 0.4);
        const double K = w0 / std::tan (w0 / (2.0 * sr));
        const double b2 = ref.a2 * norm, b1 = ref.a1 * norm, b0 = ref.a0 * norm;
        const double a2 = target.a2, a1 = target.a1, a0 = target.a0;
        main.set (b2 * K * K + b1 * K + b0, 2.0 * (b0 - b2 * K * K), b2 * K * K - b1 * K + b0,
                  a2 * K * K + a1 * K + a0, 2.0 * (a0 - a2 * K * K), a2 * K * K - a1 * K + a0);

        // heruntergedrehtes Volume: Schleiferwiderstand + Kabelkapazitaet = Tiefpass
        if (a < 0.999 && ! buffered)
        {
            const double Rw = (1.0 - a) * a * Rpot + 1.0;
            volLp.lowPass1 (std::min (sr * 0.45, 1.0 / (2 * kPi * Rw * std::max (cableC, 1e-12))), sr);
        }
        else volLp.setIdentity();
        volumeGain = (float) std::max (0.0005, a);
        f0Out = f0;
    }

    double getResonance() const { return resonance; }
    double responseDb (double f) const { return main.magnitudeDb (f, sr) + volLp.magnitudeDb (f, sr) + gainToDb (level.target); }

protected:
    void paramsChanged() override
    {
        computeFilter (resonance);
        level.set (dbToGain (param (pLevel)) * volumeGain);
    }

private:
    Biquad main, volLp;
    Smoother level;
    float volumeGain = 1.0f;
    double resonance = 3000;
};

// ================================================================== Noise Gate
class GateBlock : public Block
{
public:
    GateBlock() : Block (BlockType::Gate) {}
    enum P { pThresh, pHyst, pAttack, pHold, pRelease, pDepth };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        det.prepare (sr, 0.1f, 8.0f);
        gain = 1.0f; open = true; holdCount = 0;
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const float openT = dbToGain (param (pThresh)), closeT = dbToGain (param (pThresh) - param (pHyst));
        const int holdN = (int) (param (pHold) * 0.001 * sr);
        const float aC = (float) std::exp (-1.0 / (sr * param (pAttack) * 0.001));
        const float rC = (float) std::exp (-1.0 / (sr * param (pRelease) * 0.001));
        const float floorG = dbToGain (param (pDepth));
        for (int i = 0; i < n; ++i)
        {
            const float lvl = det.process (stereo ? 0.5f * (L[i] + R[i]) : L[i]);
            if (lvl > openT) { open = true; holdCount = holdN; }
            else if (lvl < closeT) { if (holdCount > 0) --holdCount; else open = false; }
            const float target = open ? 1.0f : floorG;
            gain = target > gain ? target + (gain - target) * aC : target + (gain - target) * rC;
            L[i] *= gain;
            if (stereo) R[i] *= gain;
        }
    }
    float getGain() const { return gain; }
private:
    EnvFollower det;
    float gain = 1.0f;
    bool open = true;
    int holdCount = 0;
};

// ================================================================== Kompressor
class CompressorBlock : public Block
{
public:
    CompressorBlock() : Block (BlockType::Compressor) {}
    enum P { pType, pThresh, pRatio, pAttack, pRelease, pKnee, pMakeup, pMix };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        env = 0; grDb = 0;
        makeup.prepare (sr, 30.0f, 1.0f);
        mix.prepare (sr, 30.0f, 1.0f);
        tone.lowPass1 (9000.0, sr);
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int t = (int) param (pType);
        const float thr = param (pThresh), ratio = param (pRatio), knee = std::max (0.01f, param (pKnee));
        const float atk = (float) std::exp (-1.0 / (sr * param (pAttack) * 0.001));
        const float rel = (float) std::exp (-1.0 / (sr * param (pRelease) * 0.001));
        const float detC = (float) std::exp (-1.0 / (sr * (t == 1 ? 0.005 : 0.0015)));
        for (int i = 0; i < n; ++i)
        {
            const float in = stereo ? std::max (std::abs (L[i]), std::abs (R[i])) : std::abs (L[i]);
            const float sq = in * in;
            env = sq + (env - sq) * detC;
            const float lvl = 10.0f * std::log10 (env + 1e-12f);
            const float over = lvl - thr;
            float target = 0;
            if (2 * over < -knee) target = 0;
            else if (2 * std::abs (over) <= knee) target = (1.0f / ratio - 1.0f) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2 * knee);
            else target = (1.0f / ratio - 1.0f) * over;
            float r = rel;
            if (t == 0) r = (float) std::pow (rel, 1.0f / (1.0f + 0.08f * std::abs (grDb))); // Opto: programmabhaengig
            grDb = target < grDb ? target + (grDb - target) * atk : target + (grDb - target) * r;
            const float g = dbToGain (grDb) * makeup.next();
            const float m = mix.next();
            for (int c = 0; c < (stereo ? 2 : 1); ++c)
            {
                float* x = c == 0 ? L : R;
                float w = x[i] * g;
                if (t == 2) w = 1.5f * fastTanh (w / 1.5f); // Pedal: leichte Saettigung
                x[i] = x[i] * (1.0f - m) + w * m;
            }
            if (t == 2) { L[i] = tone.process (L[i]); }
        }
        meterGr = grDb;
    }
    float getGainReduction() const { return meterGr; }
protected:
    void paramsChanged() override
    {
        makeup.set (dbToGain (param (pMakeup)));
        mix.set (param (pMix) / 100.0f);
    }
private:
    float env = 0, grDb = 0, meterGr = 0;
    Smoother makeup, mix;
    Biquad tone;
};

// ================================================================== Wah
class WahBlock : public MonoBlock
{
public:
    WahBlock() : MonoBlock (BlockType::Wah) {}
    enum P { pCtrl, pPos, pFmin, pFmax, pQ, pSens, pRate, pType, pMix, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        pos.prepare (sr, 12.0f, 0.5f);
        envF.prepare (sr, 4.0f, 120.0f);
        level.prepare (sr, 20.0f, 1.0f);
        svf.reset();
        firstUpdate = true;
    }
    void processMono (float* x, int n) noexcept override
    {
        const int ctrl = (int) param (pCtrl), wt = (int) param (pType);
        const float fmin = param (pFmin), fmax = param (pFmax) * (wt == 2 ? 1.25f : 1.0f);
        const float q = param (pQ) * (wt == 1 ? 0.8f : wt == 2 ? 0.65f : 1.0f);
        const float sens = param (pSens) / 10.0f, mix = param (pMix) / 100.0f;
        lfo.setRate (param (pRate), sr);
        const float lowAmt = wt == 1 ? 0.3f : 0.12f;
        for (int i = 0; i < n; ++i)
        {
            float target;
            switch (ctrl)
            {
                case 0: target = context.exp1; break;
                case 1: target = context.exp2; break;
                case 2: target = clampf (envF.process (x[i]) * (2.0f + 40.0f * sens * sens), 0.0f, 1.0f); break;
                case 3: target = 0.5f + 0.5f * lfo.value (0); lfo.advance(); break;
                default: target = param (pPos) / 10.0f; break;
            }
            pos.set (target);
            const float p = pos.next();
            if ((i & 7) == 0) svf.set (fmin * std::pow (fmax / fmin, p), q, sr);
            svf.process (x[i]);
            const float wet = (svf.band * svf.k * 3.2f + svf.low * lowAmt);
            x[i] = (x[i] * (1.0f - mix) + wet * mix) * level.next();
        }
    }
protected:
    void paramsChanged() override { level.set (dbToGain (param (pLevel))); }
private:
    SVF svf;
    Smoother pos, level;
    EnvFollower envF;
    LFO lfo;
};

// ================================================================== Parametrischer EQ
class ParamEQBlock : public StereoAware
{
public:
    ParamEQBlock() : StereoAware (BlockType::ParamEQ) {}
    enum P { pLowCut, pLowF, pLowG, pM1F, pM1G, pM1Q, pM2F, pM2G, pM2Q, pHighF, pHighG, pHighCut, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        firstUpdate = true;
    }
    void processChannel (float* x, int n, int ch) noexcept override
    {
        auto& f = filt[ch];
        const bool lc = param (pLowCut) > 21.0f, hc = param (pHighCut) < 19900.0f;
        for (int i = 0; i < n; ++i)
        {
            float v = x[i];
            if (lc) v = f[0].process (v);
            v = f[1].process (v); v = f[2].process (v); v = f[3].process (v); v = f[4].process (v);
            if (hc) v = f[5].process (v);
            x[i] = v * gain;
        }
    }
    double responseDb (double fq) const
    {
        double d = 0;
        if (param (pLowCut) > 21.0f) d += filt[0][0].magnitudeDb (fq, sr);
        for (int k = 1; k < 5; ++k) d += filt[0][(size_t) k].magnitudeDb (fq, sr);
        if (param (pHighCut) < 19900.0f) d += filt[0][5].magnitudeDb (fq, sr);
        return d + param (pLevel);
    }
protected:
    void paramsChanged() override
    {
        for (auto& f : filt)
        {
            f[0].highPass (param (pLowCut), 0.7071, sr);
            f[1].lowShelf (param (pLowF), 0.7, param (pLowG), sr);
            f[2].peak (param (pM1F), param (pM1Q), param (pM1G), sr);
            f[3].peak (param (pM2F), param (pM2Q), param (pM2G), sr);
            f[4].highShelf (param (pHighF), 0.7, param (pHighG), sr);
            f[5].lowPass (param (pHighCut), 0.7071, sr);
        }
        gain = dbToGain (param (pLevel));
    }
private:
    std::array<std::array<Biquad, 6>, 2> filt;
    float gain = 1.0f;
};

// ================================================================== Grafik-EQ
class GraphicEQBlock : public StereoAware
{
public:
    GraphicEQBlock() : StereoAware (BlockType::GraphicEQ) {}
    static constexpr float freqs[7] = { 100, 200, 400, 800, 1600, 3200, 6400 };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        firstUpdate = true;
    }
    void processChannel (float* x, int n, int ch) noexcept override
    {
        auto& f = filt[ch];
        for (int i = 0; i < n; ++i)
        {
            float v = x[i];
            for (auto& b : f) v = b.process (v);
            x[i] = v * gain;
        }
    }
    double responseDb (double fq) const
    {
        double d = 0;
        for (auto& b : filt[0]) d += b.magnitudeDb (fq, sr);
        return d + param (7);
    }
protected:
    void paramsChanged() override
    {
        for (auto& f : filt)
            for (int k = 0; k < 7; ++k) f[(size_t) k].peak (freqs[k], 1.1, param (k), sr);
        gain = dbToGain (param (7));
    }
private:
    std::array<std::array<Biquad, 7>, 2> filt;
    float gain = 1;
};

// ================================================================== Volume / Expression
class VolumeBlock : public Block
{
public:
    VolumeBlock() : Block (BlockType::Volume) {}
    enum P { pSrc, pLevel, pMin, pCurve };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        g.prepare (sr, 15.0f, 1.0f);
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int src = (int) param (pSrc);
        float p = src == 0 ? context.exp2 : src == 1 ? context.exp1 : 1.0f;
        const float mn = param (pMin) / 100.0f;
        p = mn + (1.0f - mn) * p;
        const float curve = (int) param (pCurve) == 0 ? p * p * p : p;
        g.set (curve * dbToGain (param (pLevel)));
        for (int i = 0; i < n; ++i)
        {
            const float gg = g.next();
            L[i] *= gg;
            if (stereo) R[i] *= gg;
        }
    }
private:
    Smoother g;
};

// ================================================================== Lautsprecher-Band (Hoch- und Tiefpass wie ein Gitarren-Chassis)
class SpeakerBandBlock : public Block
{
public:
    SpeakerBandBlock() : Block (BlockType::SpeakerBand) {}
    enum P { pLow, pHigh, pSlope, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        level.prepare (sr, 15.0f, 1.0f);
        firstUpdate = true;
    }
    void reset() override { for (auto& c : hp) for (auto& b : c) b.reset(); for (auto& c : lp) for (auto& b : c) b.reset(); }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int sec = sections;
        for (int c = 0; c < (stereo ? 2 : 1); ++c)
        {
            float* x = c == 0 ? L : R;
            for (int i = 0; i < n; ++i)
            {
                float v = x[i];
                for (int s = 0; s < sec; ++s) v = lp[(size_t) c][(size_t) s].process (hp[(size_t) c][(size_t) s].process (v));
                x[i] = v;
            }
        }
        for (int i = 0; i < n; ++i)
        {
            const float g = level.next();
            L[i] *= g;
            if (stereo) R[i] *= g;
        }
    }
private:
    void paramsChanged() override
    {
        // Butterworth: 2., 4. oder 8. Ordnung als Kette von Biquads
        static const double q2[] = { 0.7071 };
        static const double q4[] = { 0.5412, 1.3066 };
        static const double q8[] = { 0.5098, 0.6013, 0.9000, 2.5629 };
        const int mode = juce::jlimit (0, 2, (int) param (pSlope));
        const double* q = mode == 0 ? q2 : mode == 1 ? q4 : q8;
        sections = mode == 0 ? 1 : mode == 1 ? 2 : 4;
        const double fh = juce::jlimit (3000.0, 12000.0, (double) param (pHigh)), fl = juce::jlimit (30.0, 250.0, (double) param (pLow));
        for (int c = 0; c < 2; ++c)
            for (int s = 0; s < sections; ++s)
            {
                hp[(size_t) c][(size_t) s].highPass (fl, q[s], sr);
                lp[(size_t) c][(size_t) s].lowPass (std::min (fh, sr * 0.45), q[s], sr);
            }
        level.set (dbToGain (param (pLevel)));
    }
    std::array<std::array<Biquad, 4>, 2> hp, lp;
    int sections = 2;
    Smoother level;
};
} // namespace dtm
