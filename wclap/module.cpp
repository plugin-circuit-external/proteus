/*
    Proteus as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. PROTEUS_HEADLESS leaves out the editor,
    which is ui.wasm (editor.cpp). The user's models are kept here: the page's files are gone when it closes.
*/

#include "PluginProcessor.h"
#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace proteus_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& p, std::uint8_t type, const void* payload, std::size_t size) override
    {
        auto& processor = static_cast<ProteusAudioProcessor&> (p);
        const auto* bytes = static_cast<const std::uint8_t*> (payload);

        if (type == kFile)
        {
            files.receive (payload, size);
        }
        else if (type == kSwitch && size == 1 && bytes[0] <= 1)
        {
            processor.cab_state = bytes[0];
            pageEditedState = true;
        }
        else if (type == kModel && size > 0 && size <= 1024)
        {
            const auto name = juce::String::fromUTF8 (reinterpret_cast<const char*> (bytes), (int) size);
            processor.folder = files.getRoot();
            pageEditedState = processor.loadModel (name, files.load (name.toStdString()).toString());
        }
    }

    void opened() override
    {
        files.forget();
        sendingFiles = true;
    }

    void update (juce::AudioProcessor&, const Sender& send) override
    {
        if (sendingFiles && files.sendChanges ([&] (const auto& frame)
                                               { send (kFile, frame.data(), frame.size()); },
                                               1 << 20))
        {
            sendingFiles = false;
            send (kFiles, nullptr, 0);
        }
    }

private:
    wclap_juce::FileSync files { model_files::getFolder() };
    bool sendingFiles = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DISTORTION, CLAP_PLUGIN_FEATURE_STEREO,
                                            nullptr };

    static const PluginInfo info {
        "com.GuitarML.Proteus", // the original's bundle identifier
        "Proteus",
        "GuitarML",
        "https://github.com/GuitarML/Proteus",
        JucePlugin_VersionString,
        "Plays neural network captures of amplifiers and pedals, with equaliser and cabinet",
        features,
        "/ui/index.html",
        500,
        650
    };

    return info;
}
