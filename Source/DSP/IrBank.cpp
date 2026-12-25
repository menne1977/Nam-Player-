#include "IrBank.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace dtm
{
// ------------------------------------------------------------------ IrBank
IrBank::IrBank()
{
    for (int i = 0; i < kSlots; ++i)
    {
        conv[(size_t) i] = std::make_unique<juce::dsp::Convolution> (juce::dsp::Convolution::NonUniform { 256 });
        loaded[(size_t) i].store (false);
        irEnergy[(size_t) i].store (1.0f);
        irRate[(size_t) i].store (48000.0f);
    }
    roomL.assign (512, 0.0f);
    roomR.assign (512, 0.0f);
}

IrBank::~IrBank() = default;

void IrBank::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    for (auto& c : conv) c->prepare ({ sampleRate, (juce::uint32) maxBlock, 1 });
    for (int i = 0; i < kSlots; ++i)
    {
        gainL[(size_t) i].prepare (sr, 20.0f, 0.0f);
        gainR[(size_t) i].prepare (sr, 20.0f, 0.0f);
    }
    tmp.assign ((size_t) maxBlock, 0.0f);
    roomL.assign ((size_t) maxBlock, 0.0f);
    roomR.assign ((size_t) maxBlock, 0.0f);
    room.setSampleRate (sr);
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.28f; rp.damping = 0.55f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 1.0f; rp.freezeMode = 0.0f;
    room.setParameters (rp);
    lastOC = lastNF = 1e9f;
    lastLow = lastHigh = -1.0f;
    reset();
}

void IrBank::reset()
{
    for (auto& c : conv) c->reset();
    for (auto* arr : { &fBuild, &fBoxMid, &fProx, &fPres, &fAir, &hp, &lp })
        for (auto& b : *arr) b.reset();
    room.reset();
}

static std::atomic<bool> gTrimLead { true };

bool IrBank::getTrimLead() { return gTrimLead.load(); }
void IrBank::setTrimLead (bool on) { gTrimLead.store (on); }

// Einsatz = erster Wert ueber 10 % der Spitze, mit 16 Werten Luft davor (der Anschlag bleibt vollstaendig)
int IrBank::onsetIndex (const float* d, int n)
{
    float peak = 0.0f;
    for (int i = 0; i < n; ++i) peak = std::max (peak, std::abs (d[i]));
    for (int i = 0; i < n; ++i)
        if (std::abs (d[i]) >= 0.1f * peak) return std::max (0, i - 16);
    return 0;
}

juce::String IrBank::filePatterns (bool onlyCertain)
{
    juce::String p ("*.wav;*.wave;*.aif;*.aiff;*.aifc;*.flac;*.ogg;*.irs");
    if (! onlyCertain) p << ";*.sdir;*.wir;*.ir;*.air;*.syx;*.kipr;*.tur";
    return p;
}

// Entscheidend ist der Inhalt, nicht die Endung: .irs, .sdir, .wir ... sind oft umbenannte WAV/AIFF-Dateien
static std::unique_ptr<juce::AudioFormatReader> openIrFile (const juce::File& f, juce::String& error)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader;
    if (auto in = f.createInputStream()) reader.reset (fm.createReaderFor (std::unique_ptr<juce::InputStream> (std::move (in))));
    if (reader == nullptr) reader.reset (fm.createReaderFor (f));
    if (reader != nullptr && reader->lengthInSamples > 0 && reader->numChannels > 0 && reader->sampleRate > 0) return reader;
    const auto e = f.getFileExtension().toLowerCase();
    const auto maker = e == ".syx" || e == ".air" || e == ".ir" ? "Fractal Audio / Hersteller-Format" : e == ".kipr" ? "Kemper" : e == ".tur" ? "Two Notes"
                     : e == ".sdir" ? "Space Designer" : e == ".wir" ? "Waves" : "";
    if (juce::String (maker).isNotEmpty())
        error = juce::String::fromUTF8 ("Geschlossenes Format (") + maker + juce::String::fromUTF8 ("): ") + f.getFileName() + juce::String::fromUTF8 (". Bitte beim Hersteller als WAV exportieren.");
    else
        error = juce::String::fromUTF8 ("Keine lesbare Impulsantwort: ") + f.getFileName();
    return nullptr;
}

bool IrBank::loadIR (int slot, const juce::File& f, juce::String& error)
{
    if (slot < 0 || slot >= kSlots) return false;
    if (! f.existsAsFile()) { error = juce::String::fromUTF8 ("Datei nicht gefunden: ") + f.getFullPathName(); return false; }
    auto reader = openIrFile (f, error);
    if (reader == nullptr) return false;

    const double rate = reader->sampleRate;
    const int len = (int) std::min ((long long) reader->lengthInSamples, (long long) (rate * 30.0));
    juce::AudioBuffer<float> all ((int) reader->numChannels, len);
    all.clear();
    reader->read (&all, 0, len, 0, true, true);
    reader.reset();

    // Linker Kanal; ist er (fast) leer, der lauteste
    auto energyOf = [&] (int ch) { double e = 0.0; const float* d = all.getReadPointer (ch); for (int i = 0; i < len; ++i) e += (double) d[i] * d[i]; return e; };
    int use = 0;
    double best = energyOf (0);
    for (int ch = 1; ch < all.getNumChannels(); ++ch) { const double e = energyOf (ch); if (e > 100.0 * best) { best = e; use = ch; } }
    if (! std::isfinite (best) || best < 1.0e-14) { error = juce::String::fromUTF8 ("Die Datei ist leer oder beschädigt: ") + f.getFileName(); return false; }

    const int cut = gTrimLead.load() ? onsetIndex (all.getReadPointer (use), len) : 0;
    juce::AudioBuffer<float> ir (1, len - cut);
    ir.copyFrom (0, 0, all, use, cut, len - cut);
    // Auf Spitze 1 bringen: sonst schneidet das Trimmen (-80 dB absolut) leisen Dateien den Ausklang ab
    ir.applyGain (1.0f / juce::jmax (1.0e-9f, ir.getMagnitude (0, len - cut)));

    // Energie messen: so wird jede Box (auch sehr leise oder laute Dateien) auf gleiche Lautstaerke gebracht
    double e = 0.0;
    for (int i = 0; i < len - cut; ++i) e += (double) ir.getSample (0, i) * ir.getSample (0, i);
    irEnergy[(size_t) slot].store ((float) juce::jmax (1.0e-12, e));
    irRate[(size_t) slot].store ((float) rate);
    conv[(size_t) slot]->loadImpulseResponse (std::move (ir), rate, juce::dsp::Convolution::Stereo::no,
                                              juce::dsp::Convolution::Trim::yes, juce::dsp::Convolution::Normalise::no);
    files[(size_t) slot] = f;
    names[(size_t) slot] = f.getFileNameWithoutExtension();
    const double seconds = (len - cut) / rate;
    infos[(size_t) slot] = juce::String (seconds, seconds < 1.0 ? 2 : 1) + " s";
    loaded[(size_t) slot].store (true);
    return true;
}

void IrBank::reloadAll()
{
    for (int i = 0; i < kSlots; ++i)
        if (loaded[(size_t) i].load())
        {
            juce::String err;
            const auto f = files[(size_t) i];
            loadIR (i, f, err);
        }
}

void IrBank::morphWeights (float oc, float nf, const bool* active, float* w) noexcept
{
    const float x = clampf ((oc + 100.0f) / 200.0f, 0.0f, 1.0f), y = clampf ((nf + 100.0f) / 200.0f, 0.0f, 1.0f);
    const float corner[kSlots] = { (1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y };
    float have = 0.0f, sum = 0.0f;
    for (int i = 0; i < kSlots; ++i) if (active[i]) have += corner[i];
    // Je naeher der Punkt an einer leeren Ecke liegt, desto gleichmaessiger verteilt sich der Rest (kein Sprung)
    const float fill = 0.05f * (1.0f - have) * (1.0f - have);
    for (int i = 0; i < kSlots; ++i) { w[i] = active[i] ? corner[i] + fill : 0.0f; sum += w[i]; }
    for (int i = 0; i < kSlots; ++i) w[i] = sum > 0.0f ? w[i] / sum : 0.0f;
}

void IrBank::clearIR (int slot)
{
    if (slot < 0 || slot >= kSlots) return;
    loaded[(size_t) slot].store (false);
    files[(size_t) slot] = juce::File();
    names[(size_t) slot] = {};
    infos[(size_t) slot] = {};
}

bool IrBank::hasAny() const
{
    for (auto& l : loaded) if (l.load()) return true;
    return false;
}

void IrBank::saveState (juce::ValueTree& t) const
{
    for (int i = 0; i < kSlots; ++i)
        if (files[(size_t) i] != juce::File())
            t.setProperty ("ir" + juce::String (i), files[(size_t) i].getFullPathName(), nullptr);
}

void IrBank::loadState (const juce::ValueTree& t)
{
    for (int i = 0; i < kSlots; ++i)
    {
        const auto path = t.getProperty ("ir" + juce::String (i)).toString();
        if (path.isEmpty()) { clearIR (i); continue; }
        juce::String err;
        juce::File f (path);
        if (f.existsAsFile()) loadIR (i, f, err);
        else { clearIR (i); names[(size_t) i] = "fehlt: " + f.getFileName(); }
    }
}

juce::String IrBank::statusText() const
{
    juce::StringArray parts;
    for (int i = 0; i < kSlots; ++i)
        if (names[(size_t) i].isNotEmpty()) parts.add (juce::String (i + 1) + ": " + names[(size_t) i]);
    return parts.isEmpty() ? juce::String ("Keine Box geladen") : parts.joinIntoString ("   ");
}

void IrBank::panGains (float pan, float& l, float& r) noexcept
{
    const float p = clampf (pan / 100.0f, -1.0f, 1.0f);
    const float a = (p + 1.0f) * 0.25f * juce::MathConstants<float>::pi; // 0..pi/2
    // Mitte = 0 dB je Seite (Mono-Box bleibt gleich laut wie vorher)
    l = std::cos (a) * 1.41421356f;
    r = std::sin (a) * 1.41421356f;
    l = std::min (l, 1.0f); r = std::min (r, 1.0f);
    if (std::abs (p) < 1.0e-4f) { l = r = 1.0f; }
}

void IrBank::updateShaping (float oc, float nf) noexcept
{
    if (oc == lastOC && nf == lastNF) return;
    lastOC = oc; lastNF = nf;
    const double c = clampf (oc / 100.0f, -1.0f, 1.0f);   // -1 offen ... +1 geschlossen
    const double f = clampf (nf / 100.0f, -1.0f, 1.0f);   // -1 nah ... +1 fern
    const double ac = std::abs (c), af = std::abs (f);
    for (int ch = 0; ch < 2; ++ch)
    {
        // Bauweise: geschlossen = Tiefbass-Resonanz + Boxigkeit, offen = weniger Bass, etwas Mittenpräsenz
        fBuild[(size_t) ch].lowShelf (115.0, 0.7, c >= 0.0 ? 5.5 * ac : -7.0 * ac, sr);
        fBoxMid[(size_t) ch].peak (c >= 0.0 ? 260.0 : 950.0, 0.9, c >= 0.0 ? 2.2 * ac : 1.6 * ac, sr);
        // Abstand: nah = Naheffekt + Präsenz, fern = Höhenabfall + weniger Tiefbass
        fProx[(size_t) ch].lowShelf (210.0, 0.7, f < 0.0 ? 4.5 * af : -2.0 * af, sr);
        fPres[(size_t) ch].peak (3500.0, 1.1, f < 0.0 ? 2.8 * af : 0.0, sr);
        fAir[(size_t) ch].highShelf (3200.0, 0.7, f > 0.0 ? -7.0 * af : 0.0, sr);
    }
    roomMix = f > 0.0 ? (float) (0.26 * af) : 0.0f;
    shapeActive = ac > 0.01 || af > 0.01;
}

void IrBank::process (const float* in, float* outL, float* outR, int n, const float* real) noexcept
{
    const bool morph = real[pMode] >= 0.5f;
    const float oc = real[pOpenClosed], nf = real[pNearFar];
    const float levelGain = dbToGain (real[pLevel]);

    // Gewichte je Box
    float w[kSlots];
    bool active[kSlots];
    int numActive = 0;
    for (int i = 0; i < kSlots; ++i)
    {
        active[i] = loaded[(size_t) i].load (std::memory_order_relaxed) && conv[(size_t) i]->getCurrentIRSize() > 0
                    && real[lvlIndex (i)] > -59.5f;
        if (active[i]) ++numActive;
    }
    if (numActive == 0)
    {
        // keine Box: Signal unveraendert durchreichen (wie "Box aus")
        for (int i = 0; i < n; ++i) { outL[i] = in[i]; outR[i] = in[i]; }
        return;
    }
    if (morph)
    {
        morphWeights (oc, nf, active, w);
    }
    else
        for (int i = 0; i < kSlots; ++i) w[i] = active[i] ? 1.0f : 0.0f;

    for (int i = 0; i < n; ++i) { outL[i] = 0.0f; outR[i] = 0.0f; }

    for (int s = 0; s < kSlots; ++s)
    {
        auto& gl = gainL[(size_t) s];
        auto& gr = gainR[(size_t) s];
        float pl = 1.0f, pr = 1.0f;
        panGains (real[panIndex (s)], pl, pr);
        // Pegelausgleich: weisses Rauschen kommt mit gleichem Pegel wieder heraus (Gitarre ca. +/- 3 dB)
        const float e = irEnergy[(size_t) s].load() * (float) (sr / juce::jmax (8000.0f, irRate[(size_t) s].load()));
        const float norm = juce::jlimit (0.01f, 300.0f, 1.0f / std::sqrt (juce::jmax (1.0e-12f, e)));
        const float g = w[s] * dbToGain (real[lvlIndex (s)]) * norm;
        gl.set (g * pl);
        gr.set (g * pr);
        // Box, die gerade ausgeblendet wird, laeuft weiter, bis ihr Gewicht ~0 ist (kein Knacken)
        if (w[s] <= 0.0f && std::abs (gl.current) < 1.0e-5f && std::abs (gr.current) < 1.0e-5f)
        {
            gl.snap (0.0f); gr.snap (0.0f);
            continue;
        }
        std::copy (in, in + n, tmp.begin());
        float* ch[] = { tmp.data() };
        juce::dsp::AudioBlock<float> blk (ch, 1, (size_t) n);
        conv[(size_t) s]->process (juce::dsp::ProcessContextReplacing<float> (blk));
        for (int i = 0; i < n; ++i)
        {
            outL[i] += tmp[(size_t) i] * gl.next();
            outR[i] += tmp[(size_t) i] * gr.next();
        }
    }

    // Klangformung nur im Mischer-Modus (im Morph-Modus entscheiden die echten Aufnahmen)
    if (! morph)
    {
        updateShaping (oc, nf);
        if (shapeActive)
        {
            for (int i = 0; i < n; ++i)
            {
                outL[i] = fAir[0].process (fPres[0].process (fProx[0].process (fBoxMid[0].process (fBuild[0].process (outL[i])))));
                outR[i] = fAir[1].process (fPres[1].process (fProx[1].process (fBoxMid[1].process (fBuild[1].process (outR[i])))));
            }
            if (roomMix > 0.001f)
            {
                for (int i = 0; i < n; ++i) { roomL[(size_t) i] = outL[i]; roomR[(size_t) i] = outR[i]; }
                room.processStereo (roomL.data(), roomR.data(), n);
                for (int i = 0; i < n; ++i) { outL[i] += roomL[(size_t) i] * roomMix; outR[i] += roomR[(size_t) i] * roomMix; }
            }
        }
    }

    // Tief- und Hochschnitt, Pegel
    const float low = real[pLowCut], high = real[pHighCut];
    if (low != lastLow) { lastLow = low; hpActive = low > 21.0f; for (auto& b : hp) b.highPass (low, 0.7071, sr); }
    if (high != lastHigh) { lastHigh = high; lpActive = high < 19000.0f; for (auto& b : lp) b.lowPass (high, 0.7071, sr); }
    for (int i = 0; i < n; ++i)
    {
        float l = outL[i], r = outR[i];
        if (hpActive) { l = hp[0].process (l); r = hp[1].process (r); }
        if (lpActive) { l = lp[0].process (l); r = lp[1].process (r); }
        outL[i] = l * levelGain;
        outR[i] = r * levelGain;
    }
}

// ------------------------------------------------------------------ IrLoaderBlock
IrLoaderBlock::IrLoaderBlock() : Block (BlockType::IrLoader) {}

void IrLoaderBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    mono.assign ((size_t) maxBlock, 0.0f);
    bank.prepare (sampleRate, maxBlock);
    firstUpdate = true;
}

void IrLoaderBlock::process (float* L, float* R, int n, bool& stereo) noexcept
{
    if (stereo)
        for (int i = 0; i < n; ++i) mono[(size_t) i] = 0.5f * (L[i] + R[i]);
    else
        std::copy (L, L + n, mono.begin());
    bank.process (mono.data(), L, R, n, real.data());
    stereo = true;
}
} // namespace dtm
