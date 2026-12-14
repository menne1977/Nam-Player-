#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace dtm
{
// Farben des NAM Players frei waehlen (RGB-Regler, Farbfeld, Vorlagen)
class ColourWindow : public juce::DocumentWindow
{
public:
    static void show (std::function<void()> onChange);
    void closeButtonPressed() override { delete this; }
private:
    explicit ColourWindow (std::function<void()> onChange);
};
}
