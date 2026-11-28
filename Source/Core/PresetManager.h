#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace dtm
{
std::vector<juce::ValueTree> makeFactoryPresets();

struct PresetInfo
{
    juce::String name;
    bool factory = false;
    juce::File file;
    int factoryIndex = -1;
};

class PresetManager
{
public:
    PresetManager();
    void refresh();
    const std::vector<PresetInfo>& list() const { return presets; }
    int size() const { return (int) presets.size(); }
    juce::File getUserFolder() const;
    juce::File getUserIRFolder() const;
    juce::File getUserNamFolder() const;
    juce::File getUserEffectFolder() const;   // eigene Effekte (.dtmeff); legt beim ersten Mal Beispiele an
    bool saveUser (const juce::String& name, const juce::ValueTree& preset);
    bool deleteUser (int index);
    juce::ValueTree load (int index) const;
    int indexOfName (const juce::String& name) const;

private:
    std::vector<juce::ValueTree> factory;
    std::vector<PresetInfo> presets;
};
} // namespace dtm
