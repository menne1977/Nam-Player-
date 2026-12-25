#include "DSP/CustomBlock.h"
#include "DSP/AirwindowsBlock.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/IrBank.h"
#include "DSP/NamBlock.h"
#include "DSP/NamSetBlock.h"
#include "DSP/PluginHostBlock.h"

namespace dtm
{
// ============================================================================ Layout
juce::AudioProcessorValueTreeState::ParameterLayout TitanProcessor::createLayout (TitanProcessor* self)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using namespace juce;

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "ingain", 1 }, "Eingang", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "outgain", 1 }, "Ausgang", NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "outband", 1 }, "Lautsprecher-Band am Ausgang", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "platzon", 1 }, "Platz-Weiche aktiv", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "inch", 1 }, "Eingangskanal", StringArray { "Links / 1", "Rechts / 2", "Summe" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "dbl", 1 }, "Doppel-Spur (Stereo)", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dblamt", 1 }, "Doppel-Spur Staerke", NormalisableRange<float> (0.0f, 1.0f), 0.7f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dbltime", 1 }, "Doppel-Spur Verzoegerung", NormalisableRange<float> (0.0f, 100.0f, 0.5f), 12.0f, AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dbldet", 1 }, "Doppel-Spur Schwanken", NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "monitor", 1 }, "Abhoer-Korrektur", StringArray { "Aus", "JBL 104", "DT 880", "Blackstar ID:Core 10", "Studio-Monitor", "Kopfhoerer", "Laptop", "DT 770" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "monstr", 1 }, "Abhoer-Korrektur Staerke", NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "dual", 1 }, "Dual-Kanal (Eingang A + B)", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dcross", 1 }, "Cross (Eingang A/B mischen)", NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dvola", 1 }, "Pegel Kanal A", NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "dvolb", 1 }, "Pegel Kanal B", NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "dout", 1 }, "Dual-Ausgang", StringArray { "Summe (beide links+rechts)", "A links / B rechts" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "exp1", 1 }, "Expression 1", NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "exp2", 1 }, "Expression 2", NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "tuner", 1 }, "Stimmgeraet", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "tunermute", 1 }, "Stumm beim Stimmen", true));

    for (int s = 0; s < kNumSlots; ++s)
    {
        const String slotName = "Block " + String (s + 1);
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { slotOnId (s), 1 }, slotName + " an", true));
        for (int p = 0; p < kParamsPerSlot; ++p)
        {
            auto toText = [self, s, p] (float v, int) -> String
            {
                if (self == nullptr) return String (v, 3);
                const auto t = (BlockType) self->slotTypeAtomic[(size_t) s].load();
                const auto& info = BlockRegistry::get().info (t);
                if (p < (int) info.params.size())
                {
                    const auto& spec = info.params[(size_t) p];
                    return spec.format (spec.toReal (v));
                }
                return "-";
            };
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { slotParamId (s, p), 1 },
                                                              slotName + " P" + String (p + 1),
                                                              NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                                                              AudioParameterFloatAttributes().withStringFromValueFunction (toText)));
        }
    }
    // Split-Rack (alle Regler normiert 0..1, Anzeige ueber die ParamSpec)
    for (const auto& d : splitParamDefs())
    {
        if (d.spec.type == PType::Bool)
            layout.add (std::make_unique<AudioParameterBool> (ParameterID { d.id, 1 }, d.name, d.spec.def >= 0.5f));
        else
        {
            const ParamSpec spec = d.spec;
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { d.id, 1 }, d.name, NormalisableRange<float> (0.0f, 1.0f), spec.toNorm (spec.def),
                                                              AudioParameterFloatAttributes().withStringFromValueFunction ([spec] (float v, int) { return spec.format (spec.toReal (v)); })));
        }
    }
    return layout;
}

// ============================================================================ Konstruktion
TitanProcessor::TitanProcessor (bool asChannelB)
    : AudioProcessor (BusesProperties()
                          .withInput ("Eingang", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Ausgang", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DTMTitan", createLayout (this)),
      isB (asChannelB)
{
    for (auto& a : slotTypeAtomic) a.store (0);
    NamBlock::loadGlobalSettings(); // Interface-Bezugspegel fuer "Pegel aus Modell"
#if JUCE_PLUGINHOST_VST3
    formatManager.addFormat (new juce::VST3PluginFormat());
#endif
#if JUCE_PLUGINHOST_AU && JUCE_MAC
    formatManager.addFormat (new juce::AudioUnitPluginFormat());
#endif
    factoryCtx.formatManager = &formatManager;
    if (auto xml = juce::parseXML (getPluginListFile())) knownPlugins.recreateFromXml (*xml);

    for (int s = 0; s < kNumSlots; ++s)
    {
        slotOnObjs[(size_t) s] = apvts.getParameter (slotOnId (s));
        slotParams[(size_t) s].on = apvts.getRawParameterValue (slotOnId (s));
        for (int p = 0; p < kParamsPerSlot; ++p)
        {
            slotParamObjs[(size_t) s][(size_t) p] = apvts.getParameter (slotParamId (s, p));
            slotParams[(size_t) s].p[(size_t) p] = apvts.getRawParameterValue (slotParamId (s, p));
        }
    }
    inGainP = apvts.getRawParameterValue ("ingain");
    outGainP = apvts.getRawParameterValue ("outgain");
    outBandP = apvts.getRawParameterValue ("outband");
    platzOnP = apvts.getRawParameterValue ("platzon");
    inChanP = apvts.getRawParameterValue ("inch");
    dualP = apvts.getRawParameterValue ("dual");
    dblP = apvts.getRawParameterValue ("dbl");
    dblAmtP = apvts.getRawParameterValue ("dblamt");
    dblTimeP = apvts.getRawParameterValue ("dbltime");
    dblDetP = apvts.getRawParameterValue ("dbldet");
    monitorP = apvts.getRawParameterValue ("monitor");
    monStrP = apvts.getRawParameterValue ("monstr");
    dualCrossP = apvts.getRawParameterValue ("dcross");
    dualVolAP = apvts.getRawParameterValue ("dvola");
    dualVolBP = apvts.getRawParameterValue ("dvolb");
    dualOutP = apvts.getRawParameterValue ("dout");
    exp1P = apvts.getRawParameterValue ("exp1");
    exp2P = apvts.getRawParameterValue ("exp2");
    tunerP = apvts.getRawParameterValue ("tuner");
    tunerMuteP = apvts.getRawParameterValue ("tunermute");

    split = std::make_unique<SplitRack> (apvts);
    split->prepare (currentRate, kChunk);

    midiMapper.setParameters (getParameters());
    midiMapper.resetToDefaults (apvts.getParameter ("exp1")->getParameterIndex(), apvts.getParameter ("exp2")->getParameterIndex());

    tunerData.assign ((size_t) tunerFifo.getTotalSize(), 0.0f);
    chain.prepare (currentRate, kChunk); // vorlaeufig (Editor-Grafiken vor prepareToPlay)
    work.setSize (6, kChunk);
    backing.prepare (currentRate, kChunk);
    tracks.prepare (currentRate);

    const int start = juce::jmax (0, presets.indexOfName ("1 Spur: NAM + Box"));
    loadPreset (start);
    presetDirty = false;
    dualBufA.setSize (2, kChunk);
    dualBufB.setSize (2, kChunk);
    if (! isB) channelB = std::make_unique<TitanProcessor> (true);   // zweiter Kanal fuer Dual-Betrieb
    startTimerHz (30);
}

TitanProcessor::~TitanProcessor()
{
    stopTimer();
    cancelPendingUpdate();
}

const juce::String TitanProcessor::getProgramName (int index)
{
    if (index >= 0 && index < presets.size()) return presets.list()[(size_t) index].name;
    return {};
}

bool TitanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    return true;
}

// ============================================================================ Audio
void TitanProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    currentBlock = samplesPerBlock;
    chain.prepare (sampleRate, kChunk);
    split->prepare (sampleRate, kChunk);
    work.setSize (6, kChunk);
    backing.prepare (sampleRate, kChunk);
    tracks.prepare (sampleRate);
    inGainS.reset (sampleRate, 0.03);
    outGainS.reset (sampleRate, 0.03);
    outBand.forcePrepare (sampleRate, kChunk);
    platzA.prepare (sampleRate, kChunk);
    platzB.prepare (sampleRate, kChunk);
    platzBufA.assign (kChunk, 0.0f);
    platzBufB.assign (kChunk, 0.0f);
    initMatchEq (platzA);
    initMatchEq (platzB);
    {
        float norm[kParamsPerSlot] {};
        const auto& bi = outBand.getInfo();
        for (size_t i = 0; i < bi.params.size(); ++i) norm[i] = bi.params[i].toNorm (bi.params[i].def);
        outBand.update (norm, BlockContext{});   // 70 Hz bis 6 kHz, 24 dB/Okt
    }
    inGainS.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (inGainP->load()));
    outGainS.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outGainP->load()));
    muteGain = 0.0f;
    muteHoldSamples.store ((int) (0.05 * sampleRate));
    everPrepared = true;
    if (channelB != nullptr)
    {
        channelB->setPlayConfigDetails (2, 2, sampleRate, samplesPerBlock);
        channelB->prepareToPlay (sampleRate, samplesPerBlock);
    }
    monitorEq.prepare (sampleRate);
    autoTone.prepare (sampleRate);
    doubleTrack.prepare (sampleRate);
}

void TitanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (channelB != nullptr && dualP->load (std::memory_order_relaxed) >= 0.5f && ! testToneOn.load())
        processDual (buffer, midi);
    else
    {
        inputOverride = -1;
        forceChannels = 0;
        processEngine (buffer, midi);
    }
    // Der Testton muss mit exakt bekanntem Pegel heraus: keine Klangbearbeitung dahinter (sonst misst "Pegel messen" falsch)
    if (testToneOn.load()) return;
    // Doppel-Spur (breiter Stereo-Gitarrensound); bei "A links / B rechts" im Dual-Betrieb aus
    if (! isB && buffer.getNumChannels() > 1 && dblP->load (std::memory_order_relaxed) >= 0.5f
        && ! (channelB != nullptr && dualP->load() >= 0.5f && dualOutP->load() >= 0.5f))
        doubleTrack.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(),
                             dblTimeP->load(), dblAmtP->load(), dblDetP->load());
    // Auto-Klang und Abhoer-Korrektur ganz am Ausgang (nur Haupt-Prozessor)
    if (! isB && buffer.getNumChannels() > 0)
        autoTone.process (buffer.getWritePointer (0), buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr, buffer.getNumSamples());
    if (! isB && buffer.getNumChannels() > 0)
        monitorEq.process (buffer.getWritePointer (0), buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr,
                           buffer.getNumSamples(), juce::roundToInt (monitorP->load (std::memory_order_relaxed)), monStrP->load (std::memory_order_relaxed));
    // Auto-Klang kann um bis zu 6 dB anheben: Spitzen weich abfangen, damit das Interface nicht hart uebersteuert
    if (! isB && autoTone.isEnabled())
        for (int c = 0; c < std::min (2, buffer.getNumChannels()); ++c)
        {
            float* x = buffer.getWritePointer (c);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float a = std::abs (x[i]);
                if (a > 0.85f) x[i] = std::copysign (0.85f + 0.14f * std::tanh ((a - 0.85f) / 0.14f), x[i]);
            }
        }
}

// Dual-Betrieb: Eingang A (links) -> Kanal A, Eingang B (rechts) -> Kanal B. "Cross" mischt die beiden Eingaenge
// (0 = getrennt, 1 = beide Kanaele bekommen die Summe). Am Ende werden beide Kanaele gemischt.
void TitanProcessor::processDual (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int total = buffer.getNumSamples();
    const float* inL = numIn > 0 ? buffer.getReadPointer (0) : nullptr;
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = numOut > 0 ? buffer.getWritePointer (0) : nullptr;
    float* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

    const float cross = juce::jlimit (0.0f, 1.0f, dualCrossP->load());
    const float norm = 1.0f / (1.0f + cross);
    const float gA = juce::Decibels::decibelsToGain (dualVolAP->load(), -59.0f);
    const float gB = juce::Decibels::decibelsToGain (dualVolBP->load(), -59.0f);
    const bool split = dualOutP->load() >= 0.5f;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) { channelB->extBpm = *bpm; channelB->extBpmValid = true; }

    for (int pos = 0; pos < total; pos += kChunk)
    {
        const int n = juce::jmin (kChunk, total - pos);
        float* a0 = dualBufA.getWritePointer (0);
        float* a1 = dualBufA.getWritePointer (1);
        float* b0 = dualBufB.getWritePointer (0);
        float* b1 = dualBufB.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float l = inL != nullptr ? inL[pos + i] : 0.0f;
            const float r = inR != nullptr ? inR[pos + i] : 0.0f;
            a0[i] = a1[i] = (l + cross * r) * norm;
            b0[i] = b1[i] = (r + cross * l) * norm;
        }
        juce::AudioBuffer<float> viewA (dualBufA.getArrayOfWritePointers(), 2, n);
        juce::AudioBuffer<float> viewB (dualBufB.getArrayOfWritePointers(), 2, n);

        inputOverride = 0;  forceChannels = 2;
        channelB->inputOverride = 0;  channelB->forceChannels = 2;
        // MIDI (Pedale, Programmwechsel) gehoert zu Kanal A; nur beim ersten Teilstueck uebergeben
        if (pos > 0) midi.clear();
        processEngine (viewA, midi);
        channelB->processEngine (viewB, emptyMidi);

        for (int i = 0; i < n; ++i)
        {
            float l, r;
            if (split)
            {
                l = gA * 0.5f * (a0[i] + a1[i]);
                r = gB * 0.5f * (b0[i] + b1[i]);
            }
            else
            {
                l = gA * a0[i] + gB * b0[i];
                r = gA * a1[i] + gB * b1[i];
            }
            if (! std::isfinite (l) || ! std::isfinite (r)) l = r = 0.0f;
            auto soft = [] (float v) noexcept
            {
                const float a = std::abs (v);
                if (a <= 0.9f) return v;
                const float y = 0.9f + 0.1f * fastTanh ((a - 0.9f) / 0.1f);
                return v < 0.0f ? -y : y;
            };
            l = soft (l);
            r = soft (r);
            if (outL != nullptr && outR != nullptr) { outL[pos + i] = l; outR[pos + i] = r; }
            else if (outL != nullptr) outL[pos + i] = 0.5f * (l + r);
        }
    }
    for (int c = 2; c < numOut; ++c) buffer.clear (c, 0, total);
    forceChannels = 0;
    inputOverride = -1;
}

void TitanProcessor::processEngine (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = forceChannels > 0 ? forceChannels : getTotalNumInputChannels();
    const int numOut = forceChannels > 0 ? forceChannels : getTotalNumOutputChannels();
    const int total = buffer.getNumSamples();

    midiMapper.process (midi);

    BlockContext ctx;
    ctx.exp1 = exp1P->load();
    ctx.exp2 = exp2P->load();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) { ctx.bpm = *bpm; ctx.bpmValid = true; }
    if (! ctx.bpmValid && extBpmValid) { ctx.bpm = extBpm; ctx.bpmValid = true; }

    inGainS.setTargetValue (juce::Decibels::decibelsToGain (inGainP->load()));
    outGainS.setTargetValue (juce::Decibels::decibelsToGain (outGainP->load()));
    int inSel = (int) inChanP->load();
    if (inputOverride >= 0) inSel = inputOverride;                                  // Dual-Kanal: fester Eingang
    if (const int recSel = tracks.recordingInput(); recSel >= 0) inSel = recSel;   // aufnehmende Spur bestimmt den Eingang
    const bool tunerOn = tunerP->load() >= 0.5f;
    const bool tunerMute = tunerOn && tunerMuteP->load() >= 0.5f;
    const bool feedTuner = tunerOn || tunerVisible.load();

    const float* inL = numIn > 0 ? buffer.getReadPointer (0) : nullptr;
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : nullptr;
    float* outL = numOut > 0 ? buffer.getWritePointer (0) : nullptr;
    float* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

    float inPk = 0.0f, outPk = 0.0f;
    int clips = 0;
    const float muteStep = 1.0f / (float) (0.004 * currentRate);

    for (int pos = 0; pos < total; pos += kChunk)
    {
        const int n = juce::jmin (kChunk, total - pos);
        float* L = work.getWritePointer (0);
        float* R = work.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            float x = 0.0f;
            if (inL != nullptr)
            {
                if (inSel == 1 && inR != nullptr) x = inR[pos + i];
                else if (inSel == 2 && inR != nullptr) x = 0.5f * (inL[pos + i] + inR[pos + i]);
                else x = inL[pos + i];
            }
            inPk = std::max (inPk, std::abs (x));
            L[i] = x * inGainS.getNextValue();
        }
        if (inputOverride < 0 && platzOnP->load (std::memory_order_relaxed) > 0.5f)
        {
            // Platz-Weiche: Eingang A (links) durch Kurve A, Eingang B (rechts) durch Kurve B, danach summiert
            for (int i = 0; i < n; ++i)
            {
                platzBufA[(size_t) i] = inL != nullptr ? inL[pos + i] : 0.0f;
                platzBufB[(size_t) i] = (inR != nullptr && numIn > 1) ? inR[pos + i] : 0.0f;
            }
            if (platzAssign[0] >= 0) platzA.processMono (platzBufA.data(), n);   // ohne Kurve: unveraendert durchgereicht
            if (platzAssign[1] >= 0) platzB.processMono (platzBufB.data(), n);
            const float gIn = juce::Decibels::decibelsToGain (inGainP->load());
            const float gA = platzGainA.load(), gB = platzGainB.load();
            for (int i = 0; i < n; ++i)
            {
                const float v = gIn * (gA * platzBufA[(size_t) i] + gB * platzBufB[(size_t) i]);
                L[i] = v;
                R[i] = v;
            }
        }
        if (capActive.load (std::memory_order_relaxed))
        {
            int cp = capPos.load (std::memory_order_relaxed);
            const int room = capBuf.getNumSamples() - cp;
            const int m = juce::jmin (room, n);
            if (m > 0)
            {
                float* c0 = capBuf.getWritePointer (0);
                float* c1 = capBuf.getWritePointer (1);
                for (int i = 0; i < m; ++i)
                {
                    if (capRaw)
                    {
                        c0[cp + i] = inL != nullptr ? inL[pos + i] : 0.0f;
                        c1[cp + i] = inR != nullptr ? inR[pos + i] : c0[cp + i];
                    }
                    else c0[cp + i] = c1[cp + i] = L[i];
                }
                cp += m;
                capPos.store (cp, std::memory_order_release);
            }
            if (cp >= capBuf.getNumSamples()) capActive.store (false);
        }
        if (feedTuner)
        {
            int s1, n1, s2, n2;
            tunerFifo.prepareToWrite (n, s1, n1, s2, n2);
            std::copy (L, L + n1, tunerData.begin() + s1);
            std::copy (L + n1, L + n1 + n2, tunerData.begin() + s2);
            tunerFifo.finishedWrite (n1 + n2);
        }

        chain.process (L, R, n, slotParams, ctx, split.get(), split->getPosition());
        if (outBandP->load (std::memory_order_relaxed) > 0.5f) { bool st = true; outBand.process (L, R, n, st); }   // fester Filter am Ende
        float* bL = work.getWritePointer (2);
        float* bR = work.getWritePointer (3);
        const bool haveBacking = backing.render (bL, bR, n);
        float* tL = work.getWritePointer (4);
        float* tR = work.getWritePointer (5);
        const bool haveTracks = tracks.process (L, R, tL, tR, n);   // nimmt auf und spielt die anderen Spuren ab

        for (int i = 0; i < n; ++i)
        {
            // Stummschaltung bei Preset-Wechsel / Stimmgeraet
            int hold = muteHoldSamples.load (std::memory_order_relaxed);
            const bool wantMute = hold > 0 || tunerMute;
            if (hold > 0) muteHoldSamples.store (hold - 1, std::memory_order_relaxed);
            muteGain = wantMute ? std::max (0.0f, muteGain - muteStep) : std::min (1.0f, muteGain + muteStep * 0.25f);
            const float g = outGainS.getNextValue() * muteGain;
            float l = L[i] * g, r = R[i] * g;
            if (haveBacking) { l += bL[i] * muteGain; r += bR[i] * muteGain; }
            if (haveTracks) { l += tL[i] * muteGain; r += tR[i] * muteGain; }
            if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0.0f; }
            // Schutzbegrenzer: bis -3 dBFS unveraendert, darueber weich gegen 0 dBFS (stetig, ohne Sprung).
            // Vorher sprang das Signal beim Ueberschreiten von 0.89 schlagartig auf 0.68 -> hartes Knacken/Kratzen bei lauten Sounds.
            auto protect = [&clips] (float v) noexcept
            {
                const float a = std::abs (v);
                if (a <= 0.7f) return v;
                if (a > 0.89f) ++clips;
                const float y = 0.7f + 0.29f * fastTanh ((a - 0.7f) / 0.29f);
                return v < 0.0f ? -y : y;
            };
            l = protect (l);
            r = protect (r);
            outPk = std::max (outPk, std::max (std::abs (l), std::abs (r)));
            if (outL != nullptr && outR != nullptr) { outL[pos + i] = l; outR[pos + i] = r; }
            else if (outL != nullptr) outL[pos + i] = 0.5f * (l + r);
        }
    }
    for (int c = 2; c < numOut; ++c) buffer.clear (c, 0, total);

    // ------------------------------------------------ Testton (Ausgangspegel prüfen): 1 kHz, -18 dBFS
    if (testToneOn.load() && outL != nullptr)
    {
        const double inc = 2.0 * kPi * 1000.0 / currentRate;
        for (int i = 0; i < total; ++i)
        {
            const float v = 0.126f * (float) std::sin (tonePhase);
            tonePhase += inc;
            if (tonePhase > 2.0 * kPi) tonePhase -= 2.0 * kPi;
            outL[i] = v;
            if (outR != nullptr) outR[i] = v;
        }
    }

    // ------------------------------------------------ Metronom: Klick auf den Ausgang, Schlag-Zähler für die Anzeige
    if (metroOn.load() && outL != nullptr)
    {
        const double bpm = metroBpm.load();
        const float vol = metroVol.load();
        metroSamplesPerBeat = 60.0 * currentRate / juce::jmax (1.0, bpm);
        for (int i = 0; i < total; ++i)
        {
            if (metroPhase <= 0.0)
            {
                metroPhase += metroSamplesPerBeat;
                clickPos = 0;
                const bool accent = metroBeatInBar == 0;
                clickFreq = accent ? 2000.0 : 1300.0;
                clickAmp = accent ? vol : vol * 0.7f;
                metroBarPos.store (metroBeatInBar);
                metroBeatInBar = (metroBeatInBar + 1) % metroBeats.load();
                beatCount.fetch_add (1, std::memory_order_release);
            }
            metroPhase -= 1.0;
            if (clickPos < 1e8)
            {
                const double t = clickPos / currentRate;
                const float v = clickAmp * (float) (std::sin (2.0 * kPi * clickFreq * t) * std::exp (-t * 180.0));
                outL[i] += v;
                if (outR != nullptr) outR[i] += v;
                clickPos += 1.0;
                if (t > 0.05) clickPos = 1e9;
            }
        }
    }
    else { metroPhase = 0; metroBeatInBar = 0; }

    inPeak.store (std::max (inPeak.load() * 0.9f, inPk));
    outPeak.store (std::max (outPeak.load() * 0.9f, outPk));
    if (clips > 0) clipCount.fetch_add (1);
}

int TitanProcessor::readTunerSamples (float* dest, int maxN)
{
    int s1, n1, s2, n2;
    tunerFifo.prepareToRead (maxN, s1, n1, s2, n2);
    std::copy (tunerData.begin() + s1, tunerData.begin() + s1 + n1, dest);
    std::copy (tunerData.begin() + s2, tunerData.begin() + s2 + n2, dest + n1);
    tunerFifo.finishedRead (n1 + n2);
    return n1 + n2;
}

juce::String TitanProcessor::getAudioDiagnostics() const
{
    return juce::String (currentRate / 1000.0, 1) + " kHz  |  Puffer " + juce::String (currentBlock);
}

// ============================================================================ Slots
void TitanProcessor::applySlotValues (int slot, BlockType t, const std::map<juce::String, float>& values, bool on)
{
    const auto& info = BlockRegistry::get().info (t);
    for (int p = 0; p < kParamsPerSlot; ++p)
    {
        float norm = 0.0f;
        if (p < (int) info.params.size())
        {
            const auto& spec = info.params[(size_t) p];
            const auto it = values.find (spec.key);
            norm = spec.toNorm (it != values.end() ? it->second : spec.def);
        }
        slotParamObjs[(size_t) slot][(size_t) p]->setValueNotifyingHost (norm);
    }
    slotOnObjs[(size_t) slot]->setValueNotifyingHost (on ? 1.0f : 0.0f);
}

void TitanProcessor::setSlotVariant (int slot, const BlockVariant& v)
{
    setSlotType (slot, v.type, v.values, true);
}

static void closePluginWindowOf (Block* b)
{
    if (auto* pb = dynamic_cast<PluginHostBlock*> (b)) pb->closeEditor();
}

void TitanProcessor::setSlotType (int slot, BlockType t, const std::map<juce::String, float>& values, bool on)
{
    if (slot < 0 || slot >= kNumSlots) return;
    markSlotReady (slot, false);
    auto b = t == BlockType::None ? nullptr : createBlock (t, factoryCtx);
    std::map<juce::String, float> vals = values;
    if (t == BlockType::Airwindows && b && values.count ("fx"))
    {
        auto* ab = static_cast<AirwindowsBlock*> (b.get());
        if (chain.isPrepared()) ab->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
        if (ab->setEffect ((int) values.at ("fx")))
            for (int i = 0; i < ab->numParams(); ++i) vals["p" + juce::String (i)] = ab->paramDefault (i);
    }
    closePluginWindowOf (chain.getBlock (slot));
    slotTypes[(size_t) slot] = t;
    slotTypeAtomic[(size_t) slot].store ((int) t);
    applySlotValues (slot, t, vals, on);
    chain.setBlock (slot, std::move (b));
    markSlotReady (slot, true);
    presetDirty = true;
    sendChangeMessage();
}

void TitanProcessor::clearSlot (int slot) { setSlotType (slot, BlockType::None); }

void TitanProcessor::moveSlot (int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= kNumSlots || to >= kNumSlots) return;
    std::array<BlockType, kNumSlots> types = slotTypes;
    std::array<std::array<float, kParamsPerSlot>, kNumSlots> norms {};
    std::array<float, kNumSlots> ons {};
    std::array<std::unique_ptr<Block>, kNumSlots> taken;
    for (int s = 0; s < kNumSlots; ++s)
    {
        for (int p = 0; p < kParamsPerSlot; ++p) norms[(size_t) s][(size_t) p] = slotParamObjs[(size_t) s][(size_t) p]->getValue();
        ons[(size_t) s] = slotOnObjs[(size_t) s]->getValue();
        markSlotReady (s, false);
    }
    for (int s = 0; s < kNumSlots; ++s) taken[(size_t) s] = chain.takeBlock (s);

    std::vector<int> order;
    for (int s = 0; s < kNumSlots; ++s) order.push_back (s);
    order.erase (order.begin() + from);
    order.insert (order.begin() + to, from);

    std::array<std::unique_ptr<Block>, kNumSlots> blocks;
    for (int i = 0; i < kNumSlots; ++i)
    {
        const int src = order[(size_t) i];
        slotTypes[(size_t) i] = types[(size_t) src];
        slotTypeAtomic[(size_t) i].store ((int) types[(size_t) src]);
        for (int p = 0; p < kParamsPerSlot; ++p) slotParamObjs[(size_t) i][(size_t) p]->setValueNotifyingHost (norms[(size_t) src][(size_t) p]);
        slotOnObjs[(size_t) i]->setValueNotifyingHost (ons[(size_t) src]);
        blocks[(size_t) i] = std::move (taken[(size_t) src]);
    }
    chain.setAll (std::move (blocks), false);
    for (int s = 0; s < kNumSlots; ++s) markSlotReady (s, true);
    presetDirty = true;
    sendChangeMessage();
}

void TitanProcessor::swapSlots (int a, int b)
{
    if (a == b) return;
    const int lo = juce::jmin (a, b), hi = juce::jmax (a, b);
    moveSlot (lo, hi);
    if (hi - lo > 1) moveSlot (hi - 1, lo);
}

bool TitanProcessor::loadSlotFile (int slot, const juce::File& f, juce::String& error)
{
    auto t = slotTypes[(size_t) slot];
    if (t == BlockType::NamPedal || t == BlockType::NamAmp || t == BlockType::NamCab)
    {
        auto nb = std::make_unique<NamBlock> (t);
        if (chain.isPrepared()) nb->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
        if (! nb->loadModel (f, error)) return false;
        chain.setBlock (slot, std::move (nb));
        presetDirty = true;
        sendChangeMessage();
        return true;
    }
    if (t == BlockType::NamSet)
    {
        auto sb = std::make_unique<NamSetBlock>();
        if (chain.isPrepared()) sb->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
        if (! sb->loadSet (f, error)) return false;
        chain.setBlock (slot, std::move (sb));
        presetDirty = true;
        sendChangeMessage();
        return true;
    }
    if (t == BlockType::Plugin)
    {
        auto pb = std::make_unique<PluginHostBlock> (&formatManager);
        if (chain.isPrepared()) pb->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
        if (! pb->loadPlugin (f, error)) return false;
        closePluginWindowOf (chain.getBlock (slot));
        chain.setBlock (slot, std::move (pb));
        presetDirty = true;
        sendChangeMessage();
        return true;
    }
    if (t == BlockType::Custom)
    {
        auto cb = std::make_unique<CustomBlock>();
        if (chain.isPrepared()) cb->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
        if (! cb->loadEffect (f, error)) return false;
        // Regler auf die Standardwerte des Effekts setzen
        const auto& d = cb->getDef();
        for (size_t i = 0; i < d.params.size(); ++i)
            slotParamObjs[(size_t) slot][i]->setValueNotifyingHost (d.params[i].spec.toNorm (d.params[i].spec.def));
        chain.setBlock (slot, std::move (cb));
        presetDirty = true;
        sendChangeMessage();
        return true;
    }
    error = "Dieser Block laedt keine Dateien";
    return false;
}

bool TitanProcessor::loadSlotIr (int slot, int box, const juce::File& f, juce::String& error)
{
    auto* ib = dynamic_cast<IrLoaderBlock*> (chain.getBlock (slot));
    if (ib == nullptr) { error = "Kein IR-Loader in diesem Block"; return false; }
    if (! ib->getBank().loadIR (box, f, error)) return false;
    presetDirty = true;
    sendChangeMessage();
    return true;
}

void TitanProcessor::clearSlotIr (int slot, int box)
{
    if (auto* ib = dynamic_cast<IrLoaderBlock*> (chain.getBlock (slot))) { ib->getBank().clearIR (box); presetDirty = true; sendChangeMessage(); }
}

juce::File TitanProcessor::getPluginListFile() const { return presets.getUserFolder().getChildFile ("plugins.xml"); }

void TitanProcessor::saveKnownPlugins()
{
    if (auto xml = knownPlugins.createXml()) xml->writeTo (getPluginListFile());
}

juce::Array<juce::PluginDescription> TitanProcessor::getEffectPlugins() const
{
    juce::Array<juce::PluginDescription> out;
    for (const auto& d : knownPlugins.getTypes())
        if (! d.isInstrument && d.name != JucePlugin_Name) out.add (d);
    std::sort (out.begin(), out.end(), [] (const juce::PluginDescription& a, const juce::PluginDescription& b)
               { return a.name.compareIgnoreCase (b.name) < 0; });
    return out;
}

bool TitanProcessor::loadSlotPlugin (int slot, const juce::PluginDescription& d, juce::String& error)
{
    if (slotTypes[(size_t) slot] != BlockType::Plugin) { error = "Kein Plugin-Block"; return false; }
    auto pb = std::make_unique<PluginHostBlock> (&formatManager);
    if (chain.isPrepared()) pb->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
    if (! pb->loadFromDescription (d, error)) return false;
    closePluginWindowOf (chain.getBlock (slot));
    chain.setBlock (slot, std::move (pb));
    presetDirty = true;
    sendChangeMessage();
    return true;
}

void TitanProcessor::setSlotOn (int slot, bool on)
{
    slotOnObjs[(size_t) slot]->setValueNotifyingHost (on ? 1.0f : 0.0f);
    presetDirty = true;
}

bool TitanProcessor::isSlotOn (int slot) const { return slotOnObjs[(size_t) slot]->getValue() >= 0.5f; }

// ============================================================================ Presets
juce::ValueTree TitanProcessor::getSlotTree (int s) const
{
    const auto type = slotTypes[(size_t) s];
    if (type == BlockType::None) return {};
    const auto& info = BlockRegistry::get().info (type);
    juce::ValueTree st ("Slot");
    st.setProperty ("index", s, nullptr);
    st.setProperty ("type", info.id, nullptr);
    st.setProperty ("on", isSlotOn (s), nullptr);
    for (size_t p = 0; p < info.params.size(); ++p)
    {
        juce::ValueTree pv ("P");
        pv.setProperty ("k", info.params[p].key, nullptr);
        pv.setProperty ("v", info.params[p].toReal (slotParamObjs[(size_t) s][p]->getValue()), nullptr);
        st.appendChild (pv, nullptr);
    }
    if (auto* b = chain.getBlock (s))
    {
        juce::ValueTree ex ("Extra");
        b->saveExtra (ex);
        if (ex.getNumProperties() > 0) st.appendChild (ex, nullptr);
    }
    return st;
}

void TitanProcessor::setSlotFromTree (int slot, const juce::ValueTree& st)
{
    if (! st.isValid() || slot < 0 || slot >= kNumSlots) return;
    const auto* info = BlockRegistry::get().findById (st.getProperty ("type").toString());
    if (info == nullptr) return;
    std::map<juce::String, float> values;
    for (auto p : st)
        if (p.hasType ("P")) values[p.getProperty ("k").toString()] = (float) p.getProperty ("v");
    markSlotReady (slot, false);
    auto b = createBlock (info->type, factoryCtx);
    if (b && chain.isPrepared()) b->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
    auto ex = st.getChildWithName ("Extra");
    if (ex.isValid() && b) b->loadExtra (ex);
    slotTypes[(size_t) slot] = info->type;
    slotTypeAtomic[(size_t) slot].store ((int) info->type);
    applySlotValues (slot, info->type, values, (bool) st.getProperty ("on", true));
    chain.setBlock (slot, std::move (b));
    markSlotReady (slot, true);
    presetDirty = true;
    sendChangeMessage();
}

juce::ValueTree TitanProcessor::createPresetTree (const juce::String& name) const
{
    juce::ValueTree t ("DTMPreset");
    t.setProperty ("name", name, nullptr);
    t.setProperty ("version", 1, nullptr);
    juce::ValueTree g ("Global");
    g.setProperty ("ingain", inGainP->load(), nullptr);
    g.setProperty ("outgain", outGainP->load(), nullptr);
    t.appendChild (g, nullptr);
    for (int s = 0; s < kNumSlots; ++s)
    {
        auto st = getSlotTree (s);
        if (st.isValid()) t.appendChild (st, nullptr);
    }
    t.appendChild (createSplitTree(), nullptr);
    return t;
}

juce::ValueTree TitanProcessor::createSplitTree() const
{
    juce::ValueTree t ("Split");
    t.appendChild (split->saveFiles(), nullptr);
    for (const auto& d : splitParamDefs())
        if (auto* p = apvts.getParameter (d.id))
        {
            juce::ValueTree pv ("P");
            pv.setProperty ("id", d.id, nullptr);
            pv.setProperty ("v", p->getValue(), nullptr);
            t.appendChild (pv, nullptr);
        }
    return t;
}

void TitanProcessor::applySplitTree (const juce::ValueTree& t)
{
    // Ohne Split-Knoten (aeltere Presets): Split-Rack aus, alles auf Standard
    std::map<juce::String, float> values;
    for (auto c : t)
        if (c.hasType ("P")) values[c.getProperty ("id").toString()] = (float) c.getProperty ("v");
    for (const auto& d : splitParamDefs())
        if (auto* p = apvts.getParameter (d.id))
        {
            const auto it = values.find (d.id);
            float v = d.spec.type == PType::Bool ? (d.spec.def >= 0.5f ? 1.0f : 0.0f) : d.spec.toNorm (d.spec.def);
            if (it != values.end()) v = it->second;
            else if (! t.isValid() && d.id == "sp_on") v = 0.0f;
            p->setValueNotifyingHost (v);
        }
    split->loadFiles (t.getChildWithName ("SplitFiles"));
}

bool TitanProcessor::loadSplitNam (int lane, const juce::File& f, juce::String& error)
{
    if (! split->loadNam (lane, f, error)) return false;
    // Full-Rig-Modell enthaelt schon eine Box: IR-Loader der Spur ausschalten (sonst doppelte Box)
    if (auto* nb = split->getNam (lane))
        if (nb->isFullRig())
        {
            if (auto* p = apvts.getParameter (splitLaneId (lane, "iron"))) p->setValueNotifyingHost (0.0f);
            nb->setNote (juce::String::fromUTF8 ("Full Rig: IR-Loader dieser Spur aus"));
        }
    presetDirty = true;
    sendChangeMessage();
    return true;
}

void TitanProcessor::clearSplitNam (int lane) { split->clearNam (lane); presetDirty = true; sendChangeMessage(); }

bool TitanProcessor::loadSplitIr (int lane, int slot, const juce::File& f, juce::String& error)
{
    if (! split->getIr (lane).loadIR (slot, f, error)) return false;
    presetDirty = true;
    sendChangeMessage();
    return true;
}

void TitanProcessor::reloadIrs()
{
    for (int s = 0; s < kNumSlots; ++s)
        if (auto* ib = dynamic_cast<IrLoaderBlock*> (chain.getBlock (s))) ib->getBank().reloadAll();
    for (int l = 0; l < SplitRack::kLanes; ++l) split->getIr (l).reloadAll();
    if (channelB != nullptr) channelB->reloadIrs();
}

void TitanProcessor::clearSplitIr (int lane, int slot) { split->getIr (lane).clearIR (slot); presetDirty = true; sendChangeMessage(); }

void TitanProcessor::startCapture (double seconds, bool rawStereo)
{
    if (capActive.exchange (false)) juce::Thread::sleep (60);
    capBuf.setSize (2, juce::jmax (1, (int) (seconds * currentRate)), false, true, false);
    capBuf.clear();
    capRaw = rawStereo;
    capRate = currentRate;
    capPos.store (0);
    capActive.store (true);
}

juce::AudioBuffer<float> TitanProcessor::getCapture() const
{
    const int n = capPos.load (std::memory_order_acquire);
    juce::AudioBuffer<float> b (2, juce::jmax (0, n));
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, capBuf, c, 0, n);
    return b;
}

void TitanProcessor::applyPresetTree (const juce::ValueTree& t)
{
    if (! t.isValid()) return;
    muteHoldSamples.store ((int) (0.08 * currentRate));

    std::array<std::unique_ptr<Block>, kNumSlots> blocks;
    for (int s = 0; s < kNumSlots; ++s) markSlotReady (s, false);

    std::array<juce::ValueTree, kNumSlots> slotTrees;
    for (auto c : t)
        if (c.hasType ("Slot"))
        {
            const int idx = (int) c.getProperty ("index", -1);
            if (idx >= 0 && idx < kNumSlots) slotTrees[(size_t) idx] = c;
        }

    for (int s = 0; s < kNumSlots; ++s)
    {
        auto& st = slotTrees[(size_t) s];
        BlockType type = BlockType::None;
        std::map<juce::String, float> values;
        bool on = true;
        if (st.isValid())
        {
            if (auto* info = BlockRegistry::get().findById (st.getProperty ("type").toString())) type = info->type;
            on = (bool) st.getProperty ("on", true);
            for (auto p : st)
                if (p.hasType ("P")) values[p.getProperty ("k").toString()] = (float) p.getProperty ("v");
        }
        slotTypes[(size_t) s] = type;
        slotTypeAtomic[(size_t) s].store ((int) type);
        applySlotValues (s, type, values, on);
        if (type != BlockType::None)
        {
            blocks[(size_t) s] = createBlock (type, factoryCtx);
            if (blocks[(size_t) s] && chain.isPrepared()) blocks[(size_t) s]->prepareIfNeeded (chain.getSampleRate(), chain.getMaxBlock());
            auto ex = st.getChildWithName ("Extra");
            if (ex.isValid() && blocks[(size_t) s]) blocks[(size_t) s]->loadExtra (ex);
        }
    }
    chain.setAll (std::move (blocks), false);
    for (int s = 0; s < kNumSlots; ++s) markSlotReady (s, true);
    applySplitTree (t.getChildWithName ("Split"));

    auto g = t.getChildWithName ("Global");
    if (g.isValid())
    {
        if (auto* p = apvts.getParameter ("ingain")) p->setValueNotifyingHost (p->convertTo0to1 ((float) g.getProperty ("ingain", 0.0f)));
        if (auto* p = apvts.getParameter ("outgain")) p->setValueNotifyingHost (p->convertTo0to1 ((float) g.getProperty ("outgain", 0.0f)));
    }
    currentPresetName = t.getProperty ("name", "Preset").toString();
    presetDirty = false;
    sendChangeMessage();
}

void TitanProcessor::loadPreset (int index)
{
    if (index < 0 || index >= presets.size()) return;
    auto t = presets.load (index);
    if (! t.isValid()) return;
    currentPreset = index;
    applyPresetTree (t);
    updateHostDisplay();
}

bool TitanProcessor::saveUserPreset (const juce::String& name)
{
    const bool ok = presets.saveUser (name, createPresetTree (name));
    if (ok)
    {
        currentPresetName = name;
        currentPreset = juce::jmax (0, presets.indexOfName (name));
        presetDirty = false;
        sendChangeMessage();
    }
    return ok;
}

void TitanProcessor::updateHostDisplay()
{
    juce::AudioProcessor::updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
}

// ============================================================================ Zustand
void TitanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("DTMTitanState");
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("presetIndex", currentPreset, nullptr);
    root.setProperty ("dirty", presetDirty, nullptr);
    root.appendChild (createPresetTree (currentPresetName), nullptr);
    root.appendChild (apvts.copyState(), nullptr);
    root.appendChild (midiMapper.save(), nullptr);
    {
        juce::ValueTree pz ("DTMPlatzSpeicher");
        for (int t = 0; t < TrackRecorder::kTracks; ++t)
        {
            const auto& e = platzStore[(size_t) t];
            if (! e.has) continue;
            juce::ValueTree c ("Kurve");
            c.setProperty ("track", t, nullptr);
            c.setProperty ("name", e.name, nullptr);
            c.setProperty ("trim", e.trim, nullptr);
            juce::StringArray s;
            for (auto x : e.curve) s.add (juce::String (x, 2));
            c.setProperty ("curve", s.joinIntoString (" "), nullptr);
            pz.appendChild (c, nullptr);
        }
        pz.setProperty ("assignA", platzAssign[0], nullptr);
        pz.setProperty ("assignB", platzAssign[1], nullptr);
        root.appendChild (pz, nullptr);
    }
    root.setProperty ("AutoTone", autoTone.toString(), nullptr);
    if (channelB != nullptr)
    {
        juce::MemoryBlock mb;
        channelB->getStateInformation (mb);
        root.setProperty ("ChannelB", mb.toBase64Encoding(), nullptr);
    }
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, destData);
}

void TitanProcessor::restoreFromTree (const juce::ValueTree& root, bool)
{
    auto preset = root.getChildWithName ("DTMPreset");
    if (preset.isValid()) applyPresetTree (preset);
    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid())
    {
        // exakte Parameterwerte (normiert) wiederherstellen
        for (auto c : params)
        {
            const auto id = c.getProperty ("id").toString();
            if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) c.getProperty ("value")));
        }
    }
    midiMapper.load (root.getChildWithName ("Midi"));
    if (root.hasProperty ("AutoTone")) autoTone.fromString (root.getProperty ("AutoTone").toString());
    if (channelB != nullptr && root.hasProperty ("ChannelB"))
    {
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (root.getProperty ("ChannelB").toString()) && mb.getSize() > 0)
            channelB->setStateInformation (mb.getData(), mb.getSize());
    }
    currentPreset = juce::jlimit (0, juce::jmax (0, presets.size() - 1), (int) root.getProperty ("presetIndex", 0));
    presetDirty = (bool) root.getProperty ("dirty", false);
    sendChangeMessage();
}

void TitanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("DTMTitanState")) return;
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr && ! juce::MessageManager::existsAndIsCurrentThread())
    {
        juce::MessageManager::callAsync ([this, root] { restoreFromTree (root, false); restorePlatz (root); });
        return;
    }
    restoreFromTree (root, false);
    restorePlatz (root);
}

// ============================================================================ Message-Thread
void TitanProcessor::timerCallback()
{
    if (! isB && autoTone.consumeDone())
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, juce::String::fromUTF8 ("Auto-Klang"),
            juce::String::fromUTF8 ("Fertig: Der Klang wurde an eine CD-ähnliche Kurve angepasst (max. ±6 dB). Im Menü Werkzeuge → Auto-Klang kannst du ihn aus- und einschalten oder neu messen."));
    chain.messageThreadTick();
    split->messageThreadTick();
    platzA.messageThreadTick();
    platzB.messageThreadTick();
    midiMapper.flushToParameters();
    const int prog = midiMapper.pendingProgram.exchange (-1);
    if (prog >= 0 && prog < presets.size()) loadPreset (prog);
}

void TitanProcessor::handleAsyncUpdate() {}

juce::AudioProcessorEditor* TitanProcessor::createEditor()
{
    return new TitanEditor (*this);
}
} // namespace dtm

// Einstiegspunkt fuer die Plugin-Wrapper
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new dtm::TitanProcessor();
}

namespace dtm
{
// ============================================================================ Platz-Weiche
void TitanProcessor::initMatchEq (MatchEQBlock& b)
{
    float norm[kParamsPerSlot] {};
    const auto& bi = b.getInfo();
    for (size_t i = 0; i < bi.params.size(); ++i) norm[i] = bi.params[i].toNorm (bi.params[i].def);
    b.update (norm, BlockContext{});
}

void TitanProcessor::setPlatzEntry (int track, const std::vector<float>& curve, float trimDb, const juce::String& name)
{
    if (track < 0 || track >= TrackRecorder::kTracks) return;
    auto& e = platzStore[(size_t) track];
    e.has = true;
    e.curve = curve;
    e.trim = trimDb;
    e.name = name;
    for (int input = 0; input < 2; ++input)
        if (platzAssign[(size_t) input] == track) assignPlatzInput (input, track);   // laufende Zuordnung gleich aktualisieren
}

void TitanProcessor::assignPlatzInput (int input, int track)
{
    if (input < 0 || input > 1) return;
    platzAssign[(size_t) input] = track;
    auto& b = input == 0 ? platzA : platzB;
    auto& g = input == 0 ? platzGainA : platzGainB;
    if (track < 0 || track >= TrackRecorder::kTracks || ! platzStore[(size_t) track].has)
    {
        g.store (1.0f);
        return;
    }
    const auto& e = platzStore[(size_t) track];
    b.setCurve (e.curve, "Platz " + juce::String (input == 0 ? "A" : "B") + " (" + e.name + ")");
    b.messageThreadTick();
    g.store (juce::Decibels::decibelsToGain (e.trim));
}

void TitanProcessor::restorePlatz (const juce::ValueTree& root)
{
    auto pz = root.getChildWithName ("DTMPlatzSpeicher");
    if (! pz.isValid()) return;
    for (int i = 0; i < pz.getNumChildren(); ++i)
    {
        auto c = pz.getChild (i);
        const int t = (int) c.getProperty ("track", -1);
        if (t < 0 || t >= TrackRecorder::kTracks) continue;
        std::vector<float> curve;
        for (auto tok : juce::StringArray::fromTokens (c.getProperty ("curve").toString(), " ", ""))
            curve.push_back (tok.getFloatValue());
        setPlatzEntry (t, curve, (float) c.getProperty ("trim", 0.0), c.getProperty ("name").toString());
    }
    assignPlatzInput (0, (int) pz.getProperty ("assignA", -1));
    assignPlatzInput (1, (int) pz.getProperty ("assignB", -1));
}
} // namespace dtm
