#include "SplitRack.h"

namespace dtm
{
namespace
{
ParamSpec mkF (const char* key, const char* name, float mn, float mx, float def, const char* unit = "", float centre = 0, int dec = 1)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Float;
    p.min = mn; p.max = mx; p.def = def; p.unit = juce::String::fromUTF8 (unit); p.centre = centre; p.decimals = dec;
    return p;
}
ParamSpec mkB (const char* key, const char* name, bool def)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Bool; p.min = 0; p.max = 1; p.def = def ? 1.0f : 0.0f;
    return p;
}

ParamSpec mkC (const char* key, const char* name, const juce::StringArray& choices, int def)
{
    ParamSpec p;
    p.key = key; p.name = juce::String::fromUTF8 (name); p.type = PType::Choice;
    p.choices = choices; p.min = 0; p.max = (float) (choices.size() - 1); p.def = (float) def;
    return p;
}

const char* kLaneLetters[] = { "A", "B", "C" };
enum { kModeFree = 0, kModeParallel = 1, kModeSerial = 2 };
}

juce::String splitLaneName (int lane) { return kLaneLetters[juce::jlimit (0, 2, lane)]; }
juce::String splitLaneId (int lane, const juce::String& key) { return "sp" + juce::String (lane) + "_" + key; }

const std::vector<SplitParamDef>& splitParamDefs()
{
    static const std::vector<SplitParamDef> defs = []
    {
        std::vector<SplitParamDef> v;
        auto add = [&v] (const juce::String& id, const juce::String& name, const ParamSpec& s) { v.push_back ({ id, name, s }); };

        add ("sp_on", juce::String::fromUTF8 ("Split-Rack an"), mkB ("on", "Split-Rack", false));
        add ("sp_pos", juce::String::fromUTF8 ("Split-Rack Position"), mkF ("pos", "Position (Plätze davor)", 0.0f, 12.0f, 4.0f, "", 0, 0));
        add ("sp_level", juce::String::fromUTF8 ("Split-Rack Ausgang"), mkF ("level", "Ausgang", -24.0f, 12.0f, 0.0f, "dB"));
        // Neu (Standard so gewaehlt, dass alte Presets genau gleich klingen)
        add ("sp_mode", juce::String::fromUTF8 ("Split-Rack Modus"),
             mkC ("mode", "Modus", [] { juce::StringArray c; c.add (juce::String::fromUTF8 ("Frei (Matrix)")); c.add ("Parallel");
                                        c.add (juce::String::fromUTF8 ("Reihe A→B→C")); return c; }(), kModeFree));
        add ("sp_blend", juce::String::fromUTF8 ("Split-Rack Blend A/B"), mkF ("blend", "Blend A ↔ B", -100.0f, 100.0f, 0.0f, "%", 0, 0));
        add ("sp_auto", juce::String::fromUTF8 ("Split-Rack Auto-Pegel (Parallel)"), mkB ("auto", "Auto-Pegel", true));

        const auto& nam = BlockRegistry::get().info (BlockType::NamAmp).params;
        const auto& ir = BlockRegistry::get().info (BlockType::IrLoader).params;

        for (int l = 0; l < SplitRack::kLanes; ++l)
        {
            const juce::String pre = "Spur " + splitLaneName (l) + ": ";
            add (splitLaneId (l, "on"), pre + "NAM und IR an", mkB ("on", "Spur an", l == 0));
            for (const auto& p : nam) add (splitLaneId (l, "nam_" + p.key), pre + "NAM " + p.name, p);
            add (splitLaneId (l, "iron"), pre + "IR-Loader an", mkB ("iron", "IR-Loader", l == 0));
            for (const auto& p : ir) add (splitLaneId (l, "ir_" + p.key), pre + "IR " + p.name, p);
            add (splitLaneId (l, "fi"), pre + "von Eingang", mkF ("fi", "von Eingang", 0.0f, 200.0f, l == 0 ? 100.0f : 0.0f, "%", 0, 0));
            for (int j = 0; j < SplitRack::kLanes; ++j)
                if (j != l)
                    add (splitLaneId (l, "f" + juce::String (j)), pre + "von Spur " + splitLaneName (j),
                         mkF ("f", ("von Spur " + splitLaneName (j)).toRawUTF8(), 0.0f, 200.0f, 0.0f, "%", 0, 0));
            add (splitLaneId (l, "olvl"), pre + "Mixer Pegel", mkF ("olvl", "Pegel", -60.0f, 12.0f, 0.0f, "dB"));
            add (splitLaneId (l, "opan"), pre + "Mixer Panorama", mkF ("opan", "Panorama", -100.0f, 100.0f, 0.0f, "%", 0, 0));
            add (splitLaneId (l, "ophase"), pre + "Mixer Phase drehen", mkB ("ophase", "Phase drehen", false));
            add (splitLaneId (l, "oon"), pre + "Mixer hörbar", mkB ("oon", "Hörbar", l == 0));
        }
        return v;
    }();
    return defs;
}

// ------------------------------------------------------------------ SplitRack
SplitRack::SplitRack (juce::AudioProcessorValueTreeState& a) : apvts (a), defs (splitParamDefs())
{
    raw.resize (defs.size(), nullptr);
    std::map<juce::String, int> byId;
    for (size_t i = 0; i < defs.size(); ++i)
    {
        raw[i] = apvts.getRawParameterValue (defs[i].id);
        byId[defs[i].id] = (int) i;
    }
    auto find = [&] (const juce::String& id) { auto it = byId.find (id); return it == byId.end() ? -1 : it->second; };
    idxOn = find ("sp_on"); idxPos = find ("sp_pos"); idxLevel = find ("sp_level");
    idxMode = find ("sp_mode"); idxBlend = find ("sp_blend"); idxAuto = find ("sp_auto");
    for (int l = 0; l < kLanes; ++l)
    {
        auto& d = idx[(size_t) l];
        d.on = find (splitLaneId (l, "on"));
        d.irOn = find (splitLaneId (l, "iron"));
        d.fromIn = find (splitLaneId (l, "fi"));
        d.olvl = find (splitLaneId (l, "olvl"));
        d.opan = find (splitLaneId (l, "opan"));
        d.ophase = find (splitLaneId (l, "ophase"));
        d.oon = find (splitLaneId (l, "oon"));
        const auto& nam = BlockRegistry::get().info (BlockType::NamAmp).params;
        const auto& ir = BlockRegistry::get().info (BlockType::IrLoader).params;
        for (int k = 0; k < kNamParams; ++k) d.nam[(size_t) k] = find (splitLaneId (l, "nam_" + nam[(size_t) k].key));
        for (int k = 0; k < IrBank::kNumParams; ++k) d.ir[(size_t) k] = find (splitLaneId (l, "ir_" + ir[(size_t) k].key));
        for (int j = 0; j < kLanes; ++j) d.from[(size_t) j] = j == l ? -1 : find (splitLaneId (l, "f" + juce::String (j)));
    }
}

SplitRack::~SplitRack() = default;

float SplitRack::real (int i) const noexcept
{
    if (i < 0) return 0.0f;
    return defs[(size_t) i].spec.toReal (raw[(size_t) i]->load (std::memory_order_relaxed));
}

int SplitRack::getPosition() const { return juce::jlimit (0, kNumSlots, juce::roundToInt (real (idxPos))); }
bool SplitRack::isOn() const { return boolean (idxOn); }

void SplitRack::prepare (double sampleRate, int mb)
{
    sr = sampleRate;
    maxBlock = mb;
    in0.assign ((size_t) mb, 0.0f);
    accL.assign ((size_t) mb, 0.0f);
    accR.assign ((size_t) mb, 0.0f);
    for (auto& m : laneMono) m.assign ((size_t) mb, 0.0f);
    histIn.prepare (mb + kMaxLatency);
    sMaster.prepare (sr, 20.0f, dbToGain (real (idxLevel)));
    for (int l = 0; l < kLanes; ++l)
    {
        auto& ln = lanes[(size_t) l];
        ln.x.assign ((size_t) mb, 0.0f);
        ln.oL.assign ((size_t) mb, 0.0f);
        ln.oR.assign ((size_t) mb, 0.0f);
        ln.dry.assign ((size_t) mb, 0.0f);
        ln.hist.prepare (mb + kMaxLatency);
        ln.dryLine.prepare (mb + kMaxLatency);
        ln.outL.prepare (mb + kMaxLatency);
        ln.outR.prepare (mb + kMaxLatency);
        // Glaettung: Pegel 20 ms, Ueberblendung Spur an/aus 15 ms, Modellwechsel 40 ms
        ln.sIn.prepare (sr, 20.0f, 0.0f);
        for (auto& sm : ln.sSend) sm.prepare (sr, 20.0f, 0.0f);
        ln.sGL.prepare (sr, 20.0f, 0.0f);
        ln.sGR.prepare (sr, 20.0f, 0.0f);
        ln.sWet.prepare (sr, 15.0f, boolean (idx[(size_t) l].on) ? 1.0f : 0.0f);
        ln.sFade.prepare (sr, 40.0f, 1.0f);
        ln.lastNam = ln.nam.load();
        ln.ir.prepare (sr, mb);
        if (owned[(size_t) l]) owned[(size_t) l]->forcePrepare (sr, mb);
    }
    prepared = true;
}

bool SplitRack::loadNam (int lane, const juce::File& f, juce::String& error)
{
    if (lane < 0 || lane >= kLanes) return false;
    auto nb = std::make_unique<NamBlock> (BlockType::NamAmp);
    if (prepared) nb->prepareIfNeeded (sr, maxBlock);
    if (! nb->loadModel (f, error)) return false;
    auto old = std::move (owned[(size_t) lane]);
    owned[(size_t) lane] = std::move (nb);
    lanes[(size_t) lane].nam.store (owned[(size_t) lane].get());
    if (old) garbage.push_back ({ std::move (old), started.load() });
    return true;
}

void SplitRack::clearNam (int lane)
{
    if (lane < 0 || lane >= kLanes) return;
    auto old = std::move (owned[(size_t) lane]);
    lanes[(size_t) lane].nam.store (nullptr);
    if (old) garbage.push_back ({ std::move (old), started.load() });
}

void SplitRack::collectGarbage()
{
    const auto done = finished.load();
    const bool idle = started.load() == done;
    garbage.erase (std::remove_if (garbage.begin(), garbage.end(),
                                   [&] (const Garbage& g) { return idle || done >= g.fence; }),
                   garbage.end());
}

void SplitRack::messageThreadTick() { collectGarbage(); }

juce::String SplitRack::namStatus (int lane) const
{
    if (lane < 0 || lane >= kLanes) return {};
    if (auto* n = owned[(size_t) lane].get()) return n->getStatusText();
    return juce::String::fromUTF8 ("Kein NAM-Modell geladen");
}

juce::ValueTree SplitRack::saveFiles() const
{
    juce::ValueTree t ("SplitFiles");
    for (int l = 0; l < kLanes; ++l)
    {
        juce::ValueTree lt ("Lane");
        lt.setProperty ("index", l, nullptr);
        if (auto* n = owned[(size_t) l].get())
            if (n->getModelFile() != juce::File()) lt.setProperty ("nam", n->getModelFile().getFullPathName(), nullptr);
        const_cast<SplitRack*> (this)->lanes[(size_t) l].ir.saveState (lt);
        t.appendChild (lt, nullptr);
    }
    return t;
}

void SplitRack::loadFiles (const juce::ValueTree& t)
{
    for (int l = 0; l < kLanes; ++l) { clearNam (l); lanes[(size_t) l].ir.loadState ({}); }
    if (! t.isValid()) return;
    for (auto lt : t)
    {
        const int l = (int) lt.getProperty ("index", -1);
        if (l < 0 || l >= kLanes) continue;
        const auto path = lt.getProperty ("nam").toString();
        if (path.isNotEmpty())
        {
            juce::File f (path);
            juce::String err;
            if (f.existsAsFile()) loadNam (l, f, err);
        }
        lanes[(size_t) l].ir.loadState (lt);
    }
}

void SplitRack::process (float* L, float* R, int n, bool& stereo, const BlockContext& ctx) noexcept
{
    if (! prepared || ! boolean (idxOn) || n > maxBlock) return;
    started.fetch_add (1);

    for (int i = 0; i < n; ++i) in0[(size_t) i] = stereo ? 0.5f * (L[i] + R[i]) : L[i];
    for (int i = 0; i < n; ++i) histIn.push (in0[(size_t) i]);
    pushPeak (masterPk[0], peakOf (in0.data(), n));

    const int mode = juce::jlimit (0, 2, juce::roundToInt (real (idxMode)));

    // ---------------------------------------------------------- Verdrahtung (Zielwerte) bestimmen
    float fromIn[kLanes] {};
    float send[kLanes][kLanes] {};
    bool laneOn[kLanes], audible[kLanes];
    for (int l = 0; l < kLanes; ++l)
    {
        const auto& d = idx[(size_t) l];
        laneOn[l] = boolean (d.on);
        audible[l] = boolean (d.oon);
    }

    int order[kLanes] = { 0, 1, 2 };
    if (mode == kModeParallel)
    {
        // Alle eingeschalteten Spuren direkt vom Eingang; ausgeschaltete Spuren schweigen
        for (int l = 0; l < kLanes; ++l)
        {
            fromIn[l] = laneOn[l] ? 1.0f : 0.0f;
            audible[l] = audible[l] && laneOn[l];
        }
    }
    else if (mode == kModeSerial)
    {
        // A -> B -> C, nur eingeschaltete Spuren; zu hoeren ist die letzte
        int prev = -1;
        for (int l = 0; l < kLanes; ++l)
        {
            audible[l] = false;
            if (! laneOn[l]) continue;
            if (prev < 0) fromIn[l] = 1.0f;
            else send[l][prev] = 1.0f;
            prev = l;
        }
        if (prev < 0) { fromIn[0] = 1.0f; prev = 0; }   // nichts an: Eingang unveraendert durchreichen
        audible[prev] = true;
    }
    else
    {
        for (int l = 0; l < kLanes; ++l)
        {
            const auto& d = idx[(size_t) l];
            fromIn[l] = real (d.fromIn) * 0.01f;
            for (int j = 0; j < kLanes; ++j)
                if (j != l) send[l][j] = real (d.from[(size_t) j]) * 0.01f;
        }
        // Reihenfolge: keine Verbindung darf rueckwaerts laufen. Gibt es eine Schleife, werden rueckwaertige Verbindungen gekappt.
        static const int perms[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
        int chosen = -1;
        for (int p = 0; p < 6 && chosen < 0; ++p)
        {
            int pos[kLanes];
            for (int k = 0; k < kLanes; ++k) pos[perms[p][k]] = k;
            bool ok = true;
            for (int l = 0; l < kLanes && ok; ++l)
                for (int j = 0; j < kLanes; ++j)
                    if (j != l && send[l][j] > 0.001f && pos[j] > pos[l]) { ok = false; break; }
            if (ok) chosen = p;
        }
        if (chosen >= 0) for (int k = 0; k < kLanes; ++k) order[k] = perms[chosen][k];
    }
    int posOf[kLanes];
    for (int k = 0; k < kLanes; ++k) posOf[order[k]] = k;

    // ---------------------------------------------------------- Mixer-Zielwerte (Blend, Auto-Pegel)
    const float blend = clampf (real (idxBlend) * 0.01f, -1.0f, 1.0f);
    const float halfPi = 1.5707963f;
    float blendGain[kLanes] = { 1.0f, 1.0f, 1.0f };
    if (mode != kModeSerial)
    {
        blendGain[0] = blend > 0.0f ? std::cos (blend * halfPi) : 1.0f;    // nach rechts: A leiser
        blendGain[1] = blend < 0.0f ? std::cos (-blend * halfPi) : 1.0f;   // nach links: B leiser
    }
    float autoGain = 1.0f;
    if (mode == kModeParallel && boolean (idxAuto))
    {
        int count = 0;
        for (int l = 0; l < kLanes; ++l)
            if (audible[l] && blendGain[l] > 0.01f) ++count;
        if (count > 1) autoGain = 1.0f / std::sqrt ((float) count);
    }

    // ---------------------------------------------------------- Laufzeiten
    int ownLat[kLanes];
    for (int l = 0; l < kLanes; ++l)
    {
        auto* nb = lanes[(size_t) l].nam.load (std::memory_order_acquire);
        ownLat[l] = nb != nullptr ? juce::jlimit (0, kMaxLatency / 4, nb->getLatency()) : 0;
    }
    int cum[kLanes] {};

    std::fill (accL.begin(), accL.begin() + n, 0.0f);
    std::fill (accR.begin(), accR.begin() + n, 0.0f);

    // Erst alle Spuren rechnen (Ausgang zum Zeitpunkt cum[l]), dann ausgerichtet mischen
    for (int k = 0; k < kLanes; ++k)
    {
        const int l = order[k];
        auto& ln = lanes[(size_t) l];
        const auto& d = idx[(size_t) l];

        // Ziele setzen
        ln.sIn.set (fromIn[l]);
        for (int j = 0; j < kLanes; ++j)
            ln.sSend[(size_t) j].set ((j != l && posOf[j] < posOf[l]) ? send[l][j] : 0.0f);

        // Eingangs-Ausrichtung: auf die spaeteste aktive Quelle warten
        int D = 0;
        for (int j = 0; j < kLanes; ++j)
            if (j != l && posOf[j] < posOf[l] && (send[l][j] > 0.001f || ln.sSend[(size_t) j].current > 1.0e-4f))
                D = std::max (D, cum[j]);
        D = std::min (D, kMaxLatency / 2);
        cum[l] = D + ownLat[l];

        // Eingang dieser Spur
        float* x = ln.x.data();
        {
            const int dIn = D;
            for (int i = 0; i < n; ++i) x[i] = histIn.readInt (n - i + dIn) * ln.sIn.next();
        }
        for (int j = 0; j < kLanes; ++j)
        {
            if (j == l || posOf[j] > posOf[l]) continue;
            auto& sm = ln.sSend[(size_t) j];
            if (sm.target <= 0.0f && sm.current <= 1.0e-5f) { sm.current = 0.0f; continue; }
            const int dj = juce::jlimit (0, kMaxLatency / 2, D - cum[j]);
            const auto& h = lanes[(size_t) j].hist;
            for (int i = 0; i < n; ++i) x[i] += h.readInt (n - i + dj) * sm.next();
        }

        if (laneOn[l]) pushPeak (ln.pk[0], peakOf (x, n));

        // Bypass-Weg mit gleicher Laufzeit wie das Modell (Spur an/aus aendert die Laufzeit nicht)
        float* dry = ln.dry.data();
        for (int i = 0; i < n; ++i) ln.dryLine.push (x[i]);
        for (int i = 0; i < n; ++i) dry[i] = ln.dryLine.readInt (n - i + ownLat[l]);

        float* oL = ln.oL.data();
        float* oR = ln.oR.data();
        ln.sWet.set (laneOn[l] ? 1.0f : 0.0f);
        const bool needWet = laneOn[l] || ln.sWet.current > 1.0e-4f;

        auto* nb = ln.nam.load (std::memory_order_acquire);
        if (nb != ln.lastNam) { ln.lastNam = nb; ln.sFade.snap (0.0f); ln.sFade.set (1.0f); }   // neues Modell: weich einblenden

        if (needWet)
        {
            if (nb != nullptr)
            {
                float norm[kNamParams];
                for (int p = 0; p < kNamParams; ++p)
                    norm[p] = d.nam[(size_t) p] >= 0 ? raw[(size_t) d.nam[(size_t) p]]->load (std::memory_order_relaxed) : 0.0f;
                nb->update (norm, ctx);
                nb->processMono (x, n);
            }
            if (laneOn[l]) pushPeak (ln.pk[1], peakOf (x, n));
            else
            {
                std::copy (dry, dry + n, x);
            }
            if (boolean (d.irOn))
            {
                float r[IrBank::kNumParams];
                for (int p = 0; p < IrBank::kNumParams; ++p) r[p] = real (d.ir[(size_t) p]);
                ln.ir.process (x, oL, oR, n, r);
            }
            else
            {
                std::copy (x, x + n, oL);
                std::copy (x, x + n, oR);
            }
            // Ueberblenden zwischen Bypass und Spur (an/aus) und Einblenden nach Modellwechsel
            for (int i = 0; i < n; ++i)
            {
                const float w = ln.sWet.next() * ln.sFade.next();
                oL[i] = dry[i] + (oL[i] - dry[i]) * w;
                oR[i] = dry[i] + (oR[i] - dry[i]) * w;
            }
        }
        else
        {
            ln.sWet.current = 0.0f;
            std::copy (dry, dry + n, oL);
            std::copy (dry, dry + n, oR);
        }

        float* m = laneMono[(size_t) l].data();
        float pk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            m[i] = 0.5f * (oL[i] + oR[i]);
            pk = std::max (pk, std::abs (m[i]));
            ln.hist.push (m[i]);
        }
        ln.level.store (std::max (ln.level.load() * 0.92f, pk));
    }

    // ---------------------------------------------------------- Ausgerichtet mischen
    int maxCum = 0;
    for (int l = 0; l < kLanes; ++l)
        if (audible[l]) maxCum = std::max (maxCum, cum[l]);
    latencyNow.store (maxCum);

    for (int l = 0; l < kLanes; ++l)
    {
        auto& ln = lanes[(size_t) l];
        const auto& d = idx[(size_t) l];
        const float lvl = real (d.olvl);
        float g = audible[l] && lvl > -59.5f ? dbToGain (lvl) : 0.0f;
        g *= (boolean (d.ophase) ? -1.0f : 1.0f) * blendGain[l] * autoGain;
        const float p = clampf (real (d.opan) * 0.01f, -1.0f, 1.0f);
        ln.sGL.set (g * (p > 0.0f ? 1.0f - p : 1.0f));     // Balance: die abgewandte Seite wird leiser
        ln.sGR.set (g * (p < 0.0f ? 1.0f + p : 1.0f));

        const float* oL = ln.oL.data();
        const float* oR = ln.oR.data();
        for (int i = 0; i < n; ++i) { ln.outL.push (oL[i]); ln.outR.push (oR[i]); }
        const int dl = juce::jlimit (0, kMaxLatency / 2, maxCum - cum[l]);
        if (std::abs (ln.sGL.target) + std::abs (ln.sGR.target) <= 0.0f
            && std::abs (ln.sGL.current) + std::abs (ln.sGR.current) < 1.0e-6f)
        {
            ln.sGL.current = ln.sGR.current = 0.0f;
            continue;
        }
        float opk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float a = ln.outL.readInt (n - i + dl) * ln.sGL.next();
            const float b = ln.outR.readInt (n - i + dl) * ln.sGR.next();
            accL[(size_t) i] += a;
            accR[(size_t) i] += b;
            opk = std::max (opk, std::max (std::abs (a), std::abs (b)));
        }
        pushPeak (ln.pk[2], opk);
    }

    sMaster.set (dbToGain (real (idxLevel)));
    for (int i = 0; i < n; ++i)
    {
        const float gm = sMaster.next();
        L[i] = accL[(size_t) i] * gm;
        R[i] = accR[(size_t) i] * gm;
    }
    pushPeak (masterPk[1], std::max (peakOf (L, n), peakOf (R, n)));
    stereo = true;
    finished.fetch_add (1);
}
} // namespace dtm
