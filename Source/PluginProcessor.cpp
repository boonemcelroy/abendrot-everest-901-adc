#include "PluginProcessor.h"
#include "PluginEditor.h"

FujiProcessor::FujiProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Fuji", createLayout())
{
    sensitivity = state.getRawParameterValue (ids::sensitivity);
    clock       = state.getRawParameterValue (ids::clock);
    follow      = state.getRawParameterValue (ids::follow);
    rate        = state.getRawParameterValue (ids::rate);
    lineUp      = state.getRawParameterValue (ids::lineUp);
    depth       = state.getRawParameterValue (ids::depth);
    noise       = state.getRawParameterValue (ids::noise);
    bypass      = state.getRawParameterValue (ids::bypass);
}

juce::AudioProcessorValueTreeState::ParameterLayout FujiProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::sensitivity, 1 }, "Input sensitivity",
                                                        StringArray { "+16 dBu", "+18 dBu", "+20 dBu" }, 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::clock, 1 }, "Clock",
                                                        StringArray { "Internal", "External 10 MHz" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::follow, 1 }, "Follow session rate", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::rate, 1 }, "Converter rate",
                                                        StringArray { "44.1 kHz", "48 kHz", "88.2 kHz",
                                                                      "96 kHz", "176.4 kHz", "192 kHz" }, 3));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::lineUp, 1 }, "Line-up",
                                                       NormalisableRange<float> (12.0f, 24.0f, 0.1f), 18.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withLabel ("dBu")
                                                           .withStringFromValueFunction ([] (float v, int) { return "+" + String (v, 1); })));

    NormalisableRange<float> depthRange (1.0f, 100.0f, 0.1f);
    depthRange.setSkewForCentre (10.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::depth, 1 }, "Depth", depthRange, 1.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withLabel ("x")
                                                           .withStringFromValueFunction ([] (float v, int) { return String (v, v < 10.0f ? 1 : 0); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::noise, 1 }, "Noise floor", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    return layout;
}

int FujiProcessor::nearestRateIndex (double sampleRate)
{
    int best = 0;
    for (int i = 1; i < (int) fuji::kRates.size(); ++i)
        if (std::abs (fuji::kRates[(size_t) i] - sampleRate) < std::abs (fuji::kRates[(size_t) best] - sampleRate))
            best = i;
    return best;
}

int FujiProcessor::effectiveRateIndex() const
{
    return follow->load() > 0.5f ? sessionRateIndex.load() : (int) rate->load();
}

fuji::Settings FujiProcessor::readSettings() const
{
    fuji::Settings s;
    s.rateIndex = effectiveRateIndex();
    s.sensitivityIndex = (int) sensitivity->load();
    s.externalClock = clock->load() > 0.5f;
    s.lineUpDbu = lineUp->load();
    s.depth = depth->load();
    s.noiseOn = noise->load() > 0.5f;
    return s;
}

void FujiProcessor::prepareToPlay (double sampleRate, int)
{
    sessionRateIndex = nearestRateIndex (sampleRate);
    model.setSettings (readSettings());
    model.prepare (sampleRate);

    for (auto& d : dry)
        d.assign ((size_t) model.latencySamples() + 1, 0.0);
    dryPos = 0;
    wetMix = bypass->load() > 0.5f ? 0.0 : 1.0;
    wetStep = 1.0 / (0.01 * sampleRate);

    setLatencySamples (model.latencySamples());
}

void FujiProcessor::reset()
{
    model.reset();
    for (auto& d : dry)
        std::fill (d.begin(), d.end(), 0.0);
}

bool FujiProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

template <typename Sample>
void FujiProcessor::run (juce::AudioBuffer<Sample>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || dry[0].empty())
        return;

    model.setSettings (readSettings());

    // Work in short chunks so the dry copy lives on the stack.
    constexpr int chunk = 64;
    Sample dryCopy[2][chunk];
    const int dryLength = (int) dry[0].size();
    const double target = bypassed ? 0.0 : 1.0;

    for (int start = 0; start < numSamples; start += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - start);
        Sample* data[2] = { buffer.getWritePointer (0) + start,
                            numChannels > 1 ? buffer.getWritePointer (1) + start : nullptr };

        int pos = dryPos;
        for (int c = 0; c < numChannels; ++c)
        {
            pos = dryPos;
            auto& line = dry[(size_t) c];
            for (int i = 0; i < n; ++i)
            {
                line[(size_t) pos] = (double) data[c][i];
                pos = pos + 1 == dryLength ? 0 : pos + 1;
                dryCopy[c][i] = (Sample) line[(size_t) pos];     // oldest entry = full delay
            }
        }
        dryPos = pos;

        model.process (data[0], data[1], n);

        for (int i = 0; i < n; ++i)
        {
            if (wetMix < target)      wetMix = juce::jmin (target, wetMix + wetStep);
            else if (wetMix > target) wetMix = juce::jmax (target, wetMix - wetStep);

            if (wetMix >= 1.0) continue;    // leaves the 24-bit words untouched

            for (int c = 0; c < numChannels; ++c)
                data[c][i] = (Sample) (wetMix * data[c][i] + (1.0 - wetMix) * dryCopy[c][i]);
        }
    }
}

void FujiProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)          { run (b, bypass->load() > 0.5f); }
void FujiProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&)         { run (b, bypass->load() > 0.5f); }
void FujiProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&)  { run (b, true); }
void FujiProcessor::processBlockBypassed (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { run (b, true); }

void FujiProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void FujiProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* FujiProcessor::createEditor() { return new FujiEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FujiProcessor(); }
