#pragma once
#include "Tips.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace dtm
{
// Wandelt YouTube-Links (watch, youtu.be, shorts, embed) oder Suchtext in eine URL um.
juce::String youtubeUrlFor (const juce::String& input);

class BackingPanel : public juce::Component, private juce::Timer
{
public:
    explicit BackingPanel (TitanProcessor& p);
    ~BackingPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void loadFile();
    void openYouTube();
    static juce::String fmtTime (double s);

    TitanProcessor& proc;
    // Eigener Backing-Track
    juce::TextButton loadBtn { juce::String::fromUTF8 ("Track laden …") }, playBtn { "Play" }, stopBtn { "Stop" };
    juce::ToggleButton loopBtn { "Schleife" };
    juce::Slider position, volume;
    juce::Label fileLabel, timeLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    bool userSeeking = false;
    // YouTube / Web
    juce::TextEditor urlField;
    juce::TextButton goBtn { "Laden" }, homeBtn { "YouTube" }, backBtn { "<" }, extBtn { "Im Browser" };
   #if JUCE_WEB_BROWSER
    std::unique_ptr<juce::WebBrowserComponent> browser;
   #endif
    juce::String lastUrl = "https://www.youtube.com";
};

class BackingWindow : public juce::DocumentWindow
{
public:
    explicit BackingWindow (TitanProcessor& p);
    void closeButtonPressed() override { setVisible (false); }
private:
    Tips::RaiseOnClick raise { *this };
};
} // namespace dtm
