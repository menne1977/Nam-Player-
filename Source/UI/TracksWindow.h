#pragma once
#include "Tips.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "../Core/SpaceAssistant.h"
#include "LookAndFeel.h"

namespace dtm
{
// Drei Spuren aufnehmen (Gitarre 1, Gitarre 2, Bass) + Platz-Assistent (Frequenz-Aufteilung zwischen zwei Spuren)
// Kleine Wellenform einer Spur: zeigt die Hüllkurve (1 Balken je Sekunde, maximal 10 Minuten)
class WaveView : public juce::Component
{
public:
    static constexpr int kBins = 600;
    WaveView() { peaks.assign ((size_t) kBins, 0.0f); }

    // Nimmt neue Samples der Spur auf. Waehrend der Aufnahme nur die neuen, sonst bei Laenge-Aenderung neu.
    void update (const TrackRecorder::Track& t, double rate)
    {
        const int len = t.length.load();
        if (len <= 0 || ! t.allocated.load()) { if (shown != 0) { reset(); repaint(); } return; }
        if (len < shown || (! t.recording.load() && len != shown)) reset();
        if (len == shown) return;
        const int spb = juce::jmax (1, (int) rate);
        const float* d = t.data.data();
        for (int s = shown; s < len; ++s)
        {
            const int b = s / spb;
            if (b < kBins) peaks[(size_t) b] = juce::jmax (peaks[(size_t) b], std::abs (d[s]));
        }
        shown = len;
        repaint();
    }

    void reset() { std::fill (peaks.begin(), peaks.end(), 0.0f); shown = 0; }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Theme::panelLo);
        g.fillRoundedRectangle (b, 3.0f);
        const float mid = b.getCentreY(), half = b.getHeight() * 0.5f - 2.0f;
        g.setColour (Theme::line);
        g.drawHorizontalLine ((int) mid, b.getX(), b.getRight());
        const int w = getWidth();
        if (w <= 0 || shown <= 0) return;
        g.setColour (Theme::accent);
        for (int x = 0; x < w; ++x)
        {
            const int b0 = x * kBins / w, b1 = juce::jmax (b0 + 1, (x + 1) * kBins / w);
            float pk = 0.0f;
            for (int k = b0; k < b1 && k < kBins; ++k) pk = juce::jmax (pk, peaks[(size_t) k]);
            if (pk <= 0.0f) continue;
            const float h = juce::jlimit (0.0f, 1.0f, pk) * half;
            g.drawVerticalLine (x, mid - h, mid + h);
        }
    }

private:
    std::vector<float> peaks;
    int shown = 0;
};

class TracksPanel : public juce::Component, private juce::Timer
{
public:
    explicit TracksPanel (TitanProcessor& p);
    ~TracksPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void testAnalyse() { analyse(); }   // fuer Offline-Tests

private:
    struct Row
    {
        juce::Label name, len;
        juce::ComboBox input;
        juce::TextButton rec { juce::String::fromUTF8 ("● Aufnahme") }, load { juce::String::fromUTF8 ("Laden …") },
                         save { juce::String::fromUTF8 ("Speichern …") }, clear { juce::String::fromUTF8 ("Leeren") };
        juce::Slider gain;
        juce::ToggleButton mute { "Stumm" };
        WaveView wave;
    };

    void timerCallback() override;
    void analyse();
    void applyTo (int which);
    std::vector<float> separationCurve (bool bass);  // feste Trennkurve Gitarre (false) / Bass (true)
    void storeSeparation (int track, bool bass);                // 0 = Spur A, 1 = Spur B: Kurve in den Speicher der Spur
    void refreshPlatzCombos();
    void saveProfile();
    void loadProfile();
    int trackIndexA() const { return aBox.getSelectedId() - 1; }
    int trackIndexB() const { return bBox.getSelectedId() - 1; }
    static SpaceAssistant::Role roleOf (int track) { return track == 2 ? SpaceAssistant::Bass : SpaceAssistant::Guitar; }
    void setStatus (const juce::String& s, bool bad = false);
    juce::Rectangle<int> graphArea() const;
    static juce::String fmtTime (double s);

    TitanProcessor& proc;
    std::array<Row, TrackRecorder::kTracks> rows;
    juce::TextButton playBtn { "Play" }, stopBtn { "Stop" }, homeBtn { "Zum Anfang" };
    juce::Slider latency;
    juce::Label latencyLabel, timeLabel, statusLabel, reportLabel, titleA, titleB, helpLabel;
    juce::ComboBox aBox, bBox, platzInA, platzInB;
    juce::Label platzInLabelA, platzInLabelB;
    juce::ToggleButton platzOn { juce::String::fromUTF8 ("Platz-Weiche aktiv") };
    std::unique_ptr<juce::ParameterAttachment> platzAttach;
    juce::Slider strength, bassBias;
    juce::Label strengthLabel, biasLabel;
    juce::TextButton analyseBtn { juce::String::fromUTF8 ("Analysieren") }, applyA { juce::String::fromUTF8 ("Kurve A → Speicher Spur") },
                     applyB { juce::String::fromUTF8 ("Kurve B → Speicher Spur") },
                     guitarBtn { juce::String::fromUTF8 ("Gitarre trennen") }, bassBtn { juce::String::fromUTF8 ("Bass trennen") },
                     saveBtn { juce::String::fromUTF8 ("Profil speichern …") }, loadBtn { juce::String::fromUTF8 ("Profil laden …") };
    SpaceResult result;
    bool haveResult = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

class TracksWindow : public juce::DocumentWindow
{
public:
    explicit TracksWindow (TitanProcessor& p);
    void closeButtonPressed() override { setVisible (false); }
private:
    Tips::RaiseOnClick raise { *this };
};
} // namespace dtm
