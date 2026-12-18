#include "TracksWindow.h"
#include "Tips.h"

#include "../DSP/MatchEqBlock.h"

namespace dtm
{
using namespace juce;

TracksPanel::TracksPanel (TitanProcessor& p) : proc (p)
{
    auto& tr = proc.getTracks();
    for (int i = 0; i < TrackRecorder::kTracks; ++i)
    {
        auto& r = rows[(size_t) i];
        auto& t = tr.track (i);
        r.name.setText (t.name, dontSendNotification);
        r.name.setFont (Fonts::bodyBold (16.0f));
        r.name.setColour (Label::textColourId, Theme::text);
        r.name.setEditable (true);                       // Doppelklick: umbenennen
        r.name.setTooltip (String::fromUTF8 ("Doppelklick zum Umbenennen"));
        r.name.onTextChange = [this, i]
        {
            auto nm = rows[(size_t) i].name.getText().trim();
            if (nm.isEmpty()) nm = TrackRecorder::defaultName (i);
            proc.getTracks().track (i).name = nm;
            rows[(size_t) i].name.setText (nm, dontSendNotification);
            aBox.changeItemText (i + 1, nm);
            bBox.changeItemText (i + 1, nm);
        };
        r.len.setText ("leer", dontSendNotification);
        r.len.setColour (Label::textColourId, Theme::textDim);
        r.input.addItem ("Eingang Links", 1);
        r.input.addItem ("Eingang Rechts", 2);
        r.input.addItem ("Eingang Links + Rechts", 3);
        r.input.setSelectedId (t.input.load() + 1, dontSendNotification);
        r.input.onChange = [this, i] { proc.getTracks().track (i).input.store (rows[(size_t) i].input.getSelectedId() - 1); };
        r.input.setTooltip (String::fromUTF8 ("Welcher Interface-Eingang für diese Spur aufgenommen wird (MOTU M2: Links / Rechts / Summe)"));
        r.rec.getProperties().set ("accent", (int64) Theme::bad.getARGB());
        r.rec.setTooltip (String::fromUTF8 ("Aufnahme dieser Spur ab der aktuellen Position. Die anderen Spuren laufen mit."));
        r.rec.onClick = [this, i]
        {
            auto& trk = proc.getTracks();
            if (trk.track (i).recording.load()) { trk.stopRecord (i); return; }
            if (! trk.startRecord (i)) setStatus ("Nicht genug Speicher für die Aufnahme.", true);
            else setStatus ({});
        };
        r.gain.setSliderStyle (Slider::LinearHorizontal);
        r.gain.setTextBoxStyle (Slider::TextBoxRight, false, 54, 20);
        r.gain.setRange (-30.0, 6.0, 0.1);
        r.gain.setTextValueSuffix (" dB");
        r.gain.setValue (Decibels::gainToDecibels (t.gain.load(), -30.0f), dontSendNotification);
        r.gain.onValueChange = [this, i] { proc.getTracks().track (i).gain.store (Decibels::decibelsToGain ((float) rows[(size_t) i].gain.getValue())); };
        r.mute.setToggleState (t.mute.load(), dontSendNotification);
        r.mute.onClick = [this, i] { proc.getTracks().track (i).mute.store (rows[(size_t) i].mute.getToggleState()); };
        r.load.onClick = [this, i]
        {
            chooser = std::make_unique<FileChooser> ("Audiodatei laden", File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                                  [this, i] (const FileChooser& fc)
                                  {
                                      auto f = fc.getResult();
                                      if (! f.existsAsFile()) return;
                                      String err;
                                      if (! proc.getTracks().loadFile (i, f, err)) setStatus (err, true);
                                      else setStatus (String::fromUTF8 ("Geladen: ") + f.getFileName());
                                  });
        };
        r.save.onClick = [this, i]
        {
            chooser = std::make_unique<FileChooser> ("Spur speichern", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Spur" + String (i + 1) + ".wav"), "*.wav");
            chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                                  [this, i] (const FileChooser& fc)
                                  {
                                      auto f = fc.getResult();
                                      if (f == File()) return;
                                      String err;
                                      if (! proc.getTracks().saveWav (i, f.withFileExtension ("wav"), err)) setStatus (err, true);
                                      else setStatus (String::fromUTF8 ("Gespeichert: ") + f.getFileName());
                                  });
        };
        r.clear.onClick = [this, i] { proc.getTracks().clear (i); };
        for (auto* c : std::initializer_list<Component*> { &r.name, &r.len, &r.input, &r.rec, &r.load, &r.save, &r.clear, &r.gain, &r.mute, &r.wave })
            addAndMakeVisible (c);
    }

    playBtn.getProperties().set ("accent", (int64) Theme::good.getARGB());
    playBtn.onClick = [this]
    {
        auto& tr = proc.getTracks();
        if (! tr.isPlaying() && tr.getPosition() >= tr.getLongest()) tr.rewind();
        tr.play();
    };
    stopBtn.onClick = [this] { proc.getTracks().stop(); };
    homeBtn.onClick = [this] { proc.getTracks().rewind(); };
    latency.setSliderStyle (Slider::LinearHorizontal);
    latency.setTextBoxStyle (Slider::TextBoxRight, false, 60, 20);
    latency.setRange (0.0, 100.0, 0.5);
    latency.setTextValueSuffix (" ms");
    latency.setValue (proc.getTracks().getLatencyMs(), dontSendNotification);
    latency.onValueChange = [this] { proc.getTracks().setLatencyMs ((float) latency.getValue()); };
    latency.setTooltip (String::fromUTF8 ("Ausgleich für die Verzögerung von Interface und Wiedergabe, damit neue Aufnahmen zeitlich zu den anderen Spuren passen. "
                                          "Bei Versatz hier nachstellen."));
    latencyLabel.setText ("Latenzausgleich", dontSendNotification);
    latencyLabel.setColour (Label::textColourId, Theme::textDim);
    timeLabel.setFont (Fonts::bodyBold (18.0f));
    timeLabel.setColour (Label::textColourId, Theme::text);

    helpLabel.setText (String::fromUTF8 ("Platz-Assistent: Beide Spuren gemeinsam einspielen (ca. 20–30 Sekunden), dann Analysieren. Jede Spur bekommt eine feste Korrekturkurve, "
                                         "damit sich Gitarre und Bass nicht gegenseitig zudecken. Die Kurve wird als Ton-Abgleich-EQ in die Kette gesetzt und mit dem Preset gespeichert."),
                       dontSendNotification);
    helpLabel.setFont (Fonts::body (14.0f));
    helpLabel.setColour (Label::textColourId, Theme::textDim);
    helpLabel.setJustificationType (Justification::topLeft);
    for (int i = 0; i < TrackRecorder::kTracks; ++i)
    {
        const String nm = proc.getTracks().track (i).name;
        aBox.addItem (nm, i + 1);
        bBox.addItem (nm, i + 1);
    }
    aBox.setSelectedId (1, dontSendNotification);
    bBox.setSelectedId (3, dontSendNotification);
    titleA.setText ("Spur A", dontSendNotification);
    titleB.setText ("Spur B", dontSendNotification);
    for (auto* l : { &titleA, &titleB, &strengthLabel, &biasLabel }) l->setColour (Label::textColourId, Theme::textDim);
    strengthLabel.setText (String::fromUTF8 ("Stärke"), dontSendNotification);
    biasLabel.setText ("Bass vorne", dontSendNotification);
    strength.setSliderStyle (Slider::LinearHorizontal);
    strength.setTextBoxStyle (Slider::TextBoxRight, false, 54, 20);
    strength.setRange (0.0, 100.0, 1.0);
    strength.setValue (70.0, dontSendNotification);
    strength.setTextValueSuffix (" %");
    strength.setTooltip (String::fromUTF8 ("Wie stark die Spuren einander Platz machen"));
    bassBias.setSliderStyle (Slider::LinearHorizontal);
    bassBias.setTextBoxStyle (Slider::TextBoxRight, false, 54, 20);
    bassBias.setRange (-6.0, 6.0, 0.5);
    bassBias.setValue (0.0, dontSendNotification);
    bassBias.setTextValueSuffix (" dB");
    bassBias.setTooltip (String::fromUTF8 ("Pegelabgleich: positiv = Bass lauter gegenüber der Gitarre"));
    analyseBtn.getProperties().set ("accent", (int64) Theme::accent.getARGB());
    analyseBtn.onClick = [this] { analyse(); };
    applyA.onClick = [this] { applyTo (0); };
    guitarBtn.onClick = [this] { storeSeparation (trackIndexA(), false); };
    bassBtn.onClick = [this] { storeSeparation (trackIndexB(), true); };
    guitarBtn.setTooltip (String::fromUTF8 ("Legt die Gitarren-Trennkurve in den Speicher von Spur A"));
    bassBtn.setTooltip (String::fromUTF8 ("Legt die Bass-Trennkurve in den Speicher von Spur B"));
    platzInLabelA.setText ("Eingang A (links):", dontSendNotification);
    platzInLabelB.setText ("Eingang B (rechts):", dontSendNotification);
    for (auto* l : { &platzInLabelA, &platzInLabelB }) { l->setFont (Fonts::body (14.0f)); l->setColour (Label::textColourId, Theme::text); addAndMakeVisible (l); }
    for (auto* box : { &platzInA, &platzInB }) addAndMakeVisible (box);
    platzInA.onChange = [this] { proc.assignPlatzInput (0, platzInA.getSelectedId() - 2); };
    platzInB.onChange = [this] { proc.assignPlatzInput (1, platzInB.getSelectedId() - 2); };
    addAndMakeVisible (platzOn);
    platzOn.setClickingTogglesState (false);
    platzOn.setTooltip (String::fromUTF8 ("Platz-Weiche: Eingang A und B bekommen ihre Kurve, live gleichzeitig spielbar"));
    platzAttach = std::make_unique<ParameterAttachment> (*proc.globalParam ("platzon"), [this] (float v) { platzOn.setToggleState (v >= 0.5f, dontSendNotification); });
    platzOn.onClick = [this] { platzAttach->setValueAsCompleteGesture (platzOn.getToggleState() ? 0.0f : 1.0f); };
    platzAttach->sendInitialUpdate();
    refreshPlatzCombos();
    applyB.onClick = [this] { applyTo (1); };
    saveBtn.onClick = [this] { saveProfile(); };
    loadBtn.onClick = [this] { loadProfile(); };
    reportLabel.setFont (Fonts::body (14.0f));
    reportLabel.setColour (Label::textColourId, Theme::text);
    reportLabel.setJustificationType (Justification::topLeft);
    statusLabel.setFont (Fonts::body (14.0f));
    statusLabel.setColour (Label::textColourId, Theme::textDim);

    for (auto* c : std::initializer_list<Component*> { &playBtn, &stopBtn, &homeBtn, &latency, &latencyLabel, &timeLabel, &statusLabel, &reportLabel,
                                                       &titleA, &titleB, &helpLabel, &aBox, &bBox, &strength, &bassBias, &strengthLabel, &biasLabel,
                                                       &analyseBtn, &applyA, &applyB, &guitarBtn, &bassBtn, &saveBtn, &loadBtn })
        addAndMakeVisible (c);
    startTimerHz (15);
    Tips::set (aBox, "Welche Spur Eingang A (z. B. Gitarre) ist");
    Tips::set (bBox, "Welche Spur Eingang B (z. B. Bass) ist");
    Tips::set (platzInA, "Gespeicherte Kurve, die live auf Eingang A angewendet wird");
    Tips::set (platzInB, "Gespeicherte Kurve, die live auf Eingang B angewendet wird");
    for (auto& r : rows)
    {
        Tips::set (r.gain, "Lautstärke dieser Spur");
        Tips::set (r.len, "Länge der Aufnahme");
    }
    Tips::apply (*this);
}

TracksPanel::~TracksPanel() { stopTimer(); }

String TracksPanel::fmtTime (double s)
{
    const int m = (int) (s / 60.0);
    return String (m) + ":" + String (s - m * 60.0, 1).paddedLeft ('0', 4);
}

void TracksPanel::setStatus (const String& s, bool bad)
{
    statusLabel.setText (s, dontSendNotification);
    statusLabel.setColour (Label::textColourId, bad ? Theme::bad : Theme::textDim);
}

void TracksPanel::timerCallback()
{
    auto& tr = proc.getTracks();
    const double rate = tr.getRate();
    for (int i = 0; i < TrackRecorder::kTracks; ++i)
    {
        auto& r = rows[(size_t) i];
        const bool rec = tr.track (i).recording.load();
        r.rec.setButtonText (rec ? String::fromUTF8 ("■ Stopp") : String::fromUTF8 ("● Aufnahme"));
        r.rec.setToggleState (rec, dontSendNotification);
        const int len = tr.track (i).length.load();
        r.len.setText (len > 0 ? fmtTime (len / rate) : String ("leer"), dontSendNotification);
        r.wave.update (tr.track (i), rate);
    }
    timeLabel.setText (fmtTime (tr.getPosition() / rate) + " / " + fmtTime (tr.getLongest() / rate), dontSendNotification);
    playBtn.setToggleState (tr.isPlaying(), dontSendNotification);
}

void TracksPanel::analyse()
{
    auto& tr = proc.getTracks();
    const int a = trackIndexA(), b = trackIndexB();
    if (a == b) { setStatus ("Bitte zwei verschiedene Spuren wählen.", true); return; }
    if (tr.isRecording()) { setStatus ("Bitte zuerst die Aufnahme stoppen.", true); return; }
    auto ba = tr.getAudio (a), bb = tr.getAudio (b);
    if (tr.track (a).length.load() <= 0 || tr.track (b).length.load() <= 0) { setStatus ("Eine der beiden Spuren ist leer.", true); return; }
    result = SpaceAssistant::analyse (ba.getReadPointer (0), tr.track (a).length.load(), bb.getReadPointer (0), tr.track (b).length.load(),
                                      tr.getRate(), roleOf (a), roleOf (b), (float) (strength.getValue() / 100.0), (float) bassBias.getValue());
    haveResult = result.ok;
    reportLabel.setText (result.report, dontSendNotification);
    setStatus (result.ok ? String::fromUTF8 ("Fertig. Mit „Kurve → in die Kette“ übernehmen.") : String::fromUTF8 ("Analyse nicht möglich."), ! result.ok);
    repaint();
}

void TracksPanel::applyTo (int which)
{
    if (! haveResult) { setStatus ("Zuerst analysieren.", true); return; }
    const auto& curve = which == 0 ? result.curveA : result.curveB;
    const float trim = which == 0 ? result.trimA : result.trimB;
    const int track = which == 0 ? trackIndexA() : trackIndexB();
    const String nm = proc.getTracks().track (track).name;
    proc.setPlatzEntry (track, curve, trim, nm);   // Speicher dieser Spur (wird mit dem Plugin gespeichert)
    setStatus (String::fromUTF8 ("Kurve in den Speicher von ") + nm + String::fromUTF8 (" gelegt. Unten Eingang A/B zuordnen und die Weiche einschalten."));
    refreshPlatzCombos();
}

std::vector<float> TracksPanel::separationCurve (bool bass)
{
    // Feste Ausgangskurven aus Fachquellen (Mix-Richtwerte), kein Messergebnis
    const auto& bf = MatchEQBlock::bandFreqs();
    std::vector<float> c ((size_t) bf.size(), 0.0f);
    for (size_t i = 0; i < bf.size(); ++i)
    {
        const double f = bf[i];
        float g = 0.0f;
        if (! bass)
        {
            // Gitarre: Tiefen weg, wo der Bass spielt; tiefes E (82 Hz) bleibt erhalten;
            // 800 Hz–1 kHz zurueck (Matsch), Waerme bei 300 Hz, Glanz ab 7 kHz
            if (f < 70.0) g = -18.0f;
            else if (f < 100.0) g = -8.0f;
            else if (f < 150.0) g = -4.0f;
            else if (f >= 250.0 && f <= 350.0) g = 1.5f;
            else if (f >= 800.0 && f <= 1000.0) g = -3.0f;
            else if (f >= 7000.0) g = 1.5f;
        }
        else
        {
            // Bass: Low Cut bei 42 Hz (tiefe E-Saite), Tiefe bei 50–150 Hz,
            // Resonanz 180–200 Hz absenken, Anschlag 700–1500 Hz, sanfter Tiefpass ab 6 kHz
            if (f < 42.0) g = -4.0f;
            else if (f <= 150.0) g = 2.0f;
            else if (f >= 180.0 && f <= 200.0) g = -2.5f;
            else if (f >= 700.0 && f <= 1500.0) g = 2.0f;
            else if (f >= 6000.0) g = -6.0f;
        }
        c[i] = g;
    }
    return c;
}

void TracksPanel::storeSeparation (int track, bool bass)
{
    const String nm = proc.getTracks().track (track).name + (bass ? " (Bass-Trennung)" : " (Gitarren-Trennung)");
    proc.setPlatzEntry (track, separationCurve (bass), 0.0f, nm);
    setStatus (nm + String::fromUTF8 (" im Speicher. Unten Eingang A/B zuordnen und die Weiche einschalten."));
    refreshPlatzCombos();
}

void TracksPanel::refreshPlatzCombos()
{
    for (auto* box : { &platzInA, &platzInB })
    {
        box->clear (dontSendNotification);
        box->addItem (String::fromUTF8 ("keine (unverändert)"), 1);
        for (int t = 0; t < TrackRecorder::kTracks; ++t)
            box->addItem (proc.getTracks().track (t).name + (proc.platzEntry (t).has ? "" : "  (leer)"), t + 2);
    }
    const int a = proc.platzAssigned (0), b = proc.platzAssigned (1);
    platzInA.setSelectedId (a >= 0 ? a + 2 : 1, dontSendNotification);
    platzInB.setSelectedId (b >= 0 ? b + 2 : 1, dontSendNotification);
}

void TracksPanel::saveProfile()
{
    if (! haveResult) { setStatus ("Zuerst analysieren.", true); return; }
    chooser = std::make_unique<FileChooser> ("Platz-Profil speichern", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Platz-Profil.dtmplatz"), "*.dtmplatz");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == File()) return;
                              auto join = [] (const std::vector<float>& v) { StringArray s; for (auto x : v) s.add (String (x, 2)); return s.joinIntoString (" "); };
                              ValueTree t ("DTMPlatzProfil");
                              t.setProperty ("version", 1, nullptr);
                              t.setProperty ("nameA", proc.getTracks().track (trackIndexA()).name, nullptr);
                              t.setProperty ("nameB", proc.getTracks().track (trackIndexB()).name, nullptr);
                              t.setProperty ("curveA", join (result.curveA), nullptr);
                              t.setProperty ("curveB", join (result.curveB), nullptr);
                              t.setProperty ("trimA", result.trimA, nullptr);
                              t.setProperty ("trimB", result.trimB, nullptr);
                              t.setProperty ("report", result.report, nullptr);
                              auto xml = t.createXml();
                              const auto out = f.withFileExtension ("dtmplatz");
                              if (xml != nullptr && xml->writeTo (out)) setStatus (String::fromUTF8 ("Profil gespeichert: ") + out.getFileName());
                              else setStatus ("Profil konnte nicht gespeichert werden.", true);
                          });
}

void TracksPanel::loadProfile()
{
    chooser = std::make_unique<FileChooser> ("Platz-Profil laden", File(), "*.dtmplatz");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (! f.existsAsFile()) return;
                              auto xml = parseXML (f);
                              if (xml == nullptr || ! xml->hasTagName ("DTMPlatzProfil")) { setStatus ("Keine gültige Profil-Datei.", true); return; }
                              auto parse = [] (const String& s)
                              {
                                  StringArray a; a.addTokens (s, " ", ""); a.removeEmptyStrings();
                                  std::vector<float> v; for (auto& x : a) v.push_back (x.getFloatValue());
                                  v.resize (MatchEQBlock::bandFreqs().size(), 0.0f);
                                  return v;
                              };
                              result = SpaceResult();
                              result.curveA = parse (xml->getStringAttribute ("curveA"));
                              result.curveB = parse (xml->getStringAttribute ("curveB"));
                              result.trimA = (float) xml->getDoubleAttribute ("trimA");
                              result.trimB = (float) xml->getDoubleAttribute ("trimB");
                              result.report = xml->getStringAttribute ("report");
                              result.ok = true;
                              haveResult = true;
                              reportLabel.setText (String::fromUTF8 ("Profil geladen: ") + f.getFileName() + "\n" + result.report, dontSendNotification);
                              setStatus (String::fromUTF8 ("Profil geladen. Mit „Kurve → in die Kette“ übernehmen."));
                              repaint();
                          });
}

Rectangle<int> TracksPanel::graphArea() const
{
    return { 16, 396, getWidth() - 32, juce::jmax (120, getHeight() - 396 - 92) };
}

void TracksPanel::resized()
{
    auto b = getLocalBounds().reduced (16, 12);
    for (auto& r : rows)
    {
        auto row = b.removeFromTop (40);
        r.name.setBounds (row.removeFromLeft (150));
        r.input.setBounds (row.removeFromLeft (170).reduced (0, 6));
        row.removeFromLeft (8);
        r.rec.setBounds (row.removeFromLeft (110).reduced (0, 4));
        row.removeFromLeft (8);
        r.gain.setBounds (row.removeFromLeft (140).reduced (0, 6));
        r.mute.setBounds (row.removeFromLeft (96).reduced (0, 6));
        r.len.setBounds (row.removeFromLeft (60));
        r.load.setBounds (row.removeFromLeft (84).reduced (0, 6));
        row.removeFromLeft (4);
        r.save.setBounds (row.removeFromLeft (98).reduced (0, 6));
        row.removeFromLeft (4);
        r.clear.setBounds (row.removeFromLeft (70).reduced (0, 6));
        auto wv = b.removeFromTop (24);
        wv.removeFromLeft (150);
        r.wave.setBounds (wv.reduced (0, 3));
    }
    b.removeFromTop (6);
    auto tr = b.removeFromTop (36);
    playBtn.setBounds (tr.removeFromLeft (80).reduced (0, 3));
    tr.removeFromLeft (6);
    stopBtn.setBounds (tr.removeFromLeft (80).reduced (0, 3));
    tr.removeFromLeft (6);
    homeBtn.setBounds (tr.removeFromLeft (110).reduced (0, 3));
    tr.removeFromLeft (14);
    timeLabel.setBounds (tr.removeFromLeft (190));
    latencyLabel.setBounds (tr.removeFromLeft (120));
    latency.setBounds (tr.removeFromLeft (260).reduced (0, 6));

    b.removeFromTop (14);
    helpLabel.setBounds (b.removeFromTop (58));
    auto sel = b.removeFromTop (34);
    titleA.setBounds (sel.removeFromLeft (50));
    aBox.setBounds (sel.removeFromLeft (190).reduced (0, 4));
    sel.removeFromLeft (14);
    titleB.setBounds (sel.removeFromLeft (50));
    bBox.setBounds (sel.removeFromLeft (190).reduced (0, 4));
    sel.removeFromLeft (20);
    strengthLabel.setBounds (sel.removeFromLeft (52));
    strength.setBounds (sel.removeFromLeft (170).reduced (0, 6));
    sel.removeFromLeft (10);
    biasLabel.setBounds (sel.removeFromLeft (80));
    bassBias.setBounds (sel.removeFromLeft (170).reduced (0, 6));
    auto act = b.removeFromTop (38);
    analyseBtn.setBounds (act.removeFromLeft (130).reduced (0, 4));
    act.removeFromLeft (10);
    const auto g = graphArea();
    reportLabel.setBounds (act.getX() + 0, act.getY() - 2, act.getWidth(), 74);
    // Aktionen unter der Grafik
    auto bot = Rectangle<int> (16, g.getBottom() + 8, getWidth() - 32, 36);
    applyA.setBounds (bot.removeFromLeft (230).reduced (0, 3));
    bot.removeFromLeft (8);
    applyB.setBounds (bot.removeFromLeft (230).reduced (0, 3));
    bot.removeFromLeft (20);
    guitarBtn.setBounds (bot.removeFromLeft (130).reduced (0, 3));
    bot.removeFromLeft (8);
    bassBtn.setBounds (bot.removeFromLeft (130).reduced (0, 3));
    bot.removeFromLeft (20);
    saveBtn.setBounds (bot.removeFromLeft (150).reduced (0, 3));
    bot.removeFromLeft (8);
    loadBtn.setBounds (bot.removeFromLeft (140).reduced (0, 3));
    auto pr = Rectangle<int> (16, bot.getBottom() + 8, getWidth() - 32, 32);
    platzInLabelA.setBounds (pr.removeFromLeft (150));
    platzInA.setBounds (pr.removeFromLeft (200).reduced (0, 4));
    pr.removeFromLeft (14);
    platzInLabelB.setBounds (pr.removeFromLeft (160));
    platzInB.setBounds (pr.removeFromLeft (200).reduced (0, 4));
    pr.removeFromLeft (14);
    platzOn.setBounds (pr.removeFromLeft (200).reduced (0, 4));
    statusLabel.setBounds (16, pr.getBottom() + 14, getWidth() - 32, 22);
}

void TracksPanel::paint (Graphics& g)
{
    g.fillAll (Theme::bg);
    const auto gr = graphArea();
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (gr.toFloat(), 6.0f);
    auto top = gr.reduced (4);
    auto bottom = top.removeFromBottom (top.getHeight() * 40 / 100);
    const auto& bf = MatchEQBlock::bandFreqs();
    auto xOf = [&] (Rectangle<int> r, float f) { return (float) r.getX() + 6 + (float) (std::log (f / 30.0) / std::log (16000.0 / 30.0)) * (float) (r.getWidth() - 12); };
    auto grid = [&] (Rectangle<int> r, bool labels)
    {
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            g.setColour (Theme::line);
            g.drawVerticalLine ((int) xOf (r, f), (float) r.getY(), (float) r.getBottom());
            if (labels)
            {
                g.setFont (Fonts::body (11.0f));
                g.setColour (Theme::textFaint);
                g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), (int) xOf (r, f) + 2, r.getBottom() - 14, 30, 14, Justification::left);
            }
        }
    };
    grid (top, false);
    grid (bottom, true);
    const Colour colA = Theme::accent, colB = Colour (0xff60a5fa);
    auto plot = [&] (Rectangle<int> r, const std::vector<float>& v, Colour c, float lo, float hi, float offset, float th)
    {
        if (v.size() != bf.size()) return;
        Path p;
        bool started = false;
        for (size_t i = 0; i < bf.size(); ++i)
        {
            if (bf[i] < 30 || bf[i] > 16000) continue;
            const float val = jlimit (lo, hi, v[i] + offset);
            const float y = (float) r.getBottom() - (val - lo) / (hi - lo) * (float) r.getHeight();
            if (! started) { p.startNewSubPath (xOf (r, bf[i]), y); started = true; }
            else p.lineTo (xOf (r, bf[i]), y);
        }
        g.setColour (c);
        g.strokePath (p, PathStrokeType (th));
    };
    g.setFont (Fonts::body (12.0f));
    g.setColour (Theme::textFaint);
    g.drawText (String::fromUTF8 ("Spektrum beim gemeinsamen Spielen"), top.getX() + 8, top.getY() + 2, 300, 14, Justification::left);
    g.drawText (String::fromUTF8 ("Korrektur (dB)"), bottom.getX() + 8, bottom.getY() + 2, 200, 14, Justification::left);
    g.setColour (Theme::line);
    g.drawHorizontalLine (bottom.getCentreY(), (float) bottom.getX() + 4, (float) bottom.getRight() - 4);
    if (haveResult)
    {
        if (! result.ltasA.empty())
        {
            const float mA = *std::max_element (result.ltasA.begin(), result.ltasA.end()), mB = *std::max_element (result.ltasB.begin(), result.ltasB.end());
            plot (top, result.ltasA, colA, -60.0f, 0.0f, -mA, 2.0f);
            plot (top, result.ltasB, colB, -60.0f, 0.0f, -mB, 2.0f);
        }
        plot (bottom, result.curveA, colA, -12.0f, 12.0f, 0.0f, 2.0f);
        plot (bottom, result.curveB, colB, -12.0f, 12.0f, 0.0f, 2.0f);
        g.setFont (Fonts::bodyBold (12.0f));
        g.setColour (colA);
        g.drawText ("Spur A", gr.getRight() - 150, gr.getY() + 6, 60, 14, Justification::left);
        g.setColour (colB);
        g.drawText ("Spur B", gr.getRight() - 80, gr.getY() + 6, 60, 14, Justification::left);
    }
}

TracksWindow::TracksWindow (TitanProcessor& p)
    : DocumentWindow (String::fromUTF8 ("NAM Player  -  Spuren & Platz-Assistent"), Theme::bg, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar (true);
    setContentOwned (new TracksPanel (p), false);
    setResizable (true, false);
    setResizeLimits (980, 760, 3000, 2000);
    centreWithSize (1040, 940);
}
} // namespace dtm
