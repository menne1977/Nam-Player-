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
#include "UI/IrPadOverlay.h"
#include "UI/BackingWindow.h"
#include "UI/TracksWindow.h"
#include "UI/Tips.h"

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
        if (overlay == "tuner") { act->globalParam ("tuner")->setValueNotifyingHost (1.0f); tunerOverlay->setVisible (true); }
        if (overlay == "midi") { midiOverlay->refreshList(); midiOverlay->setVisible (true); }
        if (overlay == "save") saveOverlay->show();
        if (overlay == "metronome") metronomeOverlay->setVisible (true);
        if (overlay == "calib") calibrationOverlay->setVisible (true);
        if (overlay.isEmpty()) { if (doubleBox != nullptr) doubleBox->setVisible (false); calibrationOverlay->setVisible (false); irPadOverlay->setVisible (false); showTab (0); }
        if (overlay == "irfeld") blockEditor->openIrPad();
        if (overlay == "split") showTab (1);
        if (overlay == "doppel") showDoublePanel();
        if (overlay == "dual") { mainProc.globalParam ("dual")->setValueNotifyingHost (1.0f); refreshDualButtons(); }
        if (overlay == "kanalb") { mainProc.globalParam ("dual")->setValueNotifyingHost (1.0f); refreshDualButtons(); showChannel (1); }
    }

    void refreshColoursForTest() { refreshColours(); }
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void selectSlot (int s);

    // Dual-Kanal: mainProc = Kanal A (Host-Prozessor), act = der Kanal, der gerade angezeigt/bearbeitet wird
    TitanProcessor& mainProc;
    TitanProcessor* act = nullptr;
    void attach (TitanProcessor& p);
    void showChannel (int ch);
    void refreshDualButtons();
    void showMixPanel();
    void showDoublePanel();
    juce::Component::SafePointer<juce::CallOutBox> doubleBox;
    void rigAction (int what);   // 60 speichern, 61 laden, 62 Ordner oeffnen
    std::unique_ptr<juce::FileChooser> rigChooser;
    std::unique_ptr<Tips::RaiseOnClick> raiseOnClick;
    juce::TextButton dualButton { "DUAL-KANAL" }, chanAButton { "KANAL A" }, chanBButton { "KANAL B" }, mixButton { juce::String::fromUTF8 ("CROSS / PEGEL  ▾") };
    juce::SharedResourcePointer<TitanLookAndFeel> lnf;
    juce::Component root;
    std::unique_ptr<HeaderBar> header;
    std::unique_ptr<ChainView> chain;
    std::unique_ptr<BlockEditor> blockEditor;
    std::unique_ptr<SplitView> splitPanel;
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
    std::unique_ptr<TunerOverlay> tunerOverlay;
    std::unique_ptr<MidiOverlay> midiOverlay;
    std::unique_ptr<MetronomeOverlay> metronomeOverlay;
    std::unique_ptr<CalibrationOverlay> calibrationOverlay;
    std::unique_ptr<SaveOverlay> saveOverlay;
    std::unique_ptr<IrPadOverlay> irPadOverlay;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    std::unique_ptr<BackingWindow> backingWindow;
    std::unique_ptr<TracksWindow> tracksWindow;
    int learnShown = -1;
};
} // namespace dtm
