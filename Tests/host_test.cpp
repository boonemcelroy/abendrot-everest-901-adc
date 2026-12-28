// Loads the built VST3 as a host would and exercises it.
//   fuji_host_test <Fuji.vst3>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "PASS  " : "FAIL  ") << what << std::endl;
    if (! ok) ++failures;
}

static juce::AudioProcessorParameter* find (juce::AudioPluginInstance& p, const juce::String& name)
{
    for (auto* q : p.getParameters())
        if (q->getName (64) == name) return q;
    return nullptr;
}

int main (int argc, char** argv)
{
    if (argc < 2) return 2;
    juce::ScopedJuceInitialiser_GUI gui;
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, argv[1]);
    check (found.size() == 1, "plugin found: " + (found.isEmpty() ? juce::String ("none") : found[0]->name));
    if (found.isEmpty()) return 1;
    check (found[0]->manufacturerName == "wavRely", "developer name: " + found[0]->manufacturerName);

    juce::String error;
    auto plugin = format.createInstanceFromDescription (*found[0], 48000.0, 512, error);
    check (plugin != nullptr, "instance created " + error);
    if (plugin == nullptr) return 1;

    juce::MidiBuffer midi;
    double phase = 0.0;
    const auto run = [&] (int block, int blocks, float amp, double rate, bool& finite)
    {
        juce::AudioBuffer<float> b (2, block);
        float peak = 0.0f;
        for (int k = 0; k < blocks; ++k)
        {
            for (int i = 0; i < block; ++i)
            {
                const auto v = amp * (float) std::sin (phase);
                phase += juce::MathConstants<double>::twoPi * 440.0 / rate;
                b.setSample (0, i, v); b.setSample (1, i, v);
            }
            plugin->processBlock (b, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < block; ++i)
                    finite = finite && std::isfinite (b.getSample (c, i));
            if (k >= blocks / 2) peak = juce::jmax (peak, b.getMagnitude (0, block));
        }
        return peak;
    };

    for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int block : { 1, 37, 512, 2048 })
        {
            plugin->setPlayConfigDetails (2, 2, rate, block);
            plugin->prepareToPlay (rate, block);
            bool finite = true;
            const float peak = run (block, juce::jmax (4, (int) (rate * 0.3) / block), 0.5f, rate, finite);
            check (finite && std::abs (peak - 0.5f) < 0.002f && plugin->getLatencySamples() > 0,
                   juce::String (rate) + " Hz, block " + juce::String (block) + ", peak " + juce::String (peak, 4)
                       + ", latency " + juce::String (plugin->getLatencySamples()));
            plugin->releaseResources();
        }

    plugin->setPlayConfigDetails (2, 2, 48000.0, 512);
    plugin->prepareToPlay (48000.0, 512);

    // Random parameter changes while audio runs
    juce::Random random (7);
    bool finite = true;
    float loudest = 0.0f;
    for (int i = 0; i < 400; ++i)
    {
        auto& all = plugin->getParameters();
        all[random.nextInt (all.size())]->setValue (random.nextFloat());
        loudest = juce::jmax (loudest, run (512, 2, 0.9f, 48000.0, finite));
    }
    check (finite && loudest <= 1.2f, "random automation, loudest " + juce::String (loudest, 3));

    // State round trip
    auto* depth = find (*plugin, "Depth");
    auto* clock = find (*plugin, "Clock");
    check (depth != nullptr && clock != nullptr, "parameters found");
    depth->setValue (0.7f); clock->setValue (1.0f);
    run (512, 4, 0.1f, 48000.0, finite);
    juce::MemoryBlock saved;
    plugin->getStateInformation (saved);
    depth->setValue (0.0f); clock->setValue (0.0f);
    run (512, 4, 0.1f, 48000.0, finite);
    plugin->setStateInformation (saved.getData(), (int) saved.getSize());
    run (512, 4, 0.1f, 48000.0, finite);
    check (std::abs (depth->getValue() - 0.7f) < 0.01f && std::abs (clock->getValue() - 1.0f) < 0.01f, "state restored");

    std::cout << (failures == 0 ? "All host checks passed." : "Some host checks failed.") << std::endl;
    return failures == 0 ? 0 : 1;
}
