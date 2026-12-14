#include "AirwindowsBlock.h"
#include "../Airwindows/audioeffectx.h"

#define AW_DECL(name) AudioEffect* aw_make_##name (void*);
#include "../Airwindows/gen/AirwindowsList.inc"
#undef AW_DECL

namespace dtm
{
const std::vector<AwEntry>& airwindowsEntries()
{
    static const std::vector<AwEntry> e = {
#include "../Airwindows/gen/AirwindowsEntries.inc"
    };
    return e;
}

juce::String airwindowsPrettyName (const juce::String& id)
{
    juce::String s = id;
    if (s.length() > 2 && s[0] == 'k' && juce::CharacterFunctions::isUpperCase (s[1])) s = s.substring (1);
    juce::String out;
    for (int i = 0; i < s.length(); ++i)
    {
        const auto c = s[i];
        if (i > 0 && juce::CharacterFunctions::isUpperCase (c) && ! juce::CharacterFunctions::isUpperCase (s[i - 1])) out << ' ';
        else if (i > 0 && juce::CharacterFunctions::isDigit (c) && ! juce::CharacterFunctions::isDigit (s[i - 1])) out << ' ';
        out << c;
    }
    return out;
}

AirwindowsBlock::AirwindowsBlock() : Block (BlockType::Airwindows) {}
AirwindowsBlock::~AirwindowsBlock() = default;

bool AirwindowsBlock::setEffect (int index)
{
    const auto& list = airwindowsEntries();
    if (index < 0 || index >= (int) list.size()) return false;
    auto* raw = list[(size_t) index].make (nullptr);
    if (raw == nullptr) return false;
    std::unique_ptr<AudioEffect> p (raw);
    p->setSampleRateValue (sr);
    auto* x = dynamic_cast<AudioEffectX*> (raw);
    nParams = juce::jmin (kParamsPerSlot, list[(size_t) index].numParams);
    names.clear();
    defaults.clear();
    for (int i = 0; i < nParams; ++i)
    {
        char buf[kVstMaxNameLen + 1] = {};
        if (x != nullptr) x->getParameterName (i, buf);
        names.push_back (juce::String (buf).trim().isEmpty() ? "Regler " + juce::String (i + 1) : juce::String (buf));
        defaults.push_back (p->getParameter (i));
    }
    // Hall und Delay stehen bei Airwindows ab Werk oft auf 100 % nass: dann fehlt das trockene Signal
    // und der Ton kommt erst nach der Vorverzoegerung des Halls -> wirkt wie Latenz. Darum hier 30 % nass.
    const juce::String grp (list[(size_t) index].group);
    if (grp.startsWith ("Hall") || grp == "Delay")
        for (int i = 0; i < nParams; ++i)
        {
            const auto nm = names[(size_t) i].toLowerCase();
            if ((nm.contains ("dry/wet") || nm.startsWith ("wet")) && defaults[(size_t) i] > 0.5f)
            {
                defaults[(size_t) i] = 0.3f;
                p->setParameter (i, 0.3f);
            }
        }
    fx = std::move (p);
    fxIndex = index;
    firstUpdate = true;
    return true;
}

bool AirwindowsBlock::setEffectById (const juce::String& id)
{
    const auto& list = airwindowsEntries();
    for (size_t i = 0; i < list.size(); ++i)
        if (id == list[i].id) return setEffect ((int) i);
    return false;
}

juce::String AirwindowsBlock::effectName() const
{
    return fxIndex >= 0 ? airwindowsPrettyName (airwindowsEntries()[(size_t) fxIndex].id) : juce::String();
}

void AirwindowsBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    if (fx) fx->setSampleRateValue (sampleRate);
}

void AirwindowsBlock::paramsChanged()
{
    if (! fx) return;
    for (int i = 0; i < nParams; ++i) fx->setParameter (i, juce::jlimit (0.0f, 1.0f, real[(size_t) i]));
}

void AirwindowsBlock::process (float* L, float* R, int n, bool& stereo) noexcept
{
    if (! fx) return;
    juce::ScopedNoDenormals nd;
    if (! stereo) std::memcpy (R, L, sizeof (float) * (size_t) n);
    float* io[2] = { L, R };
    fx->processReplacing (io, io, n);
    stereo = true;
}

void AirwindowsBlock::saveExtra (juce::ValueTree& t) const
{
    if (fxIndex >= 0) t.setProperty ("fx", juce::String (airwindowsEntries()[(size_t) fxIndex].id), nullptr);
}

void AirwindowsBlock::loadExtra (const juce::ValueTree& t) { setEffectById (t.getProperty ("fx").toString()); }

juce::String AirwindowsBlock::getStatusText() const
{
    return fx ? "Airwindows: " + effectName() : juce::String::fromUTF8 ("Kein Effekt gewählt");
}
} // namespace dtm
