// Eigene Standalone-App: Eingang standardmaessig NICHT stummgeschaltet (Gitarren-Amp!),
// MIDI-Eingaenge (z. B. FCB1010 ueber USB-MIDI) werden automatisch geoeffnet.
#include <juce_core/system/juce_TargetPlatform.h>

#if JucePlugin_Build_Standalone && JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP

#include "UI/LookAndFeel.h" // vor den JUCE-Detail-Headern (die definieren das Makro "Component")
#include <juce_audio_plugin_client/detail/juce_CheckSettingMacros.h>
#include <juce_audio_plugin_client/detail/juce_IncludeSystemHeaders.h>
#include <juce_audio_plugin_client/detail/juce_IncludeModuleHeaders.h>
#include <juce_audio_plugin_client/detail/juce_PluginUtilities.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Standalone/TitanStandaloneWindow.h"

namespace dtm
{
class TitanStandaloneApp final : public juce::JUCEApplication
{
public:
    TitanStandaloneApp()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "NAM Player";
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        options.folderName = "~/.config";
       #else
        options.folderName = "NAM Player";
       #endif
        appProperties.setStorageParameters (options);
    }

    const juce::String getApplicationName() override { return "NAM Player"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return false; }
    void anotherInstanceStarted (const juce::String&) override {}

    void initialise (const juce::String&) override
    {
        juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get());
        auto* settings = appProperties.getUserSettings();
        if (! settings->containsKey ("shouldMuteInput"))
            settings->setValue ("shouldMuteInput", false); // Gitarre soll sofort klingen

        auto holder = std::make_unique<juce::StandalonePluginHolder> (settings, false, juce::String(), nullptr,
                                                                       juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), true);
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
        {
            pluginHolder = std::move (holder);
            return;
        }
        mainWindow = std::make_unique<juce::StandaloneFilterWindow> (getApplicationName(), Theme::bg, std::move (holder));
        mainWindow->setVisible (true);
    }

    void shutdown() override
    {
        pluginHolder = nullptr;
        mainWindow = nullptr;
        appProperties.saveIfNeeded();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void systemRequestedQuit() override
    {
        if (pluginHolder != nullptr) pluginHolder->savePluginState();
        if (mainWindow != nullptr) mainWindow->pluginHolder->savePluginState();
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
            juce::Timer::callAfterDelay (100, [] { if (auto app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit(); });
        else
            quit();
    }

private:
    juce::SharedResourcePointer<TitanLookAndFeel> lnf;
    juce::ApplicationProperties appProperties;
    std::unique_ptr<juce::StandaloneFilterWindow> mainWindow;
    std::unique_ptr<juce::StandalonePluginHolder> pluginHolder;
};
} // namespace dtm

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new dtm::TitanStandaloneApp(); }

#endif
