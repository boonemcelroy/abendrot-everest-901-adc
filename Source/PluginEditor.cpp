#include "PluginEditor.h"
#include <FujiAssets.h>

namespace colours
{
    const juce::Colour panel    { 0xff24474a };
    const juce::Colour well     { 0xff122a2f };
    const juce::Colour line     { 0xff3b6466 };
    const juce::Colour text     { 0xffe3efe9 };
    const juce::Colour quiet    { 0xffa3c2bc };
    const juce::Colour amber    { 0xfff4ad4e };
    const juce::Colour over     { 0xffff6a57 };
    const juce::Colour ridgeOne { 0xff9fd0c2 };
    const juce::Colour ridgeTwo { 0xff4f8482 };
}

//==============================================================================
FujiLook::FujiLook()
{
    medium = juce::Typeface::createSystemTypefaceFor (FujiAssets::BarlowCondensedMedium_ttf,
                                                      FujiAssets::BarlowCondensedMedium_ttfSize);
    semiBold = juce::Typeface::createSystemTypefaceFor (FujiAssets::BarlowCondensedSemiBold_ttf,
                                                        FujiAssets::BarlowCondensedSemiBold_ttfSize);

    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, colours::amber.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, colours::amber);
    setColour (juce::TooltipWindow::backgroundColourId, colours::well);
    setColour (juce::TooltipWindow::textColourId, colours::text);
    setColour (juce::TooltipWindow::outlineColourId, colours::line);
}

juce::Font FujiLook::text (float h) const   { return juce::Font (juce::FontOptions (medium).withHeight (h)); }
juce::Font FujiLook::strong (float h) const { return juce::Font (juce::FontOptions (semiBold).withHeight (h)); }
juce::Font FujiLook::getLabelFont (juce::Label&) { return strong (18.0f); }

void FujiLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                     float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto centre = area.getCentre();
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (colours::well);
    g.strokePath (track, stroke);
    g.setColour (colours::amber);
    g.strokePath (value, stroke);

    const float cap = radius - 7.0f;
    g.setColour (s.isMouseOverOrDragging() || s.hasKeyboardFocus (true) ? colours::line.brighter (0.15f) : colours::line);
    g.fillEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -cap + 3.0f, 3.0f, cap * 0.5f, 1.5f);
    g.setColour (colours::text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void FujiLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? colours::amber : colours::well.interpolatedWith (colours::line, over ? 0.45f : 0.0f));
    g.fillRoundedRectangle (r, 4.0f);
    if (b.hasKeyboardFocus (true))
    {
        g.setColour (colours::text);
        g.drawRoundedRectangle (r, 4.0f, 1.5f);
    }
}

void FujiLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (strong (18.0f));
    g.setColour ((b.getToggleState() ? colours::well : colours::text).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.45f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

void FujiLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const auto box = r.removeFromLeft (30.0f).withSizeKeepingCentre (28.0f, 16.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? colours::amber : colours::well);
    g.fillRoundedRectangle (box, 8.0f);
    g.setColour (on ? colours::well : colours::quiet);
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ on ? box.getRight() - 8.0f : box.getX() + 8.0f, box.getCentreY() }));
    if (b.hasKeyboardFocus (true))
    {
        g.setColour (colours::text);
        g.drawRoundedRectangle (box.expanded (1.0f), 9.0f, 1.5f);
    }
    g.setFont (text (17.0f));
    g.setColour (over ? colours::text.brighter() : colours::text);
    g.drawText (b.getButtonText(), r.withTrimmedLeft (7.0f), juce::Justification::centredLeft, false);
}

//==============================================================================
ChoiceRow::ChoiceRow (juce::RangedAudioParameter& p, const juce::StringArray& labels)
    : attachment (p, [this] (float v) { show (juce::roundToInt (v)); })
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->setTitle (p.getName (64) + " " + labels[i]);
        b->onClick = [this, i]
        {
            attachment.setValueAsCompleteGesture ((float) i);
            if (onUserChoice) onUserChoice();
        };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void ChoiceRow::show (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void ChoiceRow::resized()
{
    const float w = (float) getWidth() / (float) buttons.size();
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setBounds (juce::Rectangle<float> (w * (float) i, 0.0f, w, (float) getHeight()).toNearestInt().reduced (1, 0));
}

//==============================================================================
RidgeDisplay::RidgeDisplay (FujiProcessor& p, FujiLook& l) : processor (p), look (l)
{
    for (auto& h : history) h.fill (floorDb);
    seenOvers = processor.model.overs.load();
    setTooltip ("Level at the converter. Click to clear the peak readings.");
    startTimerHz (30);
}

// The strip above the plot holds the readings, the gutter on the right holds the scale.
juce::Rectangle<float> RidgeDisplay::plot() const
{
    return getLocalBounds().toFloat().withTrimmedTop (34.0f).withTrimmedRight (40.0f);
}

float RidgeDisplay::yFor (float db) const
{
    const auto p = plot();
    return juce::jmap (juce::jlimit (floorDb, topDb, db), floorDb, topDb, p.getBottom(), p.getY());
}

void RidgeDisplay::timerCallback()
{
    head = (head + 1) % length;
    for (size_t c = 0; c < 2; ++c)
    {
        const float db = juce::Decibels::gainToDecibels (processor.model.peak[c].exchange (0.0f), -100.0f);
        history[c][(size_t) head] = db;
        maximum[c] = juce::jmax (maximum[c], db);
    }

    const auto overs = processor.model.overs.load();
    if (overs != seenOvers) { overSince += overs - seenOvers; seenOvers = overs; overLamp = 45; }
    else if (overLamp > 0) --overLamp;
    repaint();
}

void RidgeDisplay::mouseDown (const juce::MouseEvent&)
{
    maximum.fill (-100.0f);
    overSince = 0;
    overLamp = 0;
}

void RidgeDisplay::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    juce::Path clip;
    clip.addRoundedRectangle (area, 6.0f);
    g.reduceClipRegion (clip);
    g.fillAll (colours::well);

    const auto field = plot();
    g.setFont (look.text (14.0f));
    for (int db : { 0, -12, -24, -36 })
    {
        const float y = yFor ((float) db);
        g.setColour (db == 0 ? colours::amber.withAlpha (0.7f) : colours::line.withAlpha (0.6f));
        g.fillRect (0.0f, y, field.getWidth(), 1.0f);
        g.setColour (db == 0 ? colours::amber : colours::quiet);
        g.drawText (juce::String (db), juce::Rectangle<float> (area.getWidth() - 40.0f, y - 8.0f, 30.0f, 16.0f),
                    juce::Justification::centredRight, false);
    }

    // Right channel behind, left in front.
    for (int c : { 1, 0 })
    {
        juce::Path ridge;
        ridge.startNewSubPath (0.0f, field.getBottom());
        for (int i = 0; i < length; ++i)
        {
            const float x = field.getWidth() * (float) i / (float) (length - 1);
            ridge.lineTo (x, yFor (history[(size_t) c][(size_t) ((head + 1 + i) % length)]));
        }
        ridge.lineTo (field.getWidth(), field.getBottom());
        ridge.closeSubPath();
        const auto colour = c == 0 ? colours::ridgeOne : colours::ridgeTwo;
        g.setColour (colour.withAlpha (c == 0 ? 0.55f : 0.8f));
        g.fillPath (ridge);
    }

    auto info = area.reduced (14.0f, 7.0f).removeFromTop (22.0f);
    const auto reading = [] (float db) { return db <= -99.0f ? juce::String ("--") : juce::String (db, 1); };
    g.setFont (look.strong (18.0f));
    g.setColour (colours::text);
    g.drawText ("L " + reading (maximum[0]) + "   R " + reading (maximum[1]) + "  dBFS peak",
                info.removeFromLeft (260.0f), juce::Justification::centredLeft, false);

    auto lamp = info.removeFromLeft (170.0f);
    g.setColour (overLamp > 0 ? colours::over : colours::line);
    g.fillEllipse (lamp.removeFromLeft (12.0f).withSizeKeepingCentre (11.0f, 11.0f));
    g.setColour (overSince > 0 ? colours::over : colours::quiet);
    g.drawText (overSince > 0 ? "Over: " + juce::String (overSince) + " words" : juce::String ("No overs"),
                lamp.withTrimmedLeft (8.0f), juce::Justification::centredLeft, false);
}

//==============================================================================
FujiEditor::FujiEditor (FujiProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      ridge (p, look),
      sensitivityRow (*p.state.getParameter (ids::sensitivity), { "+16", "+18", "+20" }),
      clockRow (*p.state.getParameter (ids::clock), { "Internal", "10 MHz ext" }),
      rateRow (*p.state.getParameter (ids::rate), { "44.1", "48", "88.2", "96", "176.4", "192" })
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);

    // Choosing a rate by hand turns "Follow session" off.
    rateRow.onUserChoice = [this]
    {
        if (followButton.getToggleState()) followButton.setToggleState (false, juce::sendNotificationSync);
    };

    setupKnob (lineUpKnob, " dBu");
    setupKnob (depthKnob, "x");
    lineUpKnob.setTooltip ("The analogue level that 0 dBFS in your session stands for.");
    depthKnob.setTooltip ("1x is the calibrated model. Higher values exaggerate distortion, clock and crosstalk errors, but not noise.");
    followButton.setTooltip ("Run the converter at the session sample rate.");
    noiseButton.setTooltip ("Converter and input stage noise.");

    for (auto* c : std::initializer_list<juce::Component*> { &ridge, &sensitivityRow, &clockRow, &rateRow, &followButton,
                                                             &noiseButton, &bypassButton, &lineUpKnob, &depthKnob })
        canvas.addAndMakeVisible (c);

    lineUpAttachment = std::make_unique<SliderAttachment> (p.state, ids::lineUp, lineUpKnob);
    depthAttachment  = std::make_unique<SliderAttachment> (p.state, ids::depth, depthKnob);
    noiseAttachment  = std::make_unique<ButtonAttachment> (p.state, ids::noise, noiseButton);
    bypassAttachment = std::make_unique<ButtonAttachment> (p.state, ids::bypass, bypassButton);

    followButton.onStateChange = [this] { rateRow.setAlpha (followButton.getToggleState() ? 0.6f : 1.0f); canvas.repaint(); };
    followAttachment = std::make_unique<ButtonAttachment> (p.state, ids::follow, followButton);

    timerCallback();
    startTimerHz (10);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 2, baseHeight * 2);
    setSize (baseWidth, baseHeight);
}

FujiEditor::~FujiEditor() { setLookAndFeel (nullptr); }

// Keeps the rate row on the rate actually running, whoever changed it.
void FujiEditor::timerCallback()
{
    rateRow.show (processor.effectiveRateIndex());
    if (shownRate != processor.effectiveRateIndex())
    {
        shownRate = processor.effectiveRateIndex();
        canvas.repaint();
    }
}

void FujiEditor::setupKnob (juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    s.setTextValueSuffix (suffix);
}

void FujiEditor::paint (juce::Graphics& g) { g.fillAll (colours::panel); }

void FujiEditor::resized()
{
    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));

    ridge.setBounds (24, 64, 772, 158);
    bypassButton.setBounds (706, 22, 90, 26);

    sensitivityRow.setBounds (24, 266, 180, 34);
    clockRow.setBounds (228, 266, 200, 34);
    rateRow.setBounds (24, 340, 404, 34);
    followButton.setBounds (306, 313, 130, 24);

    lineUpKnob.setBounds (468, 262, 96, 108);
    depthKnob.setBounds (580, 262, 96, 108);
    noiseButton.setBounds (696, 266, 110, 26);
}

void FujiEditor::paintCanvas (juce::Graphics& g)
{
    g.setColour (colours::text);
    g.setFont (look.strong (32.0f));
    g.drawText ("Fuji", 24, 16, 60, 36, juce::Justification::centredLeft, false);
    g.setColour (colours::quiet);
    g.setFont (look.text (18.0f));
    g.drawText ("Multi-bit converter, 24-bit", 84, 20, 240, 32, juce::Justification::centredLeft, false);

    // The rate actually running, which matters when it follows the session.
    const auto rate = fuji::kRates[(size_t) processor.effectiveRateIndex()];
    g.setColour (colours::amber);
    g.setFont (look.strong (18.0f));
    g.drawText ("Running at " + juce::String (rate / 1000.0, rate % 1000 == 0 ? 0 : 1) + " kHz",
                480, 20, 200, 32, juce::Justification::centredRight, false);

    g.setColour (colours::quiet);
    g.setFont (look.text (17.0f));
    const auto label = [&g] (const char* t, int x, int y, int w, juce::Justification j) { g.drawText (t, x, y, w, 22, j, false); };
    label ("Sensitivity, dBu at 0 dBFS", 25, 240, 190, juce::Justification::centredLeft);
    label ("Clock", 229, 240, 190, juce::Justification::centredLeft);
    label ("Converter rate, kHz", 25, 314, 190, juce::Justification::centredLeft);
    label ("Line-up", 468, 240, 96, juce::Justification::centred);
    label ("Depth", 580, 240, 96, juce::Justification::centred);

    g.setColour (colours::line);
    g.fillRect (448, 244, 1, 130);
}
