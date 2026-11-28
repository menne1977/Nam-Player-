#pragma once
// Kleine, allokationsfreie DSP-Bausteine fuer alle Bloecke.
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <array>

namespace dtm
{
constexpr double kPi = 3.14159265358979323846;
constexpr float kPiF = 3.14159265358979323846f;

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float clampf (float v, float lo, float hi) noexcept { return v < lo ? lo : (v > hi ? hi : v); }

// Schnelle, glatte tanh-Naeherung (Pade), auf +-1 begrenzt.
inline float fastTanh (float x) noexcept
{
    if (x > 4.97f) return 1.0f;
    if (x < -4.97f) return -1.0f;
    const float x2 = x * x;
    const float a = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    const float b = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return clampf (a / b, -1.0f, 1.0f);
}

// Weicher Begrenzer mit einstellbarer Knie-Haerte p (2 = weich, 6 = hart).
inline float softLimit (float x, float limit, float hardness) noexcept
{
    const float r = std::abs (x) / limit;
    return x / std::pow (1.0f + std::pow (r, hardness), 1.0f / hardness);
}

// ------------------------------------------------------------ Glaettung
struct Smoother
{
    float current = 0.0f, target = 0.0f, coef = 0.0f;
    void prepare (double sr, float timeMs, float initial)
    {
        coef = (float) std::exp (-1.0 / (sr * timeMs * 0.001));
        current = target = initial;
    }
    void set (float t) noexcept { target = t; }
    void snap (float t) noexcept { target = current = t; }
    float next() noexcept { current = target + (current - target) * coef; return current; }
    bool isSmoothing() const noexcept { return std::abs (current - target) > 1.0e-6f * (1.0f + std::abs (target)); }
};

// ------------------------------------------------------------ Einpol (TPT)
struct OnePole
{
    float G = 0.0f, s = 0.0f;
    void setCutoff (float fc, double sr) noexcept
    {
        fc = clampf (fc, 1.0f, (float) (sr * 0.49));
        const float g = (float) std::tan (kPi * fc / sr);
        G = g / (1.0f + g);
    }
    float lp (float x) noexcept { const float v = (x - s) * G; const float y = v + s; s = y + v; return y; }
    float hp (float x) noexcept { return x - lp (x); }
    void reset (float v = 0.0f) noexcept { s = v; }
};

// ------------------------------------------------------------ Biquad (TDF-II, double)
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }
    inline float process (float xf) noexcept
    {
        const double x = xf;
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void setIdentity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }
    static double w0 (double f, double sr) { return 2.0 * kPi * std::clamp (f, 1.0, sr * 0.49) / sr; }

    void lowPass (double f, double q, double sr)
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double f, double q, double sr)
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandPass (double f, double q, double sr) // Spitze 0 dB
    {
        const double w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double f, double q, double gainDb, double sr)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = w0 (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double f, double q, double gainDb, double sr)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = w0 (f, sr), c = std::cos (w), s = std::sin (w);
        const double al = s / (2 * q), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
             (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (double f, double q, double gainDb, double sr)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = w0 (f, sr), c = std::cos (w), s = std::sin (w);
        const double al = s / (2 * q), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
             (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
    // Erster Ordnung (bilinear) als Biquad
    void lowPass1 (double f, double sr)
    {
        const double k = std::tan (kPi * std::clamp (f, 1.0, sr * 0.49) / sr);
        set (k, k, 0, k + 1, k - 1, 0);
    }
    void highPass1 (double f, double sr)
    {
        const double k = std::tan (kPi * std::clamp (f, 1.0, sr * 0.49) / sr);
        set (1, -1, 0, k + 1, k - 1, 0);
    }
    // Shelf erster Ordnung: Verstaerkung unterhalb f = lowDb, oberhalb 0 dB
    void lowShelf1 (double f, double lowDb, double sr)
    {
        const double g = std::pow (10.0, lowDb / 20.0);
        const double k = std::tan (kPi * std::clamp (f, 1.0, sr * 0.49) / sr);
        // H(s) = (s + g*w)/(s + w)
        set (1 + g * k, g * k - 1, 0, 1 + k, k - 1, 0);
    }
    void highShelf1 (double f, double highDb, double sr)
    {
        const double g = std::pow (10.0, highDb / 20.0);
        const double k = std::tan (kPi * std::clamp (f, 1.0, sr * 0.49) / sr);
        // H(s) = (g*s + w)/(s + w)
        set (g + k, k - g, 0, 1 + k, k - 1, 0);
    }
    double magnitudeDb (double f, double sr) const
    {
        const double w = 2 * kPi * f / sr;
        const double cr = std::cos (w), ci = -std::sin (w), c2r = std::cos (2 * w), c2i = -std::sin (2 * w);
        const double nr = b0 + b1 * cr + b2 * c2r, ni = b1 * ci + b2 * c2i;
        const double dr = 1 + a1 * cr + a2 * c2r, di = a1 * ci + a2 * c2i;
        return 10.0 * std::log10 ((nr * nr + ni * ni) / std::max (1e-30, dr * dr + di * di));
    }
};

// ------------------------------------------------------------ Zustandsvariablen-Filter (Simper/TPT)
struct SVF
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    float low = 0, band = 0, high = 0;
    void set (float fc, float q, double sr) noexcept
    {
        fc = clampf (fc, 5.0f, (float) (sr * 0.48));
        const float g = (float) std::tan (kPi * fc / sr);
        k = 1.0f / std::max (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void process (float v0) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        low = v2; band = v1; high = v0 - k * v1 - v2;
    }
    void reset() noexcept { ic1 = ic2 = 0; }
};

// ------------------------------------------------------------ DC-Sperre
struct DCBlocker
{
    float x1 = 0, y1 = 0, R = 0.999f;
    void prepare (double sr, float fc = 10.0f) { R = (float) std::exp (-2.0 * kPi * fc / sr); x1 = y1 = 0; }
    float process (float x) noexcept { const float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
};

// ------------------------------------------------------------ Verzoegerungsleitung
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;
    void prepare (int maxSamples)
    {
        int n = 1;
        while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d in Samples (>=1), linear interpoliert
    float read (float d) const noexcept
    {
        const float rp = (float) w - d;
        const int i = (int) std::floor (rp);
        const float f = rp - (float) i;
        const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
        return a + (b - a) * f;
    }
    // Kubisch (Hermite) fuer modulierte Leitungen
    float readCubic (float d) const noexcept
    {
        const float rp = (float) w - d;
        const int i = (int) std::floor (rp);
        const float f = rp - (float) i;
        const float xm1 = buf[(size_t) ((i - 1) & mask)], x0 = buf[(size_t) (i & mask)];
        const float x1 = buf[(size_t) ((i + 1) & mask)], x2 = buf[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    float readInt (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }
    int size() const { return mask + 1; }
};

// ------------------------------------------------------------ LFO
struct LFO
{
    double phase = 0, inc = 0;
    void setRate (double hz, double sr) { inc = hz / sr; }
    void reset (double p = 0) { phase = p; }
    void advance() noexcept { phase += inc; if (phase >= 1.0) phase -= 1.0; }
    static float shape (double ph, int wave) noexcept
    {
        ph -= std::floor (ph);
        switch (wave)
        {
            case 1: return (float) (ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph);                    // Dreieck
            case 2: { const float s = (float) std::sin (2 * kPi * ph); return fastTanh (s * 6.0f); } // weiches Rechteck
            default: return (float) std::sin (2 * kPi * ph);                                // Sinus
        }
    }
    float value (int wave, double offset = 0) const noexcept { return shape (phase + offset, wave); }
};

// ------------------------------------------------------------ Huellkurve
struct EnvFollower
{
    float env = 0, att = 0, rel = 0;
    void prepare (double sr, float attackMs, float releaseMs)
    {
        att = (float) std::exp (-1.0 / (sr * std::max (0.01f, attackMs) * 0.001));
        rel = (float) std::exp (-1.0 / (sr * std::max (0.01f, releaseMs) * 0.001));
    }
    float process (float x) noexcept
    {
        const float a = std::abs (x);
        env = a > env ? a + (env - a) * att : a + (env - a) * rel;
        return env;
    }
};

// ------------------------------------------------------------ Pitch-Shifter (zwei ueberblendete Lesekoepfe)
struct PitchShifter
{
    DelayLine buf;
    float window = 2000.0f, minD = 4.0f, phase = 0.0f, ratio = 1.0f;
    void prepare (double sr, float windowMs)
    {
        window = targetWindow = (float) (windowMs * 0.001 * sr);
        maxWindow = window * 1.6f;
        buf.prepare ((int) maxWindow * 2 + 64);
        phase = 0.0f;
    }
    void setRatio (float r) noexcept { ratio = r; }
    void setWindowTarget (float samples) noexcept { targetWindow = std::clamp (samples, 64.0f, maxWindow); }
    void reset() { buf.clear(); phase = 0.0f; }
    float targetWindow = 2000.0f, maxWindow = 2000.0f;
    float process (float x) noexcept
    {
        buf.push (x);
        window += (targetWindow - window) * 0.002f;
        phase += (1.0f - ratio) / window;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        const float s = std::sin (kPiF * phase);
        const float w1 = s * s;
        return buf.read (minD + phase * window) * w1 + buf.read (minD + p2 * window) * (1.0f - w1);
    }
};

// Pseudo-Zufall (deterministisch)
struct Rng
{
    uint32_t s = 0x12345678u;
    explicit Rng (uint32_t seed = 1) : s (seed * 2654435761u + 1u) {}
    float uni() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / 16777216.0f; }
    float bi() noexcept { return uni() * 2.0f - 1.0f; }
};
} // namespace dtm
