#pragma once
#include "Block.h"
#include <juce_dsp/juce_dsp.h>

namespace dtm
{
// Mono-Block mit Ueberabtastung
class OversampledMono : public MonoBlock
{
public:
    OversampledMono (BlockType t, int log2Factor) : MonoBlock (t), osLog2 (log2Factor) {}
    void prepare (double sampleRate, int maxBlock) override
    {
        sr = sampleRate;
        maxBlockSize = maxBlock;
        os = std::make_unique<juce::dsp::Oversampling<float>> (1, (size_t) osLog2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        os->initProcessing ((size_t) maxBlock);
        osRate = sr * (double) (1 << osLog2);
        outDc.prepare (sr, 8.0f);
        prepareInternal();
        firstUpdate = true;
    }
    void reset() override { if (os) os->reset(); outDc.x1 = outDc.y1 = 0; resetInternal(); }
    void processMono (float* x, int n) noexcept override
    {
        if (! os) return;
        preProcess (x, n);
        float* ch[] = { x };
        juce::dsp::AudioBlock<float> b (ch, 1, (size_t) n);
        auto up = os->processSamplesUp (b);
        processOS (up.getChannelPointer (0), (int) up.getNumSamples());
        os->processSamplesDown (b);
        postProcess (x, n);
        // unsymmetrische Kennlinien erzeugen einen Gleichanteil (gemessen bis -28 dBFS): am Ausgang entfernen
        for (int i = 0; i < n; ++i) x[i] = outDc.process (x[i]);
    }

protected:
    virtual void prepareInternal() = 0;
    virtual void resetInternal() {}
    virtual void preProcess (float*, int) noexcept {}
    virtual void processOS (float* y, int n) noexcept = 0;
    virtual void postProcess (float*, int) noexcept {}
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    DCBlocker outDc;
    int osLog2 = 2;
    double osRate = 192000;
};

// ------------------------------------------------------------ Dioden
struct DiodeModel
{
    double Is = 2.52e-9, nVt = 1.752 * 0.02585; // Saettigungsstrom, n*Vt
};

struct DiodePair
{
    DiodeModel pos, neg; // Leitungsrichtung + / -
    bool none = false;   // keine Dioden
    void set (int type, int count);
    void setCounts (int type, int countPos, int countNeg);
    // Strom durch das Diodenpaar bei Spannung v und dessen Ableitung
    inline void current (double v, double& i, double& di) const noexcept
    {
        const double ap = std::min (60.0, v / pos.nVt), an = std::min (60.0, -v / neg.nVt);
        const double ep = std::exp (ap), en = std::exp (an);
        i = pos.Is * (ep - 1.0) - neg.Is * (en - 1.0);
        di = pos.Is * ep / pos.nVt + neg.Is * en / neg.nVt;
    }
    // Spannung ueber den Dioden allein bei Strom i (Startwert)
    double voltageFor (double i) const noexcept
    {
        if (i >= 0) return pos.nVt * std::log1p (i / pos.Is);
        return -neg.nVt * std::log1p (-i / neg.Is);
    }
};

// Dioden in der Op-Amp-Rueckkopplung: i = v/Rf + D(v)
struct FeedbackClipper
{
    DiodePair d;
    double v = 0;
    inline double solve (double i, double Rf) noexcept
    {
        if (d.none) return i * Rf;
        const double vl = i * Rf, vd = d.voltageFor (i);
        double x = std::abs (vl) < std::abs (vd) ? vl : vd;
        if (std::abs (x - v) < std::abs (x) * 0.5) x = 0.5 * (x + v);
        for (int k = 0; k < 8; ++k)
        {
            double id, did;
            d.current (x, id, did);
            const double f = x / Rf + id - i;
            const double fp = 1.0 / Rf + did;
            double step = f / fp;
            step = std::clamp (step, -0.25, 0.25);
            x -= step;
            if (std::abs (step) < 1e-7) break;
        }
        v = x;
        return x;
    }
};

// Dioden gegen Masse hinter Serienwiderstand mit Kondensator (trapezfoermig, Newton)
struct ShuntClipper
{
    DiodePair d;
    double v = 0, gPrev = 0, Rs = 1000, C = 10e-9, T = 1.0 / 192000.0;
    void setup (double rs, double c, double fs) { Rs = rs; C = c; T = 1.0 / fs; }
    inline float process (double u) noexcept
    {
        if (d.none)
        {
            // nur RC-Tiefpass
            const double k = T / (2 * C * Rs);
            const double vn = (v * (1 - k) + k * (u + uPrev)) / (1 + k);
            uPrev = u; v = vn;
            return (float) v;
        }
        // Rueckwaerts-Euler (unbedingt stabil). Die fruehere Trapezregel geriet bei lauten, hohen Toenen aus dem Tritt
        // (kleines C, steile Diodenkennlinie): der Zustand lief weg und der verzerrte Zweig blieb danach dauerhaft stumm.
        const double h = T / C;
        double x = v;
        for (int it = 0; it < 12; ++it)
        {
            double id, did;
            d.current (x, id, did);
            const double g = (u - x) / Rs - id;
            const double F = x - v - h * g;
            const double Fp = 1.0 + h * (1.0 / Rs + did);
            double step = std::clamp (F / Fp, -0.25, 0.25);
            x -= step;
            if (std::abs (step) < 1e-7) break;
        }
        if (! std::isfinite (x) || std::abs (x) > 50.0) x = 0.0;   // Sicherheitsnetz: nie haengen bleiben
        gPrev = 0;
        v = x;
        uPrev = u;
        return (float) x;
    }
    void reset() { v = gPrev = uPrev = 0; }
    double uPrev = 0;
};

// ------------------------------------------------------------ Booster
class BoostBlock : public OversampledMono
{
public:
    BoostBlock() : OversampledMono (BlockType::Boost, 1) {}
protected:
    void prepareInternal() override;
    void paramsChanged() override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    Biquad inHp, shapeA, shapeB, toneLo, toneHi;
    Smoother gain, level;
    float gridBias = 0;
};

// ------------------------------------------------------------ Verzerrer (Op-Amp + Dioden)
class DriveBlock : public OversampledMono
{
public:
    DriveBlock() : OversampledMono (BlockType::Drive, 2) {}
protected:
    void prepareInternal() override;
    void resetInternal() override;
    void paramsChanged() override;
    void preProcess (float* x, int n) noexcept override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    std::vector<float> dry;
    int mode = 0;
    bool fbClip = true, gndClip = false;
    FeedbackClipper fb, fb2;
    ShuntClipper shunt, shunt2;
    Biquad inHp, gainHp, gainHp2, gbwLp, capLp, interStage, toneA, toneB, toneC, cleanShape, fatLow, fatHigh;
    bool fat = false;
    OnePole tsTone;
    float toneAmt = 0.5f, rail = 3.5f;
    Smoother rf, gainAmt, level, mix;
    float slewStep = 0.0f, slewPrev = 0.0f;   // Anstiegsbegrenzung des Op-Amps (LM308, 741), 0 = aus
    float mixScale = 1.0f;                    // Klon: Clean-Anteil sinkt mit dem Gain-Regler (Tandem-Poti)
    // Anschlag A/B/C: B = hinter dem Clipping heller, C = zusaetzlich Hoehen im ersten Moment des Anschlags vor dem Clipping
    int attackMode = 0;
    float atkEnvF = 0, atkEnvS = 0, atkFa = 0, atkFr = 0, atkSa = 0, atkSr = 0;
    Biquad atkHp, brightPost;
    double R4 = 4700.0;
};

// ------------------------------------------------------------ Fuzz
class FuzzBlock : public OversampledMono
{
public:
    FuzzBlock() : OversampledMono (BlockType::Fuzz, 2) {}
protected:
    void prepareInternal() override;
    void resetInternal() override;
    void paramsChanged() override;
    void processOS (float* y, int n) noexcept override;
    void postProcess (float* x, int n) noexcept override;
private:
    int ftype = 0;
    Biquad inHp, mid1, interHp, lpA, lpB, toneLp, toneHp, outLp;
    OnePole envF;
    float g = 10, bias = 0, toneMix = 0.5f;
    Smoother level;
    float dcState = 0;
    DCBlocker dc;
};
} // namespace dtm
