#pragma once
#include "Block.h"

namespace dtm
{
inline float fastTanApprox (float x) noexcept { const float x2 = x * x; return x * (1.0f + x2 * (0.33333f + x2 * 0.13333f)); }

// Mix-Regel: 0..50 % Effekt rein, darueber Dry raus
inline void mixGains (float mixPct, float& dry, float& wet)
{
    const float m = mixPct / 100.0f;
    wet = std::min (1.0f, m * 2.0f);
    dry = std::min (1.0f, (1.0f - m) * 2.0f);
}

// ================================================================== Chorus / Vibrato / Dimension
class ChorusBlock : public Block
{
public:
    ChorusBlock() : Block (BlockType::Chorus) {}
    enum P { pMode, pRate, pDepth, pDelay, pFb, pTone, pWidth, pMix };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        for (auto& l : lines) l.prepare ((int) (0.08 * sr));
        lfo.reset();
        dl.prepare (sr, 60.0f, 8.0f);
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int mode = (int) param (pMode);
        const float depth = param (pDepth) / 10.0f, fb = param (pFb) / 100.0f, width = param (pWidth) / 100.0f;
        float dry, wet; mixGains (param (pMix), dry, wet);
        if (mode == 1) { dry = 0.0f; wet = 1.0f; }
        { const float nrm = 1.0f / std::sqrt (std::max (1.0e-6f, dry * dry + wet * wet)); dry *= nrm; wet *= nrm; }   // gleiche Lautstaerke wie ohne Effekt (vorher +3 dB)
        lfo.setRate (param (pRate), sr);
        dl.set (param (pDelay));
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = stereo ? R[i] : L[i];
            const float base = dl.next();
            const float amp = depth * std::min (base * 0.9f, mode == 1 ? 3.0f : 6.0f);
            float outW[2];
            for (int c = 0; c < 2; ++c)
            {
                const double off = c == 0 ? 0.0 : 0.25 * width;
                const float in = c == 0 ? inL : inR;
                float w;
                if (mode == 2)
                {
                    const float a = lfo.value (1, off), b = lfo.value (1, off + 0.5);
                    const float d1 = (base + amp * 0.5f * (1 + a)) * 0.001f * (float) sr;
                    const float d2 = (base * 1.3f + amp * 0.5f * (1 + b)) * 0.001f * (float) sr;
                    w = 0.5f * (lines[(size_t) c].readCubic (d1) + lines[(size_t) c].readCubic (d2));
                }
                else
                {
                    const float d = (base + amp * 0.5f * (1 + lfo.value (0, off))) * 0.001f * (float) sr;
                    w = lines[(size_t) c].readCubic (std::max (2.0f, d));
                }
                w = tone[c].lp (w);
                lines[(size_t) c].push (in + fb * w);
                outW[c] = w;
            }
            lfo.advance();
            // Breite: Mitte/Seite des Effektsignals
            const float mid = 0.5f * (outW[0] + outW[1]), side = 0.5f * (outW[0] - outW[1]) * width;
            L[i] = inL * dry + (mid + side) * wet;
            R[i] = inR * dry + (mid - side) * wet;
        }
        stereo = true;
    }
protected:
    void paramsChanged() override { for (auto& t : tone) t.setCutoff (param (pTone), sr); }
private:
    std::array<DelayLine, 2> lines;
    std::array<OnePole, 2> tone;
    LFO lfo;
    Smoother dl;
};

// ================================================================== Flanger
class FlangerBlock : public Block
{
public:
    FlangerBlock() : Block (BlockType::Flanger) {}
    enum P { pRate, pDepth, pManual, pFb, pWidth, pMix };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        for (auto& l : lines) l.prepare ((int) (0.03 * sr));
        man.prepare (sr, 50.0f, 1.5f);
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const float depth = param (pDepth) / 10.0f, fb = param (pFb) / 100.0f * 0.97f, width = param (pWidth) / 100.0f;
        float dry, wet; mixGains (param (pMix), dry, wet);
        lfo.setRate (param (pRate), sr);
        man.set (param (pManual));
        for (int i = 0; i < n; ++i)
        {
            const float m = man.next();
            float in[2] = { L[i], stereo ? R[i] : L[i] };
            float out[2];
            for (int c = 0; c < 2; ++c)
            {
                const float l = lfo.value (1, c == 0 ? 0.0 : 0.5 * width);
                const float dms = m * (1.0f + depth * 0.95f * l) + 0.05f;
                const float w = lines[(size_t) c].readCubic (std::max (1.5f, dms * 0.001f * (float) sr));
                lines[(size_t) c].push (in[c] + fb * w);
                out[c] = in[c] * dry + w * wet;
            }
            lfo.advance();
            L[i] = out[0]; R[i] = out[1];
        }
        stereo = true;
    }
private:
    std::array<DelayLine, 2> lines;
    LFO lfo;
    Smoother man;
};

// ================================================================== Phaser / Vibe
class PhaserBlock : public Block
{
public:
    PhaserBlock() : Block (BlockType::Phaser) {}
    enum P { pMode, pRate, pDepth, pCenter, pFb, pWidth, pMix };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        for (auto& c : st) for (auto& s : c) s = 0;
        fbState[0] = fbState[1] = 0;
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int mode = (int) param (pMode);
        static const int stagesFor[] = { 4, 6, 8, 12, 4 };
        const int ns = stagesFor[juce::jlimit (0, 4, mode)];
        const bool vibe = mode == 4;
        const float depth = param (pDepth) / 10.0f, fb = param (pFb) / 100.0f * 0.9f, width = param (pWidth) / 100.0f;
        const float centre = param (pCenter);
        float dry, wet; mixGains (param (pMix), dry, wet);
        { const float nrm = 1.0f / std::sqrt (std::max (1.0e-6f, dry * dry + wet * wet)); dry *= nrm; wet *= nrm; }   // gleiche Lautstaerke wie ohne Effekt (vorher +3 dB)
        lfo.setRate (param (pRate), sr);
        static const float vibeMul[] = { 0.25f, 0.9f, 2.4f, 6.0f };
        for (int i = 0; i < n; ++i)
        {
            float in[2] = { L[i], stereo ? R[i] : L[i] };
            for (int c = 0; c < 2; ++c)
            {
                float l = lfo.value (0, c == 0 ? 0.0 : 0.25 * width);
                if (vibe) { const float u = 0.5f + 0.5f * l; l = 2.0f * u * u - 1.0f; } // Fotozelle: schief
                const float f = centre * std::pow (2.0f, depth * 2.0f * l);
                float x = in[c] + fb * fbState[c];
                for (int s = 0; s < ns; ++s)
                {
                    const float fs = vibe ? f * vibeMul[s] : f;
                    const float t = fastTanApprox (std::min (1.2f, kPiF * fs / (float) sr));
                    const float a = (t - 1.0f) / (t + 1.0f);
                    const float y = a * x + st[c][(size_t) s];
                    st[c][(size_t) s] = x - a * y;
                    x = y;
                }
                fbState[c] = x;
                const float out = in[c] * dry + x * wet;
                if (c == 0) L[i] = out; else R[i] = out;
            }
            lfo.advance();
        }
        stereo = true;
    }
private:
    std::array<std::array<float, 12>, 2> st {};
    float fbState[2] = { 0, 0 };
    LFO lfo;
};

// ================================================================== Tremolo / Pan
class TremoloBlock : public Block
{
public:
    TremoloBlock() : Block (BlockType::Tremolo) {}
    enum P { pWave, pRate, pDepth, pPan, pLevel };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        for (int c = 0; c < 2; ++c) { split[c].setCutoff (750.0f, sr); }
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const int wave = (int) param (pWave);
        const float depth = param (pDepth) / 100.0f, lvl = dbToGain (param (pLevel));
        const bool pan = param (pPan) > 0.5f;
        lfo.setRate (param (pRate), sr);
        const bool st = stereo || pan;
        for (int i = 0; i < n; ++i)
        {
            const float l = lfo.value (wave == 3 ? 0 : wave);
            lfo.advance();
            float in[2] = { L[i], stereo ? R[i] : L[i] };
            for (int c = 0; c < 2; ++c)
            {
                float x = in[c];
                if (wave == 3)
                {
                    const float lo = split[c].lp (x), hi = x - lo;
                    const float g1 = 1.0f - depth * (0.5f + 0.5f * l), g2 = 1.0f - depth * (0.5f - 0.5f * l);
                    x = lo * g1 + hi * g2;
                }
                else
                {
                    const float ll = pan && c == 1 ? -l : l;
                    x *= 1.0f - depth * (0.5f - 0.5f * ll);
                }
                x *= lvl;
                if (c == 0) L[i] = x; else R[i] = x;
            }
        }
        stereo = st;
    }
private:
    LFO lfo;
    OnePole split[2];
};

// ================================================================== Rotary
class RotaryBlock : public Block
{
public:
    RotaryBlock() : Block (BlockType::Rotary) {}
    enum P { pFast, pAccel, pHorn, pDrum, pDrive, pWidth, pMix };
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate; maxBlockSize = maxBlock;
        for (auto& l : hornLines) l.prepare ((int) (0.01 * sr));
        for (auto& l : drumLines) l.prepare ((int) (0.01 * sr));
        xoLo1.lowPass (800, 0.7071, sr); xoLo2.lowPass (800, 0.7071, sr);
        xoHi1.highPass (800, 0.7071, sr); xoHi2.highPass (800, 0.7071, sr);
        hornSpeed = 0.8; drumSpeed = 0.7;
        firstUpdate = true;
    }
    void process (float* L, float* R, int n, bool& stereo) noexcept override
    {
        const bool fast = param (pFast) > 0.5f;
        const double hornT = fast ? 6.7 : 0.8, drumT = fast ? 5.9 : 0.7;
        const double acc = param (pAccel);
        const double kh = 1.0 - std::exp (-1.0 / (sr * acc * 0.6)), kd = 1.0 - std::exp (-1.0 / (sr * acc * 2.2));
        const float hornG = dbToGain (param (pHorn)), drumG = dbToGain (param (pDrum));
        const float drive = 1.0f + param (pDrive) * 0.8f, width = param (pWidth) / 100.0f;
        float dry, wet; mixGains (param (pMix), dry, wet);
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = stereo ? R[i] : L[i];
            float x = 0.5f * (inL + inR);
            x = fastTanh (x * drive) / std::max (0.5f, fastTanh (drive * 0.5f) * 2.0f);
            const float lo = xoLo2.process (xoLo1.process (x)), hi = xoHi2.process (xoHi1.process (x));
            hornSpeed += (hornT - hornSpeed) * kh; drumSpeed += (drumT - drumSpeed) * kd;
            hornPh += hornSpeed / sr; if (hornPh >= 1) hornPh -= 1;
            drumPh += drumSpeed / sr; if (drumPh >= 1) drumPh -= 1;
            hornLines[0].push (hi); drumLines[0].push (lo);
            float outC[2];
            for (int c = 0; c < 2; ++c)
            {
                const double off = c == 0 ? 0.0 : 0.25 + 0.25 * (1 - width);
                const float hs = (float) std::sin (2 * kPi * (hornPh + off)), ds = (float) std::sin (2 * kPi * (drumPh + off));
                const float hd = (0.6f + 0.45f * hs) * 0.001f * (float) sr, dd = (0.8f + 0.5f * ds) * 0.001f * (float) sr;
                const float h = hornLines[0].readCubic (hd + 2) * (0.62f + 0.38f * hs) * hornG;
                const float d = drumLines[0].readCubic (dd + 2) * (0.8f + 0.2f * ds) * drumG;
                outC[c] = h + d;
            }
            L[i] = inL * dry + outC[0] * wet;
            R[i] = inR * dry + outC[1] * wet;
        }
        stereo = true;
    }
private:
    std::array<DelayLine, 1> hornLines, drumLines;
    Biquad xoLo1, xoLo2, xoHi1, xoHi2;
    double hornSpeed = 0.8, drumSpeed = 0.7, hornPh = 0, drumPh = 0;
};
} // namespace dtm
