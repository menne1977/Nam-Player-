#pragma once
#include <juce_core/juce_core.h>

namespace dtm
{
// Nachbardatei im selben Ordner (alphabetisch, mit Umlauf). dir = -1 zurueck, +1 weiter.
// Gibt File() zurueck, wenn der Ordner keine passende Datei hat.
inline juce::File stepFile (const juce::File& current, const juce::File& fallbackFolder, const juce::String& patterns, int dir)
{
    const auto folder = current.existsAsFile() ? current.getParentDirectory() : fallbackFolder;
    auto files = folder.findChildFiles (juce::File::findFiles, false, patterns);
    files.sort();
    if (files.isEmpty()) return {};
    const int cur = files.indexOf (current);
    const int next = cur < 0 ? (dir > 0 ? 0 : files.size() - 1) : (cur + dir + files.size()) % files.size();
    return files[next];
}
}
