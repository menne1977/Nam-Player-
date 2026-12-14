#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
// Startbild: wird beim ersten Oeffnen des Fensters ca. 2,5 s gezeigt (abschaltbar, Klick = ueberspringen).
// Ohne eigenes Bild wird das eingebaute NAM-Player-Logo gezeichnet.
class NamSplash : public juce::Component, private juce::Timer
{
public:
    NamSplash();
    void start (int durationMs = 2600);
    void reloadImage();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { finish(); }
    std::function<void()> onFinished;

    static void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, float shimmer);
    static bool shownThisSession;

private:
    void timerCallback() override;
    void finish();
    juce::Image custom;
    double startMs = 0.0;
    int duration = 2600;
};
}
