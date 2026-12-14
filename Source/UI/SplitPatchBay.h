#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"

namespace dtm
{
// Steckfeld des Split-Rack: Eingang, NAM 1/2/3 und Ausgang als Module mit Buchsen.
// Kabel zieht man mit der Maus von einem Ausgang (rechte Buchse) zu einem Eingang (linke Buchse).
// Klick auf ein Kabel: Pegel / entfernen. Jedes Modul zeigt die Aussteuerung (Eingang, nach NAM, Ausgang).
class SplitPatchBay : public juce::Component, private juce::Timer
{
public:
    explicit SplitPatchBay (TitanProcessor& p);
    ~SplitPatchBay() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    std::function<void (int lane)> onLoadNam;   // "NAM laden …" aus dem Modul-Menue
    std::function<void()> onWiringChanged;

    // Vorlagen: 0 Parallel, 1 Reihe 1>2>3, 2 (1>2)|3, 3 1|(2>3), 4 1>(2|3), 5 nur NAM 1, 6 alle Kabel ab
    void applyTemplate (int t);
    static juce::StringArray templateNames();

    // Tatsaechliche Verdrahtung je nach Modus (Prozent / hoerbar)
    float effFromIn (int lane) const;
    float effSend (int lane, int from) const;
    bool effAudible (int lane) const;

private:
    enum { kIn = -1, kOut = 3 };
    struct Cable { int from, to; float amount; };   // from: kIn oder Spur, to: Spur oder kOut
    struct Meter { float disp = -100.0f, hold = -100.0f; int holdTicks = 0; bool clip = false; };

    void timerCallback() override;
    float real (const juce::String& id) const;
    void setReal (const juce::String& id, float v);
    int mode() const;
    void ensureFree();
    std::vector<Cable> cables() const;
    juce::Path cablePath (juce::Point<float> a, juce::Point<float> b) const;
    juce::Point<float> outJack (int node) const;   // node: kIn oder Spur
    juce::Point<float> inJack (int node) const;    // node: Spur oder kOut
    int hitOutJack (juce::Point<float> p) const;
    int hitInJack (juce::Point<float> p) const;
    int hitCable (juce::Point<float> p) const;
    int hitModule (juce::Point<float> p) const;
    void connect (int from, int to);
    void disconnect (const Cable& c);
    void setAmount (const Cable& c, float amount);
    void showCableMenu (const Cable& c);
    void showModuleMenu (int lane);
    void drawMeter (juce::Graphics&, juce::Rectangle<float> r, const Meter& m, const juce::String& label, juce::Colour col);
    static void feed (Meter& m, float peak);
    juce::Colour laneCol (int l) const;

    TitanProcessor& proc;
    juce::Rectangle<float> inBox, outBox, laneBox[3];
    std::array<std::array<Meter, 3>, 3> laneMeters;
    std::array<Meter, 2> masterMeters;
    int dragFrom = -2;
    juce::Point<float> dragPos;
    int hoverCable = -1;
};
} // namespace dtm
