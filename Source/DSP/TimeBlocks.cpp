#include "TimeBlocks.h"
#include "ModBlocks.h"

namespace dtm
{
// ================================================================== Delay
void DelayBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; maxBlockSize = maxBlock;
    for (auto& l : lines) l.prepare ((int) (2.6 * sr));
    timeMs.prepare (sr, 180.0f, real[pTime]);
    duckEnv.prepare (sr, 5.0f, 250.0f);
    wow.reset(); flutter.reset();
    firstUpdate = true;
}

void DelayBlock::reset()
{
    for (auto& l : lines) l.clear();
    for (auto& f : hp) f.reset();
    for (auto& f : lp) f.reset();
    for (auto& f : lp2) f.reset();
}

void DelayBlock::paramsChanged()
{
    const int t = (int) param (pType);
    const float age = param (pAge) / 10.0f;
    float hc = param (pHighCut);
    if (t == 1) hc = std::min (hc, 5000.0f - 2500.0f * age);
    if (t == 2) hc = std::min (hc, 7000.0f - 4000.0f * age);
    for (int c = 0; c < 2; ++c)
    {
        hp[(size_t) c].highPass (param (pLowCut), 0.7071, sr);
        lp[(size_t) c].lowPass (hc, 0.7071, sr);
        lp2[(size_t) c].lowPass (t == 1 ? hc * 1.2f : 18000.0f, 0.6, sr);
    }
}

void DelayBlock::perBlockUpdate()
{
    float ms = param (pTime);
    const int sync = (int) param (pSync);
    if (sync > 0 && context.bpmValid && context.bpm > 20.0)
    {
        static const float beats[] = { 0, 2.0f, 1.0f, 1.5f, 2.0f / 3.0f, 0.5f, 0.75f, 1.0f / 3.0f, 0.25f };
        ms = (float) (60000.0 / context.bpm) * beats[juce::jlimit (0, 8, sync)];
    }
    timeMs.set (juce::jlimit (5.0f, 2400.0f, ms));
}

void DelayBlock::process (float* L, float* R, int n, bool& stereo) noexcept
{
    const int t = (int) param (pType);
    const float fb = juce::jmin (1.05f, param (pFb) / 100.0f * (t == 0 ? 1.0f : 1.03f));
    float dry, wet; mixGains (param (pMix), dry, wet);
    const float mod = param (pMod) / 10.0f, age = param (pAge) / 10.0f;
    const float duck = param (pDuck) / 10.0f, width = param (pWidth) / 100.0f;
    wow.setRate (param (pModRate), sr);
    flutter.setRate (5.8, sr);
    const bool ping = t == 3;
    if (t == 4)
    {
        // Reverse: zwei gegenlaeufige Lesekoepfe mit sin^2-Ueberblendung lesen das letzte Segment rueckwaerts
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = stereo ? R[i] : L[i];
            const float tm = std::min (1200.0f, timeMs.next());
            if (revPos == 0) revN = std::max (256, (int) (tm * 0.001f * (float) sr));
            float out[2] = { 0, 0 };
            for (int k = 0; k < 2; ++k)
            {
                const int ck = (revPos + k * revN / 2) % revN;
                const float s = std::sin (kPiF * (float) ck / (float) revN);
                const float w = s * s;
                out[0] += w * lines[0].readInt (2 * ck + 2);
                out[1] += w * lines[1].readInt (2 * ck + 2);
            }
            revPos = (revPos + 1) % revN;
            const float fL = lp[0].process (hp[0].process (out[0])) * fb, fR = lp[1].process (hp[1].process (out[1])) * fb;
            lines[0].push (inL + fL);
            lines[1].push (inR + fR);
            float wg = wet;
            if (duck > 0.001f) wg /= (1.0f + duck * 30.0f * duckEnv.process (0.5f * (inL + inR)));
            const float mid = 0.5f * (out[0] + out[1]), side = 0.5f * (out[0] - out[1]) * width;
            L[i] = inL * dry + (mid + side) * wg;
            R[i] = inR * dry + (mid - side) * wg;
        }
        stereo = true;
        return;
    }
    for (int i = 0; i < n; ++i)
    {
        const float inL = L[i], inR = stereo ? R[i] : L[i];
        const float tm = timeMs.next();
        // Modulation in ms
        float m = 0;
        if (t == 0) m = mod * 0.35f * wow.value (0);
        else if (t == 1) m = mod * 0.6f * wow.value (1);
        else if (t == 2)
        {
            drift += 0.0005f * (rng.bi() - drift * 0.02f);
            m = mod * (0.9f * wow.value (0) + 0.12f * flutter.value (0)) * (0.5f + age) + drift * age * 0.3f;
        }
        wow.advance(); flutter.advance();
        const float dL = std::max (2.0f, (tm + m) * 0.001f * (float) sr);
        const float dR = ping ? dL : std::max (2.0f, (tm * (1.0f + 0.018f * width) + m) * 0.001f * (float) sr);
        float wL = lines[0].readCubic (dL), wR = lines[1].readCubic (dR);

        auto shape = [&] (float x, int c)
        {
            x = lp2[(size_t) c].process (lp[(size_t) c].process (hp[(size_t) c].process (x)));
            if (t == 1) x = 0.9f * fastTanh (x * (1.0f + age) / 0.9f) / (1.0f + age * 0.5f);
            else if (t == 2) x = fastTanh (x * (1.0f + 1.5f * age)) / (1.0f + 0.9f * age);
            else x = juce::jlimit (-4.0f, 4.0f, x);
            return x;
        };
        const float fL = shape (wL, 0) * fb, fR = shape (wR, 1) * fb;
        if (ping)
        {
            const float mono = 0.5f * (inL + inR);
            lines[0].push (mono + fR);
            lines[1].push (fL);
        }
        else
        {
            lines[0].push (inL + fL);
            lines[1].push (inR + fR);
        }
        float wg = wet;
        if (duck > 0.001f)
        {
            const float e = duckEnv.process (0.5f * (inL + inR));
            wg /= (1.0f + duck * 30.0f * e);
        }
        float oL = wL, oR = wR;
        if (ping)
        {
            const float mid = 0.5f * (wL + wR), side = 0.5f * (wL - wR) * width;
            oL = mid + side; oR = mid - side;
        }
        // Echos durch die Filter faerben (wie im Rueckkopplungsweg)
        L[i] = inL * dry + oL * wg;
        R[i] = inR * dry + oR * wg;
    }
    stereo = true;
}

// ================================================================== Hall
static const float fdnMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 79.3f };
static const float diffMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
// Allpaesse in den Rueckkopplungen (teilerfremde Laengen)
static const float loopApMs[8] = { 3.1f, 4.3f, 5.3f, 6.7f, 7.9f, 8.9f, 10.1f, 11.3f };
// Fruehe Reflexionen fuer den Raum: Zeit (ms) und Pegel je Seite
static const float erMsL[6] = { 4.3f, 9.7f, 14.1f, 21.3f, 28.9f, 37.3f }, erGL[6] = { 0.42f, -0.33f, 0.27f, -0.22f, 0.17f, -0.12f };
static const float erMsR[6] = { 5.9f, 11.3f, 17.7f, 23.9f, 31.1f, 41.7f }, erGR[6] = { -0.38f, 0.31f, -0.26f, 0.21f, -0.16f, 0.11f };

void ReverbBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; maxBlockSize = maxBlock;
    for (auto& l : lines) l.prepare ((int) (0.25 * sr));
    pre.prepare ((int) (0.4 * sr));   // Vorverzoegerung bis 250 ms + fruehe Reflexionen
    for (auto& a : diff) a.d.prepare ((int) (0.05 * sr));
    for (auto& a : loopAp) a.d.prepare ((int) (0.04 * sr));
    for (auto& s : springLine) s.prepare ((int) (0.12 * sr));
    for (int i = 0; i < N; ++i) mods[(size_t) i].setRate (0.13 + 0.07 * i, sr);
    shimmerPS.prepare (sr, 80.0f);
    shimmerPS.setRatio (2.0f);
    shimmerLp.setCutoff (6000.0f, sr);
    firstUpdate = true;
    reset();
}

void ReverbBlock::reset()
{
    for (auto& l : lines) l.clear();
    pre.clear();
    for (auto& a : diff) a.d.clear();
    for (auto& a : loopAp) a.d.clear();
    for (auto& s : springLine) s.clear();
    for (auto& c : springAp) c.fill (0);
}

void ReverbBlock::paramsChanged()
{
    type = (int) param (pType);
    const float size = param (pSize) / 10.0f;
    // Raum war frueher sehr kurz (Leitungen ab ca. 8 ms) und klang dadurch blechern. Jetzt laenger,
    // der kleine Raumeindruck kommt von den fruehen Reflexionen.
    static const float typeScale[] = { 0.58f, 1.0f, 0.72f, 1.0f, 1.15f };
    sizeScale = typeScale[juce::jlimit (0, 4, type)] * (0.55f + 0.9f * size);
    shimmerAmt = type == 4 ? param (pShimmer) / 100.0f : 0.0f;
    const float rt = std::max (0.1f, param (pDecay));
    for (int i = 0; i < N; ++i)
    {
        len[(size_t) i] = fdnMs[i] * sizeScale * 0.001f * (float) sr;
        g[(size_t) i] = std::pow (10.0f, -3.0f * (len[(size_t) i] / (float) sr) / rt);
        damp[(size_t) i].setCutoff (param (pDamp) * (type == 2 ? 1.3f : 1.0f), sr);
    }
    const float dif = param (pDiff) / 10.0f;
    for (int k = 0; k < 4; ++k)
    {
        diff[(size_t) k].len = diffMs[k] * (type == 2 ? 0.8f : 1.0f) * (0.4f + 0.6f * size) * 0.001f * (float) sr;
        diff[(size_t) k].g = 0.45f + 0.3f * dif;
    }
    for (int k = 0; k < N; ++k)
    {
        loopAp[(size_t) k].len = loopApMs[k] * (0.5f + 0.5f * size) * 0.001f * (float) sr;
        loopAp[(size_t) k].g = 0.25f + 0.35f * dif;
    }
    modDepth = param (pMod) / 10.0f * 0.0007f * (float) sr;
    for (auto& h : outHp) h.highPass (param (pLowCut), 0.7071, sr);
    // Feder: zwei Federn ~33/41 ms
    springLen[0] = 0.033f * (0.8f + 0.4f * size) * (float) sr;
    springLen[1] = 0.041f * (0.8f + 0.4f * size) * (float) sr;
    springG = std::pow (10.0f, -3.0f * 0.037f / rt);
    for (int c = 0; c < 2; ++c)
    {
        springLp[(size_t) c].setCutoff (std::min (param (pDamp), 5000.0f), sr);
        springHp[(size_t) c].highPass (180.0, 0.7, sr);
    }
}

void ReverbBlock::process (float* L, float* R, int n, bool& stereo) noexcept
{
    float dry, wet; mixGains (param (pMix), dry, wet);
    const float width = param (pWidth) / 100.0f;
    const float preS = std::max (1.0f, param (pPre) * 0.001f * (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float inL = L[i], inR = stereo ? R[i] : L[i];
        pre.push (0.5f * (inL + inR));
        float x = pre.read (preS);
        float oL = 0, oR = 0;

        if (type == 3)
        {
            // Federhall: dispersive Allpass-Kette in einer Rueckkopplungsschleife
            for (int c = 0; c < 2; ++c)
            {
                float y = springLine[(size_t) c].read (springLen[c]);
                float v = x * 0.6f + y * springG;
                const float a = 0.62f + 0.04f * (float) c;
                for (int s = 0; s < 14; ++s)
                {
                    const float o = -a * v + springAp[(size_t) c][(size_t) s];
                    springAp[(size_t) c][(size_t) s] = v + a * o;
                    v = o;
                }
                v = springLp[(size_t) c].lp (springHp[(size_t) c].process (v));
                springLine[(size_t) c].push (fastTanh (v));
                (c == 0 ? oL : oR) = y;
            }
            oL *= 1.8f; oR *= 1.8f;
        }
        else
        {
            // Eingangs-Diffusion
            for (auto& a : diff)
            {
                const float d = a.d.read (a.len);
                const float v = x + a.g * d;
                a.d.push (v);
                x = d - a.g * v;
            }
            std::array<float, N> o;
            float sum = 0;
            for (int k = 0; k < N; ++k)
            {
                const float md = modDepth * mods[(size_t) k].value (0);
                mods[(size_t) k].advance();
                float v = damp[(size_t) k].lp (lines[(size_t) k].readCubic (len[(size_t) k] + md + 2.0f));
                auto& ap = loopAp[(size_t) k];
                const float d = ap.d.read (ap.len);
                const float w = v + ap.g * d;
                ap.d.push (w);
                v = d - ap.g * w;
                o[(size_t) k] = v;
                sum += v;
            }
            const float hh = sum * (2.0f / N);
            float sh = 0.0f;
            if (shimmerAmt > 0.001f)
            {
                // Oktave hoch im Rueckkopplungsweg -> Shimmer
                sh = shimmerLp.lp (shimmerPS.process (sum * 0.25f));
                sh = 0.9f * fastTanh (sh / 0.9f) * shimmerAmt * 0.55f;
            }
            for (int k = 0; k < N; ++k)
            {
                const float in = x * ((k & 1) ? -0.5f : 0.5f) + sh * ((k & 2) ? -1.0f : 1.0f);
                lines[(size_t) k].push (in + g[(size_t) k] * (o[(size_t) k] - hh));
            }
            oL = (o[0] - o[2] + o[4] - o[6] + o[1] * 0.5f - o[7] * 0.5f) * 0.6f;
            oR = (o[1] - o[3] + o[5] - o[7] + o[2] * 0.5f - o[6] * 0.5f) * 0.6f;
            if (type == 0)
            {
                // fruehe Reflexionen im Raum
                const float es = 0.001f * (float) sr * (0.6f + 0.8f * param (pSize) / 10.0f);
                for (int t = 0; t < 6; ++t)
                {
                    oL += 0.55f * erGL[t] * pre.read (preS + erMsL[t] * es);
                    oR += 0.55f * erGR[t] * pre.read (preS + erMsR[t] * es);
                }
            }
        }
        oL = outHp[0].process (oL);
        oR = outHp[1].process (oR);
        const float mid = 0.5f * (oL + oR), side = 0.5f * (oL - oR) * width;
        L[i] = inL * dry + (mid + side) * wet;
        R[i] = inR * dry + (mid - side) * wet;
    }
    stereo = true;
}
} // namespace dtm
