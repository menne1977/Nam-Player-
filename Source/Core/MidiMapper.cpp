#include "MidiMapper.h"

namespace dtm
{
MidiMapper::MidiMapper()
{
    for (auto& c : ccToParam) c.store (-1);
    for (auto& t : toggleMode) t.store (false);
    for (auto& v : pendingValue) v.store (0.0f);
    for (auto& f : pendingFlag) f.store (false);
}

void MidiMapper::setParameters (const juce::Array<juce::AudioProcessorParameter*>& p) { parameters = p; }

void MidiMapper::process (const juce::MidiBuffer& midi) noexcept
{
    const int ch = channel.load();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (ch > 0 && m.getChannel() != ch) continue;

        if (m.isProgramChange())
        {
            lastProgram.store (m.getProgramChangeNumber());
            activityStamp.store (juce::Time::getMillisecondCounter());
            if (programChangeEnabled.load())
                pendingProgram.store (juce::jmax (0, m.getProgramChangeNumber() - programOffset.load()));
            continue;
        }
        if (! m.isController()) continue;

        const int cc = m.getControllerNumber(), val = m.getControllerValue();
        lastCC.store (cc); lastValue.store (val);
        activityStamp.store (juce::Time::getMillisecondCounter());

        const int learn = learnParam.load();
        if (learn >= 0)
        {
            // vorhandene Zuordnung dieses Parameters entfernen
            for (auto& c : ccToParam) if (c.load() == learn) c.store (-1);
            ccToParam[(size_t) cc].store (learn);
            auto* p = learn < parameters.size() ? parameters[learn] : nullptr;
            toggleMode[(size_t) cc].store (p != nullptr && p->isBoolean());
            learnParam.store (-1);
            lastCCValue[(size_t) cc] = val;
            continue;
        }

        const int pi = ccToParam[(size_t) cc].load();
        if (pi < 0 || pi >= parameters.size() || pi >= kMaxParams) { lastCCValue[(size_t) cc] = val; continue; }
        auto* p = parameters[pi];
        float v;
        if (toggleMode[(size_t) cc].load())
        {
            // Fussschalter: jeder Druck (Flanke >= 64) schaltet um
            const bool rising = val >= 64 && lastCCValue[(size_t) cc] < 64;
            lastCCValue[(size_t) cc] = val;
            if (! rising) continue;
            v = p->getValue() >= 0.5f ? 0.0f : 1.0f;
        }
        else
        {
            lastCCValue[(size_t) cc] = val;
            v = (float) val / 127.0f;
        }
        p->setValue (v); // sofort hoerbar
        pendingValue[(size_t) pi].store (v);
        pendingFlag[(size_t) pi].store (true);
    }
}

void MidiMapper::flushToParameters()
{
    const int n = juce::jmin (parameters.size(), kMaxParams);
    for (int i = 0; i < n; ++i)
        if (pendingFlag[(size_t) i].exchange (false))
            parameters[i]->setValueNotifyingHost (pendingValue[(size_t) i].load());
}

int MidiMapper::getCCForParam (int paramIndex) const
{
    for (int c = 0; c < 128; ++c)
        if (ccToParam[(size_t) c].load() == paramIndex) return c;
    return -1;
}

void MidiMapper::clearParam (int paramIndex)
{
    for (auto& c : ccToParam)
        if (c.load() == paramIndex) c.store (-1);
}

void MidiMapper::setMapping (int cc, int paramIndex, bool toggle)
{
    if (cc < 0 || cc > 127) return;
    ccToParam[(size_t) cc].store (paramIndex);
    toggleMode[(size_t) cc].store (toggle);
}

void MidiMapper::resetToDefaults (int exp1Index, int exp2Index)
{
    for (auto& c : ccToParam) c.store (-1);
    for (auto& t : toggleMode) t.store (false);
    setMapping (27, exp1Index, false); // FCB1010 Expression A
    setMapping (7, exp2Index, false);  // FCB1010 Expression B
}

std::vector<MidiMapper::Entry> MidiMapper::getMappings() const
{
    std::vector<Entry> e;
    for (int c = 0; c < 128; ++c)
        if (ccToParam[(size_t) c].load() >= 0)
            e.push_back ({ c, ccToParam[(size_t) c].load(), toggleMode[(size_t) c].load() });
    return e;
}

juce::ValueTree MidiMapper::save() const
{
    juce::ValueTree t ("Midi");
    t.setProperty ("pc", programChangeEnabled.load(), nullptr);
    t.setProperty ("channel", channel.load(), nullptr);
    t.setProperty ("pcOffset", programOffset.load(), nullptr);
    for (auto& e : getMappings())
    {
        juce::ValueTree m ("Map");
        m.setProperty ("cc", e.cc, nullptr);
        m.setProperty ("param", parameters[e.param] != nullptr ? dynamic_cast<juce::AudioProcessorParameterWithID*> (parameters[e.param])->paramID : juce::String(), nullptr);
        m.setProperty ("toggle", e.toggle, nullptr);
        t.appendChild (m, nullptr);
    }
    return t;
}

void MidiMapper::load (const juce::ValueTree& t)
{
    if (! t.isValid()) return;
    programChangeEnabled.store ((bool) t.getProperty ("pc", true));
    channel.store ((int) t.getProperty ("channel", 0));
    programOffset.store ((int) t.getProperty ("pcOffset", 0));
    for (auto& c : ccToParam) c.store (-1);
    for (auto m : t)
    {
        const auto id = m.getProperty ("param").toString();
        for (int i = 0; i < parameters.size(); ++i)
            if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameters[i]); p != nullptr && p->paramID == id)
            {
                setMapping ((int) m.getProperty ("cc"), i, (bool) m.getProperty ("toggle"));
                break;
            }
    }
}
} // namespace dtm
