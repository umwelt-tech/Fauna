#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include "DesktopAudio.h"

// The legacy multi-engine trial also used the name Fauna. Give this instrument
// a separate preferences file so running one never overwrites the other.
class FaunaDesktop final : public juce::JUCEApplication, public fauna::DesktopAudio
{
    juce::ApplicationProperties settings;
    std::unique_ptr<juce::StandaloneFilterWindow> window;

  public:
    const juce::String getApplicationName() override { return "Fauna"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    void initialise(const juce::String&) override
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "Fauna-2";
        options.folderName = "Umwelt Technologies";
#if JUCE_LINUX
        options.folderName = "~/.config/umwelt-tech";
#endif
        options.osxLibrarySubFolder = "Application Support";
        options.filenameSuffix = ".settings";
        settings.setStorageParameters(options);
        window = std::make_unique<juce::StandaloneFilterWindow>(
            getApplicationName(), juce::Colour(0xff101e23), settings.getUserSettings(), false);
        window->setVisible(true);
    }
    void showAudioSettings() override
    {
        if (window)
            window->getPluginHolder()->showAudioSettingsDialog();
    }
    void systemRequestedQuit() override
    {
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
        {
            juce::Timer::callAfterDelay(120,
                                        []
                                        {
                                            if (auto* app = getInstance())
                                                app->systemRequestedQuit();
                                        });
            return;
        }
        if (window)
            window->pluginHolder->savePluginState();
        quit();
    }
    void shutdown() override
    {
        window.reset();
        settings.saveIfNeeded();
    }
};
JUCE_CREATE_APPLICATION_DEFINE(FaunaDesktop)
