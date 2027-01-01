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
    void initialise(const juce::String& arguments) override
    {
        // Exercise the shipped executable before creating a device manager.
        // No audio hardware, live session recall or MIDI devices are involved.
        if (arguments.trim() == "--offline-check")
        {
            setApplicationReturnValue(offlineCheck() ? 0 : 1);
            quit();
            return;
        }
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
            getApplicationName(), juce::Colour(0xfff8edd4), settings.getUserSettings(), false);
        window->setVisible(true);
    }
    static bool offlineCheck()
    {
        auto processor = juce::createPluginFilterOfType(juce::AudioProcessor::wrapperType_Standalone);
        if (!processor || !processor->hasEditor() || processor->getNumPrograms() < 1)
            return false;
        processor->setRateAndBufferSizeDetails(48000, 256);
        processor->prepareToPlay(48000, 256);
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorAndMakeActive());
        if (!editor)
            return false;
        auto image = editor->createComponentSnapshot(editor->getLocalBounds());
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer events;
        events.addEvent(juce::MidiMessage::noteOn(1, 62, (juce::uint8)96), 0);
        float peak = 0;
        for (int i = 0; i < 64; ++i)
        {
            processor->processBlock(audio, events);
            events.clear();
            peak = std::max(peak, audio.getMagnitude(0, 256));
        }
        processor->editorBeingDeleted(editor.get());
        editor.reset();
        processor->releaseResources();
        return image.isValid() &&
               image.getPixelAt(image.getWidth() / 2, image.getHeight() / 2).getAlpha() > 0 &&
               peak > .00001f && peak < 1;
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
