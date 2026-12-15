#include "PluginManagerWindow.h"
#include "../PluginProcessor.h"

namespace dtm
{
namespace { juce::Component::SafePointer<PluginManagerWindow> instanceWin; }

PluginManagerWindow::PluginManagerWindow (TitanProcessor& p)
    : juce::DocumentWindow (juce::String::fromUTF8 ("NAM Player – VST-Erweiterung (Plugins suchen)"), juce::Colour (0xff1b1d22), juce::DocumentWindow::closeButton),
      proc (p)
{
    const auto pedal = proc.getPresets().getUserFolder().getChildFile ("plugin-scan-absturz.txt");
    auto* list = new juce::PluginListComponent (proc.getFormatManager(), proc.getKnownPlugins(), pedal, nullptr, true);
    list->setSize (760, 520);
    setContentOwned (list, true);
    setUsingNativeTitleBar (true);
    setResizable (true, false);
    proc.getKnownPlugins().addChangeListener (this);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);
    toFront (true);
}

PluginManagerWindow::~PluginManagerWindow()
{
    proc.getKnownPlugins().removeChangeListener (this);
    proc.saveKnownPlugins();
}

void PluginManagerWindow::changeListenerCallback (juce::ChangeBroadcaster*) { proc.saveKnownPlugins(); }

void PluginManagerWindow::closeButtonPressed() { delete this; }

void PluginManagerWindow::closeIfOpen()
{
    if (instanceWin != nullptr) delete instanceWin.getComponent();
}

void PluginManagerWindow::show (TitanProcessor& p)
{
    if (instanceWin != nullptr) { instanceWin->toFront (true); return; }
    instanceWin = new PluginManagerWindow (p);
}
}
