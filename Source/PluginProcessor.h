#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "ConverterModel.h"

namespace ids
{
    inline constexpr auto sensitivity = "sensitivity";
    inline constexpr auto clock       = "clock";
    inline constexpr auto follow      = "follow";
    inline constexpr auto rate        = "rate";
    inline constexpr auto lineUp      = "lineup";
    inline constexpr auto depth       = "depth";
    inline constexpr auto noise       = "noise";
    inline constexpr auto bypass      = "bypass";
}

class FujiProcessor final : public juce::AudioProcessor
{
public:
    FujiProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Fuji"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter (ids::bypass); }

    // Converter rate index in use now, after "follow session" is applied.
    int effectiveRateIndex() const;

    juce::AudioProcessorValueTreeState state;
    fuji::ConverterModel model;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static int nearestRateIndex (double sampleRate);

    fuji::Settings readSettings() const;

    template <typename Sample> void run (juce::AudioBuffer<Sample>&, bool bypassed);

    std::atomic<float>* sensitivity = nullptr;
    std::atomic<float>* clock = nullptr;
    std::atomic<float>* follow = nullptr;
    std::atomic<float>* rate = nullptr;
    std::atomic<float>* lineUp = nullptr;
    std::atomic<float>* depth = nullptr;
    std::atomic<float>* noise = nullptr;
    std::atomic<float>* bypass = nullptr;

    std::atomic<int> sessionRateIndex { 1 };

    // Dry path, delayed to line up with the model, plus a short crossfade for bypass.
    std::array<std::vector<double>, 2> dry;
    int dryPos = 0;
    double wetMix = 1.0, wetStep = 0.01;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FujiProcessor)
};
