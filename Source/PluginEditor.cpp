#include "PluginEditor.h"

namespace dtm
{
TitanEditor::TitanEditor (TitanProcessor& p)
    : AudioProcessorEditor (p), proc (p), header (p), chain (p), blockEditor (p), splitPanel (p),
      tunerOverlay (p), midiOverlay (p), metronomeOverlay (p), calibrationOverlay (p), saveOverlay (p)
{
    setLookAndFeel (&lnf.get());
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get()); // auch Standalone-Dialoge dunkel

    addAndMakeVisible (root);
    root.addAndMakeVisible (header);
    root.addAndMakeVisible (chain);
    root.addAndMakeVisible (blockEditor);
    root.addChildComponent (splitPanel);
    root.addAndMakeVisible (tabBlock);
    root.addAndMakeVisible (tabSplit);
    for (auto* b : { &tabBlock, &tabSplit }) { b->setClickingTogglesState (false); b->getProperties().set ("accent", (juce::int64) Theme::accent.getARGB()); }
    tabBlock.onClick = [this] { showTab (0); };
    tabSplit.onClick = [this] { showTab (1); };
    root.addChildComponent (tunerOverlay);
    root.addChildComponent (midiOverlay);
    root.addChildComponent (metronomeOverlay);
    root.addChildComponent (calibrationOverlay);
    root.addChildComponent (saveOverlay);
    tooltips = std::make_unique<juce::TooltipWindow> (this, 700);

    chain.onSelect = [this] (int s) { selectSlot (s); showTab (0); };
    blockEditor.onChanged = [this] { chain.refresh(); header.refresh(); };
    header.onPresetChanged = [this] { chain.refresh(); blockEditor.rebuild (true); };
    header.onSaveAs = [this] { saveOverlay.show(); };
    header.onBacking = [this]
    {
        if (backingWindow == nullptr) backingWindow = std::make_unique<BackingWindow> (proc);
        backingWindow->setVisible (true);
        backingWindow->toFront (true);
    };
    header.onMidi = [this] { midiOverlay.refreshList(); midiOverlay.setVisible (true); };
    tunerOverlay.onClose = [this]
    {
        if (auto* t = proc.globalParam ("tuner")) t->setValueNotifyingHost (0.0f);
        tunerOverlay.setVisible (false);
    };
    midiOverlay.onClose = [this] { midiOverlay.setVisible (false); };
    metronomeOverlay.onClose = [this] { metronomeOverlay.setVisible (false); };
    calibrationOverlay.onClose = [this] { calibrationOverlay.setVisible (false); };
    header.onTools = [this]
    {
        juce::PopupMenu m;
        m.addItem (1, juce::String::fromUTF8 ("Metronom (BPM, Klick, Tap-Tempo)"));
        m.addItem (2, juce::String::fromUTF8 ("Pegel einmessen (Interface)"));
        m.addItem (3, juce::String::fromUTF8 ("Spuren aufnehmen & Platz-Assistent (Gitarre + Bass)"));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&header).withMinimumWidth (300),
                         [this] (int r)
                         {
                             if (r == 1) { metronomeOverlay.setVisible (true); metronomeOverlay.toFront (false); }
                             if (r == 2) { calibrationOverlay.setVisible (true); calibrationOverlay.toFront (false); }
                             if (r == 3)
                             {
                                 if (tracksWindow == nullptr) tracksWindow = std::make_unique<TracksWindow> (proc);
                                 tracksWindow->setVisible (true);
                                 tracksWindow->toFront (true);
                             }
                         });
    };
    saveOverlay.onClose = [this] { saveOverlay.setVisible (false); };
    saveOverlay.onSaved = [this] { header.refresh(); };

    selectSlot (0);
    showTab (0);

    proc.addChangeListener (this);
    setResizable (true, true);
    setResizeLimits (960, 600, 2560, 1600);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setSize (designW, designH);
    startTimerHz (30);
}

TitanEditor::~TitanEditor()
{
    backingWindow.reset();
    tracksWindow.reset();
    proc.removeChangeListener (this);
    proc.tunerVisible.store (false);
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &lnf.get())
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void TitanEditor::showTab (int tab)
{
    currentTab = tab;
    blockEditor.setVisible (tab == 0);
    splitPanel.setVisible (tab == 1);
    tabBlock.setToggleState (tab == 0, juce::dontSendNotification);
    tabSplit.setToggleState (tab == 1, juce::dontSendNotification);
    if (tab == 1) splitPanel.refresh();
}

void TitanEditor::selectSlot (int s)
{
    chain.setSelected (s);
    blockEditor.setSlot (s);
}

void TitanEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    chain.refresh();
    header.refresh();
    blockEditor.rebuild (false);
    if (splitPanel.isVisible()) splitPanel.refresh();
}

void TitanEditor::timerCallback()
{
    header.tick();
    const bool tunerOn = proc.globalParam ("tuner")->getValue() >= 0.5f;
    if (tunerOn != tunerOverlay.isVisible()) tunerOverlay.setVisible (tunerOn);
    // Kacheln aktualisieren (Schalter per MIDI, Parameter per Automation)
    static int frame = 0;
    if (++frame % 6 == 0) chain.refresh();
}

void TitanEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::bg);
}

void TitanEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    root.setBounds (0, 0, designW, designH);
    root.setTransform (juce::AffineTransform::scale (scale));
    auto r = juce::Rectangle<int> (0, 0, designW, designH);
    header.setBounds (r.removeFromTop (64));
    chain.setBounds (r.removeFromTop (230));
    auto tabs = r.removeFromTop (30);
    tabBlock.setBounds (tabs.removeFromLeft (170).reduced (2, 2));
    tabSplit.setBounds (tabs.removeFromLeft (230).reduced (2, 2));
    blockEditor.setBounds (r);
    splitPanel.setBounds (r);
    for (auto* o : std::initializer_list<juce::Component*> { &tunerOverlay, &midiOverlay, &metronomeOverlay, &calibrationOverlay, &saveOverlay })
        o->setBounds (0, 0, designW, designH);
}
} // namespace dtm
