#include "Overlays.h"
#include "Tips.h"

#include "../DSP/NamBlock.h"

namespace dtm
{
// ================================================================== Overlay
void Overlay::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (Colours::black.withAlpha (0.62f));
    auto p = panel().toFloat();
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (p.translated (0, 6).expanded (4), 14.0f);
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (p, 12.0f);
    g.setColour (Theme::lineHi);
    g.drawRoundedRectangle (p.reduced (0.5f), 12.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (Theme::text);
        g.setFont (Fonts::title (24.0f));
        g.drawText (title, p.reduced (24, 16).removeFromTop (30), Justification::centredLeft);
    }
}

// ================================================================== Tuner
TunerOverlay::TunerOverlay (TitanProcessor& p) : Overlay (640, 340), proc (p)
{
    title = juce::String::fromUTF8 ("STIMMGERÄT");
    buf.assign (8192, 0.0f);
    int id = 1;
    for (auto& t : tuningList()) tuningBox.addItem (juce::String::fromUTF8 (t.name), id++);
    tuningBox.setSelectedId (1, juce::dontSendNotification);
    tuningBox.setTooltip (juce::String::fromUTF8 ("Stimmung wählen: Gitarre, Bass, Drop-Stimmungen oder chromatisch"));
    addAndMakeVisible (tuningBox);
    addAndMakeVisible (mute);
    addAndMakeVisible (close);
    mute.getProperties().set ("accent", (juce::int64) Theme::good.getARGB());
    muteAttach = std::make_unique<juce::ParameterAttachment> (*proc.globalParam ("tunermute"), [this] (float v) { mute.setToggleState (v >= 0.5f, juce::dontSendNotification); });
    mute.onClick = [this] { muteAttach->setValueAsCompleteGesture (mute.getToggleState() ? 1.0f : 0.0f); };
    muteAttach->sendInitialUpdate();
    close.onClick = [this] { if (onClose) onClose(); };
    Tips::apply (*this);
}

void TunerOverlay::visibilityChanged()
{
    proc.tunerVisible.store (isVisible());
    if (isVisible())
    {
        tuner.setSampleRate (proc.getCurrentSampleRate());
        startTimerHz (30);
    }
    else stopTimer();
}

void TunerOverlay::timerCallback()
{
    int n;
    while ((n = proc.readTunerSamples (buf.data(), (int) buf.size())) > 0)
        tuner.push (buf.data(), n);
    res = tuner.analyse();
    float cents = 0;
    if (res.valid)
    {
        const auto& tun = tuningList()[(size_t) juce::jlimit (0, (int) tuningList().size() - 1, tuningBox.getSelectedItemIndex())];
        cents = (float) matchString (tun, res.freq).cents;
    }
    const float target = res.valid ? juce::jlimit (-50.0f, 50.0f, cents) : 0.0f;
    needle += (target - needle) * 0.35f;
    repaint();
}

void TunerOverlay::resized()
{
    tuningBox.setBounds (panel().getX() + 150, panel().getY() + 6, panel().getWidth() - 174, 24);
    auto p = panel().reduced (24, 18);
    auto bottom = p.removeFromBottom (36);
    close.setBounds (bottom.removeFromRight (120));
    mute.setBounds (bottom.removeFromLeft (240));
}

void TunerOverlay::paint (juce::Graphics& g)
{
    using namespace juce;
    Overlay::paint (g);
    auto p = panel().toFloat().reduced (24, 18);
    p.removeFromTop (34);
    p.removeFromBottom (44);
    // Ziel: nächste Saite der gewählten Stimmung (oder chromatisch)
    const auto& tun = tuningList()[(size_t) juce::jlimit (0, (int) tuningList().size() - 1, tuningBox.getSelectedItemIndex())];
    StringMatch sm;
    if (res.valid) sm = matchString (tun, res.freq);
    const float cents = res.valid ? (float) sm.cents : 0.0f;
    const bool inTune = res.valid && std::abs (cents) < 3.0f;
    const auto col = ! res.valid ? Theme::textFaint : inTune ? Theme::good : (std::abs (cents) < 15 ? Theme::warn : Theme::bad);

    // Notenname bzw. Saite
    auto noteArea = p.removeFromLeft (180);
    g.setColour (col);
    g.setFont (Fonts::title (110.0f));
    juce::String big = juce::String::fromUTF8 ("\xe2\x80\x93");
    if (res.valid) big = Tuner::noteName (((int) sm.targetMidi % 12 + 12) % 12);
    g.drawText (big, noteArea.withTrimmedBottom (30), Justification::centred);
    g.setFont (Fonts::label (18.0f));
    g.setColour (Theme::textDim);
    if (res.valid)
    {
        juce::String info = midiNoteName ((int) sm.targetMidi) + juce::String::fromUTF8 ("  ·  ") + String (res.freq, 1) + " Hz";
        if (sm.index >= 0) info = juce::String::fromUTF8 ("Saite ") + String (sm.index + 1) + "  ·  " + info;
        g.drawText (info, noteArea.removeFromBottom (30), Justification::centred);
    }

    // Skala
    auto scale = p.reduced (10, 30);
    const float cy = scale.getCentreY();
    for (int c = -50; c <= 50; c += 5)
    {
        const float x = scale.getX() + scale.getWidth() * (c + 50) / 100.0f;
        const float h = c == 0 ? 60.0f : (c % 25 == 0 ? 38.0f : 20.0f);
        g.setColour (c == 0 ? Theme::good : Theme::lineHi);
        g.fillRect (x - (c == 0 ? 1.5f : 0.75f), cy - h * 0.5f, c == 0 ? 3.0f : 1.5f, h);
        if (c % 25 == 0)
        {
            g.setColour (Theme::textFaint);
            g.setFont (Fonts::label (13.0f));
            g.drawText ((c > 0 ? "+" : "") + String (c), Rectangle<float> (x - 20, cy + 34, 40, 16), Justification::centred);
        }
    }
    // Zeiger
    const float nx = scale.getX() + scale.getWidth() * (needle + 50.0f) / 100.0f;
    g.setColour (col.withAlpha (0.25f));
    g.fillRoundedRectangle (Rectangle<float> (16, 84).withCentre ({ nx, cy }), 6.0f);
    g.setColour (col);
    g.fillRoundedRectangle (Rectangle<float> (5, 78).withCentre ({ nx, cy }), 2.5f);
    g.setFont (Fonts::label (16.0f));
    g.setColour (Theme::textDim);
    if (res.valid)
        g.drawText ((cents >= 0 ? "+" : "") + String (cents, 1) + " Cent", scale.withY (scale.getY() - 26).withHeight (20), Justification::centred);
    else
        g.drawText (juce::String::fromUTF8 ("Saite anschlagen …"), scale.withY (scale.getY() - 26).withHeight (20), Justification::centred);
}

// ================================================================== MIDI
MidiOverlay::MidiOverlay (TitanProcessor& p) : Overlay (760, 560), proc (p)
{
    title = juce::String::fromUTF8 ("MIDI  ·  FCB1010  ·  EINGANG");
    addAndMakeVisible (pcEnable);
    pcEnable.setToggleState (proc.getMidi().programChangeEnabled.load(), juce::dontSendNotification);
    pcEnable.onClick = [this] { proc.getMidi().programChangeEnabled.store (pcEnable.getToggleState()); };

    channel.addItem (juce::String::fromUTF8 ("Omni (alle Kanäle)"), 1);
    for (int i = 1; i <= 16; ++i) channel.addItem ("Kanal " + juce::String (i), i + 1);
    channel.setSelectedId (proc.getMidi().channel.load() + 1, juce::dontSendNotification);
    channel.onChange = [this] { proc.getMidi().channel.store (channel.getSelectedId() - 1); };
    addAndMakeVisible (channel);

    offset.addItem ("PC 0 = erstes Preset", 1);
    offset.addItem ("PC 1 = erstes Preset", 2);
    offset.setSelectedId (proc.getMidi().programOffset.load() + 1, juce::dontSendNotification);
    offset.onChange = [this] { proc.getMidi().programOffset.store (offset.getSelectedId() - 1); };
    addAndMakeVisible (offset);

    inputChannel.addItemList ({ "Eingang: Links / 1", "Eingang: Rechts / 2", "Eingang: Summe" }, 1);
    inputAttach = std::make_unique<juce::ComboBoxParameterAttachment> (*proc.globalParam ("inch"), inputChannel);
    inputChannel.setTooltip ("Auf welchem Interface-Kanal steckt die Gitarre?");
    addAndMakeVisible (inputChannel);

    for (auto* s : { &exp1, &exp2 })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);
    }
    exp1.getProperties().set ("accent", (juce::int64) BlockRegistry::categoryColour (Category::Filter).getARGB());
    exp2.getProperties().set ("accent", (juce::int64) BlockRegistry::categoryColour (Category::Utility).getARGB());
    exp1Attach = std::make_unique<juce::SliderParameterAttachment> (*proc.globalParam ("exp1"), exp1);
    exp2Attach = std::make_unique<juce::SliderParameterAttachment> (*proc.globalParam ("exp2"), exp2);

    defaults.onClick = [this]
    {
        proc.getMidi().resetToDefaults (proc.globalParam ("exp1")->getParameterIndex(), proc.globalParam ("exp2")->getParameterIndex());
        refreshList();
    };
    clearAll.onClick = [this]
    {
        for (auto& e : proc.getMidi().getMappings()) proc.getMidi().clearParam (e.param);
        refreshList();
    };
    close.onClick = [this] { if (onClose) onClose(); };
    for (auto* b : { &defaults, &clearAll, &close }) addAndMakeVisible (b);
    view.setViewedComponent (&listHolder, false);
    view.setScrollBarsShown (true, false);
    addAndMakeVisible (view);
    refreshList();
    startTimerHz (10);
    Tips::set (channel, "MIDI-Kanal, auf dem der Fußcontroller sendet");
    Tips::set (offset, "Verschiebung der Preset-Nummern bei Program Change");
    Tips::set (exp1, "Expression-Pedal 1 (Anzeige und Testwert)");
    Tips::set (exp2, "Expression-Pedal 2 (Anzeige und Testwert)");
    Tips::apply (*this);
}

juce::String MidiOverlay::paramLabel (int index) const
{
    auto params = proc.getParameters();
    if (index < 0 || index >= params.size()) return "?";
    auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[index]);
    if (p == nullptr) return "?";
    const auto id = p->paramID;
    if (id.startsWith ("s"))
    {
        const int slot = id.substring (1).getIntValue();
        const auto t = proc.getSlotType (slot);
        const auto& info = BlockRegistry::get().info (t);
        juce::String base = "Block " + juce::String (slot + 1) + " (" + info.shortName + ")";
        if (id.endsWith ("on")) return base + juce::String::fromUTF8 ("  ·  An/Aus");
        const int pi = id.fromFirstOccurrenceOf ("p", false, false).getIntValue();
        if (pi < (int) info.params.size()) return base + juce::String::fromUTF8 ("  ·  ") + info.params[(size_t) pi].name;
        return base + juce::String::fromUTF8 ("  ·  P") + juce::String (pi + 1);
    }
    return p->getName (64);
}

void MidiOverlay::refreshList()
{
    rows.clear();
    auto maps = proc.getMidi().getMappings();
    lastCount = maps.size();
    int y = 0;
    for (auto& e : maps)
    {
        auto* r = rows.add (new Row());
        r->text = "CC " + juce::String (e.cc).paddedLeft ('0', 3) + juce::String::fromUTF8 ("   →   ") + paramLabel (e.param) + (e.toggle ? "   (Schalter)" : "");
        const int pIndex = e.param;
        r->del.onClick = [this, pIndex] { proc.getMidi().clearParam (pIndex); juce::MessageManager::callAsync ([this] { refreshList(); }); };
        r->setBounds (0, y, view.getWidth() - 10, 32);
        listHolder.addAndMakeVisible (r);
        y += 34;
    }
    listHolder.setSize (juce::jmax (10, view.getWidth() - 10), juce::jmax (y, 10));
}

void MidiOverlay::timerCallback()
{
    auto& m = proc.getMidi();
    juce::String msg;
    if (m.lastCC.load() >= 0) msg = "Letzter CC: " + juce::String (m.lastCC.load()) + " = " + juce::String (m.lastValue.load());
    if (m.lastProgram.load() >= 0) msg << "     Letzter PC: " << m.lastProgram.load();
    if (m.getLearnParam() >= 0) msg = juce::String::fromUTF8 ("MIDI-Learn aktiv: bewege jetzt Pedal / Schalter …");
    if (msg != lastMsg) { lastMsg = msg; repaint(); }
    if (m.getMappings().size() != lastCount) refreshList();
}

void MidiOverlay::resized()
{
    auto p = panel().reduced (24, 18);
    p.removeFromTop (40);
    auto row = p.removeFromTop (32);
    pcEnable.setBounds (row.removeFromLeft (300));
    offset.setBounds (row.removeFromRight (200));
    row.removeFromRight (10);
    channel.setBounds (row.removeFromRight (180));
    p.removeFromTop (14);
    auto expRow = p.removeFromTop (28);
    inputChannel.setBounds (expRow.removeFromRight (180));
    expRow.removeFromLeft (110);
    exp1.setBounds (expRow.removeFromLeft (150));
    expRow.removeFromLeft (124);
    exp2.setBounds (expRow.removeFromLeft (150));
    p.removeFromTop (40);
    auto bottom = p.removeFromBottom (36);
    close.setBounds (bottom.removeFromRight (120));
    bottom.removeFromRight (10);
    clearAll.setBounds (bottom.removeFromRight (130));
    bottom.removeFromRight (10);
    defaults.setBounds (bottom.removeFromRight (170));
    p.removeFromBottom (74);
    view.setBounds (p);
    refreshList();
}

void MidiOverlay::paint (juce::Graphics& g)
{
    using namespace juce;
    Overlay::paint (g);
    auto p = panel().reduced (24, 18);
    g.setFont (Fonts::label (14.0f));
    g.setColour (Theme::textDim);
    auto expRow = p.withTrimmedTop (40 + 32 + 14).withHeight (28);
    g.drawText ("EXPRESSION 1", expRow.withWidth (116), Justification::centredLeft);
    g.drawText ("EXPRESSION 2", expRow.withTrimmedLeft (270).withWidth (116), Justification::centredLeft);
    auto listTitle = p.withTrimmedTop (40 + 32 + 14 + 28 + 14).withHeight (20);
    g.drawText (juce::String::fromUTF8 ("ZUORDNUNGEN (CC  →  PARAMETER)"), listTitle, Justification::centredLeft);
    g.setColour (proc.getMidi().getLearnParam() >= 0 ? Theme::accent : Theme::good);
    g.drawText (lastMsg, listTitle, Justification::centredRight);

    auto help = p.withTrimmedBottom (40).removeFromBottom (70);
    g.setColour (Theme::textFaint);
    g.setFont (Fonts::body (13.5f));
    g.drawFittedText (String::fromUTF8 ("FCB1010 per USB-MIDI-Interface anschließen. Standalone: unter \"Optionen\" den MIDI-Eingang aktivieren; in der DAW MIDI auf die Spur legen.\n"
                                        "Expression A (CC 27) steuert Expression 1 (Wah), Expression B (CC 7) Expression 2 (Volume). "
                                        "Fußschalter senden Program Change (Presets) – oder per Rechtsklick auf einen Regler/Block-Schalter → MIDI-Learn beliebig zuordnen. "
                                        "Audio: ") + proc.getAudioDiagnostics(),
                      help, Justification::topLeft, 4);
}

// ================================================================== Speichern
SaveOverlay::SaveOverlay (TitanProcessor& p) : Overlay (520, 210), proc (p)
{
    title = "PRESET SPEICHERN";
    name.setFont (Fonts::body (18.0f));
    name.setJustification (juce::Justification::centredLeft);
    name.setIndents (10, 6);
    name.onReturnKey = [this] { doSave(); };
    name.onEscapeKey = [this] { if (onClose) onClose(); };
    addAndMakeVisible (name);
    ok.getProperties().set ("accent", (juce::int64) Theme::accent.getARGB());
    ok.setToggleState (true, juce::dontSendNotification);
    ok.onClick = [this] { doSave(); };
    cancel.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (ok);
    addAndMakeVisible (cancel);
    Tips::set (name, "Name des neuen Presets");
    ok.setTooltip (juce::String::fromUTF8 ("Preset unter diesem Namen speichern"));
    Tips::apply (*this);
}

void SaveOverlay::show()
{
    error.clear();
    name.setText (proc.getCurrentPresetName(), juce::dontSendNotification);
    name.selectAll();
    setVisible (true);
    name.grabKeyboardFocus();
}

void SaveOverlay::doSave()
{
    const auto n = name.getText().trim();
    if (n.isEmpty()) { error = "Bitte einen Namen eingeben"; repaint(); return; }
    if (! proc.saveUserPreset (n)) { error = "Speichern fehlgeschlagen"; repaint(); return; }
    if (onSaved) onSaved();
    if (onClose) onClose();
}

void SaveOverlay::resized()
{
    auto p = panel().reduced (24, 18);
    p.removeFromTop (44);
    name.setBounds (p.removeFromTop (40));
    auto b = p.removeFromBottom (36);
    ok.setBounds (b.removeFromRight (130));
    b.removeFromRight (10);
    cancel.setBounds (b.removeFromRight (130));
}

void SaveOverlay::paint (juce::Graphics& g)
{
    Overlay::paint (g);
    auto p = panel().reduced (24, 18);
    g.setFont (Fonts::body (13.5f));
    g.setColour (error.isNotEmpty() ? Theme::bad : Theme::textFaint);
    g.drawText (error.isNotEmpty() ? error : "Ordner: " + proc.getPresets().getUserFolder().getFullPathName(),
                p.withTrimmedTop (92).withHeight (24), juce::Justification::centredLeft);
}

// ================================================================== Metronom
static int gNodRate = 0, gNodAmt = 1;   // Kopfnicker-Duo: Tempo (0 normal, 1 halb, 2 doppelt), Staerke (0 sanft, 1 normal, 2 kraeftig)
static int gMetroAnim = 1;   // gewaehlte Anzeige, bleibt waehrend der Sitzung erhalten

void MetronomeOverlay::setAnim (int index) { gMetroAnim = index; }

MetronomeOverlay::MetronomeOverlay (TitanProcessor& p) : Overlay (600, 470), proc (p)
{
    title = juce::String::fromUTF8 ("METRONOM");
    bpm.setSliderStyle (juce::Slider::LinearHorizontal);
    bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    bpm.setRange (30.0, 300.0, 1.0);
    bpm.setValue (proc.getMetronomeBpm(), juce::dontSendNotification);
    bpm.setTextValueSuffix (" BPM");
    bpm.onValueChange = [this] { proc.setMetronome (proc.isMetronomeOn(), (float) bpm.getValue(), proc.getMetronomeVolume()); };
    volume.setSliderStyle (juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    volume.setRange (0.0, 100.0, 1.0);
    volume.setValue (proc.getMetronomeVolume() * 100.0, juce::dontSendNotification);
    volume.setTextValueSuffix (" %");
    volume.onValueChange = [this] { proc.setMetronome (proc.isMetronomeOn(), (float) bpm.getValue(), (float) volume.getValue() / 100.0f); };
    startBtn.getProperties().set ("accent", (juce::int64) Theme::good.getARGB());
    startBtn.onClick = [this] { proc.setMetronome (! proc.isMetronomeOn(), (float) bpm.getValue(), (float) volume.getValue() / 100.0f); };
    tapBtn.onClick = [this] { tap(); };
    close.onClick = [this] { if (onClose) onClose(); };
    for (int n : { 2, 3, 4, 5, 6, 7, 8 }) beatsBox.addItem (juce::String (n) + " Schläge", n);
    beatsBox.setSelectedId (proc.getMetronomeBeats(), juce::dontSendNotification);
    beatsBox.onChange = [this] { proc.setMetronomeBeats (beatsBox.getSelectedId()); };
    animBox.addItem (juce::String::fromUTF8 ("Anzeige: aus"), 1);
    animBox.addItem (juce::String::fromUTF8 ("Pendel: Gitarre mit Männchen"), 2);
    animBox.addItem (juce::String::fromUTF8 ("Läufer (vor und zurück)"), 3);
    animBox.addItem (juce::String::fromUTF8 ("Hüpfender Ball"), 4);
    animBox.addItem (juce::String::fromUTF8 ("Nickender Smiley"), 5);
    animBox.addItem (juce::String::fromUTF8 ("Tanzende Note"), 6);
    animBox.addItem (juce::String::fromUTF8 ("Kopfnicker-Duo: gemeinsam"), 7);
    animBox.addItem (juce::String::fromUTF8 ("Kopfnicker-Duo: versetzt"), 8);
    nodRateBox.addItem ("Tempo: normal", 1); nodRateBox.addItem ("Tempo: halb", 2); nodRateBox.addItem ("Tempo: doppelt", 3);
    nodRateBox.setSelectedId (gNodRate + 1, juce::dontSendNotification);
    nodRateBox.onChange = [this] { gNodRate = nodRateBox.getSelectedId() - 1; };
    nodAmtBox.addItem (juce::String::fromUTF8 ("Stärke: sanft"), 1); nodAmtBox.addItem (juce::String::fromUTF8 ("Stärke: normal"), 2); nodAmtBox.addItem (juce::String::fromUTF8 ("Stärke: kräftig"), 3);
    nodAmtBox.setSelectedId (gNodAmt + 1, juce::dontSendNotification);
    nodAmtBox.onChange = [this] { gNodAmt = nodAmtBox.getSelectedId() - 1; };
    animBox.setSelectedId (gMetroAnim + 1, juce::dontSendNotification);
    animBox.onChange = [this] { gMetroAnim = animBox.getSelectedId() - 1; };
    for (auto* c : std::initializer_list<juce::Component*> { &bpm, &volume, &startBtn, &tapBtn, &close, &beatsBox, &animBox, &nodRateBox, &nodAmtBox }) addAndMakeVisible (c);
    Tips::set (bpm, "Tempo in Schlägen pro Minute");
    Tips::set (volume, "Lautstärke des Klicks");
    Tips::set (beatsBox, "Schläge pro Takt (der erste wird betont)");
    Tips::set (animBox, "Wie der Takt angezeigt wird (Pendel, Blinken …)");
    Tips::set (nodRateBox, "Geschwindigkeit der Nick-Bewegung in der Anzeige");
    Tips::set (nodAmtBox, "Stärke der Nick-Bewegung in der Anzeige");
    Tips::apply (*this);
}

void MetronomeOverlay::visibilityChanged()
{
    if (isVisible()) { lastBeat = proc.getBeatCount(); startTimerHz (30); }
    else stopTimer();
}

void MetronomeOverlay::tap()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (! taps.empty() && now - taps.back() > 2500.0) taps.clear();
    taps.push_back (now);
    if (taps.size() > 6) taps.erase (taps.begin());
    if (taps.size() >= 2)
    {
        double sum = 0;
        for (size_t i = 1; i < taps.size(); ++i) sum += taps[i] - taps[i - 1];
        const double avg = sum / (double) (taps.size() - 1);
        bpm.setValue (juce::jlimit (30.0, 300.0, std::round (60000.0 / avg)), juce::sendNotificationSync);
    }
}

void MetronomeOverlay::timerCallback()
{
    const unsigned int b = proc.getBeatCount();
    if (b != lastBeat)
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (lastBeatMs > 0.0 && now - lastBeatMs < 3000.0) beatPeriodMs = now - lastBeatMs;
        lastBeatMs = now; lastBeat = b; flash = 1.0f; barPos = proc.getBeatInBar();
    }
    flash *= 0.8f;
    {   // Phase seit dem letzten Schlag, Pendelausschlag und Feder fuers nachschwingende Maennchen
        const bool on = proc.isMetronomeOn();
        double ph = 0.0;
        if (on && lastBeatMs > 0.0) ph = juce::jlimit (0.0, 1.0, (juce::Time::getMillisecondCounterHiRes() - lastBeatMs) / beatPeriodMs);
        phNow = (float) ph;
        const int dir = (lastBeat & 1u) ? 1 : -1;
        swingNow = on ? (float) (dir * std::cos (ph * juce::MathConstants<double>::pi)) : 0.0f;
        const float dt = 1.0f / 30.0f, target = -swingNow * 0.55f;
        manVel += (-60.0f * (manAng - target) - 5.0f * manVel) * dt;   // Feder mit Daempfung: Maennchen hinkt hinterher und wackelt
        manAng += manVel * dt;
    }
    startBtn.setButtonText (proc.isMetronomeOn() ? juce::String::fromUTF8 ("Stopp") : juce::String ("Start"));
    startBtn.getProperties().set ("accent", (juce::int64) (proc.isMetronomeOn() ? Theme::bad : Theme::good).getARGB());
    repaint();
}

void MetronomeOverlay::resized()
{
    auto p = panel().reduced (28, 18);
    p.removeFromTop (44);
    auto bottom = p.removeFromBottom (40);
    close.setBounds (bottom.removeFromRight (130));
    bottom.removeFromRight (10);
    tapBtn.setBounds (bottom.removeFromRight (130));
    bottom.removeFromRight (10);
    startBtn.setBounds (bottom.removeFromLeft (150));
    p.removeFromTop (220);
    bpm.setBounds (p.removeFromTop (30));
    p.removeFromTop (14);
    volume.setBounds (p.removeFromTop (30));
    p.removeFromTop (14);
    auto row = p.removeFromTop (28);
    beatsBox.setBounds (row.removeFromLeft (100));
    row.removeFromLeft (10);
    animBox.setBounds (row.removeFromLeft (184));
    row.removeFromLeft (10);
    nodRateBox.setBounds (row.removeFromLeft (118));
    row.removeFromLeft (10);
    nodAmtBox.setBounds (row.removeFromLeft (112));
}

void MetronomeOverlay::paint (juce::Graphics& g)
{
    using namespace juce;
    Overlay::paint (g);
    auto area = panel().reduced (28, 18).withTrimmedTop (44).withHeight (200);
    const bool on = proc.isMetronomeOn();
    const double bpmV = bpm.getValue();
    const int beats = proc.getMetronomeBeats();

    // Blinkkreis (Betonung auf Eins in anderer Farbe)
    const float d = 96.0f;
    auto circle = Rectangle<float> (d, d).withCentre ({ (float) area.getX() + 56.0f, (float) area.getY() + 52.0f });
    const bool downbeat = barPos == 0;
    const Colour beatCol = downbeat ? Theme::good : Theme::accent;
    g.setColour (Theme::bgDeep);
    g.fillEllipse (circle);
    g.setColour ((on ? beatCol : Theme::textFaint).withAlpha (0.25f + 0.75f * flash));
    g.fillEllipse (circle.reduced (6.0f + (1.0f - flash) * 4.0f));

    // BPM-Zahl und Tempobegriff
    g.setColour (Theme::text);
    g.setFont (Fonts::title (38.0f));
    g.drawText (String ((int) std::round (bpmV)) + " BPM", Rectangle<float> (area.getX() + 120.0f, circle.getY() - 4.0f, 240.0f, 48.0f), Justification::centredLeft);
    const char* tempo = bpmV < 60 ? "Largo" : bpmV < 76 ? "Adagio" : bpmV < 108 ? "Andante" : bpmV < 120 ? "Moderato" : bpmV < 156 ? "Allegro" : bpmV < 176 ? "Vivace" : "Presto";
    g.setFont (Fonts::label (15.0f));
    g.setColour (Theme::textFaint);
    g.drawText (String (tempo) + "  ·  " + String (beats) + " Schläge pro Takt", Rectangle<float> (area.getX() + 122.0f, circle.getY() + 46.0f, 260.0f, 20.0f), Justification::centredLeft);

    // Animation rechts (Auswahl ueber das Menue); alles im Takt der echten Schlaege
    {
        const float cx = (float) area.getRight() - 78.0f, top = (float) area.getY() + 6.0f;
        const float t = (float) Time::getMillisecondCounterHiRes() * 0.001f;
        const float ang = -swingNow * 0.55f;
        const float s = 0.86f;
        auto stroke = [&] (Colour c, float w) { g.setColour (c); return PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded); };
        if (gMetroAnim == 1)
        {
            // Balken bleibt; daran haengt die Gitarre (Kopfplatte oben), darunter an einem Seil das Maennchen
            g.setColour (Theme::textFaint);
            g.drawLine (cx - 40.0f, top, cx + 40.0f, top, 3.0f);
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::rotation (ang).scaled (s).translated (cx, top));
            // Hals + Kopfplatte
            g.setColour (Colour (0xff8a5a2b));
            g.fillRoundedRectangle (-4.0f, 6.0f, 8.0f, 50.0f, 2.0f);
            g.setColour (Colour (0xff3a2a1a));
            g.fillRoundedRectangle (-6.0f, 0.0f, 12.0f, 14.0f, 3.0f);
            g.setColour (Colour (0xffc0c0c0));
            for (int k = 0; k < 3; ++k) { g.fillEllipse (-9.0f, 2.0f + k * 4.0f, 3.0f, 3.0f); g.fillEllipse (6.0f, 2.0f + k * 4.0f, 3.0f, 3.0f); }
            // Korpus
            g.setColour (Theme::accent);
            g.fillEllipse (-15.0f, 50.0f, 30.0f, 26.0f);
            g.fillEllipse (-19.0f, 66.0f, 38.0f, 34.0f);
            g.setColour (Theme::bgDeep);
            g.fillEllipse (-6.0f, 66.0f, 12.0f, 12.0f);
            g.fillRoundedRectangle (-9.0f, 88.0f, 18.0f, 3.0f, 1.5f);
            // Seil unten am Korpus, daran das Maennchen (eigene Feder-Auslenkung = wackelt nach)
            const float rel = (manAng - ang) * 1.6f;   // Auslenkung gegenueber der Gitarre
            Graphics::ScopedSaveState s2 (g);
            g.addTransform (AffineTransform::rotation (rel, 0.0f, 100.0f));
            g.setColour (Theme::textFaint);
            g.drawLine (0.0f, 100.0f, 0.0f, 112.0f, 1.5f);
            g.setColour (Theme::text);
            const float wig = std::sin (t * 9.0f) * (4.0f + 14.0f * std::min (1.0f, std::abs (manVel) * 0.5f));
            g.drawEllipse (-6.0f, 112.0f, 12.0f, 12.0f, 2.0f);                              // Kopf
            g.drawLine (0.0f, 124.0f, 0.0f, 142.0f, 2.0f);                                  // Koerper
            g.drawLine (0.0f, 128.0f, -9.0f, 114.0f, 2.0f);                                 // Arme halten das Seil
            g.drawLine (0.0f, 128.0f, 9.0f, 114.0f, 2.0f);
            g.drawLine (0.0f, 142.0f, -6.0f - wig * 0.4f, 156.0f, 2.0f);                    // Beine wackeln
            g.drawLine (0.0f, 142.0f, 6.0f + wig * 0.4f, 156.0f, 2.0f);
            g.fillEllipse (-2.5f, 116.0f, 2.0f, 2.0f);
            g.fillEllipse (1.5f, 116.0f, 2.0f, 2.0f);
        }
        else if (gMetroAnim == 2)
        {
            // Laeufer: pro Schlag eine Strecke, dann zurueck; Beine schreiten im Takt
            const float w = 120.0f;
            const float x0 = cx - w * 0.5f, y0 = top + 80.0f;
            g.setColour (Theme::textFaint);
            g.drawLine (x0 - 10.0f, y0 + 26.0f, x0 + w + 10.0f, y0 + 26.0f, 2.0f);
            const bool fwd = (lastBeat & 1u) != 0;
            const float u = proc.isMetronomeOn() ? phNow : 0.0f;
            const float px = x0 + w * (fwd ? u : 1.0f - u);
            const float dirS = fwd ? 1.0f : -1.0f;
            const float step = std::sin (u * MathConstants<float>::twoPi * 2.0f) * 8.0f;
            const float bob = std::abs (std::sin (u * MathConstants<float>::twoPi * 2.0f)) * 2.5f;
            g.setColour (Theme::text);
            const float hy = y0 - bob;
            g.drawEllipse (px - 6.0f, hy - 30.0f, 12.0f, 12.0f, 2.0f);
            g.drawLine (px, hy - 18.0f, px, hy - 2.0f, 2.0f);
            g.drawLine (px, hy - 14.0f, px + (10.0f + step * 0.3f) * dirS, hy - 6.0f, 2.0f);
            g.drawLine (px, hy - 14.0f, px - (10.0f + step * 0.3f) * dirS, hy - 8.0f, 2.0f);
            g.drawLine (px, hy - 2.0f, px + step, y0 + 26.0f, 2.0f);
            g.drawLine (px, hy - 2.0f, px - step, y0 + 26.0f, 2.0f);
            g.setColour (Theme::accent);
            g.fillEllipse (px + 4.0f * dirS - 2.0f, hy - 26.0f, 4.0f, 4.0f);   // Blickrichtung
        }
        else if (gMetroAnim == 3)
        {
            // Ball hopst im Takt, Stauchung beim Aufprall
            const float u = proc.isMetronomeOn() ? phNow : 0.0f;
            const float h = 70.0f * (1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f));
            const float floorY = top + 108.0f;
            const float sq = (u < 0.12f || u > 0.88f) ? 0.78f : 1.0f;
            g.setColour (Theme::textFaint);
            g.drawLine (cx - 44.0f, floorY, cx + 44.0f, floorY, 2.0f);
            g.setColour (Theme::bgDeep);
            g.fillEllipse (Rectangle<float> (26.0f - h * 0.12f, 6.0f).withCentre ({ cx, floorY + 3.0f }));
            g.setColour ((barPos == 0 ? Theme::good : Theme::accent));
            const float bw = 26.0f / sq, bh = 26.0f * sq;
            g.fillEllipse (Rectangle<float> (bw, bh).withCentre ({ cx, floorY - h - bh * 0.5f }));
        }
        else if (gMetroAnim == 4)
        {
            // Smiley nickt im Takt (Kopfnicker), Mund oeffnet beim Schlag
            const float nod = proc.isMetronomeOn() ? std::cos (phNow * MathConstants<float>::pi) * -0.0f + (1.0f - phNow) * 0.35f * (barPos == 0 ? 1.3f : 1.0f) : 0.0f;
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::rotation (nod * (barPos & 1 ? -1.0f : 1.0f), cx, top + 100.0f));
            auto face = Rectangle<float> (74.0f, 74.0f).withCentre ({ cx, top + 56.0f });
            g.setColour (Colour (0xfff2c14e));
            g.fillEllipse (face);
            g.setColour (Colour (0xff2a2a2a));
            g.fillEllipse (cx - 18.0f, top + 42.0f, 9.0f, 11.0f);
            g.fillEllipse (cx + 9.0f, top + 42.0f, 9.0f, 11.0f);
            Path m; m.addCentredArc (cx, top + 52.0f, 20.0f, 12.0f + 8.0f * flash, 0.0f, MathConstants<float>::pi * 0.62f, MathConstants<float>::pi * 1.38f, true);   // symmetrisch um 6 Uhr
            g.strokePath (m, stroke (Colour (0xff2a2a2a), 3.0f));
        }
        else if (gMetroAnim == 6 || gMetroAnim == 7)
        {
            // Zwei eigene Kopfnicker: gemeinsam im Takt oder die zweite Figur um einen halben Schlag versetzt
            const bool on2 = proc.isMetronomeOn();
            auto phase = [&] (float offset)
            {
                float u = phNow;
                if (gNodRate == 1) u = 0.5f * u + ((lastBeat & 1u) ? 0.5f : 0.0f);
                else if (gNodRate == 2) u = std::fmod (u * 2.0f, 1.0f);
                return std::fmod (u + offset, 1.0f);
            };
            const float amp = gNodAmt == 0 ? 0.20f : gNodAmt == 1 ? 0.38f : 0.60f;
            auto banger = [&] (float bx, bool longHair, float u)
            {
                const float dip = on2 ? amp * (1.0f - u) * (1.0f - u) : 0.0f;       // Kopf faellt auf den Schlag und kommt zurueck
                const float lag = on2 ? amp * 0.7f * std::sin (u * MathConstants<float>::pi) : 0.0f;
                const float neckY = top + 92.0f;
                // Koerper
                g.setColour (longHair ? Colour (0xff1f9d8f) : Colour (0xff8b5cf6));
                g.fillRoundedRectangle (bx - 17.0f, neckY, 34.0f, 44.0f, 6.0f);
                g.setColour (Colour (0xff2b3139));
                g.fillRoundedRectangle (bx - 14.0f, neckY + 44.0f, 11.0f, 18.0f, 3.0f);
                g.fillRoundedRectangle (bx + 3.0f, neckY + 44.0f, 11.0f, 18.0f, 3.0f);
                g.setColour (Colour (0xffe8b98a));
                g.fillRoundedRectangle (bx - 25.0f, neckY + 6.0f, 8.0f, 26.0f, 4.0f);
                g.fillRoundedRectangle (bx + 17.0f, neckY + 6.0f, 8.0f, 26.0f, 4.0f);
                Graphics::ScopedSaveState hs (g);
                g.addTransform (AffineTransform::rotation (dip, bx, neckY));
                if (longHair)
                {
                    // lange glatte Haare, schwingen mit Verzoegerung nach
                    Graphics::ScopedSaveState hair (g);
                    g.addTransform (AffineTransform::rotation (-lag * 0.8f, bx, neckY - 38.0f));
                    g.setColour (Colour (0xff3b2a20));
                    Path hp; hp.addRoundedRectangle (bx - 22.0f, neckY - 62.0f, 44.0f, 70.0f, 18.0f);
                    g.fillPath (hp);
                }
                g.setColour (Colour (0xffe8b98a));
                g.fillEllipse (bx - 17.0f, neckY - 52.0f, 34.0f, 36.0f);
                if (longHair)
                {
                    g.setColour (Colour (0xff3b2a20));
                    g.fillRect (bx - 18.0f, neckY - 54.0f, 36.0f, 9.0f);
                    g.setColour (Colour (0xff111111));                                    // Sonnenbrille
                    g.fillRoundedRectangle (bx - 14.0f, neckY - 40.0f, 28.0f, 8.0f, 3.0f);
                }
                else
                {
                    g.setColour (Colour (0xff7c3aed));                                    // Muetze
                    g.fillRoundedRectangle (bx - 18.0f, neckY - 60.0f, 36.0f, 16.0f, 7.0f);
                    g.setColour (Colour (0xff111111));
                    g.fillEllipse (bx - 10.0f, neckY - 38.0f, 6.0f, 6.0f);
                    g.fillEllipse (bx + 4.0f, neckY - 38.0f, 6.0f, 6.0f);
                    g.setColour (Colour (0xff5b3a29));                                    // Bart
                    g.fillRoundedRectangle (bx - 13.0f, neckY - 30.0f, 26.0f, 16.0f, 8.0f);
                }
                // Mund: offener Kopfnicker-Mund auf dem Schlag
                g.setColour (Colour (0xff3a1d1d));
                const float open = on2 ? 3.0f + 4.0f * (1.0f - u) : 3.0f;
                g.fillEllipse (bx - 5.0f, neckY - (longHair ? 26.0f : 23.0f), 10.0f, open);
            };
            const float u1 = phase (0.0f), u2 = phase (gMetroAnim == 7 ? 0.5f : 0.0f);
            g.setColour (Theme::bgDeep);
            g.fillRoundedRectangle (cx - 76.0f, top + 154.0f, 152.0f, 4.0f, 2.0f);
            banger (cx - 36.0f, true, u1);
            banger (cx + 36.0f, false, u2);
        }
        else if (gMetroAnim == 5)
        {
            // Tanzende Note: wippt, dreht sich leicht, Faehnchen schwingt
            const float u = proc.isMetronomeOn() ? phNow : 0.0f;
            const float side = ((lastBeat & 1u) ? 1.0f : -1.0f) * std::cos (u * MathConstants<float>::pi);
            const float yy = top + 62.0f - 10.0f * std::sin (u * MathConstants<float>::pi);
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::rotation (-side * 0.3f, cx, yy + 22.0f).translated (side * -12.0f, 0.0f));
            g.setColour (barPos == 0 ? Theme::good : Theme::accent);
            g.fillEllipse (cx - 14.0f, yy + 20.0f, 26.0f, 20.0f);
            g.fillRect (cx + 9.0f, yy - 22.0f, 4.0f, 46.0f);
            Path flag; flag.startNewSubPath (cx + 13.0f, yy - 22.0f);
            flag.quadraticTo (cx + 34.0f, yy - 14.0f + side * 6.0f, cx + 26.0f, yy + 2.0f);
            g.strokePath (flag, stroke (barPos == 0 ? Theme::good : Theme::accent, 4.0f));
            g.setColour (Theme::bgDeep);
            g.fillEllipse (cx - 6.0f, yy + 26.0f, 4.0f, 4.0f);
        }
    }

    // Taktlampen
    const float lampD = 30.0f, gap = 12.0f;
    const float total = beats * lampD + (beats - 1) * gap;
    float x = (float) area.getCentreX() - total * 0.5f;
    const float y = (float) area.getY() + 128.0f;
    for (int i = 0; i < beats; ++i)
    {
        const bool lit = on && i == barPos;
        const Colour c = i == 0 ? Theme::good : Theme::accent;
        auto r = Rectangle<float> (lampD, lampD).withPosition (x, y);
        g.setColour (Theme::bgDeep);
        g.fillEllipse (r);
        g.setColour (c.withAlpha (lit ? (0.45f + 0.55f * flash) : 0.18f));
        g.fillEllipse (r.reduced (lit ? 3.0f - 2.0f * flash : 5.0f));
        g.setColour (Theme::text.withAlpha (0.7f));
        g.setFont (Fonts::label (13.0f));
        g.drawText (String (i + 1), r, Justification::centred);
        x += lampD + gap;
    }

    // Schlagabstand in ms
    g.setFont (Fonts::label (14.0f));
    g.setColour (Theme::textFaint);
    g.drawText (String::fromUTF8 ("Klick über den Ausgang · Betonung auf der Eins · ") + String ((int) std::round (60000.0 / juce::jmax (1.0, bpmV))) + " ms pro Schlag",
                area.withY (area.getBottom() - 6).withHeight (16), Justification::centred);
}

// ================================================================== Pegel einmessen
CalibrationOverlay::CalibrationOverlay (TitanProcessor& p) : Overlay (680, 570), proc (p)
{
    title = juce::String::fromUTF8 ("PEGEL EINMESSEN");
    autoBox.addItem (juce::String::fromUTF8 ("Aus (nur Schalter am NAM-Baustein)"), 1);
    autoBox.addItem (juce::String::fromUTF8 ("An: bei allen Modellen mit Pegelangabe"), 2);
    autoBox.addItem (juce::String::fromUTF8 ("An: bei allen Modellen (ohne Angabe +12 dBu)"), 3);
    autoBox.setSelectedId (NamBlock::getAutoLevelMode() + 1, juce::dontSendNotification);
    autoBox.setTooltip (juce::String::fromUTF8 ("Stellt den Eingang bei jedem geladenen Modell automatisch so ein, wie das Modell aufgenommen wurde (Interface-Pegel minus Modell-Pegel). Sonst wird der Eingang nur dort angepasst, wo „Pegel aus Modell“ am Baustein an ist."));
    autoBox.onChange = [this] { NamBlock::setAutoLevelMode (autoBox.getSelectedId() - 1); };
    addAndMakeVisible (autoBox);
    presetBox.addItem (juce::String::fromUTF8 ("Typische Werte (Richtwert)"), 1);
    for (int v : { 8, 10, 12, 14, 16, 18, 20 }) presetBox.addItem ("+" + juce::String (v) + " dBu", 100 + v);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.setTooltip (juce::String::fromUTF8 ("Richtwerte für den Interface-Eingangspegel bei 0 dBFS. Der echte Wert steht im Handbuch und hängt vom Gain-Regler ab – am genauesten ist „Pegel messen“."));
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id >= 100) refSlider.setValue ((double) (id - 100), juce::sendNotificationSync); };
    addAndMakeVisible (presetBox);
    refSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    refSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 24);
    refSlider.setRange (-10.0, 30.0, 0.5);
    refSlider.setTextValueSuffix (" dBu");
    refSlider.setValue (NamBlock::getInterfaceRefDbu(), juce::dontSendNotification);
    refSlider.setTooltip (juce::String::fromUTF8 ("So viel dBu liefert dein Interface-Eingang bei 0 dBFS (steht im Handbuch als maximaler Eingangspegel; hängt vom Gain-Regler am Interface ab). Wird für „Pegel aus Modell“ im NAM-Block benutzt."));
    refSlider.onValueChange = [this] { NamBlock::setInterfaceRefDbu ((float) refSlider.getValue()); };
    addAndMakeVisible (refSlider);

    outSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    outSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 24);
    outSlider.setRange (-10.0, 30.0, 0.5);
    outSlider.setTextValueSuffix (" dBu");
    outSlider.setValue (NamBlock::getInterfaceOutDbu(), juce::dontSendNotification);
    outSlider.setTooltip (juce::String::fromUTF8 ("Maximaler Pegel des Interface-Ausgangs bei voll aufgedrehtem Lautstärkeregler (MOTU M2: +16 dBu, steht im Handbuch)."));
    outSlider.onValueChange = [this] { NamBlock::setInterfaceOutDbu ((float) outSlider.getValue()); };
    addAndMakeVisible (outSlider);

    // Messung: Kabel vom Ausgang in den Gitarreneingang, Testton (-18 dBFS) an. Eingang = Ausgangspegel - 18 dB - gemessene Spitze.
    measureBtn.onClick = [this]
    {
        if (! proc.isTestToneOn()) { measureMsg = juce::String::fromUTF8 ("Erst „Testton ausgeben“ drücken, dann messen."); repaint(); return; }
        if (hold < -60.0f) { measureMsg = juce::String::fromUTF8 ("Kein Signal am Eingang – Kabel Ausgang → Eingang prüfen."); repaint(); return; }
        if (hold > -0.5f) { measureMsg = juce::String::fromUTF8 ("Eingang übersteuert – Gain am Interface zurückdrehen und neu messen."); repaint(); return; }
        const float ref = (float) outSlider.getValue() - 18.0f - hold;
        refSlider.setValue (std::round (ref * 2.0f) / 2.0f, juce::sendNotificationSync);
        measureMsg = juce::String::fromUTF8 ("Gemessen: Spitze ") + juce::String (hold, 1) + " dBFS  →  Interface-Pegel " + juce::String (ref, 1) + juce::String::fromUTF8 (" dBu übernommen.");
        repaint();
    };
    addAndMakeVisible (measureBtn);
    testBtn.onClick = [this] { proc.setTestTone (! proc.isTestToneOn()); };
    resetBtn.onClick = [this] { hold = -80.0f; holdTicks = 0; proc.resetPeaks(); };
    close.onClick = [this] { if (onClose) onClose(); };
    for (auto* c : std::initializer_list<juce::Component*> { &testBtn, &resetBtn, &close }) addAndMakeVisible (c);
    Tips::apply (*this);
}

void CalibrationOverlay::visibilityChanged()
{
    if (isVisible()) startTimerHz (30);
    else { stopTimer(); proc.setTestTone (false); }
}

void CalibrationOverlay::timerCallback()
{
    const float pk = proc.inPeak.load();
    const float db = pk > 1e-6f ? juce::Decibels::gainToDecibels (pk, -80.0f) : -80.0f;
    shown += (db - shown) * 0.5f;
    if (db > hold) { hold = db; holdTicks = 0; }
    else if (++holdTicks > 60) hold -= 0.5f;   // Spitze halten (ca. 2 s), dann langsam fallen
    testBtn.setButtonText (proc.isTestToneOn() ? juce::String::fromUTF8 ("Testton aus") : juce::String::fromUTF8 ("Testton ausgeben"));
    testBtn.getProperties().set ("accent", (juce::int64) (proc.isTestToneOn() ? Theme::warn : Theme::good).getARGB());
    repaint();
}

void CalibrationOverlay::resized()
{
    auto p = panel().reduced (28, 18);
    p.removeFromTop (44);
    auto bottom = p.removeFromBottom (40);
    p.removeFromBottom (36);   // Platz fuer die Meldung der Messung
    auto outRow = p.removeFromBottom (28);
    outRow.removeFromLeft (300);
    outSlider.setBounds (outRow);
    p.removeFromBottom (8);
    auto refRow = p.removeFromBottom (28);
    refRow.removeFromLeft (300);
    refSlider.setBounds (refRow);
    p.removeFromBottom (8);
    auto presetRow = p.removeFromBottom (28);
    presetRow.removeFromLeft (300);
    presetBox.setBounds (presetRow);
    p.removeFromBottom (8);
    auto autoRow = p.removeFromBottom (28);
    autoRow.removeFromLeft (300);
    autoBox.setBounds (autoRow);
    close.setBounds (bottom.removeFromRight (120));
    bottom.removeFromRight (10);
    resetBtn.setBounds (bottom.removeFromRight (150));
    bottom.removeFromRight (10);
    testBtn.setBounds (bottom.removeFromLeft (170));
    bottom.removeFromLeft (10);
    measureBtn.setBounds (bottom.removeFromLeft (170));
}

void CalibrationOverlay::paint (juce::Graphics& g)
{
    using namespace juce;
    Overlay::paint (g);
    auto p = panel().reduced (28, 18).withTrimmedTop (44);
    {
        auto area = panel().reduced (28, 18);
        area.removeFromBottom (40);
        auto msgRow = area.removeFromBottom (36);
        auto outRow = area.removeFromBottom (28);
        area.removeFromBottom (8);
        auto refRow = area.removeFromBottom (28);
        area.removeFromBottom (8);
        auto presetRow = area.removeFromBottom (28);
        area.removeFromBottom (8);
        auto autoRow = area.removeFromBottom (28);
        g.setFont (Fonts::body (14.0f));
        g.setColour (Theme::text);
        g.drawText (String::fromUTF8 ("Interface-Vorlage"), presetRow.removeFromLeft (290), Justification::centredLeft);
        g.drawText (String::fromUTF8 ("Automatischer Pegel (alle Modelle)"), autoRow.removeFromLeft (290), Justification::centredLeft);
        g.drawText (String::fromUTF8 ("NAM: Interface-Pegel bei 0 dBFS"), refRow.removeFromLeft (290), Justification::centredLeft);
        g.drawText (String::fromUTF8 ("Messung: Ausgang bei 0 dBFS"), outRow.removeFromLeft (290), Justification::centredLeft);
        g.setFont (Fonts::body (13.0f));
        g.setColour (measureMsg.isNotEmpty() ? Theme::accent : Theme::textFaint);
        g.drawText (measureMsg.isNotEmpty() ? measureMsg
                                            : String::fromUTF8 ("Lautsprecher aus! Kabel Ausgang L → Gitarreneingang, Lautstärke am Interface voll, Testton an, dann „Pegel messen“."),
                    msgRow, Justification::centredLeft);
    }
    p.removeFromBottom (156 + 72);
    // Skala: -60 .. 0 dBFS (Eingang vor dem Eingangsregler, also Interface-Pegel)
    auto bar = p.removeFromTop (46).reduced (0, 6).translated (0, 30);
    auto xOf = [&] (float db) { return (float) bar.getX() + (float) bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (bar.toFloat(), 6.0f);
    // Zonen: unter -18 dB zu leise, -18..-6 Ziel (grün), -6..-1 laut (gelb), über -1 Übersteuerung (rot)
    g.setColour (Theme::bad.withAlpha (0.35f)); g.fillRect (Rectangle<float> (xOf (-1.0f), (float) bar.getY(), xOf (0) - xOf (-1.0f), (float) bar.getHeight()));
    g.setColour (Theme::warn.withAlpha (0.30f)); g.fillRect (Rectangle<float> (xOf (-6.0f), (float) bar.getY(), xOf (-1.0f) - xOf (-6.0f), (float) bar.getHeight()));
    g.setColour (Theme::good.withAlpha (0.30f)); g.fillRect (Rectangle<float> (xOf (-18.0f), (float) bar.getY(), xOf (-6.0f) - xOf (-18.0f), (float) bar.getHeight()));
    // Pegel und Spitze
    g.setColour (Theme::text);
    g.fillRect (Rectangle<float> (xOf (-80) , (float) bar.getY() + 6, xOf (shown) - xOf (-80), (float) bar.getHeight() - 12));
    g.setColour (Theme::accent);
    g.fillRect (Rectangle<float> (xOf (hold) - 2.0f, (float) bar.getY() - 4, 4.0f, (float) bar.getHeight() + 8));
    g.setFont (Fonts::label (13.0f));
    g.setColour (Theme::textFaint);
    for (int db : { -60, -48, -36, -24, -18, -12, -6, 0 })
        g.drawText (String (db), Rectangle<float> (xOf ((float) db) - 20, (float) bar.getBottom() + 4, 40, 16), Justification::centred);

    g.setFont (Fonts::title (44.0f));
    g.setColour (shown > -1.0f ? Theme::bad : shown > -6.0f ? Theme::warn : shown > -18.0f ? Theme::good : Theme::textDim);
    g.drawText (String (shown, 1) + " dBFS", Rectangle<int> (p.getX(), p.getY() + 84, p.getWidth(), 50), Justification::centredLeft);
    g.setFont (Fonts::body (14.0f));
    g.setColour (Theme::textDim);
    g.drawText (String::fromUTF8 ("Spitze: ") + String (hold, 1) + " dBFS   ·   Ziel: -18 bis -6 dBFS (grün), Rot = Übersteuerung"
                                                  "\nSpiele so laut und kräftig wie im Stück. Eingangsregler des Interfaces so drehen, dass die Spitzen grün bis gelb sind.",
                Rectangle<int> (p.getX(), p.getY() + 142, p.getWidth(), 56), Justification::topLeft, 3);
}
} // namespace dtm
