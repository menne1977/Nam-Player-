#include "CustomBlock.h"

namespace dtm
{
// ------------------------------------------------------------------ ein Baustein mit Zustand
struct CustomBlock::Node
{
    enum Kind { Gain, Filter, Shaper, Comp, Gate, Delay, Mod, AutoWah, Pitch, Crush };
    Kind kind = Gain;
    const EffectNodeDef* d = nullptr;
    int mode = 0, wave = 0;
    static constexpr int maxVals = 6;
    float v[maxVals] {}, last[maxVals] {};
    bool first = true;

    // Zustand (je nach Art genutzt)
    Smoother s1, s2, s3;
    Biquad bq;
    SVF svf;
    DCBlocker dc;
    EnvFollower env;
    DelayLine dl;
    OnePole tone;
    LFO lfo;
    PitchShifter ps;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    float bias = 0, biasOut = 0, gateGain = 1, gAtt = 0, gRel = 0, thr = 0, ratio = 1, makeup = 1;
    float fb = 0, mix = 1, depth = 0, hold = 0, levels = 0;
    int ds = 1, holdCnt = 0, wahCnt = 0;
    double sr = 48000;

    static const char* const* keys (Kind k)
    {
        static const char* gain[] = { "db", nullptr };
        static const char* filter[] = { "freq", "q", "db", nullptr };
        static const char* shaper[] = { "drive", "bias", "output", nullptr };
        static const char* comp[] = { "threshold", "ratio", "attack", "release", "makeup", nullptr };
        static const char* gate[] = { "threshold", "release", nullptr };
        static const char* delay[] = { "time", "feedback", "mix", "tone", nullptr };
        static const char* mod[] = { "rate", "depth", "mix", "feedback", nullptr };
        static const char* wah[] = { "min", "max", "q", "sensitivity", "attack", "release", nullptr };
        static const char* pitch[] = { "semitones", "mix", nullptr };
        static const char* crush[] = { "bits", "downsample", nullptr };
        switch (k)
        {
            case Gain: return gain; case Filter: return filter; case Shaper: return shaper; case Comp: return comp;
            case Gate: return gate; case Delay: return delay; case Mod: return mod; case AutoWah: return wah;
            case Pitch: return pitch; case Crush: return crush;
        }
        return gain;
    }
    float defaultFor (int i) const
    {
        switch (kind)
        {
            case Gain: return 0.0f;
            case Filter: { const float d3[] = { 1000.0f, 0.707f, 0.0f }; return d3[i]; }
            case Shaper: { const float d3[] = { 12.0f, 0.0f, -6.0f }; return d3[i]; }
            case Comp: { const float d5[] = { -24.0f, 4.0f, 5.0f, 120.0f, 0.0f }; return d5[i]; }
            case Gate: { const float d2[] = { -60.0f, 80.0f }; return d2[i]; }
            case Delay: { const float d4[] = { 350.0f, 0.35f, 0.3f, 6000.0f }; return d4[i]; }
            case Mod:
            {
                const float mixDef = (mode == 2 || mode == 3) ? 0.5f : 1.0f;
                const float d4[] = { 1.0f, 0.5f, mixDef, mode == 3 ? 0.5f : 0.0f };
                return d4[i];
            }
            case AutoWah: { const float d6[] = { 350.0f, 2200.0f, 4.0f, 0.5f, 4.0f, 120.0f }; return d6[i]; }
            case Pitch: { const float d2[] = { 12.0f, 0.5f }; return d2[i]; }
            case Crush: { const float d2[] = { 8.0f, 1.0f }; return d2[i]; }
        }
        return 0.0f;
    }

    void prepare (double rate, int maxBlock)
    {
        sr = rate;
        first = true;
        dc.prepare (sr, 8.0f);
        s1.prepare (sr, 20.0f, 1.0f); s2.prepare (sr, 20.0f, 1.0f); s3.prepare (sr, 60.0f, 0.0f);
        if (kind == Shaper)
        {
            os = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
            os->initProcessing ((size_t) maxBlock);
        }
        if (kind == Delay) dl.prepare ((int) (sr * 2.6));
        if (kind == Mod) dl.prepare ((int) (sr * 0.06));
        if (kind == Pitch) ps.prepare (sr, 40.0f);
        lfo.reset();
        bq.reset(); svf.reset();
    }
    void reset()
    {
        if (os) os->reset();
        dl.clear(); bq.reset(); svf.reset(); dc.x1 = dc.y1 = 0; env.env = 0; tone.reset();
        if (kind == Pitch) ps.reset();
        gateGain = 1; hold = 0; holdCnt = 0;
    }

    // Formeln auswerten und bei Aenderung Koeffizienten setzen (Audio-Thread, allokationsfrei)
    void update (const float* vars) noexcept
    {
        auto ks = keys (kind);
        bool changed = first;
        for (int i = 0; ks[i] != nullptr && i < maxVals; ++i)
        {
            v[i] = d->get (ks[i], vars, defaultFor (i));
            if (! std::isfinite (v[i])) v[i] = defaultFor (i);
            if (std::abs (v[i] - last[i]) > 1.0e-5f * (1.0f + std::abs (last[i]))) changed = true;
        }
        if (! changed) return;
        const bool snap = first;
        first = false;
        for (int i = 0; i < maxVals; ++i) last[i] = v[i];
        const float nyq = (float) sr * 0.45f;
        switch (kind)
        {
            case Gain: snap ? s1.snap (dbToGain (clampf (v[0], -60, 40))) : s1.set (dbToGain (clampf (v[0], -60, 40))); break;
            case Filter:
            {
                const float f = clampf (v[0], 15.0f, nyq), q = clampf (v[1], 0.1f, 30.0f), g = clampf (v[2], -30, 30);
                if (mode <= 3) svf.set (f, q, sr);
                else if (mode == 4) bq.peak (f, q, g, sr);
                else if (mode == 5) bq.lowShelf (f, q, g, sr);
                else bq.highShelf (f, q, g, sr);
                break;
            }
            case Shaper:
            {
                const float dr = dbToGain (clampf (v[0], -24, 72)), out = dbToGain (clampf (v[2], -60, 24));
                if (snap) { s1.snap (dr); s2.snap (out); } else { s1.set (dr); s2.set (out); }
                bias = clampf (v[1], -1.0f, 1.0f);
                biasOut = curve (bias);
                break;
            }
            case Comp:
                thr = clampf (v[0], -80, 0); ratio = std::max (1.0f, v[1]);
                env.prepare (sr, clampf (v[2], 0.1f, 500), clampf (v[3], 5, 3000));
                makeup = dbToGain (clampf (v[4], -24, 36));
                break;
            case Gate:
                thr = dbToGain (clampf (v[0], -100, 0));
                env.prepare (sr, 1.0f, 30.0f);
                gAtt = (float) std::exp (-1.0 / (sr * 0.001));
                gRel = (float) std::exp (-1.0 / (sr * clampf (v[1], 5, 3000) * 0.001));
                break;
            case Delay:
            {
                const float t = clampf (v[0], 1.0f, 2500.0f) * 0.001f * (float) sr;
                snap ? s1.snap (t) : s1.set (t);
                fb = clampf (v[1], 0.0f, 0.98f); mix = clampf (v[2], 0.0f, 2.0f);
                tone.setCutoff (clampf (v[3], 200.0f, nyq), sr);
                s1.coef = (float) std::exp (-1.0 / (sr * 0.12)); // weiches Nachfuehren der Zeit
                break;
            }
            case Mod:
                lfo.setRate (clampf (v[0], 0.01f, 30.0f), sr);
                depth = clampf (v[1], 0.0f, 1.0f); mix = clampf (v[2], 0.0f, 1.0f); fb = clampf (v[3], -0.95f, 0.95f);
                break;
            case AutoWah:
                env.prepare (sr, clampf (v[4], 0.1f, 200), clampf (v[5], 5, 2000));
                break;
            case Pitch:
                ps.setRatio (std::pow (2.0f, clampf (v[0], -24, 24) / 12.0f));
                mix = clampf (v[1], 0.0f, 1.0f);
                break;
            case Crush:
                levels = std::pow (2.0f, clampf (v[0], 1.0f, 24.0f) - 1.0f);
                ds = juce::jlimit (1, 64, (int) std::round (v[1]));
                break;
        }
    }

    float curve (float u) const noexcept
    {
        switch (mode)
        {
            case 0: return fastTanh (u);                                                   // soft
            case 1: return clampf (u, -1.0f, 1.0f);                                        // hard
            case 2: return fastTanh (u + 0.25f * u * u / (1.0f + std::abs (u)));           // tube (gerade Obertoene)
            case 3: return (u >= 0 ? 1.0f : -1.0f) * (1.0f - std::exp (-std::abs (u)));     // diode
            case 4: { const float t = fastTanh (4.0f * u); return t > 0 ? t : 0.6f * t; }   // fuzz (asymmetrisch)
            case 5: return std::sin (u * 1.5707963f);                                      // fold
            case 6: return std::abs (u);                                                   // rectify (Oktave hoch)
        }
        return u;
    }

    void process (float* x, int n) noexcept
    {
        switch (kind)
        {
            case Gain:
                for (int i = 0; i < n; ++i) x[i] *= s1.next();
                break;
            case Filter:
                if (mode <= 3)
                    for (int i = 0; i < n; ++i)
                    {
                        svf.process (x[i]);
                        x[i] = mode == 0 ? svf.low : mode == 1 ? svf.high : mode == 2 ? svf.band * svf.k : svf.low + svf.high;
                    }
                else
                    for (int i = 0; i < n; ++i) x[i] = bq.process (x[i]);
                break;
            case Shaper:
            {
                float* ch[] = { x };
                juce::dsp::AudioBlock<float> b (ch, 1, (size_t) n);
                auto up = os->processSamplesUp (b);
                float* y = up.getChannelPointer (0);
                const int N = (int) up.getNumSamples();
                const int f = N / std::max (1, n);
                for (int i = 0; i < N; ++i)
                {
                    const float dr = (i % f == 0) ? s1.next() : s1.current;
                    y[i] = curve (y[i] * dr + bias) - biasOut;
                }
                os->processSamplesDown (b);
                for (int i = 0; i < n; ++i) x[i] = dc.process (x[i]) * s2.next();
                break;
            }
            case Comp:
                for (int i = 0; i < n; ++i)
                {
                    const float e = gainToDb (env.process (x[i]) + 1.0e-9f);
                    const float over = e - thr;
                    const float gr = over > 0 ? -over * (1.0f - 1.0f / ratio) : 0.0f;
                    x[i] *= dbToGain (gr) * makeup;
                }
                break;
            case Gate:
                for (int i = 0; i < n; ++i)
                {
                    const float target = env.process (x[i]) > thr ? 1.0f : 0.0f;
                    gateGain = target + (gateGain - target) * (target > gateGain ? gAtt : gRel);
                    x[i] *= gateGain;
                }
                break;
            case Delay:
                for (int i = 0; i < n; ++i)
                {
                    const float wet = dl.read (std::max (1.0f, s1.next()));
                    dl.push (x[i] + fb * tone.lp (wet));
                    x[i] += mix * wet;
                }
                break;
            case Mod:
                for (int i = 0; i < n; ++i)
                {
                    const float l = lfo.value (wave);
                    lfo.advance();
                    const float ms = (float) sr * 0.001f;
                    float wet = x[i];
                    switch (mode)
                    {
                        case 0: wet = x[i] * (1.0f - depth * (0.5f - 0.5f * l)); break;                     // tremolo
                        case 1: wet = dl.readCubic ((5.0f + 4.0f * depth * l) * ms); dl.push (x[i]); break;  // vibrato
                        case 2: wet = dl.readCubic ((15.0f + 6.0f * depth * l) * ms); dl.push (x[i]); break; // chorus
                        case 3:                                                                              // flanger
                        {
                            wet = dl.readCubic (std::max (0.3f, 2.5f + 2.2f * depth * l) * ms);
                            dl.push (x[i] + fb * wet);
                            break;
                        }
                        default: break;
                    }
                    x[i] = x[i] * (1.0f - mix) + wet * mix;
                }
                break;
            case AutoWah:
            {
                const float fmin = clampf (v[0], 30.0f, (float) sr * 0.4f), fmax = clampf (v[1], 30.0f, (float) sr * 0.45f);
                const float q = clampf (v[2], 0.3f, 20.0f), sens = clampf (v[3], 0.0f, 1.0f) * 10.0f;
                for (int i = 0; i < n; ++i)
                {
                    const float e = clampf (env.process (x[i]) * sens, 0.0f, 1.0f);
                    if (wahCnt-- <= 0) { wahCnt = 15; svf.set (fmin * std::pow (fmax / fmin, e), q, sr); }
                    svf.process (x[i]);
                    x[i] = mode == 0 ? svf.low : svf.band * svf.k * 2.0f;
                }
                break;
            }
            case Pitch:
                for (int i = 0; i < n; ++i) x[i] = x[i] * (1.0f - mix) + ps.process (x[i]) * mix;
                break;
            case Crush:
                for (int i = 0; i < n; ++i)
                {
                    if (holdCnt-- <= 0) { holdCnt = ds - 1; hold = std::round (x[i] * levels) / levels; }
                    x[i] = hold;
                }
                break;
        }
    }
};

// ------------------------------------------------------------------ Block
CustomBlock::CustomBlock() : MonoBlock (BlockType::Custom) {}
CustomBlock::~CustomBlock() = default;

bool CustomBlock::loadEffectText (const juce::String& json, juce::String& err)
{
    EffectDef d;
    if (! parseEffect (json, d, err)) { error = err; return false; }
    def = std::move (d);
    sourceText = json;
    loaded = true;
    error.clear();
    build();
    return true;
}

bool CustomBlock::loadEffect (const juce::File& f, juce::String& err)
{
    if (! f.existsAsFile()) { err = "Datei fehlt: " + f.getFileName(); error = err; return false; }
    if (! loadEffectText (f.loadFileAsString(), err)) { err = f.getFileName() + ": " + err; error = err; return false; }
    file = f;
    return true;
}

void CustomBlock::build()
{
    nodes.clear();
    static const juce::StringArray kinds { "gain", "filter", "shaper", "compressor", "gate", "delay", "modulation", "autowah", "pitch", "crush" };
    static const juce::StringArray filterModes { "lowpass", "highpass", "bandpass", "notch", "peak", "lowshelf", "highshelf" };
    static const juce::StringArray curves { "soft", "hard", "tube", "diode", "fuzz", "fold", "rectify" };
    static const juce::StringArray modKinds { "tremolo", "vibrato", "chorus", "flanger" };
    for (auto& nd : def.chain)
    {
        auto n = std::make_unique<Node>();
        n->kind = (Node::Kind) std::max (0, kinds.indexOf (nd.type));
        n->d = &nd;
        if (n->kind == Node::Filter) n->mode = std::max (0, filterModes.indexOf (nd.mode));
        if (n->kind == Node::Shaper) n->mode = std::max (0, curves.indexOf (nd.mode));
        if (n->kind == Node::Mod) n->mode = std::max (0, modKinds.indexOf (nd.mode));
        if (n->kind == Node::AutoWah) n->mode = nd.mode == "bandpass" ? 1 : 0;
        n->wave = nd.wave == "triangle" ? 1 : nd.wave == "square" ? 2 : 0;
        if (preparedSr > 0) n->prepare (sr, maxBlockSize);
        nodes.push_back (std::move (n));
    }
    varsDirty = true;
}

void CustomBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    preparedSr = sampleRate; // fuer build()
    dry.assign ((size_t) maxBlock, 0.0f);
    mix.prepare (sr, 30.0f, 1.0f);
    outGain.prepare (sr, 30.0f, 1.0f);
    for (auto& n : nodes) n->prepare (sr, maxBlock);
    varsDirty = true;
    firstUpdate = true;
}

void CustomBlock::reset()
{
    for (auto& n : nodes) n->reset();
}

void CustomBlock::paramsChanged()
{
    for (size_t i = 0; i < def.params.size(); ++i)
        vars[i] = def.params[i].spec.toReal (clampf (real[i], 0.0f, 1.0f));
    mix.set (clampf (real[(size_t) pMix] / 100.0f, 0.0f, 1.0f));
    outGain.set (dbToGain (real[(size_t) pOut]));
    varsDirty = true;
}

void CustomBlock::perBlockUpdate()
{
    const size_t np = def.params.size();
    vars[np] = context.exp1; vars[np + 1] = context.exp2; vars[np + 2] = (float) context.bpm;
    if (! varsDirty)
        for (size_t i = 0; i < np + 3; ++i)
            if (vars[i] != lastVars[i]) { varsDirty = true; break; }
    if (varsDirty) updateValues (false);
}

void CustomBlock::updateValues (bool) noexcept
{
    for (auto& n : nodes) n->update (vars.data());
    lastVars = vars;
    varsDirty = false;
}

void CustomBlock::processMono (float* x, int n) noexcept
{
    if (! loaded || nodes.empty()) return;
    std::copy (x, x + n, dry.begin());
    for (auto& nd : nodes) nd->process (x, n);
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float m = mix.next();
        float y = dry[(size_t) i] * (1.0f - m) + x[i] * m;
        if (! std::isfinite (y)) { y = 0.0f; bad = true; }
        x[i] = clampf (y * outGain.next(), -8.0f, 8.0f);
    }
    if (bad) reset();
}

void CustomBlock::saveExtra (juce::ValueTree& t) const
{
    if (file != juce::File()) t.setProperty ("effFile", file.getFullPathName(), nullptr);
    if (sourceText.isNotEmpty()) t.setProperty ("effText", sourceText, nullptr);
}

void CustomBlock::loadExtra (const juce::ValueTree& t)
{
    juce::String err;
    const juce::File f (t.getProperty ("effFile").toString());
    const auto text = t.getProperty ("effText").toString();
    // Datei hat Vorrang (neuere Version); sonst der im Preset gesicherte Text
    if (f.existsAsFile() && loadEffect (f, err)) return;
    if (text.isNotEmpty() && loadEffectText (text, err)) { file = f; return; }
    if (t.hasProperty ("effFile")) { file = f; error = "Effekt-Datei fehlt: " + f.getFileName(); }
}

juce::String CustomBlock::getStatusText() const
{
    if (error.isNotEmpty()) return error;
    if (! loaded) return juce::String::fromUTF8 ("Kein Effekt geladen – „Effekt laden …“");
    juce::String s = def.name;
    if (def.author.isNotEmpty()) s << "  |  von " << def.author;
    if (def.description.isNotEmpty()) s << "  |  " << def.description;
    return s;
}
} // namespace dtm
