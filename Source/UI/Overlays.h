#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../Core/Tuner.h"
#include "../Core/Tuning.h"
#include "LookAndFeel.h"

namespace dtm
{
// Basis: abgedunkelter Hintergrund + zentriertes Panel
class Overlay : public juce::Component
{
public:
    Overlay (int w, int h) : panelW (w), panelH (h) { setInterceptsMouseClicks (true, true); }
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! panel().contains (e.getPosition()) && onClose) onClose(); }
    juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre (panelW, panelH); }
    std::function<void()> onClose;
    juce::String title;
protected:
    int panelW, panelH;
};

class TunerOverlay : public Overlay, private juce::Timer
{
public:
    explicit TunerOverlay (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
private:
    void timerCallback() override;
    TitanProcessor& proc;
    Tuner tuner;
    Tuner::Result res;
    std::vector<float> buf;
    juce::ToggleButton mute { "Stumm beim Stimmen" };
    juce::TextButton close { juce::String::fromUTF8 ("Schließen") };
    std::unique_ptr<juce::ParameterAttachment> muteAttach;
    juce::ComboBox tuningBox;
    float needle = 0;
};

// Metronom: BPM, Start/Stop, Tap-Tempo, blinkende Anzeige
class MetronomeOverlay : public Overlay, private juce::Timer
{
public:
    static void setAnim (int index);   // fuer Offline-Tests: gewaehlte Anzeige (0 = aus ... 7 = Duo versetzt)
    explicit MetronomeOverlay (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
private:
    void timerCallback() override;
    void tap();
    TitanProcessor& proc;
    juce::Slider bpm, volume;
    juce::TextButton startBtn { "Start" }, tapBtn { "Tap-Tempo" }, close { juce::String::fromUTF8 ("Schließen") };
    juce::ComboBox beatsBox, animBox, nodRateBox, nodAmtBox;
    float swingNow = 0, manAng = 0, manVel = 0, phNow = 0;
    juce::Label bpmLabel;
    std::vector<double> taps;
    double lastBeatMs = 0, beatPeriodMs = 600;
    int barPos = 0;
    unsigned int lastBeat = 0;
    float flash = 0;
};

// Pegel einmessen: Eingangspegel mit Zielbereich, Spitzenhalter, Testton für den Ausgang
class CalibrationOverlay : public Overlay, private juce::Timer
{
public:
    explicit CalibrationOverlay (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
private:
    void timerCallback() override;
    TitanProcessor& proc;
    juce::TextButton testBtn { juce::String::fromUTF8 ("Testton ausgeben") }, resetBtn { juce::String::fromUTF8 ("Spitze löschen") }, close { juce::String::fromUTF8 ("Schließen") };
    juce::Slider refSlider;   // Interface-Bezugspegel fuer "Pegel aus Modell" (NAM)
    juce::ComboBox autoBox, presetBox;   // Automatischer Pegel, typische Interface-Werte
    juce::Slider outSlider;   // Interface-Ausgangspegel bei 0 dBFS (fuer die Messung)
    juce::TextButton measureBtn { juce::String::fromUTF8 ("Pegel messen") };
    juce::String measureMsg;
    float shown = -80.0f, hold = -80.0f;
    int holdTicks = 0;
};

class MidiOverlay : public Overlay, private juce::Timer
{
public:
    explicit MidiOverlay (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshList();
private:
    void timerCallback() override;
    juce::String paramLabel (int index) const;
    TitanProcessor& proc;
    juce::ToggleButton pcEnable { "Program Change wechselt Presets" };
    juce::ComboBox channel, offset, inputChannel;
    std::unique_ptr<juce::ComboBoxParameterAttachment> inputAttach;
    juce::TextButton defaults { "FCB1010-Standard" }, clearAll { juce::String::fromUTF8 ("Alle löschen") }, close { juce::String::fromUTF8 ("Schließen") };
    juce::Slider exp1, exp2;
    std::unique_ptr<juce::SliderParameterAttachment> exp1Attach, exp2Attach;
    struct Row : public juce::Component
    {
        juce::String text; juce::TextButton del { "X" };
        Row() { addAndMakeVisible (del); }
        void resized() override { del.setBounds (getLocalBounds().removeFromRight (34).reduced (3)); }
        void paint (juce::Graphics& g) override
        {
            g.setColour (Theme::panelLo); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1), 4.0f);
            g.setColour (Theme::text); g.setFont (Fonts::body (14.0f));
            g.drawText (text, getLocalBounds().reduced (10, 0).withTrimmedRight (36), juce::Justification::centredLeft);
        }
    };
    juce::Component listHolder;
    juce::Viewport view;
    juce::OwnedArray<Row> rows;
    juce::String lastMsg;
    size_t lastCount = 0;
};

class SaveOverlay : public Overlay
{
public:
    explicit SaveOverlay (TitanProcessor& p);
    void show();
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void()> onSaved;
private:
    void doSave();
    TitanProcessor& proc;
    juce::TextEditor name;
    juce::TextButton ok { "Speichern" }, cancel { "Abbrechen" };
    juce::String error;
};
} // namespace dtm
