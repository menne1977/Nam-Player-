#include "HeaderBar.h"
#include "Tips.h"


namespace dtm
{
void LevelMeter::setLevel (float peak)
{
    const float db = juce::jlimit (-60.0f, 6.0f, juce::Decibels::gainToDecibels (peak, -60.0f));
    const float v = (db + 60.0f) / 66.0f;
    level = v > level ? v : level * 0.85f + v * 0.15f;
    if (v >= hold) { hold = v; holdFrames = 40; }
    else if (--holdFrames < 0) hold = juce::jmax (v, hold - 0.01f);
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (r, 3.0f);
    auto fill = r.reduced (2.0f);
    const float h = fill.getHeight() * level;
    ColourGradient grad (Theme::good, 0, fill.getBottom(), Theme::bad, 0, fill.getY(), false);
    grad.addColour (0.75, Theme::warn);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (fill.withTop (fill.getBottom() - h), 2.0f);
    g.setColour (Colours::white.withAlpha (0.8f));
    const float hy = fill.getBottom() - fill.getHeight() * hold;
    g.fillRect (fill.getX(), hy, fill.getWidth(), 1.5f);
}

HeaderBar::HeaderBar (TitanProcessor& p) : proc (p)
{
    for (auto* b : { &prev, &next, &presetButton, &save, &saveAs, &tunerButton, &bandButton, &midiButton, &backingButton, &toolsButton })
        addAndMakeVisible (b);
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip (juce::String::fromUTF8 ("Preset wählen (Werks- und eigene Presets)"));
    save.onClick = [this]
    {
        const int idx = proc.getCurrentPresetIndex();
        const auto& list = proc.getPresets().list();
        if (idx >= 0 && idx < (int) list.size() && ! list[(size_t) idx].factory && list[(size_t) idx].name == proc.getCurrentPresetName())
        {
            proc.saveUserPreset (proc.getCurrentPresetName());
            refresh();
        }
        else if (onSaveAs) onSaveAs();
    };
    save.setTooltip (juce::String::fromUTF8 ("Eigenes Preset überschreiben (Werkspresets: als neues speichern)"));
    saveAs.onClick = [this] { if (onSaveAs) onSaveAs(); };
    midiButton.onClick = [this] { if (onMidi) onMidi(); };
    backingButton.onClick = [this] { if (onBacking) onBacking(); };
    toolsButton.onClick = [this] { if (onTools) onTools(); };
    toolsButton.setTooltip (juce::String::fromUTF8 ("Metronom und Pegel einmessen"));
    backingButton.setTooltip (juce::String::fromUTF8 ("Backing-Tracks abspielen oder YouTube öffnen und mitspielen"));
    midiButton.setTooltip ("MIDI-Einstellungen, FCB1010, Zuordnungen");
    bandButton.setClickingTogglesState (false);
    bandButton.setTooltip (juce::String::fromUTF8 ("Lautsprecher-Band am Ausgang: begrenzt alles auf ca. 70 Hz bis 6 kHz (Gitarrenbox)"));
    bandButton.getProperties().set ("accent", (juce::int64) Theme::accent.getARGB());
    bandAttach = std::make_unique<juce::ParameterAttachment> (*proc.globalParam ("outband"), [this] (float v) { bandButton.setToggleState (v >= 0.5f, juce::dontSendNotification); });
    bandButton.onClick = [this] { bandAttach->setValueAsCompleteGesture (bandButton.getToggleState() ? 0.0f : 1.0f); };
    bandAttach->sendInitialUpdate();
    tunerButton.setClickingTogglesState (false);
    tunerButton.getProperties().set ("accent", (juce::int64) Theme::good.getARGB());
    tunerAttach = std::make_unique<juce::ParameterAttachment> (*proc.globalParam ("tuner"), [this] (float v) { tunerButton.setToggleState (v >= 0.5f, juce::dontSendNotification); });
    tunerButton.onClick = [this] { tunerAttach->setValueAsCompleteGesture (tunerButton.getToggleState() ? 0.0f : 1.0f); };
    tunerAttach->sendInitialUpdate();

    for (auto* k : { &inKnob, &outKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        k->getProperties().set ("accent", (juce::int64) Theme::accent.getARGB());
        k->setPopupDisplayEnabled (true, true, nullptr);
        addAndMakeVisible (k);
    }
    inKnob.getProperties().set ("bipolar", true);
    inAttach = std::make_unique<juce::SliderParameterAttachment> (*proc.globalParam ("ingain"), inKnob);
    outAttach = std::make_unique<juce::SliderParameterAttachment> (*proc.globalParam ("outgain"), outKnob);
    inKnob.setDoubleClickReturnValue (true, 0.0);
    outKnob.setDoubleClickReturnValue (true, 0.0);
    inKnob.setTooltip (juce::String::fromUTF8 ("Eingangspegel (dB) – so einstellen, dass der IN-Pegel bei hartem Anschlag gelb wird"));
    outKnob.setTooltip ("Ausgangspegel (dB)");
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    refresh();
    Tips::apply (*this);
}

void HeaderBar::step (int d)
{
    const int n = proc.getPresets().size();
    if (n == 0) return;
    proc.loadPreset ((proc.getCurrentPresetIndex() + d + n) % n);
    if (onPresetChanged) onPresetChanged();
    refresh();
}

void HeaderBar::showPresetMenu()
{
    proc.getPresets().refresh();
    juce::PopupMenu m, user;
    const auto& list = proc.getPresets().list();
    m.addSectionHeader ("Werkspresets");
    for (size_t i = 0; i < list.size(); ++i)
    {
        juce::String label = (i < 128 ? "PC " + juce::String ((int) i + proc.getMidi().programOffset.load()).paddedLeft ('0', 2) + "   " : juce::String()) + list[i].name;
        if (list[i].factory) m.addItem ((int) i + 1, label, true, (int) i == proc.getCurrentPresetIndex());
        else user.addItem ((int) i + 1, label, true, (int) i == proc.getCurrentPresetIndex());
    }
    m.addSeparator();
    m.addSectionHeader ("Eigene Presets");
    if (user.getNumItems() == 0) m.addItem (-1, juce::String::fromUTF8 ("(noch keine – \"Speichern als\")"), false);
    else
        for (juce::PopupMenu::MenuItemIterator it (user); it.next();)
            m.addItem (it.getItem());
    m.addSeparator();
    juce::PopupMenu manage;
    const int cur = proc.getCurrentPresetIndex();
    const bool userPreset = cur >= 0 && cur < (int) list.size() && ! list[(size_t) cur].factory;
    manage.addItem (10001, juce::String::fromUTF8 ("Aktuelles Preset löschen"), userPreset);
    manage.addItem (10002, juce::String::fromUTF8 ("Preset-Ordner öffnen"));
    m.addSubMenu ("Verwalten", manage);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton).withMinimumWidth (presetButton.getWidth()), [this] (int r)
    {
        if (r <= 0) return;
        if (r == 10001) { proc.getPresets().deleteUser (proc.getCurrentPresetIndex()); proc.getPresets().refresh(); refresh(); return; }
        if (r == 10002) { proc.getPresets().getUserFolder().startAsProcess(); return; }
        proc.loadPreset (r - 1);
        if (onPresetChanged) onPresetChanged();
        refresh();
    });
}

void HeaderBar::refresh()
{
    juce::String name = proc.getCurrentPresetName();
    if (proc.isPresetDirty()) name << "  *";
    presetButton.setButtonText (name);
    repaint();
}

void HeaderBar::tick()
{
    inMeter.setLevel (proc.inPeak.load());
    outMeter.setLevel (proc.outPeak.load());
    const bool m = juce::Time::getMillisecondCounter() - proc.getMidi().activityStamp.load() < 150;
    const int c = proc.clipCount.load();
    if (c != lastClip) { lastClip = c; clipFrames = 30; }
    const bool cl = clipFrames-- > 0;
    if (m != midiLed || cl != clipLed) { midiLed = m; clipLed = cl; repaint(); }
    if (proc.isPresetDirty() != presetButton.getButtonText().endsWith ("*")) refresh();
}

void HeaderBar::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    r.removeFromLeft (176); // Logo
    auto presetArea = r.removeFromLeft (472);
    prev.setBounds (presetArea.removeFromLeft (36));
    presetArea.removeFromLeft (4);
    presetButton.setBounds (presetArea.removeFromLeft (170));
    presetArea.removeFromLeft (4);
    next.setBounds (presetArea.removeFromLeft (36));
    presetArea.removeFromLeft (10);
    save.setBounds (presetArea.removeFromLeft (90));
    presetArea.removeFromLeft (6);
    saveAs.setBounds (presetArea.removeFromLeft (100));

    auto right = r;
    midiButton.setBounds (right.removeFromRight (60));
    right.removeFromRight (6);
    toolsButton.setBounds (right.removeFromRight (106));
    right.removeFromRight (6);
    right.removeFromRight (6);
    backingButton.setBounds (right.removeFromRight (136));
    right.removeFromRight (6);
    tunerButton.setBounds (right.removeFromRight (100));
    right.removeFromRight (6);
    bandButton.setBounds (right.removeFromRight (80));
    right.removeFromRight (12);
    outMeter.setBounds (right.removeFromRight (10).reduced (0, 2));
    right.removeFromRight (4);
    outKnob.setBounds (right.removeFromRight (44).withTrimmedBottom (2));
    right.removeFromRight (28);
    inMeter.setBounds (right.removeFromRight (10).reduced (0, 2));
    right.removeFromRight (4);
    inKnob.setBounds (right.removeFromRight (44).withTrimmedBottom (2));
}

void HeaderBar::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    ColourGradient bg (Theme::panelHi, 0, 0, Theme::panel, 0, r.getBottom(), false);
    if (drawSkinArea (g, *this, SkinImages::header))
    {
        g.setGradientFill (bg);
        g.setOpacity (SkinImages::panelOpacity * 0.6f);
        g.fillRect (r);
        g.setOpacity (1.0f);
    }
    else
    {
        g.setGradientFill (bg);
        g.fillRect (r);
    }
    g.setColour (Colours::black);
    g.drawHorizontalLine (getHeight() - 1, 0, r.getRight());

    // Logo
    auto logo = Rectangle<float> (16, 0, 190, r.getHeight());
    if (SkinImages::logo.isValid())
        g.drawImage (SkinImages::logo, logo.reduced (0, 4), RectanglePlacement::xLeft | RectanglePlacement::yMid | RectanglePlacement::onlyReduceInSize);
    else
    {
    g.setFont (Fonts::title (30.0f));
    g.setColour (Theme::text);
    g.drawText ("NAM", logo, Justification::centredLeft);
    const float w = GlyphArrangement::getStringWidth (Fonts::title (30.0f), "NAM ");
    g.setColour (Theme::accent);
    g.drawText ("PLAYER", logo.withTrimmedLeft (w), Justification::centredLeft);
    g.setFont (Fonts::label (11.0f));
    g.setColour (Theme::textFaint);
    g.drawText (juce::String::fromUTF8 ("SPLIT  ·  IR  ·  EFFEKTE"), logo.withTrimmedLeft (2).withTrimmedTop (r.getHeight() - 16), Justification::topLeft);
    }

    // Beschriftung IN/OUT
    g.setFont (Fonts::label (12.0f));
    g.setColour (Theme::textDim);
    g.drawText ("IN", inKnob.getBounds().toFloat().translated (-22, 0).withWidth (20), Justification::centred);
    g.drawText ("OUT", outKnob.getBounds().toFloat().translated (-26, 0).withWidth (24), Justification::centred);
    if (clipLed)
    {
        g.setColour (Theme::bad);
        g.fillEllipse (Rectangle<float> (6, 6).withCentre (outMeter.getBounds().toFloat().getTopLeft().translated (5, -4)));
    }

    // MIDI-LED
    auto led = Rectangle<float> (8, 8).withCentre ({ (float) midiButton.getRight() - 10, (float) midiButton.getY() + 10 });
    g.setColour (midiLed ? Theme::good : Theme::line);
    g.fillEllipse (led);

}
} // namespace dtm
