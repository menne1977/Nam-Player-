#include "BackingWindow.h"
#include "Tips.h"


namespace dtm
{
juce::String youtubeUrlFor (const juce::String& raw)
{
    auto in = raw.trim();
    if (in.isEmpty()) return "https://www.youtube.com";
    auto idAfter = [&] (const juce::String& marker) -> juce::String
    {
        if (! in.contains (marker)) return {};
        return in.fromFirstOccurrenceOf (marker, false, true).initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-");
    };
    juce::String id;
    for (auto* m : { "watch?v=", "&v=", "youtu.be/", "/shorts/", "/embed/", "/live/" })
        if ((id = idAfter (m)).length() >= 6) break;
    if (id.length() >= 6) return "https://www.youtube.com/watch?v=" + id;
    if (in.startsWithIgnoreCase ("http://") || in.startsWithIgnoreCase ("https://")) return in;
    if (in.containsChar ('.') && ! in.containsChar (' ')) return "https://" + in;
    // sonst: YouTube-Suche (z. B. "blues backing track A")
    return "https://www.youtube.com/results?search_query=" + juce::URL::addEscapeChars (in, true);
}

BackingPanel::BackingPanel (TitanProcessor& p) : proc (p)
{
    using namespace juce;
    auto& bp = proc.getBacking();
    for (auto* c : std::initializer_list<Component*> { &loadBtn, &playBtn, &stopBtn, &loopBtn, &position, &volume, &fileLabel, &timeLabel,
                                                       &urlField, &goBtn, &homeBtn, &backBtn, &extBtn })
        addAndMakeVisible (c);

    loadBtn.onClick = [this] { loadFile(); };
    playBtn.onClick = [this] { proc.getBacking().togglePlay(); };
    stopBtn.onClick = [this] { proc.getBacking().stop(); };
    playBtn.getProperties().set ("accent", (int64) Theme::good.getARGB());
    loopBtn.setToggleState (bp.isLooping(), dontSendNotification);
    loopBtn.onClick = [this] { proc.getBacking().setLooping (loopBtn.getToggleState()); };

    position.setSliderStyle (Slider::LinearHorizontal);
    position.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    position.setRange (0.0, 1.0);
    position.onDragStart = [this] { userSeeking = true; };
    position.onDragEnd = [this] { userSeeking = false; proc.getBacking().setPosition (position.getValue() * proc.getBacking().getLength()); };

    volume.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    volume.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    volume.setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
    volume.setRange (-40.0, 6.0, 0.1);
    volume.setValue (-3.0, dontSendNotification);
    volume.setDoubleClickReturnValue (true, -3.0);
    volume.onValueChange = [this] { proc.getBacking().setGainDb ((float) volume.getValue()); };
    volume.setPopupDisplayEnabled (true, true, nullptr);
    volume.textFromValueFunction = [] (double v) { return String (v, 1) + " dB"; };
    volume.setTooltip ("Lautstärke des Backing-Tracks");
    proc.getBacking().setGainDb (-3.0f);

    fileLabel.setFont (Fonts::bodyBold (15.0f));
    fileLabel.setColour (Label::textColourId, Theme::text);
    timeLabel.setFont (Fonts::label (15.0f));
    timeLabel.setJustificationType (Justification::centredRight);
    timeLabel.setColour (Label::textColourId, Theme::textDim);

    urlField.setFont (Fonts::body (16.0f));
    urlField.setIndents (10, 6);
    urlField.setTextToShowWhenEmpty (String::fromUTF8 ("YouTube-Link einfügen oder Suchbegriff (z. B. \"blues backing track A\") …"), Theme::textFaint);
    urlField.onReturnKey = [this] { openYouTube(); };
    goBtn.onClick = [this] { openYouTube(); };
    goBtn.getProperties().set ("accent", (int64) Theme::bad.getARGB());
    homeBtn.onClick = [this] { urlField.clear(); openYouTube(); };
    extBtn.setTooltip ("Im normalen Web-Browser öffnen");
    extBtn.onClick = [this] { URL (lastUrl).launchInDefaultBrowser(); };

   #if JUCE_WEB_BROWSER
    auto opts = WebBrowserComponent::Options()
                    .withKeepPageLoadedWhenBrowserIsHidden()
                   #if JUCE_WINDOWS
                    .withBackend (WebBrowserComponent::Options::Backend::webview2)
                    .withWinWebView2Options (WebBrowserComponent::Options::WinWebView2()
                                                 .withUserDataFolder (File::getSpecialLocation (File::userApplicationDataDirectory)
                                                                          .getChildFile ("NAM Player").getChildFile ("WebView2"))
                                                 .withStatusBarDisabled())
                   #endif
                    ;
    if (WebBrowserComponent::areOptionsSupported (opts))
    {
        browser = std::make_unique<WebBrowserComponent> (opts);
        addAndMakeVisible (*browser);
        backBtn.onClick = [this] { browser->goBack(); };
        browser->goToURL (lastUrl);
    }
   #endif
    backBtn.setEnabled (
       #if JUCE_WEB_BROWSER
        browser != nullptr
       #else
        false
       #endif
    );
    startTimerHz (10);
    Tips::set (position, "Position im Track – ziehen zum Springen");
    Tips::set (urlField, "YouTube-Link einfügen oder Suchbegriff eintippen, dann „Laden“");
    Tips::apply (*this);
}

BackingPanel::~BackingPanel() = default;

juce::String BackingPanel::fmtTime (double s)
{
    const int t = (int) s;
    return juce::String (t / 60) + ":" + juce::String (t % 60).paddedLeft ('0', 2);
}

void BackingPanel::loadFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Backing-Track laden", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.mp3;*.wav;*.flac;*.ogg;*.aif;*.aiff;*.m4a");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        juce::String err;
        if (! proc.getBacking().load (f, err)) { fileLabel.setText ("Fehler: " + err, juce::dontSendNotification); return; }
        proc.getBacking().play();
    });
}

void BackingPanel::openYouTube()
{
    lastUrl = youtubeUrlFor (urlField.getText());
   #if JUCE_WEB_BROWSER
    if (browser) { browser->goToURL (lastUrl); return; }
   #endif
    juce::URL (lastUrl).launchInDefaultBrowser();
}

void BackingPanel::timerCallback()
{
    auto& bp = proc.getBacking();
    fileLabel.setText (bp.hasFile() ? bp.getFile().getFileNameWithoutExtension() : juce::String::fromUTF8 ("Kein Track geladen – MP3, WAV, FLAC, OGG …"),
                       juce::dontSendNotification);
    const double len = bp.getLength();
    if (! userSeeking && len > 0) position.setValue (bp.getPosition() / len, juce::dontSendNotification);
    timeLabel.setText (fmtTime (bp.getPosition()) + " / " + fmtTime (len), juce::dontSendNotification);
    const bool playing = bp.isPlaying();
    if (playBtn.getToggleState() != playing)
    {
        playBtn.setToggleState (playing, juce::dontSendNotification);
        playBtn.setButtonText (playing ? "Pause" : "Play");
    }
}

void BackingPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    auto top = r.removeFromTop (44);
    loadBtn.setBounds (top.removeFromLeft (130).reduced (0, 4));
    top.removeFromLeft (8);
    playBtn.setBounds (top.removeFromLeft (80).reduced (0, 4));
    top.removeFromLeft (6);
    stopBtn.setBounds (top.removeFromLeft (70).reduced (0, 4));
    top.removeFromLeft (8);
    loopBtn.setBounds (top.removeFromLeft (120));
    volume.setBounds (top.removeFromRight (44));
    top.removeFromRight (4);
    timeLabel.setBounds (top.removeFromRight (110));
    fileLabel.setBounds (top);
    position.setBounds (r.removeFromTop (22));
    r.removeFromTop (10);
    auto web = r.removeFromTop (40);
    backBtn.setBounds (web.removeFromLeft (40).reduced (0, 4));
    web.removeFromLeft (6);
    extBtn.setBounds (web.removeFromRight (110).reduced (0, 4));
    web.removeFromRight (6);
    homeBtn.setBounds (web.removeFromRight (100).reduced (0, 4));
    web.removeFromRight (6);
    goBtn.setBounds (web.removeFromRight (90).reduced (0, 4));
    web.removeFromRight (8);
    urlField.setBounds (web.reduced (0, 4));
    r.removeFromTop (8);
    r.removeFromBottom (24);
   #if JUCE_WEB_BROWSER
    if (browser) browser->setBounds (r);
   #endif
}

void BackingPanel::paint (juce::Graphics& g)
{
    g.fillAll (Theme::panel);
    auto r = getLocalBounds().reduced (14, 10);
    g.setColour (Theme::textFaint);
    g.setFont (Fonts::body (13.0f));
    g.drawFittedText (juce::String::fromUTF8 ("Eigene Tracks laufen über dein Audio-Interface mit dem Amp. YouTube spielt über die System-Wiedergabe – "
                                              "bei ASIO im Treibermenü \"Windows-Sound\"/Mehrfachnutzung erlauben oder WASAPI verwenden."),
                      r.removeFromBottom (20), juce::Justification::centredLeft, 1, 0.8f);
   #if JUCE_WEB_BROWSER
    if (browser) return;
   #endif
    auto area = getLocalBounds().reduced (14, 10).withTrimmedTop (44 + 22 + 10 + 40 + 8).withTrimmedBottom (24);
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (area.toFloat(), 8.0f);
    g.setColour (Theme::textDim);
    g.setFont (Fonts::body (16.0f));
    g.drawFittedText (juce::String::fromUTF8 ("Eingebettetes Video ist in diesem Build nicht verfügbar.\n"
                                              "\"Laden\" öffnet YouTube im normalen Browser – der Amp läuft daneben weiter."),
                      area.reduced (20), juce::Justification::centred, 3);
}

BackingWindow::BackingWindow (TitanProcessor& p)
    : DocumentWindow ("NAM Player  -  Backing-Track & YouTube", Theme::bg, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar (true);
    setContentOwned (new BackingPanel (p), false);
    setResizable (true, false);
    setResizeLimits (640, 300, 3000, 2000);
    centreWithSize (1000, 680);
}
} // namespace dtm
