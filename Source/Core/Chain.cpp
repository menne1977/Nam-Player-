#include "../DSP/NamSetBlock.h"
#include "../DSP/CustomBlock.h"
#include "../DSP/AirwindowsBlock.h"
#include "Chain.h"
#include "../DSP/MatchEqBlock.h"
#include "../DSP/IrBank.h"
#include "../DSP/DriveBlocks.h"
#include "../DSP/TitanZerreBlock.h"
#include "../DSP/UtilityBlocks.h"
#include "../DSP/ModBlocks.h"
#include "../DSP/TimeBlocks.h"
#include "../DSP/NamBlock.h"
#include "../DSP/PluginHostBlock.h"
#include "../DSP/PedalBlocks.h"
#include "../DSP/StudioBlocks.h"
#include "../DSP/SpecialBlocks.h"

namespace dtm
{
std::unique_ptr<Block> createBlock (BlockType t, BlockFactoryContext& ctx)
{
    switch (t)
    {
        case BlockType::Pickup:     return std::make_unique<PickupBlock>();
        case BlockType::Gate:       return std::make_unique<GateBlock>();
        case BlockType::Compressor: return std::make_unique<CompressorBlock>();
        case BlockType::Boost:      return std::make_unique<BoostBlock>();
        case BlockType::Drive:      return std::make_unique<DriveBlock>();
        case BlockType::Fuzz:       return std::make_unique<FuzzBlock>();
        case BlockType::TitanZerre: return std::make_unique<TitanZerreBlock>();
        case BlockType::Wah:        return std::make_unique<WahBlock>();
        case BlockType::NamPedal:
        case BlockType::NamAmp:
        case BlockType::NamCab:     return std::make_unique<NamBlock> (t);
        case BlockType::NamSet:     return std::make_unique<NamSetBlock>();
        case BlockType::ParamEQ:    return std::make_unique<ParamEQBlock>();
        case BlockType::GraphicEQ:  return std::make_unique<GraphicEQBlock>();
        case BlockType::Chorus:     return std::make_unique<ChorusBlock>();
        case BlockType::Flanger:    return std::make_unique<FlangerBlock>();
        case BlockType::Phaser:     return std::make_unique<PhaserBlock>();
        case BlockType::Tremolo:    return std::make_unique<TremoloBlock>();
        case BlockType::Rotary:     return std::make_unique<RotaryBlock>();
        case BlockType::Delay:      return std::make_unique<DelayBlock>();
        case BlockType::Reverb:     return std::make_unique<ReverbBlock>();
        case BlockType::Volume:     return std::make_unique<VolumeBlock>();
        case BlockType::SpeakerBand: return std::make_unique<SpeakerBandBlock>();
        case BlockType::Plugin:     return std::make_unique<PluginHostBlock> (ctx.formatManager);
        case BlockType::Pitch:      return std::make_unique<PitchBlock>();
        case BlockType::SlowGear:   return std::make_unique<SlowGearBlock>();
        case BlockType::RingMod:    return std::make_unique<RingModBlock>();
        case BlockType::Acoustic:   return std::make_unique<AcousticBlock>();
        case BlockType::Humanizer:  return std::make_unique<HumanizerBlock>();
        case BlockType::MetalZone:  return std::make_unique<MetalZoneBlock>();
        case BlockType::ModernPre:  return std::make_unique<ModernPreBlock>();
        case BlockType::PedalLab:   return std::make_unique<PedalLabBlock>();
        case BlockType::IrLoader:   return std::make_unique<IrLoaderBlock>();
        case BlockType::MatchEQ:    return std::make_unique<MatchEQBlock>();
        case BlockType::StudioFinish: return std::make_unique<StudioFinishBlock>();
        case BlockType::Custom:     return std::make_unique<CustomBlock>();
        case BlockType::Airwindows: return std::make_unique<AirwindowsBlock>();
        default: break;
    }
    return nullptr;
}

Chain::Chain()
{
    current.store (new Snapshot());
}

Chain::~Chain()
{
    delete current.exchange (nullptr);
    garbage.clear();
}

void Chain::prepare (double sampleRate, int mb)
{
    sr = sampleRate;
    maxBlock = mb;
    dryL.assign ((size_t) mb, 0.0f); dryR.assign ((size_t) mb, 0.0f);
    tL.assign ((size_t) mb, 0.0f); tR.assign ((size_t) mb, 0.0f);
    for (auto& b : owned)
        if (b) b->forcePrepare (sr, maxBlock);
    fade.fill (-1.0f);
    lastBlock.fill (nullptr);
    trailQuiet.fill (0);
    prepared = true;
}

void Chain::publish()
{
    auto* s = new Snapshot();
    for (int i = 0; i < kNumSlots; ++i) s->blocks[(size_t) i] = owned[(size_t) i].get();
    auto* old = current.exchange (s);
    garbage.push_back ({ nullptr, std::unique_ptr<Snapshot> (old), started.load() });
}

void Chain::setBlock (int slot, std::unique_ptr<Block> b)
{
    if (b && prepared) b->prepareIfNeeded (sr, maxBlock);
    auto old = std::move (owned[(size_t) slot]);
    owned[(size_t) slot] = std::move (b);
    publish();
    if (old) garbage.push_back ({ std::move (old), nullptr, started.load() });
}

void Chain::setAll (std::array<std::unique_ptr<Block>, kNumSlots>&& blocks, bool prepareBlocks)
{
    if (prepareBlocks && prepared)
        for (auto& b : blocks)
            if (b) b->prepareIfNeeded (sr, maxBlock);
    std::array<std::unique_ptr<Block>, kNumSlots> old;
    for (int i = 0; i < kNumSlots; ++i)
    {
        old[(size_t) i] = std::move (owned[(size_t) i]);
        owned[(size_t) i] = std::move (blocks[(size_t) i]);
    }
    publish();
    const auto fence = started.load();
    for (auto& o : old)
        if (o) garbage.push_back ({ std::move (o), nullptr, fence });
}

std::unique_ptr<Block> Chain::takeBlock (int slot)
{
    // Nur zusammen mit setAll benutzen (Block bleibt bis zum naechsten publish im Snapshot)
    return std::move (owned[(size_t) slot]);
}

void Chain::collectGarbage()
{
    const auto done = finished.load();
    const bool idle = started.load() == done;
    garbage.erase (std::remove_if (garbage.begin(), garbage.end(),
                                   [&] (const Garbage& g) { return idle || done >= g.fence; }),
                   garbage.end());
}

void Chain::messageThreadTick()
{
    for (auto& b : owned)
        if (b) b->messageThreadTick();
    collectGarbage();
}

void Chain::process (float* L, float* R, int n, std::array<SlotParams, kNumSlots>& params, const BlockContext& ctx,
                     InsertHook* hook, int hookPos) noexcept
{
    started.fetch_add (1);
    Snapshot* s = current.load();
    bool stereo = false;
    const float fadeStep = 1.0f / (float) (0.012 * sr);
    float norm[kParamsPerSlot];

    for (int slot = 0; slot <= kNumSlots; ++slot)
    {
        if (hook != nullptr && slot == hookPos) hook->process (L, R, n, stereo, ctx);
        if (slot == kNumSlots || s == nullptr) { if (slot == kNumSlots) break; continue; }
        Block* b = s->blocks[(size_t) slot];
        if (b == nullptr) continue;
        auto& sp = params[(size_t) slot];
        const bool on = sp.on != nullptr && sp.on->load (std::memory_order_relaxed) >= 0.5f;
        if (b != lastBlock[(size_t) slot] || fade[(size_t) slot] < 0.0f)
        {
            lastBlock[(size_t) slot] = b;
            fade[(size_t) slot] = on ? 1.0f : 0.0f;
            trailQuiet[(size_t) slot] = 0;
        }
        if (sp.ready.load())
        {
            for (int k = 0; k < kParamsPerSlot; ++k)
                norm[k] = sp.p[(size_t) k] != nullptr ? sp.p[(size_t) k]->load (std::memory_order_relaxed) : 0.0f;
            b->update (norm, ctx);
        }

        float& f = fade[(size_t) slot];
        if (! on && f <= 0.0f)
        {
            // Ausklang (Delay/Hall) weiterlaufen lassen
            if (b->hasTrails() && trailQuiet[(size_t) slot] < (int) (3.0 * sr))
            {
                std::fill (tL.begin(), tL.begin() + n, 0.0f);
                std::fill (tR.begin(), tR.begin() + n, 0.0f);
                bool tst = false;
                b->process (tL.data(), tR.data(), n, tst);
                if (! tst) std::copy (tL.begin(), tL.begin() + n, tR.begin());
                if (! stereo) { std::copy (L, L + n, R); stereo = true; }
                float e = 0;
                for (int i = 0; i < n; ++i) { L[i] += tL[(size_t) i]; R[i] += tR[(size_t) i]; e += std::abs (tL[(size_t) i]) + std::abs (tR[(size_t) i]); }
                trailQuiet[(size_t) slot] = e < 1.0e-5f * (float) n ? trailQuiet[(size_t) slot] + n : 0;
            }
            continue;
        }
        if (on && f >= 1.0f)
        {
            b->process (L, R, n, stereo);
            continue;
        }

        // Ueberblendung beim Ein-/Ausschalten
        const bool dryStereo = stereo;
        std::copy (L, L + n, dryL.begin());
        std::copy (dryStereo ? R : L, (dryStereo ? R : L) + n, dryR.begin());
        b->process (L, R, n, stereo);
        if (! stereo) std::copy (L, L + n, R);
        const float target = on ? 1.0f : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            f = f < target ? std::min (target, f + fadeStep) : std::max (target, f - fadeStep);
            const float g = f * f * (3.0f - 2.0f * f);
            L[i] = dryL[(size_t) i] * (1.0f - g) + L[i] * g;
            R[i] = dryR[(size_t) i] * (1.0f - g) + R[i] * g;
        }
        stereo = true;
        trailQuiet[(size_t) slot] = 0;
    }
    if (! stereo) std::copy (L, L + n, R);
    finished.fetch_add (1);
}
} // namespace dtm
