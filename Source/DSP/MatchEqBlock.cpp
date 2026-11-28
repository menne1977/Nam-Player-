#include "MatchEqBlock.h"
#include <complex>

namespace dtm
{
namespace
{
using cd = std::complex<double>;

void fft (std::vector<cd>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2 * kPi / (double) len * (inverse ? 1 : -1);
        const cd wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            cd w (1);
            for (size_t j = 0; j < len / 2; ++j)
            {
                const cd u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    if (inverse)
        for (auto& x : a) x /= (double) n;
}


// komplexes Minimalphasen-Spektrum aus Betragsverlauf (N Punkte, voll)
std::vector<cd> minPhaseSpectrum (const std::vector<double>& mag, int N)
{
    std::vector<cd> a ((size_t) N);
    for (int k = 0; k <= N / 2; ++k)
    {
        const double lm = std::log (std::max (1e-7, mag[(size_t) k]));
        a[(size_t) k] = lm;
        if (k > 0 && k < N / 2) a[(size_t) (N - k)] = lm;
    }
    fft (a, true);
    for (int i = 0; i < N; ++i)
    {
        const double w = (i == 0 || i == N / 2) ? 1.0 : (i < N / 2 ? 2.0 : 0.0);
        a[(size_t) i] = cd (a[(size_t) i].real() * w, 0.0);
    }
    fft (a, false);
    for (auto& x : a) x = std::exp (x);
    return a;
}
} // namespace

juce::AudioBuffer<float> minPhaseIRFromDb (const std::function<double (double)>& dbAt, double sampleRate, double lengthSec)
{
    const int N = 16384;
    std::vector<double> mag ((size_t) N / 2 + 1);
    for (int k = 0; k <= N / 2; ++k)
        mag[(size_t) k] = std::pow (10.0, std::max (-120.0, dbAt (std::max (5.0, (double) k * sampleRate / N))) / 20.0);
    auto H = minPhaseSpectrum (mag, N);
    fft (H, true);
    const int len = std::min (N, (int) (lengthSec * sampleRate));
    juce::AudioBuffer<float> ir (1, len);
    auto* h = ir.getWritePointer (0);
    const int fade = len / 4;
    for (int i = 0; i < len; ++i)
    {
        double v = H[(size_t) i].real();
        if (i > len - fade) v *= 0.5 * (1 + std::cos (kPi * (double) (i - (len - fade)) / fade));
        h[i] = (float) v;
    }
    return ir;
}

// ================================================================== Bass-Boxen

const std::vector<float>& MatchEQBlock::bandFreqs()
{
    static const std::vector<float> f = []
    {
        std::vector<float> v;
        for (double x = 25.0; x <= 16500.0; x *= std::pow (2.0, 1.0 / 6.0)) v.push_back ((float) x);
        return v;
    }();
    return f;
}

MatchEQBlock::MatchEQBlock() : MonoBlock (BlockType::MatchEQ) { curve.assign (bandFreqs().size(), 0.0f); }

void MatchEQBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; maxBlockSize = maxBlock;
    conv.prepare ({ sr, (juce::uint32) maxBlock, 1 });
    level.prepare (sr, 30.0f, dbToGain (param (pLevel)));
    have = false; dirty = true;
}

void MatchEQBlock::paramsChanged()
{
    lowCut.highPass (param (pLowCut), 0.7071, sr);
    highCut.lowPass (param (pHighCut), 0.7071, sr);
    level.set (dbToGain (param (pLevel)));
    if (param (pAmount) != lastAmount) dirty = true;
}

void MatchEQBlock::processMono (float* x, int n) noexcept
{
    float* ch[] = { x };
    juce::dsp::AudioBlock<float> b (ch, 1, (size_t) n);
    conv.process (juce::dsp::ProcessContextReplacing<float> (b));
    for (int i = 0; i < n; ++i) x[i] = highCut.process (lowCut.process (x[i])) * level.next();
}

double MatchEQBlock::curveDb (double f) const
{
    const auto& bf = bandFreqs();
    if (curve.empty()) return 0;
    if (f <= bf.front()) return curve.front();
    if (f >= bf.back()) return curve.back();
    const double pos = std::log (f / bf.front()) / std::log (std::pow (2.0, 1.0 / 6.0));
    const int i = juce::jlimit (0, (int) curve.size() - 2, (int) pos);
    const double t = pos - i;
    return curve[(size_t) i] * (1 - t) + curve[(size_t) i + 1] * t;
}

void MatchEQBlock::messageThreadTick()
{
    if (! dirty.exchange (false) && have) return;
    const double amt = param (pAmount) / 100.0;
    lastAmount = param (pAmount);
    auto ir = minPhaseIRFromDb ([&] (double f) { return curveDb (f) * amt; }, sr, 0.25);
    conv.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
    have = true;
}

void MatchEQBlock::setCurve (const std::vector<float>& db, const juce::String& src)
{
    curve = db;
    curve.resize (bandFreqs().size(), 0.0f);
    source = src;
    dirty = true;
}

void MatchEQBlock::saveExtra (juce::ValueTree& t) const
{
    juce::StringArray s;
    for (auto v : curve) s.add (juce::String (v, 2));
    t.setProperty ("curve", s.joinIntoString (" "), nullptr);
    t.setProperty ("source", source, nullptr);
}

void MatchEQBlock::loadExtra (const juce::ValueTree& t)
{
    juce::StringArray s;
    s.addTokens (t.getProperty ("curve").toString(), " ", "");
    s.removeEmptyStrings();
    std::vector<float> c;
    for (auto& x : s) c.push_back (x.getFloatValue());
    setCurve (c, t.getProperty ("source").toString());
}

void MatchEQBlock::getResponse (std::vector<float>& f, std::vector<float>& db)
{
    f.clear(); db.clear();
    const double amt = param (pAmount) / 100.0;
    for (double fr = 20; fr <= 20000; fr *= 1.03)
    {
        f.push_back ((float) fr);
        db.push_back ((float) (curveDb (fr) * amt + lowCut.magnitudeDb (fr, sr) + highCut.magnitudeDb (fr, sr) + param (pLevel)));
    }
}
} // namespace dtm
