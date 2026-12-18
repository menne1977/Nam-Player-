// Entwicklungs-Werkzeug: prueft, ob die Regler der Effekte hoerbar etwas aendern.
// Fuer jeden Baustein und jeden Regler wird ein Gitarren-Testsignal einmal mit Regler auf Minimum und
// einmal auf Maximum verarbeitet (alle anderen Regler auf Standard) und der Unterschied gemessen.
//   Aufruf: ./NamEffCheck <ausgabeordner>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include "Core/BlockRegistry.h"
#include "DSP/Block.h"
#include "DSP/AirwindowsBlock.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

using namespace dtm;

static constexpr double kSr = 48000.0;
static constexpr int kBlock = 512;

static std::vector<float> makeSignal (bool pauses = false)
{
    // gezupfte Einzeltoene und ein Akkord mit Obertoenen, verschiedene Lautstaerken
    const int N = (int) (2.4 * kSr);
    std::vector<float> s ((size_t) N, 0.0f);
    const float notes[] = { 82.41f, 110.0f, 146.83f, 196.0f, 246.94f, 329.63f, 110.0f, 164.81f };
    const float amps[]  = { 0.30f, 0.22f, 0.30f, 0.12f, 0.25f, 0.30f, 0.18f, 0.28f };
    juce::Random rnd (42);
    for (int n = 0; n < 8; ++n)
    {
        const int start = (int) (n * 0.30 * kSr);
        for (int h = 1; h <= 12; ++h)
        {
            const float f = notes[n] * (float) h;
            if (f > 9000.0f) break;
            const float a = amps[n] / (float) h;
            for (int i = 0; i < (int) (0.7 * kSr) && start + i < N; ++i)
            {
                const double t = i / kSr;
                s[(size_t) (start + i)] += a * (float) (std::sin (2.0 * juce::MathConstants<double>::pi * f * t) * std::exp (-t * (3.0 + 0.5 * h)));
            }
        }
    }
    if (pauses) // kurze Toene mit stillen Pausen (Rauschteppich ca. -55 dB), damit ein Gate etwas zu tun hat
    {
        for (int n = 0; n < 8; ++n)
            for (int i = (int) ((n * 0.30 + 0.13) * kSr); i < (int) ((n + 1) * 0.30 * kSr) && i < N; ++i)
                s[(size_t) i] *= (float) std::exp (-(i - (n * 0.30 + 0.13) * kSr) / (0.01 * kSr));
        for (auto& x : s) x += (rnd.nextFloat() - 0.5f) * 0.004f;
        return s;
    }
    for (auto& x : s) x += (rnd.nextFloat() - 0.5f) * 0.002f;
    return s;
}

struct Result { std::vector<float> ch; bool ok = false; };

static Result run (const BlockVariant& v, int paramIdx, float normValue, const std::vector<float>& sig, float baseFill = -1.0f)
{
    Result r;
    BlockFactoryContext ctx;
    auto b = createBlock (v.type, ctx);
    if (b == nullptr) return r;
    const auto& info = b->getInfo();
    b->forcePrepare (kSr, kBlock);
    AirwindowsBlock* aw = v.type == BlockType::Airwindows ? static_cast<AirwindowsBlock*> (b.get()) : nullptr;
    if (aw != nullptr && ! aw->setEffect ((int) v.values.at ("fx"))) return r;
    std::array<float, kParamsPerSlot> norm {};
    for (size_t i = 0; i < info.params.size(); ++i)
    {
        float real = info.params[i].def;
        auto it = v.values.find (info.params[i].key);
        if (it != v.values.end()) real = it->second;
        if (aw != nullptr && (int) i < aw->numParams()) real = aw->paramDefault ((int) i);
        norm[i] = baseFill >= 0.0f ? baseFill : info.params[i].toNorm (real);
    }
    if (paramIdx >= 0) norm[(size_t) paramIdx] = normValue;
    BlockContext bc;
    const int N = (int) sig.size();
    std::vector<float> L (sig), R (sig);
    bool stereo = false;
    for (int pos = 0; pos < N; pos += kBlock)
    {
        const int n = std::min (kBlock, N - pos);
        b->update (norm.data(), bc);
        b->process (L.data() + pos, R.data() + pos, n, stereo);
    }
    r.ch.reserve ((size_t) N * 2);
    const int skip = (int) (0.25 * kSr);
    for (int i = skip; i < N; ++i) r.ch.push_back (L[(size_t) i]);
    for (int i = skip; i < N; ++i) r.ch.push_back (stereo ? R[(size_t) i] : L[(size_t) i]);
    for (auto x : r.ch) if (! std::isfinite (x)) return r;
    r.ok = true;
    return r;
}

static double rms (const std::vector<float>& a)
{
    double s = 0; for (auto x : a) s += (double) x * x;
    return std::sqrt (s / std::max<size_t> (1, a.size()));
}

// mittleres Spektrum in Terzbaendern (dB)
static std::vector<double> bands (const std::vector<float>& a)
{
    const int order = 12, size = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> buf ((size_t) size * 2);
    std::vector<double> acc ((size_t) size / 2, 0.0);
    const size_t half = a.size() / 2; // nur linker Kanal
    int frames = 0;
    for (size_t pos = 0; pos + (size_t) size <= half; pos += (size_t) size / 2)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < size; ++i)
            buf[(size_t) i] = a[pos + (size_t) i] * (0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) size));
        fft.performFrequencyOnlyForwardTransform (buf.data());
        for (int k = 0; k < size / 2; ++k) acc[(size_t) k] += (double) buf[(size_t) k] * buf[(size_t) k];
        ++frames;
    }
    std::vector<double> out;
    for (double fc = 100.0; fc <= 10000.0; fc *= std::pow (2.0, 1.0 / 3.0))
    {
        const double lo = fc / std::pow (2.0, 1.0 / 6.0), hi = fc * std::pow (2.0, 1.0 / 6.0);
        double e = 0;
        for (int k = 1; k < size / 2; ++k)
        {
            const double f = k * kSr / size;
            if (f >= lo && f < hi) e += acc[(size_t) k];
        }
        out.push_back (10.0 * std::log10 (e / std::max (1, frames) + 1e-18));
    }
    return out;
}

struct Metric { double rel = -200, meanBand = 0, maxBand = 0, level = 0; };

static Metric compare (const std::vector<float>& a, const std::vector<float>& b)
{
    Metric m;
    std::vector<float> d (a.size());
    for (size_t i = 0; i < a.size(); ++i) d[i] = a[i] - b[i];
    const double ra = rms (a), rb = rms (b), rd = rms (d);
    m.rel = 20.0 * std::log10 (rd / (0.5 * (ra + rb) + 1e-12) + 1e-12);
    m.level = 20.0 * std::log10 ((rb + 1e-9) / (ra + 1e-9));
    const auto ba = bands (a), bb = bands (b);
    double top = -300;
    for (auto x : ba) top = std::max (top, x);
    int cnt = 0;
    for (size_t i = 0; i < ba.size(); ++i)
    {
        if (std::max (ba[i], bb[i]) < top - 60.0) continue; // praktisch Stille
        const double dd = std::abs (ba[i] - bb[i]);
        m.meanBand += dd; m.maxBand = std::max (m.maxBand, dd); ++cnt;
    }
    if (cnt > 0) m.meanBand /= cnt;
    return m;
}

// Hall-Pruefung: Impulsantwort, dann "Metallklang" = wie stark einzelne Frequenzen im Nachhall herausstehen
// (Abweichung des Spektrums von seiner geglaetteten Form, 200 Hz bis 6 kHz, in dB). Kleiner = dichter/weicher.
static void hallCheck()
{
    const auto& reg = BlockRegistry::get();
    std::printf ("%-32s %10s %10s\n", "Hall", "Metall dB", "Dichte");
    for (const auto& v : reg.variants())
    {
        if (v.type != BlockType::Reverb) continue;
        const int N = (int) (2.5 * kSr);
        std::vector<float> imp ((size_t) N, 0.0f);
        imp[100] = 1.0f;
        BlockFactoryContext ctx;
        auto b = createBlock (v.type, ctx);
        const auto& info = b->getInfo();
        std::array<float, kParamsPerSlot> norm {};
        for (size_t i = 0; i < info.params.size(); ++i)
        {
            float real = info.params[i].def;
            if (auto it = v.values.find (info.params[i].key); it != v.values.end()) real = it->second;
            if (info.params[i].key == "mix") real = 100.0f;
            norm[i] = info.params[i].toNorm (real);
        }
        b->forcePrepare (kSr, kBlock);
        BlockContext bc;
        std::vector<float> L (imp), R (imp);
        bool st = false;
        for (int pos = 0; pos < N; pos += kBlock)
        {
            const int n = std::min (kBlock, N - pos);
            b->update (norm.data(), bc);
            b->process (L.data() + pos, R.data() + pos, n, st);
        }
        // Nachhall ab 80 ms, 8192 Werte
        const int order = 13, size = 1 << order, from = (int) (0.08 * kSr);
        juce::dsp::FFT fft (order);
        std::vector<float> buf ((size_t) size * 2, 0.0f);
        for (int i = 0; i < size && from + i < N; ++i) buf[(size_t) i] = L[(size_t) (from + i)];
        fft.performFrequencyOnlyForwardTransform (buf.data());
        std::vector<double> db ((size_t) size / 2);
        for (int k = 0; k < size / 2; ++k) db[(size_t) k] = 20.0 * std::log10 (buf[(size_t) k] + 1e-12);
        double dev = 0; int cnt = 0;
        for (int k = 1; k < size / 2; ++k)
        {
            const double f = k * kSr / size;
            if (f < 200 || f > 6000) continue;
            const int w = std::max (3, (int) (f / 6.0 / (kSr / size)));   // ca. 1/6 Oktave glaetten
            double m = 0; int c = 0;
            for (int j = std::max (1, k - w); j <= std::min (size / 2 - 1, k + w); ++j) { m += db[(size_t) j]; ++c; }
            m /= c;
            dev += (db[(size_t) k] - m) * (db[(size_t) k] - m); ++cnt;
        }
        // Dichte: Anteil der Werte in 50..150 ms, die ueber -40 dB des Maximums liegen
        float mx = 0; for (int i = (int) (0.05 * kSr); i < (int) (0.15 * kSr); ++i) mx = std::max (mx, std::abs (L[(size_t) i]));
        int dense = 0, tot = 0;
        for (int i = (int) (0.05 * kSr); i < (int) (0.15 * kSr); ++i) { ++tot; if (std::abs (L[(size_t) i]) > mx * 0.01f) ++dense; }
        std::printf ("%-32s %10.2f %9.0f%%\n", v.menuName.toRawUTF8(), std::sqrt (dev / std::max (1, cnt)), 100.0 * dense / tot);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc > 1 && juce::String (argv[1]) == "--hall") { hallCheck(); return 0; }
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/effcheck");
    outDir.createDirectory();
    const auto sig = makeSignal();
    const auto sigGap = makeSignal (true);
    const juce::String only = argc > 2 ? juce::String (argv[2]) : juce::String();
    const auto& reg = BlockRegistry::get();

    juce::String csv = "baustein;variante;regler;typ;unterschied_db;band_mittel_db;band_max_db;pegel_db;urteil\n";
    juce::String report;
    int total = 0, dead = 0, weak = 0, bad = 0, skipped = 0;
    juce::StringArray deadList, weakList, badList, skipList;

    for (const auto& v : reg.variants())
    {
        const auto& info = reg.info (v.type);
        if (only.isNotEmpty() && ! v.menuName.containsIgnoreCase (only)) continue;
        if (v.type == BlockType::None || v.type == BlockType::Plugin || v.type == BlockType::NamPedal || v.type == BlockType::NamAmp
            || v.type == BlockType::NamCab || v.type == BlockType::IrLoader || v.type == BlockType::Custom || v.type == BlockType::MatchEQ)
        {
            ++skipped; skipList.add (v.menuName + " (braucht Datei)");
            continue;
        }
        if (only.isNotEmpty())
        {
            auto d = run (v, -1, 0.0f, sig);
            size_t nf = 0; for (auto x : d.ch) if (! std::isfinite (x)) ++nf;
            { size_t first = d.ch.size(); for (size_t i = 0; i < d.ch.size(); ++i) if (! std::isfinite (d.ch[i])) { first = i; break; } std::printf ("erster ungueltiger Wert bei Position %zu\n", first); }
            std::printf ("Standardlauf '%s': ok=%d, nichtendliche Werte=%zu von %zu, rms=%.4f\n", v.menuName.toRawUTF8(), (int) d.ok, nf, d.ch.size(), rms (d.ch));
        }
        size_t nUse = info.params.size();
        std::vector<juce::String> awNames;
        if (v.type == BlockType::Airwindows)
        {
            BlockFactoryContext fc;
            auto probe = createBlock (v.type, fc);
            auto* ab = static_cast<AirwindowsBlock*> (probe.get());
            ab->forcePrepare (kSr, kBlock);
            ab->setEffect ((int) v.values.at ("fx"));
            nUse = (size_t) ab->numParams();
            for (int i = 0; i < ab->numParams(); ++i) awNames.push_back (ab->paramName (i));
        }
        for (size_t p = 0; p < nUse; ++p)
        {
            auto ps = info.params[p];
            if (p < awNames.size()) ps.name = awNames[p];
            // Regler, die absichtlich nur an/aus oder Pegel sind, trotzdem messen
            ++total;
            juce::String urteil, typ = ps.type == PType::Float ? "Regler" : (ps.type == PType::Bool ? "Schalter" : "Auswahl");
            Metric m; bool anyOk = false, allOk = true;
            // Drei Ausgangslagen der uebrigen Regler (Standard, niedrig, hoch): manche Regler wirken erst,
            // wenn andere aufgedreht sind (z. B. Frequenz bei 0 dB Anhebung). Es zaehlt die staerkste Wirkung.
            for (float base : { -1.0f, 0.25f, 0.75f })
            {
                const auto& useSig = v.type == BlockType::Gate ? sigGap : sig;
                auto lo = run (v, (int) p, 0.0f, useSig, base), hi = run (v, (int) p, 1.0f, useSig, base);
                if (! lo.ok || ! hi.ok) { allOk = false; continue; }
                const auto mm = compare (lo.ch, hi.ch);
                if (! anyOk || mm.rel > m.rel) m = mm;
                anyOk = true;
            }
            if (! anyOk || ! allOk)
            {
                urteil = "FEHLER (ungueltige Zahlen oder nicht erzeugbar)";
                ++bad; badList.add (v.menuName + " / " + ps.name);
            }
            else
            {
                if (m.rel < -70.0) { urteil = "TOT"; ++dead; deadList.add (v.menuName + " / " + ps.name); }
                else if (m.rel < -25.0 && m.meanBand < 0.7 && std::abs (m.level) < 0.7) { urteil = "KAUM"; ++weak; weakList.add (v.menuName + " / " + ps.name + juce::String::formatted (" (%.0f dB)", m.rel)); }
                else urteil = "ok";
            }
            csv << v.menuName << ";" << v.menuName << ";" << ps.name << ";" << typ << ";" << juce::String (m.rel, 1) << ";"
                << juce::String (m.meanBand, 2) << ";" << juce::String (m.maxBand, 2) << ";" << juce::String (m.level, 2) << ";" << urteil << "\n";
        }
    }

    report << "Regler-Pruefung\n===============\n"
           << "Geprueft: " << total << " Regler/Schalter in " << (int) reg.variants().size() - skipped << " Bausteinen. Uebersprungen (braucht Datei/Plugin): " << skipped << "\n"
           << "TOT (Regler aendert nichts): " << dead << "\n"
           << "KAUM (Unterschied fast nicht hoerbar): " << weak << "\n"
           << "FEHLER: " << bad << "\n\n";
    report << "--- TOT ---\n" << deadList.joinIntoString ("\n") << "\n\n--- KAUM ---\n" << weakList.joinIntoString ("\n") << "\n\n--- FEHLER ---\n" << badList.joinIntoString ("\n") << "\n";
    outDir.getChildFile ("regler.csv").replaceWithText (csv);
    outDir.getChildFile ("bericht.txt").replaceWithText (report);
    std::printf ("%s\n", report.toRawUTF8());
    return 0;
}
