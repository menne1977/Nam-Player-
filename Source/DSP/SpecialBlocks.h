#pragma once
#include "Block.h"
#include "ModBlocks.h"

namespace dtm
{
// ================================================================== Tonhoehenerkennung ohne Allokation (fuer Harmonist)
class PitchTracker
{
public:
    void prepare (double sr)
    {
        decim = juce::jmax (1, (int) std::round (sr / 8000.0));
        rate = sr / decim;
        buf.fill (0.0f);
        lp.setCutoff (1500.0f, sr);
        pos = fresh = 0;
        acc = 0; accN = 0;
    }
    // gibt true zurueck, wenn ein neuer Messwert vorliegt (midi = MIDI-Notennummer, gebrochen)
    bool push (float x, float& midiOut) noexcept
    {
        acc += lp.lp (x); ++accN;
        if (accN < decim) return false;
        buf[(size_t) pos] = acc / (float) accN;
        acc = 0; accN = 0;
        pos = (pos + 1) % N;
        if (++fresh < 192) return false;
        fresh = 0;
        return analyse (midiOut);
    }
private:
    bool analyse (float& midiOut) noexcept
    {
        constexpr int W = 384, maxTau = 320;
        float x[N];
        float lvl = 0;
        for (int i = 0; i < N; ++i) { x[i] = buf[(size_t) ((pos + i) % N)]; lvl = std::max (lvl, std::abs (x[i])); }
        if (lvl < 0.004f) return false;
        const int minTau = (int) (rate / 1200.0);
        float running = 0;
        int best = -1;
        for (int tau = 1; tau < maxTau; ++tau)
        {
            float s = 0;
            for (int j = 0; j < W; ++j) { const float d = x[j] - x[j + tau]; s += d * d; }
            running += s;
            d_[(size_t) tau] = running > 0 ? s * (float) tau / running : 1.0f;
        }
        for (int tau = std::max (2, minTau); tau < maxTau - 1; ++tau)
            if (d_[(size_t) tau] < 0.18f)
            {
                while (tau + 1 < maxTau - 1 && d_[(size_t) (tau + 1)] < d_[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        if (best < 2) return false;
        const float a = d_[(size_t) (best - 1)], b = d_[(size_t) best], c = d_[(size_t) (best + 1)];
        const float den = a + c - 2 * b;
        const float t = (float) best + (std::abs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f);
        const float f = (float) (rate / t);
        if (f < 60.0f || f > 1300.0f) return false;
        midiOut = 69.0f + 12.0f * std::log2 (f / 440.0f);
        return true;
    }
    static constexpr int N = 768;
    std::array<float, N> buf {};
    std::array<float, 400> d_ {};
    OnePole lp;
    int decim = 6, pos = 0, fresh = 0, accN = 0;
    float acc = 0;
    double rate = 8000;
};

// ================================================================== Pitch / Octaver / Harmonist / Detune
class PitchBlock : public Block
{
public:
    PitchBlock() : Block (BlockType::Pitch) {}
    enum P { pMode, pShift1, pShift2, pFine, pKey, pScale, pHarm1, pHarm2, pDry, pLvl1, pLvl2, pOctUp, pTone };

    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        v1.prepare (sr, 45.0f); v2.prepare (sr, 60.0f); up.prepare (sr, 25.0f);
        tracker.prepare (sr);
        subLp1.setCutoff (1400.0f, sr); subLp2.setCutoff (900.0f, sr);
        inLp.setCutoff (2500.0f, sr);
        st1.prepare (sr, 25.0f, 0.0f); st2.prepare (sr, 25.0f, 0.0f);
        octIn1.lowPass (900.0, 0.7, sr); octIn2.lowPass (900.0, 0.7, sr);
        octOut1.setCutoff (700.0f, sr); octOut2.setCutoff (400.0f, sr);
        octEnv.prepare (sr, 2.0f, 80.0f);
        ff1 = ff2 = 1.0f; above = false; lastFf1 = 1.0f;
        firstUpdate = true;
    }

    // Tonleiter-Schritte -> Halbtoene
    static int diatonicShift (int midiNote, int key, bool minor, int steps)
    {
        static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }, minr[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const int* sc = minor ? minr : maj;
        const int pc = ((midiNote - key) % 12 + 12) % 12;
        int deg = 0;
        for (int i = 0; i < 7; ++i) if (sc[i] <= pc) deg = i;
        const int off = pc - sc[deg]; // nicht-leitereigene Note: Abstand mitnehmen
        int t = deg + steps;
        int oct = 0;
        while (t < 0) { t += 7; --oct; }
        while (t >= 7) { t -= 7; ++oct; }
        return sc[t] + 12 * oct + off - pc;
    }

    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        static const int harmSteps[10] = { -7, -5, -4, -3, -2, 2, 3, 4, 5, 7 };
        const int mode = (int) param (pMode);
        const float dry = dbOrOff (param (pDry)), g1 = dbOrOff (param (pLvl1)), g2 = dbOrOff (param (pLvl2)), gu = dbOrOff (param (pOctUp));
        const float fine = param (pFine);
        tone[0].setCutoff (param (pTone), sr); tone[1].setCutoff (param (pTone), sr);

        float t1 = 0, t2 = 0;
        switch (mode)
        {
            case 0: t1 = -12.0f; t2 = -24.0f; break;
            case 1: t1 = std::round (param (pShift1)) + fine / 100.0f; t2 = std::round (param (pShift2)); break;
            case 3: t1 = fine / 100.0f; t2 = -fine / 100.0f; break;
            default: break;
        }
        if (mode != 2) { st1.set (t1); st2.set (t2); }
        up.setRatio (2.0f);
        const bool st = mode == 3;
        for (int i = 0; i < n; ++i)
        {
            const float x = stereo ? 0.5f * (L[i] + R[i]) : L[i];
            float midi;
            if (mode != 0 && tracker.push (x, midi))
            {
                // Fenster = ganzzahliges Vielfaches der Periode -> keine Schwebungen
                const float period = (float) (sr / (440.0 * std::pow (2.0, (midi - 69.0f) / 12.0)));
                const float w = period * std::max (2.0f, std::round (0.035f * (float) sr / period));
                v1.setWindowTarget (w); v2.setWindowTarget (w);
                if (mode == 2)
                {
                    const int note = (int) std::round (midi);
                    const int key = (int) param (pKey);
                    const bool minor = (int) param (pScale) == 1;
                    st1.set ((float) diatonicShift (note, key, minor, harmSteps[juce::jlimit (0, 9, (int) param (pHarm1))]));
                    st2.set ((float) diatonicShift (note, key, minor, harmSteps[juce::jlimit (0, 9, (int) param (pHarm2))]));
                }
            }
            if ((i & 15) == 0)
            {
                v1.setRatio (std::pow (2.0f, st1.current / 12.0f));
                v2.setRatio (std::pow (2.0f, st2.current / 12.0f));
            }
            st1.next(); st2.next();
            float a, b;
            if (mode == 0)
            {
                // Analoger Octaver (OC-Art): Flip-Flop an Nulldurchgaengen, mit dem Signal multipliziert
                const float f = octIn2.process (octIn1.process (x));
                const float e = octEnv.process (f);
                const float thr = 0.08f * e;
                if (! above && f > thr) { above = true; ff1 = -ff1; if (ff1 > 0.0f) ff2 = -ff2; }
                else if (above && f < -thr) above = false;
                a = octOut1.lp (std::abs (f) * ff1 * 1.6f);
                b = octOut2.lp (std::abs (f) * ff2 * 1.8f);
            }
            else
            {
                a = v1.process (x);
                b = v2.process (x);
            }
            float o1 = a * g1, o2 = b * g2;
            float extra = mode == 0 && gu > 0 ? up.process (x) * gu : 0.0f;
            if (st)
            {
                L[i] = x * dry + tone[0].lp (o1);
                R[i] = x * dry + tone[1].lp (o2);
            }
            else
            {
                const float w = tone[0].lp (o1 + o2 + extra);
                L[i] = R[i] = x * dry + w;
            }
        }
        stereo = st || stereo;
        if (! st && stereo) {} // L == R, bleibt formal stereo
    }

private:
    static float dbOrOff (float db) { return db <= -59.5f ? 0.0f : dbToGain (db); }
    PitchShifter v1, v2, up;
    PitchTracker tracker;
    Biquad octIn1, octIn2;
    OnePole octOut1, octOut2;
    EnvFollower octEnv;
    float ff1 = 1.0f, ff2 = 1.0f, lastFf1 = 1.0f;
    bool above = false;
    OnePole subLp1, subLp2, inLp, tone[2];
    Smoother st1, st2;
};

// ================================================================== Slow Gear
class SlowGearBlock : public Block
{
public:
    SlowGearBlock() : Block (BlockType::SlowGear) {}
    enum P { pSens, pRise, pCurve, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        env.prepare (sr, 0.5f, 60.0f);
        t = 1.0f; armed = true;
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const float on = dbToGain (param (pSens)), off = dbToGain (param (pSens) - 8.0f);
        const float inc = 1.0f / (float) (param (pRise) * 0.001 * sr);
        const int curve = (int) param (pCurve);
        const float lvl = dbToGain (param (pLevel));
        for (int i = 0; i < n; ++i)
        {
            const float e = env.process (stereo ? 0.5f * (L[i] + R[i]) : L[i]);
            if (armed && e > on) { t = 0.0f; armed = false; }
            if (e < off) armed = true;
            t = std::min (1.0f, t + inc);
            float g;
            switch (curve)
            {
                case 1: g = t; break;
                case 2: g = t * t * t; break;
                default: g = t * t * (3.0f - 2.0f * t); break;
            }
            g *= lvl;
            L[i] *= g;
            if (stereo) R[i] *= g;
        }
    }
private:
    EnvFollower env;
    float t = 1.0f;
    bool armed = true;
};

// ================================================================== Ring-Modulator
class RingModBlock : public MonoBlock
{
public:
    RingModBlock() : MonoBlock (BlockType::RingMod) {}
    enum P { pFreq, pLRate, pLDepth, pTone, pMix, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        phase = 0; lfo.reset();
        firstUpdate = true;
    }
    void processMono (float* x, int n) noexcept override
    {
        tone.setCutoff (param (pTone), sr);
        lfo.setRate (param (pLRate), sr);
        const float depth = param (pLDepth) / 10.0f, mix = param (pMix) / 100.0f, lvl = dbToGain (param (pLevel));
        const double f0 = param (pFreq);
        for (int i = 0; i < n; ++i)
        {
            const double f = f0 * std::pow (2.0, depth * 1.5 * lfo.value (0));
            lfo.advance();
            phase += f / sr;
            if (phase >= 1.0) phase -= 1.0;
            const float wet = tone.lp (x[i] * (float) std::sin (2.0 * kPi * phase));
            x[i] = (x[i] * (1.0f - mix) + wet * mix * 1.4f) * lvl;
        }
    }
private:
    double phase = 0;
    LFO lfo;
    OnePole tone;
};

// ================================================================== Akustik-Simulator
class AcousticBlock : public MonoBlock
{
public:
    AcousticBlock() : MonoBlock (BlockType::Acoustic) {}
    enum P { pBody, pBodyAmt, pTop, pBass, pMix, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        box.prepare ((int) (0.02 * sr));
        boxLp.setCutoff (3200.0f, sr);
        firstUpdate = true;
    }
    void processMono (float* x, int n) noexcept override
    {
        const float mix = param (pMix) / 100.0f, lvl = dbToGain (param (pLevel)), amt = param (pBodyAmt) / 10.0f;
        const float d1 = 0.0013f * (float) sr, d2 = 0.0029f * (float) sr, d3 = 0.0047f * (float) sr;
        for (int i = 0; i < n; ++i)
        {
            float v = x[i];
            for (auto& f : eq) v = f.process (v);
            box.push (v);
            const float b = boxLp.lp (0.28f * box.read (d1) + 0.2f * box.read (d2) + 0.14f * box.read (d3));
            v = (v + amt * b) * 1.6f;
            x[i] = (x[i] * (1.0f - mix) + v * mix) * lvl;
        }
    }
    double responseDb (double f) const { double d = 0; for (auto& b : eq) d += b.magnitudeDb (f, sr); return d + 4.0; }
protected:
    void paramsChanged() override
    {
        struct Body { float r1, g1, q1, r2, g2, scoop, sg, pres, pg, lp; };
        static const Body bodies[] = {
            { 98, 7, 3.0f, 210, 4, 600, -5, 2500, 3, 18000 },  // Dreadnought
            { 85, 8, 2.5f, 190, 5, 550, -4, 3000, 2, 18000 },  // Jumbo
            { 140, 5, 3.0f, 260, 4, 700, -6, 3500, 4, 18000 }, // Konzert
            { 110, 6, 2.5f, 220, 3, 800, -3, 2000, 2, 7000 },  // Nylon
        };
        const auto& b = bodies[juce::jlimit (0, 3, (int) param (pBody))];
        const float amt = param (pBodyAmt) / 10.0f;
        eq[0].highPass (70.0, 0.7, sr);
        eq[1].peak (b.r1, b.q1, b.g1 * amt, sr);
        eq[2].peak (b.r2, 2.0, b.g2 * amt, sr);
        eq[3].peak (b.scoop, 1.0, b.sg, sr);                     // Magnet-Pickup-Mitten raus
        eq[4].peak (b.pres, 1.0, b.pg, sr);
        eq[5].highShelf (4500.0, 0.7, 8.0 + param (pTop), sr);  // Saiten-Glanz (Piezo-artig)
        eq[6].lowShelf (150.0, 0.7, param (pBass), sr);
        eq[7].lowPass (b.lp, 0.7, sr);
    }
private:
    std::array<Biquad, 8> eq;
    DelayLine box;
    OnePole boxLp;
};

// ================================================================== Humanizer / Talk-Wah
class HumanizerBlock : public MonoBlock
{
public:
    HumanizerBlock() : MonoBlock (BlockType::Humanizer) {}
    enum P { pV1, pV2, pCtrl, pRate, pSens, pPos, pQ, pMix, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        envF.prepare (sr, 3.0f, 150.0f);
        pos.prepare (sr, 15.0f, 0.5f);
        for (auto& f : fm) f.reset();
        firstUpdate = true;
    }
    void processMono (float* x, int n) noexcept override
    {
        static const float formants[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
        const auto& a = formants[juce::jlimit (0, 4, (int) param (pV1))];
        const auto& b = formants[juce::jlimit (0, 4, (int) param (pV2))];
        const int ctrl = (int) param (pCtrl);
        const float sens = param (pSens) / 10.0f, q = param (pQ), mix = param (pMix) / 100.0f, lvl = dbToGain (param (pLevel));
        lfo.setRate (param (pRate), sr);
        for (int i = 0; i < n; ++i)
        {
            float target;
            switch (ctrl)
            {
                case 0: target = 0.5f + 0.5f * lfo.value (0); lfo.advance(); break;
                case 1: target = clampf (envF.process (x[i]) * (3.0f + 60.0f * sens * sens), 0.0f, 1.0f); break;
                case 2: target = context.exp1; break;
                case 3: target = context.exp2; break;
                default: target = param (pPos) / 10.0f; break;
            }
            pos.set (target);
            const float p = pos.next();
            if ((i & 15) == 0)
                for (int k = 0; k < 3; ++k)
                    fm[k].set (a[k] * std::pow (b[k] / a[k], p), q * (k == 0 ? 1.0f : 1.3f), sr);
            float wet = 0;
            static const float gains[3] = { 1.0f, 0.7f, 0.35f };
            for (int k = 0; k < 3; ++k) { fm[k].process (x[i]); wet += fm[k].band * fm[k].k * gains[k]; }
            x[i] = (x[i] * (1.0f - mix) + wet * 3.0f * mix) * lvl;
        }
    }
private:
    SVF fm[3];
    EnvFollower envF;
    Smoother pos;
    LFO lfo;
};
} // namespace dtm
