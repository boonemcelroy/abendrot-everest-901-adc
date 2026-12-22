#pragma once

#include "PluginProcessor.h"

//==============================================================================
class FujiLook final : public juce::LookAndFeel_V4
{
public:
    FujiLook();

    juce::Font text (float height) const;
    juce::Font strong (float height) const;

    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getLabelFont (juce::Label&) override;

private:
    juce::Typeface::Ptr medium, semiBold;
};

//==============================================================================
// A row of buttons bound to one choice parameter.
class ChoiceRow final : public juce::Component
{
public:
    ChoiceRow (juce::RangedAudioParameter&, const juce::StringArray& labels);
    void resized() override;
    void show (int index);              // highlight without changing the parameter

    std::function<void()> onUserChoice;

private:
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Recent converter level drawn as a ridge rising toward the 0 dBFS line.
class RidgeDisplay final : public juce::Component,
                           public juce::SettableTooltipClient,
                           private juce::Timer
{
public:
    RidgeDisplay (FujiProcessor&, FujiLook&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    juce::Rectangle<float> plot() const;
    float yFor (float db) const;

    static constexpr int length = 240;
    static constexpr float floorDb = -48.0f, topDb = 3.0f;

    FujiProcessor& processor;
    FujiLook& look;
    std::array<std::array<float, length>, 2> history {};
    int head = 0;
    std::array<float, 2> maximum { -100.0f, -100.0f };
    juce::uint32 seenOvers = 0, overSince = 0;
    int overLamp = 0;
};

//==============================================================================
class FujiEditor final : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit FujiEditor (FujiProcessor&);
    ~FujiEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Everything sits on a fixed canvas that is scaled to the window.
    struct Canvas final : public juce::Component
    {
        explicit Canvas (FujiEditor& e) : owner (e) {}
        void paint (juce::Graphics& g) override { owner.paintCanvas (g); }
        FujiEditor& owner;
    };

    void timerCallback() override;
    void paintCanvas (juce::Graphics&);
    void setupKnob (juce::Slider&, const juce::String& suffix);

    int shownRate = -1;
    static constexpr int baseWidth = 820, baseHeight = 400;

    FujiProcessor& processor;
    FujiLook look;
    Canvas canvas { *this };
    RidgeDisplay ridge;
    ChoiceRow sensitivityRow, clockRow, rateRow;
    juce::ToggleButton followButton { "Follow session" }, noiseButton { "Noise floor" }, bypassButton { "Bypass" };
    juce::Slider lineUpKnob, depthKnob;
    juce::TooltipWindow tooltips { this, 600 };

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ButtonAttachment> followAttachment, noiseAttachment, bypassAttachment;
    std::unique_ptr<SliderAttachment> lineUpAttachment, depthAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FujiEditor)
};
