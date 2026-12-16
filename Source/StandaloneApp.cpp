/*
    Aplikasi Standalone VLT Sadalaras.

    Berbeda dari StandaloneFilterApp bawaan JUCE, aplikasi ini mengaktifkan
    semua perangkat MIDI input yang tersedia secara otomatis saat aplikasi
    dibuka (termasuk perangkat yang dicolokkan belakangan). Dengan demikian
    keyboard/controller MIDI langsung berbunyi tanpa perlu membuka menu
    Options terlebih dahulu, di Windows maupun macOS.
*/

#include <juce_audio_plugin_client/juce_audio_plugin_client.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace
{
    class SadalarasStandaloneApp final : public juce::JUCEApplication
    {
    public:
        SadalarasStandaloneApp()
        {
            juce::PropertiesFile::Options options;

            options.applicationName     = juce::CharPointer_UTF8(JucePlugin_Name);
            options.filenameSuffix      = ".settings";
            options.osxLibrarySubFolder = "Application Support";
           #if JUCE_LINUX || JUCE_BSD
            options.folderName          = "~/.config";
           #else
            options.folderName          = "";
           #endif

            appProperties.setStorageParameters(options);
        }

        const juce::String getApplicationName() override
        {
            return juce::CharPointer_UTF8(JucePlugin_Name);
        }

        const juce::String getApplicationVersion() override
        {
            return JucePlugin_VersionString;
        }

        bool moreThanOneInstanceAllowed() override              { return true; }
        void anotherInstanceStarted(const juce::String&) override {}

        juce::StandaloneFilterWindow* createWindow()
        {
            if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
            {
                jassertfalse;
                return nullptr;
            }

            return new juce::StandaloneFilterWindow(
                getApplicationName(),
                juce::LookAndFeel::getDefaultLookAndFeel()
                    .findColour(juce::ResizableWindow::backgroundColourId),
                createPluginHolder());
        }

        std::unique_ptr<juce::StandalonePluginHolder> createPluginHolder()
        {
            // Aktifkan semua MIDI input secara otomatis agar aplikasi siap pakai
            // segera setelah dibuka.
            constexpr bool autoOpenMidiDevices = true;

           #ifdef JucePlugin_PreferredChannelConfigurations
            constexpr juce::StandalonePluginHolder::PluginInOuts channels[]
                { JucePlugin_PreferredChannelConfigurations };
            const juce::Array<juce::StandalonePluginHolder::PluginInOuts> channelConfig(
                channels, juce::numElementsInArray(channels));
           #else
            const juce::Array<juce::StandalonePluginHolder::PluginInOuts> channelConfig;
           #endif

            return std::make_unique<juce::StandalonePluginHolder>(
                appProperties.getUserSettings(),
                false,
                juce::String{},
                nullptr,
                channelConfig,
                autoOpenMidiDevices);
        }

        void initialise(const juce::String&) override
        {
            mainWindow.reset(createWindow());

            if (mainWindow != nullptr)
            {
               #if JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE
                juce::Desktop::getInstance().setKioskModeComponent(mainWindow.get(), false);
               #endif

                mainWindow->setVisible(true);
            }
            else
            {
                pluginHolder = createPluginHolder();
            }
        }

        void shutdown() override
        {
            pluginHolder = nullptr;
            mainWindow = nullptr;
            appProperties.saveIfNeeded();
        }

        void systemRequestedQuit() override
        {
            if (pluginHolder != nullptr)
                pluginHolder->savePluginState();

            if (mainWindow != nullptr)
                mainWindow->pluginHolder->savePluginState();

            if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
            {
                juce::Timer::callAfterDelay(100, []()
                {
                    if (auto app = juce::JUCEApplicationBase::getInstance())
                        app->systemRequestedQuit();
                });
            }
            else
            {
                quit();
            }
        }

    protected:
        juce::ApplicationProperties appProperties;
        std::unique_ptr<juce::StandaloneFilterWindow> mainWindow;
        std::unique_ptr<juce::StandalonePluginHolder> pluginHolder;
    };
} // namespace

juce::JUCEApplicationBase* juce_CreateApplication()
{
    return new SadalarasStandaloneApp();
}
