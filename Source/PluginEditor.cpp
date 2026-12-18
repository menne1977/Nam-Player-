#include "PluginEditor.h"
#include <map>
#include "UI/Tone3000Window.h"
#include "UI/PluginManagerWindow.h"
#include "UI/UiSettings.h"
#include "UI/ColourWindow.h"

namespace dtm
{
TitanEditor::TitanEditor (TitanProcessor& p)
    : AudioProcessorEditor (p), proc (p), header (p), chain (p), blockEditor (p), splitPanel (p),
      tunerOverlay (p), midiOverlay (p), metronomeOverlay (p), calibrationOverlay (p), saveOverlay (p)
{
    setLookAndFeel (&lnf.get());
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get()); // auch Standalone-Dialoge dunkel

    addAndMakeVisible (root);
    root.getProperties().set ("skinRoot", true);   // fuer Design-Bilder (Lage der Flaechen im Fenster)
    root.addAndMakeVisible (header);
    root.addAndMakeVisible (chain);
    root.addAndMakeVisible (blockEditor);
    root.addChildComponent (splitPanel);
    root.addAndMakeVisible (tabBlock);
    root.addAndMakeVisible (tabSplit);
    for (auto* b : { &tabBlock, &tabSplit }) { b->setClickingTogglesState (false); b->getProperties().set ("accent", (juce::int64) Theme::accent.getARGB()); }
    tabBlock.onClick = [this] { showTab (0); };
    tabSplit.onClick = [this] { showTab (1); };
    root.addAndMakeVisible (t3kButton);
    t3kButton.setTooltip (juce::String::fromUTF8 ("TONE3000: Amps, Effekte und IRs suchen, speichern, laden, löschen"));
    t3kButton.onClick = [this]
    {
        Tone3000::show (proc, [this] { return chain.getSelected(); }, [this]
        {
            chain.refresh(); blockEditor.rebuild (true); splitPanel.refresh(); header.refresh();
        });
    };
    root.addAndMakeVisible (viewButton);
    viewButton.setTooltip (juce::String::fromUTF8 ("Fenstergröße (Voll, Halb …), Farben und Startbild"));
    viewButton.onClick = [this] { showViewMenu(); };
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

TitanEditor::~TitanEditor()
{
    Tone3000::close();
    PluginManagerWindow::closeIfOpen();
    backingWindow.reset();
    tracksWindow.reset();
    proc.removeChangeListener (this);
    proc.tunerVisible.store (false);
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
    header.setBounds (r.removeFromTop (64));
    chain.setBounds (r.removeFromTop (230));
    auto tabs = r.removeFromTop (30);
    tabBlock.setBounds (tabs.removeFromLeft (170).reduced (2, 2));
    tabSplit.setBounds (tabs.removeFromLeft (230).reduced (2, 2));
    viewButton.setBounds (tabs.removeFromRight (210).reduced (2, 2));
    t3kButton.setBounds (tabs.removeFromRight (110).reduced (2, 2));
    blockEditor.setBounds (r);
    splitPanel.setBounds (r);
    for (auto* o : std::initializer_list<juce::Component*> { &tunerOverlay, &midiOverlay, &metronomeOverlay, &calibrationOverlay, &saveOverlay })
        o->setBounds (0, 0, designW, designH);
    splash.setBounds (0, 0, designW, designH);
    splash.toFront (false);
    // Groesse merken (fuer "Start: zuletzt gewaehlte Groesse"), aber nicht die Startgroesse selbst
    if (getWidth() > 0 && ! startingUp) UiSettings::setScale ((double) getWidth() / designW);
}
} // namespace dtm
