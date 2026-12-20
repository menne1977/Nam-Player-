#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace dtm
{
// Rig-Profil (.dtmrig): ein Preset (Amp, Box, Effekte, Einstellungen) als EINE Datei.
// Die benutzten Modelle (.nam), Boxen (.wav) und eigenen Effekte werden mit eingepackt,
// damit das Profil auch auf einem anderen Rechner ohne die Originaldateien klingt.
namespace RigBundle
{
inline bool isFileKey (const juce::String& k)
{
    if (k == "namFile" || k == "nam" || k == "effFile" || k == "setFile") return true;
    return k.startsWith ("ir") && k.length() > 2 && k.substring (2).containsOnly ("0123456789");
}

inline juce::File rigsFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Rigs");
    f.createDirectory();
    return f;
}

inline juce::String safeName (juce::String s)
{
    s = s.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ._-").trim();
    return s.isEmpty() ? juce::String ("Rig") : s;
}

// ------------------------------------------------------------------ Speichern
inline void packRec (juce::ValueTree t, juce::ValueTree& files, juce::StringArray& seen, int& packed, int& missing)
{
    for (int i = 0; i < t.getNumProperties(); ++i)
    {
        const auto key = t.getPropertyName (i);
        if (! isFileKey (key.toString())) continue;
        const auto path = t.getProperty (key).toString();
        if (path.isEmpty()) continue;
        juce::File f (path);
        if (! f.existsAsFile()) { ++missing; continue; }
        int id = seen.indexOf (path);
        if (id < 0)
        {
            juce::MemoryBlock mb;
            if (! f.loadFileAsData (mb)) { ++missing; continue; }
            id = seen.size();
            seen.add (path);
            juce::ValueTree d ("Datei");
            d.setProperty ("id", id, nullptr);
            d.setProperty ("name", f.getFileName(), nullptr);
            d.setProperty ("data", juce::var (mb), nullptr);
            files.appendChild (d, nullptr);
            ++packed;
        }
        t.setProperty (key, "@rig:" + juce::String (id), nullptr);
    }
    for (auto c : t) packRec (c, files, seen, packed, missing);
}

inline bool save (const juce::ValueTree& preset, const juce::String& name, const juce::File& out, juce::String& info)
{
    auto copy = preset.createCopy();
    copy.setProperty ("name", name, nullptr);
    juce::ValueTree files ("Dateien");
    juce::StringArray seen;
    int packed = 0, missing = 0;
    packRec (copy, files, seen, packed, missing);
    copy.appendChild (files, nullptr);

    out.deleteFile();
    juce::FileOutputStream os (out);
    if (! os.openedOk()) { info = juce::String::fromUTF8 ("Datei kann nicht geschrieben werden"); return false; }
    os.writeText ("DTMRIG1", false, false, nullptr);
    copy.writeToStream (os);
    os.flush();
    info = juce::String (packed) + juce::String::fromUTF8 (" Datei(en) eingepackt");
    if (missing > 0) info += ", " + juce::String (missing) + juce::String::fromUTF8 (" fehlten (nicht mitgespeichert)");
    return true;
}

// ------------------------------------------------------------------ Laden
inline void unpackRec (juce::ValueTree t, const juce::StringArray& paths)
{
    for (int i = 0; i < t.getNumProperties(); ++i)
    {
        const auto key = t.getPropertyName (i);
        const auto v = t.getProperty (key).toString();
        if (isFileKey (key.toString()) && v.startsWith ("@rig:"))
        {
            const int id = v.fromFirstOccurrenceOf (":", false, false).getIntValue();
            t.setProperty (key, juce::isPositiveAndBelow (id, paths.size()) ? paths[id] : juce::String(), nullptr);
        }
    }
    for (auto c : t) unpackRec (c, paths);
}

inline bool load (const juce::File& in, juce::ValueTree& preset, juce::String& error)
{
    juce::FileInputStream is (in);
    if (! is.openedOk()) { error = juce::String::fromUTF8 ("Datei nicht lesbar"); return false; }
    char head[7] = {};
    if (is.read (head, 7) != 7 || juce::String (head, 7) != "DTMRIG1") { error = juce::String::fromUTF8 ("Das ist kein Rig-Profil (.dtmrig)"); return false; }
    auto t = juce::ValueTree::readFromStream (is);
    if (! t.isValid() || ! t.hasType ("DTMPreset")) { error = juce::String::fromUTF8 ("Rig-Profil ist beschädigt"); return false; }

    auto dir = rigsFolder().getChildFile (safeName (in.getFileNameWithoutExtension()));
    dir.createDirectory();
    juce::StringArray paths;
    auto files = t.getChildWithName ("Dateien");
    for (auto d : files)
    {
        const int id = (int) d.getProperty ("id");
        while (paths.size() <= id) paths.add ({});
        auto target = dir.getChildFile (safeName (d.getProperty ("name").toString()));
        if (auto* mb = d.getProperty ("data").getBinaryData())
        {
            if (! target.existsAsFile() || target.getSize() != (juce::int64) mb->getSize())
                target.replaceWithData (mb->getData(), mb->getSize());
            paths.set (id, target.getFullPathName());
        }
    }
    t.removeChild (files, nullptr);
    unpackRec (t, paths);
    preset = t;
    return true;
}
} // namespace RigBundle
} // namespace dtm
