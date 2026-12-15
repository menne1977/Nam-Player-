#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
class TitanProcessor;

// VST-Erweiterung: Fenster zum Suchen der installierten VST3-(und AU-)Plugins.
// Gefundene Effekte erscheinen danach im Plugin-Block unter "Plugin laden" und mit < > durchschaltbar.
class PluginManagerWindow : public juce::DocumentWindow, private juce::ChangeListener
{
public:
    explicit PluginManagerWindow (TitanProcessor& p);
    ~PluginManagerWindow() override;
    void closeButtonPressed() override;
    static void show (TitanProcessor& p);   // einmaliges Fenster
    static void closeIfOpen();              // beim Schliessen des Editors

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    TitanProcessor& proc;
};
}
