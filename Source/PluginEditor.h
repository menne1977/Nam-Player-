#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/ChainView.h"
#include "UI/BlockEditor.h"
#include "UI/SplitPanel.h"
#include "UI/SplashScreen.h"
#include "UI/HeaderBar.h"
#include "UI/Overlays.h"
#include "UI/BackingWindow.h"
#include "UI/TracksWindow.h"

namespace dtm
{
class TitanEditor : public juce::AudioProcessorEditor,
                    public juce::DragAndDropContainer,
                    private juce::ChangeListener,
                    private juce::Timer
{
public:
    explicit TitanEditor (TitanProcessor& p);
    ~TitanEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designW = 1280, designH = 920;
    void testShow (int slot, const juce::String& overlay)
    {
        selectSlot (slot);
        if (overlay == "tuner") { proc.globalParam ("tuner")->setValueNotifyingHost (1.0f); tunerOverlay.setVisible (true); }
        if (overlay == "midi") { midiOverlay.refreshList(); midiOverlay.setVisible (true); }
        if (overlay == "save") saveOverlay.show();
        if (overlay == "metronome") metronomeOverlay.setVisible (true);
        if (overlay == "calib") calibrationOverlay.setVisible (true);
    }

    void refreshColoursForTest() { refreshColours(); }
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void selectSlot (int s);

    TitanProcessor& proc;
    juce::SharedResourcePointer<TitanLookAndFeel> lnf;
    juce::Component root;
    HeaderBar header;
    ChainView chain;
    BlockEditor blockEditor;
    SplitView splitPanel;
    juce::TextButton t3kButton { "TONE3000" };
    juce::TextButton viewButton { juce::String::fromUTF8 ("ANSICHT  ·  FARBEN  ▾") };
    NamSplash splash;
    void showViewMenu();
    void applyScale (double s);
    double screenFitScale() const;
    bool startingUp = false;
    void refreshColours();
    juce::TextButton tabBlock { "BLOCK-EDITOR" }, tabSplit { "SPLIT-RACK  (3x NAM)" };
    void showTab (int tab);
    int currentTab = 0;
    juce::uint32 shownColours[4] { Theme::accent.getARGB(), Theme::laneA.getARGB(), Theme::laneB.getARGB(), Theme::laneC.getARGB() };
    TunerOverlay tunerOverlay;
    MidiOverlay midiOverlay;
    MetronomeOverlay metronomeOverlay;
    CalibrationOverlay calibrationOverlay;
    SaveOverlay saveOverlay;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    std::unique_ptr<BackingWindow> backingWindow;
    std::unique_ptr<TracksWindow> tracksWindow;
    int learnShown = -1;
};
} // namespace dtm
