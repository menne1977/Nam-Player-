#include "PluginEditor.h"
#include <map>
#include "UI/Tone3000Window.h"
#include "UI/PluginManagerWindow.h"
#include "UI/UiSettings.h"
#include "UI/ColourWindow.h"
#include "UI/Tips.h"
#include "Core/RigBundle.h"
#include "DSP/NamSetBlock.h"
#include "DSP/IrBank.h"

namespace dtm
{
TitanEditor::TitanEditor (TitanProcessor& p)
    : AudioProcessorEditor (p), mainProc (p)
{
    setLookAndFeel (&lnf.get());
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get()); // auch Standalone-Dialoge dunkel

    addAndMakeVisible (root);
    root.getProperties().set ("skinRoot", true);   // fuer Design-Bilder (Lage der Flaechen im Fenster)
    root.addAndMakeVisible (tabBlock);
    root.addAndMakeVisible (tabSplit);
    for (auto* b : { &tabBlock, &tabSplit }) { b->setClickingTogglesState (false); b->getProperties().set ("accent", (juce::int64) Theme::accent.getARGB()); }
    tabBlock.onClick = [this] { showTab (0); };
    tabSplit.onClick = [this] { showTab (1); };
    root.addAndMakeVisible (t3kButton);
    t3kButton.setTooltip (juce::String::fromUTF8 ("TONE3000: Amps, Effekte und IRs suchen, speichern, laden, löschen"));
    t3kButton.onClick = [this]
    {
        Tone3000::show (*act, [this] { return chain->getSelected(); }, [this]
        {
            chain->refresh(); blockEditor->rebuild (true); splitPanel->refresh(); header->refresh();
        });
    };
    root.addAndMakeVisible (viewButton);
    viewButton.setTooltip (juce::String::fromUTF8 ("Fenstergröße (Voll, Halb …), Farben und Startbild"));
    viewButton.onClick = [this] { showViewMenu(); };

    // Dual-Kanal: zwei komplette Kanaele (Eingang A links, Eingang B rechts)
    for (auto* b : { &dualButton, &chanAButton, &chanBButton, &mixButton })
    {
        root.addAndMakeVisible (*b);
        b->getProperties().set ("accent", (juce::int64) Theme::accent.getARGB());
    }
    dualButton.setTooltip (juce::String::fromUTF8 ("Dual-Kanal an/aus: Eingang A (links) und Eingang B (rechts) laufen durch je eine eigene Kette, z. B. Gitarre und Bass gleichzeitig"));
    chanAButton.setTooltip (juce::String::fromUTF8 ("Kanal A bearbeiten (Eingang A = linker Eingang)"));
    chanBButton.setTooltip (juce::String::fromUTF8 ("Kanal B bearbeiten (Eingang B = rechter Eingang)"));
    mixButton.setTooltip (juce::String::fromUTF8 ("Cross (Eingänge mischen), Pegel A/B und Ausgangsart"));
    dualButton.onClick = [this]
    {
        auto* d = mainProc.globalParam ("dual");
        const bool on = d->getValue() < 0.5f;
        d->setValueNotifyingHost (on ? 1.0f : 0.0f);
        if (! on && act != &mainProc) attach (mainProc);
        refreshDualButtons();
    };
    chanAButton.onClick = [this] { showChannel (0); };
    chanBButton.onClick = [this] { showChannel (1); };
    mixButton.onClick = [this] { showMixPanel(); };

    if (juce::JUCEApplicationBase::isStandaloneApp()) raiseOnClick = std::make_unique<Tips::RaiseOnClick> (*this);
    attach (mainProc);
    refreshDualButtons();
    IrBank::setTrimLead (UiSettings::getIrVorlauf());
    if (UiSettings::helpEnabled()) tooltips = std::make_unique<juce::TooltipWindow> (this, 700);

    setResizable (true, true);
    setResizeLimits (designW / 2 - 40, designH / 2 - 30, designW * 5 / 2, designH * 5 / 2);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    {
        // Startgroesse: standardmaessig 100 %. Nur wenn der Bildschirm zu klein ist, so gross wie moeglich.
        const double fit = screenFitScale();
        const int mode = UiSettings::getStartMode();
        double sc = mode == 1 ? UiSettings::getScale() : mode == 2 ? fit : 1.0;
        if (fit > 0.0) sc = juce::jmin (sc, fit);
        startingUp = true;
        setSize (juce::roundToInt (designW * sc), juce::roundToInt (designH * sc));
        startingUp = false;
    }
    startTimerHz (30);

    // Startbild (einmal pro Programmstart, abschaltbar)
    root.addChildComponent (splash);
    if (UiSettings::splashEnabled() && ! NamSplash::shownThisSession)
        splash.start();
}

// Baut alle Teile der Oberflaeche fuer den gewaehlten Kanal (A oder B) neu auf.
void TitanEditor::attach (TitanProcessor& p)
{
    const int tab = currentTab;
    const int slot = chain != nullptr ? chain->getSelected() : 0;
    if (act != nullptr)
    {
        act->removeChangeListener (this);
        act->tunerVisible.store (false);
        Tone3000::close();
        PluginManagerWindow::closeIfOpen();
    }
    backingWindow.reset();
    tracksWindow.reset();
    irPadOverlay.reset(); saveOverlay.reset(); calibrationOverlay.reset(); metronomeOverlay.reset(); midiOverlay.reset(); tunerOverlay.reset();
    splitPanel.reset(); blockEditor.reset(); chain.reset(); header.reset();

    act = &p;
    header = std::make_unique<HeaderBar> (p);
    chain = std::make_unique<ChainView> (p);
    blockEditor = std::make_unique<BlockEditor> (p);
    splitPanel = std::make_unique<SplitView> (p);
    tunerOverlay = std::make_unique<TunerOverlay> (p);
    midiOverlay = std::make_unique<MidiOverlay> (p);
    metronomeOverlay = std::make_unique<MetronomeOverlay> (p);
    calibrationOverlay = std::make_unique<CalibrationOverlay> (p);
    saveOverlay = std::make_unique<SaveOverlay> (p);

    root.addAndMakeVisible (*header);
    root.addAndMakeVisible (*chain);
    root.addAndMakeVisible (*blockEditor);
    root.addChildComponent (*splitPanel);
    root.addChildComponent (*tunerOverlay);
    root.addChildComponent (*midiOverlay);
    root.addChildComponent (*metronomeOverlay);
    root.addChildComponent (*calibrationOverlay);
    root.addChildComponent (*saveOverlay);
    irPadOverlay = std::make_unique<IrPadOverlay>();
    root.addChildComponent (*irPadOverlay);
    irPadOverlay->onClose = [this] { irPadOverlay->setVisible (false); blockEditor->rebuild (true); splitPanel->refresh(); };
    auto openPad = [this] (IrPadOverlay::Target t) { irPadOverlay->open (std::move (t)); };
    blockEditor->onOpenIrPad = openPad;
    splitPanel->panel.onOpenIrPad = openPad;

    chain->onSelect = [this] (int s) { selectSlot (s); showTab (0); };
    blockEditor->onChanged = [this] { chain->refresh(); header->refresh(); };
    header->onPresetChanged = [this] { chain->refresh(); blockEditor->rebuild (true); };
    header->onSaveAs = [this] { saveOverlay->show(); };
    header->onBacking = [this]
    {
        if (backingWindow == nullptr) backingWindow = std::make_unique<BackingWindow> (*act);
        backingWindow->setVisible (true);
        backingWindow->toFront (true);
    };
    header->onMidi = [this] { midiOverlay->refreshList(); midiOverlay->setVisible (true); };
    tunerOverlay->onClose = [this]
    {
        if (auto* t = act->globalParam ("tuner")) t->setValueNotifyingHost (0.0f);
        tunerOverlay->setVisible (false);
    };
    midiOverlay->onClose = [this] { midiOverlay->setVisible (false); };
    metronomeOverlay->onClose = [this] { metronomeOverlay->setVisible (false); };
    calibrationOverlay->onClose = [this] { calibrationOverlay->setVisible (false); };
    header->onTools = [this]
    {
        juce::PopupMenu m;
        m.addItem (1, juce::String::fromUTF8 ("Metronom (BPM, Klick, Tap-Tempo)"));
        m.addItem (2, juce::String::fromUTF8 ("Pegel einmessen (Interface)"));
        m.addItem (75, juce::String::fromUTF8 ("Vorlauf von Boxen (IR) entfernen – gegen verspäteten Klang (an/aus)"), true, IrBank::getTrimLead());
        m.addItem (70, juce::String::fromUTF8 ("Hilfetexte beim Überfahren mit der Maus (an/aus)"), true, tooltips != nullptr);
        m.addItem (3, juce::String::fromUTF8 ("Spuren aufnehmen & Platz-Assistent (Gitarre + Bass)"));
        {
            juce::PopupMenu rm;
            rm.addItem (60, juce::String::fromUTF8 ("Aktuelles Rig als Profil speichern (Amp + Box in einer Datei) …"));
            rm.addItem (61, juce::String::fromUTF8 ("Rig-Profil laden …"));
            rm.addItem (63, juce::String::fromUTF8 ("Regler-Set erstellen (mehrere .nam → eine Datei) …"));
            rm.addItem (62, juce::String::fromUTF8 ("Ordner „Rigs“ öffnen"));
            m.addSubMenu (juce::String::fromUTF8 ("Rig-Profile (Amp + Box als eigene Datei)"), rm);
        }
        m.addItem (50, juce::String::fromUTF8 ("Doppel-Spur (Drehknöpfe: Breite und Verzögerung) …"), true, mainProc.globalParam ("dbl")->getValue() > 0.5f);
        {
            auto& at = mainProc.getAutoTone();
            juce::PopupMenu am;
            am.addItem (40, at.isMeasuring() ? juce::String::fromUTF8 ("Messung läuft … (") + juce::String (at.progressPercent()) + " %)" : juce::String::fromUTF8 ("Messen: 10 Sekunden normal spielen"), ! at.isMeasuring());
            am.addItem (41, "Auto-Klang an", true, at.isEnabled());
            am.addItem (42, juce::String::fromUTF8 ("Zurücksetzen"));
            m.addSubMenu (juce::String::fromUTF8 ("Auto-Klang (stellt sich auf CD-Sound ein)"), am);
        }
        {
            juce::PopupMenu mon;
            const int cur = juce::roundToInt (mainProc.globalParam ("monitor")->convertFrom0to1 (mainProc.globalParam ("monitor")->getValue()));
            for (int i : MonitorEq::menuOrder())
                mon.addItem (10 + i, juce::String::fromUTF8 (MonitorEq::profileName (i)), true, i == cur);
            mon.addSeparator();
            const float st = mainProc.globalParam ("monstr")->getValue();
            mon.addItem (30, "Stärke 100 %", true, st > 0.9f);
            mon.addItem (31, "Stärke 75 %", true, st > 0.6f && st <= 0.9f);
            mon.addItem (32, "Stärke 50 %", true, st <= 0.6f);
            m.addSubMenu (juce::String::fromUTF8 ("Abhör-Korrektur (Box / Kopfhörer anpassen)"), mon);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (header.get()).withMinimumWidth (300),
                         [this] (int r)
                         {
                             if (r >= 10 && r < 10 + MonitorEq::numProfiles)
                             {
                                 auto* mp = mainProc.globalParam ("monitor");
                                 mp->setValueNotifyingHost (mp->convertTo0to1 ((float) (r - 10)));
                             }
                             if (r == 50) showDoublePanel();
                             if (r == 40)
                             {
                                 mainProc.getAutoTone().startMeasure (10.0f);
                                 juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, juce::String::fromUTF8 ("Auto-Klang"),
                                     juce::String::fromUTF8 ("Spiel jetzt etwa 10 Sekunden so, wie du später klingen willst (Riffs, Akkorde). Danach stellt sich der Klang von selbst ein. Stille wird nicht mitgezählt."));
                             }
                             if (r == 41) mainProc.getAutoTone().setEnabled (! mainProc.getAutoTone().isEnabled());
                             if (r == 42) mainProc.getAutoTone().clear();
                             if (r >= 30 && r <= 32) mainProc.globalParam ("monstr")->setValueNotifyingHost (r == 30 ? 1.0f : r == 31 ? 0.75f : 0.5f);
                             if (r >= 60 && r <= 63) rigAction (r);
                             if (r == 75)
                             {
                                 IrBank::setTrimLead (! IrBank::getTrimLead());
                                 UiSettings::setIrVorlauf (IrBank::getTrimLead());
                                 mainProc.reloadIrs();
                             }
                             if (r == 70)
                             {
                                 const bool on = tooltips == nullptr;
                                 UiSettings::setHelpEnabled (on);
                                 tooltips.reset();
                                 if (on) tooltips = std::make_unique<juce::TooltipWindow> (this, 700);
                             }
                             if (r == 1) { metronomeOverlay->setVisible (true); metronomeOverlay->toFront (false); }
                             if (r == 2) { calibrationOverlay->setVisible (true); calibrationOverlay->toFront (false); }
                             if (r == 3)
                             {
                                 if (tracksWindow == nullptr) tracksWindow = std::make_unique<TracksWindow> (*act);
                                 tracksWindow->setVisible (true);
                                 tracksWindow->toFront (true);
                             }
                         });
    };
    saveOverlay->onClose = [this] { saveOverlay->setVisible (false); };
    saveOverlay->onSaved = [this] { header->refresh(); };

    act->addChangeListener (this);
    selectSlot (juce::jlimit (0, kNumSlots - 1, slot));
    showTab (tab);
    if (getWidth() > 0) resized();
    splash.toFront (false);
    Tips::apply (root);
    repaint();
}

void TitanEditor::showChannel (int ch)
{
    TitanProcessor* target = ch == 1 ? mainProc.getChannelB() : &mainProc;
    if (target == nullptr) return;
    if (ch == 1 && ! mainProc.isDual()) mainProc.globalParam ("dual")->setValueNotifyingHost (1.0f);
    if (target != act) attach (*target);
    refreshDualButtons();
}

void TitanEditor::refreshDualButtons()
{
    const bool on = mainProc.isDual();
    dualButton.setButtonText (on ? juce::String::fromUTF8 ("DUAL-KANAL: AN") : juce::String::fromUTF8 ("DUAL-KANAL: AUS"));
    dualButton.setToggleState (on, juce::dontSendNotification);
    chanAButton.setVisible (on);
    chanBButton.setVisible (on);
    mixButton.setVisible (on);
    chanAButton.setToggleState (act == &mainProc, juce::dontSendNotification);
    chanBButton.setToggleState (act != &mainProc, juce::dontSendNotification);
}

namespace
{
// Kleines Fenster: Cross, Pegel A/B und Ausgangsart (Parameter von Kanal A / Host-Prozessor)
class DualMixPanel : public juce::Component
{
public:
    explicit DualMixPanel (TitanProcessor& p)
    {
        auto setup = [this, &p] (juce::Slider& s, juce::Label& l, const juce::String& text, const char* id, std::unique_ptr<juce::SliderParameterAttachment>& at)
        {
            addAndMakeVisible (l);
            l.setText (text, juce::dontSendNotification);
            l.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (s);
            s.setSliderStyle (juce::Slider::LinearHorizontal);
            s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
            at = std::make_unique<juce::SliderParameterAttachment> (*p.globalParam (id), s);
        };
        setup (cross, lCross, juce::String::fromUTF8 ("Cross (0 = getrennt, 1 = beide hören die Summe)"), "dcross", aCross);
        setup (volA, lVolA, "Pegel Kanal A", "dvola", aVolA);
        setup (volB, lVolB, "Pegel Kanal B", "dvolb", aVolB);
        addAndMakeVisible (lOut);
        lOut.setText ("Ausgang", juce::dontSendNotification);
        addAndMakeVisible (outBox);
        outBox.addItem (juce::String::fromUTF8 ("Summe (A + B links und rechts)"), 1);
        outBox.addItem (juce::String::fromUTF8 ("A links / B rechts (getrennt)"), 2);
        aOut = std::make_unique<juce::ComboBoxParameterAttachment> (*p.globalParam ("dout"), outBox);
        setSize (460, 190);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 8);
        for (auto [l, s] : { std::pair<juce::Label*, juce::Component*> { &lCross, &cross }, { &lVolA, &volA }, { &lVolB, &volB } })
        {
            auto row = r.removeFromTop (44);
            l->setBounds (row.removeFromTop (18));
            s->setBounds (row);
        }
        auto row = r.removeFromTop (30);
        lOut.setBounds (row.removeFromLeft (80));
        outBox.setBounds (row);
    }
private:
    juce::Slider cross, volA, volB;
    juce::Label lCross, lVolA, lVolB, lOut;
    juce::ComboBox outBox;
    std::unique_ptr<juce::SliderParameterAttachment> aCross, aVolA, aVolB;
    std::unique_ptr<juce::ComboBoxParameterAttachment> aOut;
};
}

namespace
{
// Doppel-Spur: An/Aus und zwei Drehknöpfe (Breite 0-100 %, Verzögerung 0-100 ms)
class DoubleTrackPanel : public juce::Component
{
public:
    explicit DoubleTrackPanel (TitanProcessor& p)
    {
        auto* onParam = p.globalParam ("dbl");
        addAndMakeVisible (on);
        on.setButtonText (juce::String::fromUTF8 ("Doppel-Spur an"));
        on.setTooltip (juce::String::fromUTF8 ("Doppel-Spur ein- oder ausschalten"));
        aOn = std::make_unique<juce::ButtonParameterAttachment> (*onParam, on);
        auto setup = [this, &p, onParam] (juce::Slider& s, juce::Label& l, const char* text, const char* id, const char* tip,
                                          std::unique_ptr<juce::SliderParameterAttachment>& at)
        {
            addAndMakeVisible (l);
            l.setText (juce::String::fromUTF8 (text), juce::dontSendNotification);
            l.setJustificationType (juce::Justification::centred);
            addAndMakeVisible (s);
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
            s.setTooltip (juce::String::fromUTF8 (tip));
            at = std::make_unique<juce::SliderParameterAttachment> (*p.globalParam (id), s);
            s.onDragStart = [onParam] { if (onParam->getValue() < 0.5f) onParam->setValueNotifyingHost (1.0f); };   // Drehen schaltet ein
        };
        setup (width, lWidth, "Breite", "dblamt", "0 % = nur dein Original, 100 % = nur die zwei breiten Kopien", aWidth);
        setup (time, lTime, "Verzögerung", "dbltime", "Abstand der zweiten Spur: kurz = eng und direkt, lang = hörbares Echo", aTime);
        setup (wobble, lWobble, "Schwanken", "dbldet", "0 % = der Klang steht ruhig. Mehr = die Kopien schwanken leicht in der Tonhöhe, wie von Hand gespielt; bei langen Tönen wandert der Klang dann hin und her", aWobble);
        wobble.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
        wobble.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
        wobble.updateText();
        width.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
        width.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
        time.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " ms"; };
        time.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
        width.updateText();
        time.updateText();
        setSize (430, 190);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 8);
        on.setBounds (r.removeFromTop (26));
        const int w = r.getWidth() / 3;
        auto place = [&r, w] (juce::Label& l, juce::Slider& s) { auto c = r.removeFromLeft (w); l.setBounds (c.removeFromTop (20)); s.setBounds (c); };
        place (lWidth, width);
        place (lTime, time);
        place (lWobble, wobble);
    }
private:
    juce::ToggleButton on;
    juce::Slider width, time, wobble;
    juce::Label lWidth, lTime, lWobble;
    std::unique_ptr<juce::ButtonParameterAttachment> aOn;
    std::unique_ptr<juce::SliderParameterAttachment> aWidth, aTime, aWobble;
};
} // namespace

void TitanEditor::showDoublePanel()
{
    if (doubleBox != nullptr) doubleBox->dismiss();
    auto panel = std::make_unique<DoubleTrackPanel> (mainProc);
    auto& box = juce::CallOutBox::launchAsynchronously (std::move (panel), getLocalArea (header.get(), header->getLocalBounds()), this);
    doubleBox = &box;
}

void TitanEditor::showMixPanel()
{
    auto panel = std::make_unique<DualMixPanel> (mainProc);
    juce::CallOutBox::launchAsynchronously (std::move (panel), mixButton.getScreenBounds(), nullptr);
}

TitanEditor::~TitanEditor()
{
    if (doubleBox != nullptr) doubleBox->dismiss();
    Tone3000::close();
    PluginManagerWindow::closeIfOpen();
    backingWindow.reset();
    tracksWindow.reset();
    if (act != nullptr)
    {
        act->removeChangeListener (this);
        act->tunerVisible.store (false);
    }
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &lnf.get())
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

double TitanEditor::screenFitScale() const
{
    const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
    if (d == nullptr || d->userArea.isEmpty()) return 0.0;
    // Platz fuer Titelleiste/Rahmen des Fensters lassen
    return juce::jlimit (0.4, 2.5, juce::jmin ((d->userArea.getWidth() - 16) / (double) designW, (d->userArea.getHeight() - 70) / (double) designH));
}

void TitanEditor::applyScale (double sc)
{
    sc = juce::jlimit (0.4, 2.5, sc);
    UiSettings::setScale (sc);
    setSize (juce::roundToInt (designW * sc), juce::roundToInt (designH * sc));
}

void TitanEditor::refreshColours()
{
    // Bausteine, die ihre Akzentfarbe beim Bau gemerkt haben ("accent"-Eigenschaft), auf die neuen Farben umstellen
    const juce::Colour now[] = { Theme::accent, Theme::laneA, Theme::laneB, Theme::laneC };
    std::map<juce::uint32, juce::uint32> remap;
    for (int i = 0; i < 4; ++i)
        if (shownColours[i] != now[i].getARGB()) remap[shownColours[i]] = now[i].getARGB();
    if (! remap.empty())
    {
        std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
        {
            auto& props = c.getProperties();
            if (props.contains ("accent"))
            {
                const auto v = (juce::uint32) (juce::int64) props["accent"];
                if (auto it = remap.find (v); it != remap.end()) props.set ("accent", (juce::int64) it->second);
            }
            for (auto* ch : c.getChildren()) walk (*ch);
        };
        walk (*this);
    }
    for (int i = 0; i < 4; ++i) shownColours[i] = now[i].getARGB();
    lnf->applyColours();
    sendLookAndFeelChange();
    root.sendLookAndFeelChange();
    repaint();
    root.repaint();
}

void TitanEditor::showViewMenu()
{
    juce::PopupMenu size;
    const double cur = (double) getWidth() / designW;
    auto add = [&] (int id, const juce::String& name, double sc) { size.addItem (id, name, true, std::abs (cur - sc) < 0.02); };
    size.addItem (1, juce::String::fromUTF8 ("Voll (Bildschirm ausfüllen)"));
    add (2, juce::String::fromUTF8 ("Groß (125 %)"), 1.25);
    add (3, juce::String::fromUTF8 ("Normal (100 %)"), 1.0);
    add (4, juce::String::fromUTF8 ("Mittel (85 %)"), 0.85);
    add (5, juce::String::fromUTF8 ("Klein (75 %)"), 0.75);
    add (6, juce::String::fromUTF8 ("Halb (50 %)"), 0.5);
    size.addSeparator();
    size.addSectionHeader ("Beim Start");
    size.addItem (50, juce::String::fromUTF8 ("Immer 100 % (Standard)"), true, UiSettings::getStartMode() == 0);
    size.addItem (51, juce::String::fromUTF8 ("Zuletzt gewählte Größe"), true, UiSettings::getStartMode() == 1);
    size.addItem (52, juce::String::fromUTF8 ("Bildschirm ausfüllen"), true, UiSettings::getStartMode() == 2);

    juce::PopupMenu m;
    m.addSectionHeader ("Fenster");
    m.addSubMenu (juce::String::fromUTF8 ("Größe"), size);
    m.addSeparator();
    juce::PopupMenu skins;
    for (int i = 0; i < (int) UiSettings::builtinSkins().size(); ++i) skins.addItem (30 + i, UiSettings::builtinSkins()[(size_t) i].name);
    skins.addSeparator();
    skins.addItem (40, juce::String::fromUTF8 ("Design aus Datei laden (.dtmskin) …"));
    skins.addItem (41, juce::String::fromUTF8 ("Aktuelles Design als Datei speichern …"));
    skins.addSeparator();
    skins.addSectionHeader ("Eigene Grafiken (auch von anderen KIs)");
    skins.addItem (43, juce::String::fromUTF8 ("Vorlage für andere KI / Grafikprogramm erstellen …"));
    skins.addItem (42, juce::String::fromUTF8 ("Design neu laden (nach Ändern der Bilder)"), UiSettings::activeSkinFile().existsAsFile());
    skins.addItem (44, juce::String::fromUTF8 ("Ordner „Designs“ öffnen"));
    skins.addItem (45, juce::String::fromUTF8 ("Grafiken entfernen (nur Farben)"), SkinImages::any());
    m.addSubMenu ("Design", skins);
    m.addSectionHeader ("Farben");
    m.addItem (10, juce::String::fromUTF8 ("Farben einstellen (RGB) …"));
    m.addItem (11, juce::String::fromUTF8 ("Farben zurücksetzen"));
    m.addSeparator();
    m.addSectionHeader ("Startbild");
    m.addItem (20, juce::String::fromUTF8 ("Startbild beim Start zeigen"), true, UiSettings::splashEnabled());
    m.addItem (21, juce::String::fromUTF8 ("Eigenes Startbild wählen (PNG/JPG) …"));
    m.addItem (22, juce::String::fromUTF8 ("Eingebautes NAM-Player-Startbild nehmen"), UiSettings::splashImageFile() != juce::File());
    m.addItem (23, juce::String::fromUTF8 ("Startbild jetzt ansehen"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&viewButton), [this] (int r)
    {
        switch (r)
        {
            case 1:
            {
                const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
                if (d == nullptr) d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
                if (d == nullptr) break;
                const auto area = d->userArea;
                applyScale (juce::jmin ((area.getWidth() - 16) / (double) designW, (area.getHeight() - 60) / (double) designH));
                if (auto* top = getTopLevelComponent(); top != nullptr && top != this)
                    top->setTopLeftPosition (area.getX() + 4, area.getY() + 4);
                break;
            }
            case 50: case 51: case 52: UiSettings::setStartMode (r - 50); break;
            case 2: applyScale (1.25); break;
            case 3: applyScale (1.0); break;
            case 4: applyScale (0.85); break;
            case 5: applyScale (0.75); break;
            case 6: applyScale (0.5); break;
            case 10: ColourWindow::show ([safe = juce::Component::SafePointer<TitanEditor> (this)] { if (safe != nullptr) safe->refreshColours(); }); break;
            case 11: UiSettings::resetColours(); refreshColours(); break;
            case 40:
            {
                auto fc = std::make_shared<juce::FileChooser> ("Design laden", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.dtmskin;*.json");
                fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                 [fc, safe = juce::Component::SafePointer<TitanEditor> (this)] (const juce::FileChooser& c)
                {
                    if (safe == nullptr || ! c.getResult().existsAsFile()) return;
                    juce::String err;
                    if (UiSettings::loadSkinFile (c.getResult(), err))
                    {
                        safe->refreshColours();
                        if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Design", juce::String::fromUTF8 ("Design geladen, aber:\n") + err);
                    }
                    else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Design", err);
                });
                break;
            }
            case 41:
            {
                auto fc = std::make_shared<juce::FileChooser> ("Design speichern", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mein Design.dtmskin"), "*.dtmskin");
                fc->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                                 [fc] (const juce::FileChooser& c)
                {
                    if (c.getResult() != juce::File()) UiSettings::saveSkinFile (c.getResult().withFileExtension ("dtmskin"));
                });
                break;
            }
            case 42:
            {
                juce::String err;
                const auto f = UiSettings::activeSkinFile();
                if (f.existsAsFile() && UiSettings::loadSkinFile (f, err)) refreshColours();
                if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Design", err);
                break;
            }
            case 43:
            {
                const auto shot = root.createComponentSnapshot (root.getLocalBounds(), true, 1.0f);
                const auto dir = UiSettings::writeSkinTemplate (shot);
                dir.startAsProcess();
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Design-Vorlage",
                    juce::String::fromUTF8 ("Vorlage erstellt in:\n") + dir.getFullPathName()
                    + juce::String::fromUTF8 ("\n\nGib „ANLEITUNG-FUER-KI.txt“ und „aktuelle-oberflaeche.png“ einer anderen KI. "
                                              "Die neuen Bilder mit gleichem Namen in den Ordner legen und dann „design.dtmskin“ laden."));
                break;
            }
            case 44:
            {
                auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Designs");
                d.createDirectory();
                d.startAsProcess();
                break;
            }
            case 45: UiSettings::clearSkinImages(); refreshColours(); break;
            case 20: UiSettings::setSplashEnabled (! UiSettings::splashEnabled()); break;
            case 21:
            {
                auto fc = std::make_shared<juce::FileChooser> ("Startbild", juce::File::getSpecialLocation (juce::File::userPicturesDirectory), "*.png;*.jpg;*.jpeg");
                fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [fc] (const juce::FileChooser& c)
                {
                    if (c.getResult().existsAsFile()) { UiSettings::setSplashImageFile (c.getResult()); UiSettings::setSplashEnabled (true); }
                });
                break;
            }
            case 22: UiSettings::setSplashImageFile ({}); break;
            case 23:
                splash.reloadImage();
                splash.toFront (false);
                splash.start();
                break;
            default:
                if (r >= 30 && r < 30 + (int) UiSettings::builtinSkins().size())
                {
                    UiSettings::applySkin (UiSettings::builtinSkins()[(size_t) (r - 30)]);
                    refreshColours();
                }
                break;
        }
    });
}

void TitanEditor::showTab (int tab)
{
    currentTab = tab;
    blockEditor->setVisible (tab == 0);
    splitPanel->setVisible (tab == 1);
    tabBlock.setToggleState (tab == 0, juce::dontSendNotification);
    tabSplit.setToggleState (tab == 1, juce::dontSendNotification);
    if (tab == 1) splitPanel->refresh();
}

void TitanEditor::selectSlot (int s)
{
    chain->setSelected (s);
    blockEditor->setSlot (s);
}

void TitanEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    chain->refresh();
    header->refresh();
    blockEditor->rebuild (false);
    if (splitPanel->isVisible()) splitPanel->refresh();
}

void TitanEditor::timerCallback()
{
    header->tick();
    const bool tunerOn = act->globalParam ("tuner")->getValue() >= 0.5f;
    if (tunerOn != tunerOverlay->isVisible()) tunerOverlay->setVisible (tunerOn);
    // Kacheln aktualisieren (Schalter per MIDI, Parameter per Automation)
    static int frame = 0;
    if (++frame % 6 == 0) chain->refresh();
    if (frame % 30 == 0) Tips::apply (root);   // neu gebaute Regler und Schalter bekommen ihren Hilfetext
}

void TitanEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::bg);
    if (SkinImages::background.isValid())
    {
        g.drawImage (SkinImages::background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
        g.fillAll (Theme::bg.withAlpha (SkinImages::panelOpacity * 0.5f));
    }
}

void TitanEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    root.setBounds (0, 0, designW, designH);
    root.setTransform (juce::AffineTransform::scale (scale));
    auto r = juce::Rectangle<int> (0, 0, designW, designH);
    header->setBounds (r.removeFromTop (64));
    chain->setBounds (r.removeFromTop (230));
    auto tabs = r.removeFromTop (30);
    tabBlock.setBounds (tabs.removeFromLeft (170).reduced (2, 2));
    tabSplit.setBounds (tabs.removeFromLeft (230).reduced (2, 2));
    viewButton.setBounds (tabs.removeFromRight (210).reduced (2, 2));
    t3kButton.setBounds (tabs.removeFromRight (110).reduced (2, 2));
    dualButton.setBounds (tabs.removeFromLeft (150).reduced (2, 2));
    chanAButton.setBounds (tabs.removeFromLeft (90).reduced (2, 2));
    chanBButton.setBounds (tabs.removeFromLeft (90).reduced (2, 2));
    mixButton.setBounds (tabs.removeFromLeft (170).reduced (2, 2));
    blockEditor->setBounds (r);
    splitPanel->setBounds (r);
    for (auto* o : std::initializer_list<juce::Component*> { tunerOverlay.get(), midiOverlay.get(), metronomeOverlay.get(), calibrationOverlay.get(), saveOverlay.get(), irPadOverlay.get() })
        o->setBounds (0, 0, designW, designH);
    splash.setBounds (0, 0, designW, designH);
    splash.toFront (false);
    // Groesse merken (fuer "Start: zuletzt gewaehlte Groesse"), aber nicht die Startgroesse selbst
    if (getWidth() > 0 && ! startingUp) UiSettings::setScale ((double) getWidth() / designW);
}
} // namespace dtm

namespace dtm
{
void TitanEditor::rigAction (int what)
{
    auto folder = RigBundle::rigsFolder();
    if (what == 62) { folder.startAsProcess(); return; }
    auto info = [] (const juce::String& title, const juce::String& text, bool warn)
    {
        juce::AlertWindow::showMessageBoxAsync (warn ? juce::MessageBoxIconType::WarningIcon : juce::MessageBoxIconType::InfoIcon, title, text);
    };
    if (what == 63)
    {
        rigChooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Mehrere .nam-Dateien desselben Geräts wählen (z. B. Gain 2, 4, 6, 8)"),
                                                          mainProc.getPresets().getUserNamFolder(), "*.nam");
        rigChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::canSelectMultipleItems,
                                 [this, info] (const juce::FileChooser& fc)
                                 {
                                     auto files = fc.getResults();
                                     if (files.size() < 2) { if (files.size() == 1) info ("Regler-Set", juce::String::fromUTF8 ("Bitte mindestens 2 Modelle wählen."), true); return; }
                                     if (files.size() > 12) { info ("Regler-Set", juce::String::fromUTF8 ("Höchstens 12 Modelle pro Set."), true); return; }
                                     // Zahl am Ende des Dateinamens (Gain5, Drive 7.5 ...) als Stufe; sonst nach Namen sortiert gleichmäßig verteilt
                                     auto numberOf = [] (const juce::File& f, double& v)
                                     {
                                         auto s = f.getFileNameWithoutExtension().replaceCharacter (',', '.');
                                         int e = s.length();
                                         while (e > 0 && ! juce::CharacterFunctions::isDigit (s[e - 1])) --e;
                                         if (e == 0) return false;
                                         int b = e;
                                         while (b > 0 && (juce::CharacterFunctions::isDigit (s[b - 1]) || s[b - 1] == '.')) --b;
                                         v = s.substring (b, e).getDoubleValue();
                                         return true;
                                     };
                                     std::vector<std::pair<double, juce::File>> list;
                                     bool allNum = true;
                                     for (auto& f : files) { double v = 0; if (! numberOf (f, v)) allNum = false; list.push_back ({ v, f }); }
                                     if (! allNum)
                                     {
                                         std::sort (list.begin(), list.end(), [] (auto& a, auto& b) { return a.second.getFileName().compareNatural (b.second.getFileName()) < 0; });
                                         for (size_t i = 0; i < list.size(); ++i) list[i].first = (double) i;
                                     }
                                     else std::sort (list.begin(), list.end(), [] (auto& a, auto& b) { return a.first < b.first; });
                                     const double lo = list.front().first, hi = list.back().first;
                                     if (hi - lo < 1.0e-9) { info ("Regler-Set", juce::String::fromUTF8 ("Die Stufen sind alle gleich."), true); return; }
                                     std::vector<NamSetFile::Item> items;
                                     for (auto& e : list)
                                     {
                                         NamSetFile::Item it;
                                         it.pos = (float) ((e.first - lo) / (hi - lo) * 10.0);
                                         it.name = e.second.getFileName();
                                         e.second.loadFileAsData (it.data);
                                         if (it.data.getSize() == 0) { info ("Regler-Set", juce::String::fromUTF8 ("Nicht lesbar: ") + it.name, true); return; }
                                         items.push_back (std::move (it));
                                     }
                                     const auto base = files[0].getParentDirectory().getFileName();
                                     const auto sets = NamSetFile::setsFolder();
                                     rigChooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Regler-Set speichern"), sets.getChildFile (NamSetFile::safeName (base) + ".dtmset"), "*.dtmset");
                                     rigChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                                                              [info, items = std::move (items), allNum] (const juce::FileChooser& fc2)
                                                              {
                                                                  auto out = fc2.getResult();
                                                                  if (out == juce::File()) return;
                                                                  if (! out.hasFileExtension ("dtmset")) out = out.withFileExtension ("dtmset");
                                                                  juce::String err;
                                                                  if (! NamSetFile::write (out, out.getFileNameWithoutExtension(), items, err)) { info ("Regler-Set", err, true); return; }
                                                                  info ("Regler-Set", juce::String::fromUTF8 ("Gespeichert: ") + out.getFileName() + " (" + juce::String ((int) items.size()) + juce::String::fromUTF8 (" Stufen, ")
                                                                        + (allNum ? juce::String::fromUTF8 ("Stufen aus den Zahlen im Dateinamen") : juce::String::fromUTF8 ("gleichmäßig nach Dateinamen verteilt"))
                                                                        + juce::String::fromUTF8 (").\nLaden: Baustein „NAM Regler-Set“ einfügen und Datei laden."), false);
                                                              });
                                 });
        return;
    }
    if (what == 60)
    {
        rigChooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Rig-Profil speichern"),
                                                          folder.getChildFile (RigBundle::safeName (act->getCurrentPresetName()) + ".dtmrig"), "*.dtmrig");
        rigChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::warnAboutOverwriting,
                                 [this, info] (const juce::FileChooser& fc)
                                 {
                                     auto f = fc.getResult();
                                     if (f == juce::File()) return;
                                     if (! f.hasFileExtension ("dtmrig")) f = f.withFileExtension ("dtmrig");
                                     const auto name = f.getFileNameWithoutExtension();
                                     juce::String msg;
                                     const bool ok = RigBundle::save (act->createPresetTree (name), name, f, msg);
                                     info ("Rig-Profil", ok ? juce::String::fromUTF8 ("Gespeichert: ") + f.getFileName() + "\n" + msg : msg, ! ok);
                                 });
        return;
    }
    rigChooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Rig-Profil laden"), folder, "*.dtmrig");
    rigChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this, info] (const juce::FileChooser& fc)
                             {
                                 auto f = fc.getResult();
                                 if (f == juce::File()) return;
                                 juce::ValueTree t;
                                 juce::String err;
                                 if (! RigBundle::load (f, t, err)) { info ("Rig-Profil", err, true); return; }
                                 act->applyPresetTree (t);
                             });
}
} // namespace dtm
