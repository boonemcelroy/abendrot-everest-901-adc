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
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getLabelFont (juce::Label&) override;

    static void drawKnob (juce::Graphics&, juce::Point<float> centre, float radius, float angle, bool lit);
    static void drawLamp (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, float brightness);

private:
    juce::Typeface::Ptr medium, semiBold;
};

//==============================================================================
// A metal lever with one stop per choice. Index 0 is the lowest stop.
class LeverSwitch final : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    LeverSwitch (juce::RangedAudioParameter&, const juce::StringArray& labels, FujiLook&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    int getIndex() const { return index; }
    void choose (int);
    juce::String describe() const { return labels[index]; }
    int count() const { return labels.size(); }

private:
    float stopY (int) const;

    juce::StringArray labels;
    FujiLook& look;
    int index = 0;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Six-position selector with engraved rates and a lamp at the running position.
class RateSelector final : public juce::Slider
{
public:
    explicit RateSelector (FujiLook&);
    void paint (juce::Graphics&) override;

private:
    FujiLook& look;
};

//==============================================================================
// Level lamps that climb both slopes of the mountain: left channel on the left,
// right channel on the right. The summit lamp warns when a word clips.
class SlopeMeter final : public juce::Component,
                         private juce::Timer
{
public:
    explicit SlopeMeter (FujiProcessor&);
    void paint (juce::Graphics&) override;
    void clear();

    juce::String peakText() const;
    juce::uint32 overCount() const { return overSince; }

    // Mountain outline in this component's coordinates.
    juce::Path outline() const;
    juce::Point<float> slopePoint (float height, bool rightSide) const;   // 0 = foot, 1 = summit

    std::function<void()> onUpdate;

private:
    void timerCallback() override;

    static constexpr int lampsPerSide = 16;
    static constexpr float floorDb = -48.0f;

    FujiProcessor& processor;
    std::array<float, 2> level { -100.0f, -100.0f }, maximum { -100.0f, -100.0f };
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
    void renderFace();
    void setupKnob (juce::Slider&, const juce::String& suffix);

    static constexpr int baseWidth = 980, baseHeight = 352, faceHeight = 262;

    FujiProcessor& processor;
    FujiLook look;
    Canvas canvas { *this };
    juce::Image face;
    SlopeMeter meter;
    LeverSwitch clockLever, sensitivityLever;
    RateSelector rateSelector;
    juce::ToggleButton followButton { "Follow session" }, noiseButton { "Noise floor" }, bypassButton { "Bypass" };
    juce::Slider lineUpKnob, depthKnob;
    juce::Label readout;
    juce::TooltipWindow tooltips { this, 600 };
    int shownRate = -1;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ButtonAttachment> followAttachment, noiseAttachment, bypassAttachment;
    std::unique_ptr<SliderAttachment> lineUpAttachment, depthAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FujiEditor)
};
