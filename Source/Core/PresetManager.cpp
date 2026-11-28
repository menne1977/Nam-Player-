#include "BinaryData.h"
#include "PresetManager.h"

namespace dtm
{
PresetManager::PresetManager()
{
    factory = makeFactoryPresets();
    refresh();
}

juce::File PresetManager::getUserFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Presets");
    f.createDirectory();
    return f;
}

juce::File PresetManager::getUserIRFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("IRs");
    f.createDirectory();
    return f;
}

juce::File PresetManager::getUserEffectFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Effekte");
    f.createDirectory();
    // Beispiel-Effekte aus dem Programm in den Ordner legen. Jedes Beispiel nur EINMAL:
    // neue Beispiele aus Updates kommen dazu, selbst geloeschte kommen nicht wieder,
    // vorhandene (evtl. von dir geaenderte) Dateien werden nie ueberschrieben.
    auto marker = f.getChildFile (".beispiele");
    juce::StringArray delivered;
    if (marker.existsAsFile()) delivered.addLines (marker.loadFileAsString());
    else
        for (auto& e : f.findChildFiles (juce::File::findFiles, false, "*.dtmeff")) delivered.add (e.getFileName()); // aeltere Version
    bool changed = ! marker.existsAsFile();
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String fn (BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i]));
        if (! fn.endsWithIgnoreCase (".dtmeff") || delivered.contains (fn)) continue;
        int size = 0;
        if (auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
            if (! f.getChildFile (fn).existsAsFile())
                f.getChildFile (fn).replaceWithData (data, (size_t) size);
        delivered.add (fn);
        changed = true;
    }
    if (changed) marker.replaceWithText (delivered.joinIntoString ("\n"));
    return f;
}

juce::File PresetManager::getUserNamFolder() const
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("NAM");
    f.createDirectory();
    return f;
}

void PresetManager::refresh()
{
    presets.clear();
    for (size_t i = 0; i < factory.size(); ++i)
        presets.push_back ({ factory[i].getProperty ("name").toString(), true, {}, (int) i });
    auto files = getUserFolder().findChildFiles (juce::File::findFiles, false, "*.dtmpreset");
    files.sort();
    for (auto& f : files)
        presets.push_back ({ f.getFileNameWithoutExtension(), false, f, -1 });
}

bool PresetManager::saveUser (const juce::String& name, const juce::ValueTree& preset)
{
    auto safe = juce::File::createLegalFileName (name.trim());
    if (safe.isEmpty()) return false;
    auto t = preset.createCopy();
    t.setProperty ("name", name.trim(), nullptr);
    auto file = getUserFolder().getChildFile (safe + ".dtmpreset");
    std::unique_ptr<juce::XmlElement> xml (t.createXml());
    const bool ok = xml != nullptr && xml->writeTo (file);
    refresh();
    return ok;
}

bool PresetManager::deleteUser (int index)
{
    if (index < 0 || index >= size() || presets[(size_t) index].factory) return false;
    const bool ok = presets[(size_t) index].file.deleteFile();
    refresh();
    return ok;
}

juce::ValueTree PresetManager::load (int index) const
{
    if (index < 0 || index >= size()) return {};
    const auto& p = presets[(size_t) index];
    if (p.factory) return factory[(size_t) p.factoryIndex].createCopy();
    if (auto xml = juce::XmlDocument::parse (p.file))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.hasProperty ("name")) t.setProperty ("name", p.name, nullptr);
        return t;
    }
    return {};
}

int PresetManager::indexOfName (const juce::String& name) const
{
    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name == name) return (int) i;
    return -1;
}
} // namespace dtm
