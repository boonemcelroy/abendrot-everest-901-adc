#include "PluginEditor.h"
#include <FujiAssets.h>

namespace colours
{
    const juce::Colour room     { 0xff222428 };
    const juce::Colour panel    { 0xff24262a };
    const juce::Colour panelLow { 0xff17181b };
    const juce::Colour edge     { 0xff30333a };
    const juce::Colour recess   { 0xff070708 };
    const juce::Colour text     { 0xffeeedea };
    const juce::Colour quiet    { 0xffa3a4a8 };
    const juce::Colour lamp     { 0xffff3a30 };
    const juce::Colour red      { 0xffb93a30 };
}

//==============================================================================
FujiLook::FujiLook()
{
    medium = juce::Typeface::createSystemTypefaceFor (FujiAssets::FujiSerifRegular_ttf,
                                                      FujiAssets::FujiSerifRegular_ttfSize);
    semiBold = juce::Typeface::createSystemTypefaceFor (FujiAssets::FujiSerifBold_ttf,
                                                        FujiAssets::FujiSerifBold_ttfSize);

    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, colours::lamp.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, colours::lamp);
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::TooltipWindow::backgroundColourId, colours::recess);
    setColour (juce::TooltipWindow::textColourId, colours::text);
    setColour (juce::TooltipWindow::outlineColourId, colours::panel);
}

juce::Font FujiLook::text (float h) const   { return juce::Font (juce::FontOptions (medium).withHeight (h)); }
juce::Font FujiLook::strong (float h) const { return juce::Font (juce::FontOptions (semiBold).withHeight (h)); }
juce::Font FujiLook::getLabelFont (juce::Label&) { return text (14.0f); }

void FujiLook::drawLamp (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, float brightness)
{
    g.setColour (colours::recess);
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f + 2.5f, r * 2.0f + 2.5f).withCentre (c));
    if (brightness > 0.0f)
    {
        g.setGradientFill ({ colour.withAlpha (0.5f * brightness), c, colour.withAlpha (0.0f), c.translated (r * 3.2f, 0.0f), true });
        g.fillEllipse (juce::Rectangle<float> (r * 6.4f, r * 6.4f).withCentre (c));
    }
    g.setColour (colour.withMultipliedSaturation (0.7f).withMultipliedBrightness (0.28f).interpolatedWith (colour, brightness));
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (juce::Colours::white.withAlpha (0.2f + 0.6f * brightness));
    g.fillEllipse (juce::Rectangle<float> (r * 0.7f, r * 0.7f).withCentre (c.translated (-r * 0.3f, -r * 0.3f)));
}

void FujiLook::drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle, bool lit)
{
    const auto disc = [c] (float radius) { return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c); };

    g.setGradientFill ({ juce::Colours::black.withAlpha (0.55f), c.translated (0.0f, r * 0.25f),
                         juce::Colours::transparentBlack, c.translated (0.0f, r * 1.45f), true });
    g.fillEllipse (disc (r * 1.35f).translated (0.0f, r * 0.2f));

    // Fluted skirt
    juce::Path skirt;
    constexpr int flutes = 28;
    for (int i = 0; i <= flutes * 4; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) (flutes * 4);
        const auto p = c.getPointOnCircumference (r - (i % 4 < 2 ? 0.0f : r * 0.045f), a + angle);
        if (i == 0) skirt.startNewSubPath (p); else skirt.lineTo (p);
    }
    skirt.closeSubPath();
    g.setGradientFill ({ juce::Colour (0xff4a4c52), c.translated (0.0f, -r), juce::Colour (0xff0c0c0e), c.translated (0.0f, r), false });
    g.fillPath (skirt);

    // Turned cap
    g.setGradientFill ({ juce::Colour (lit ? 0xff595c63 : 0xff484a50), c.translated (-r * 0.4f, -r * 0.7f),
                         juce::Colour (0xff17181a), c.translated (r * 0.4f, r * 0.8f), false });
    g.fillEllipse (disc (r * 0.8f));
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawEllipse (disc (r * 0.8f), 0.8f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-r * 0.04f - 0.6f, -r * 0.76f, r * 0.08f + 1.2f, r * 0.42f, 1.0f);
    g.setColour (colours::text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c));
}

void FujiLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = area.getCentre();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (colours::recess);
    g.strokePath (track, stroke);
    g.setColour (colours::lamp);
    g.strokePath (value, stroke);
    drawKnob (g, c, r - 5.0f, angle, s.isMouseOverOrDragging() || s.hasKeyboardFocus (true));
}

void FujiLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const auto lamp = r.removeFromLeft (26.0f).getCentre();
    drawLamp (g, lamp, 3.9f, colours::lamp, b.getToggleState() ? 1.0f : 0.0f);
    g.setFont (text (13.0f));
    g.setColour (over ? juce::Colours::white : colours::text);
    const auto words = r;
    g.drawText (b.getButtonText(), words, juce::Justification::centredLeft, false);
    if (b.hasKeyboardFocus (true))
    {
        g.setColour (colours::lamp);
        g.drawRoundedRectangle (b.getLocalBounds().toFloat().reduced (1.0f), 4.0f, 1.2f);
    }
}

//==============================================================================
LeverSwitch::LeverSwitch (juce::RangedAudioParameter& p, const juce::StringArray& l, FujiLook& lf)
    : labels (l), look (lf),
      attachment (p, [this] (float v) { index = juce::roundToInt (v); repaint(); })
{
    setTitle (p.getName (64));
    setWantsKeyboardFocus (true);
    attachment.sendInitialUpdate();
}

float LeverSwitch::stopY (int i) const
{
    const float top = 34.0f, bottom = (float) getHeight() - 34.0f;
    return juce::jmap ((float) i, 0.0f, (float) (labels.size() - 1), bottom, top);
}

void LeverSwitch::choose (int i)
{
    i = juce::jlimit (0, labels.size() - 1, i);
    if (i == index) return;
    attachment.setValueAsCompleteGesture ((float) i);
    if (auto* h = getAccessibilityHandler()) h->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
}

void LeverSwitch::mouseDown (const juce::MouseEvent& e) { mouseDrag (e); }

void LeverSwitch::mouseDrag (const juce::MouseEvent& e)
{
    int nearest = 0;
    for (int i = 1; i < labels.size(); ++i)
        if (std::abs (stopY (i) - e.position.y) < std::abs (stopY (nearest) - e.position.y)) nearest = i;
    choose (nearest);
}

bool LeverSwitch::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::upKey)   { choose (index + 1); return true; }
    if (k == juce::KeyPress::downKey) { choose (index - 1); return true; }
    return false;
}

std::unique_ptr<juce::AccessibilityHandler> LeverSwitch::createAccessibilityHandler()
{
    struct Value final : public juce::AccessibilityValueInterface
    {
        explicit Value (LeverSwitch& s) : lever (s) {}
        bool isReadOnly() const override { return false; }
        double getCurrentValue() const override { return lever.getIndex(); }
        void setValue (double v) override { lever.choose (juce::roundToInt (v)); }
        juce::String getCurrentValueAsString() const override { return lever.describe(); }
        void setValueAsString (const juce::String& t) override { lever.choose (t.getIntValue()); }
        AccessibleValueRange getRange() const override { return { { 0.0, (double) lever.count() - 1.0 }, 1.0 }; }
        LeverSwitch& lever;
    };
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider, juce::AccessibilityActions(),
                                                         juce::AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) });
}

void LeverSwitch::paint (juce::Graphics& g)
{
    const float x = 26.0f, middle = (float) getHeight() * 0.5f;

    // Escutcheon with a vertical slot
    const auto plate = juce::Rectangle<float> (34.0f, (float) getHeight() - 22.0f).withCentre ({ x, middle });
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.fillRoundedRectangle (plate.translated (0.0f, 2.0f), 17.0f);
    g.setGradientFill ({ juce::Colour (0xff3b3d43), plate.getTopLeft(), juce::Colour (0xff1b1c1f), plate.getBottomLeft(), false });
    g.fillRoundedRectangle (plate, 17.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (plate.reduced (0.5f), 16.5f, 1.0f);
    g.setColour (colours::recess);
    g.fillRoundedRectangle (plate.withSizeKeepingCentre (9.0f, plate.getHeight() - 26.0f), 4.5f);

    // Lever: pivots at the middle, so the bat leans toward its stop
    const juce::Point<float> tip (x, stopY (index)), pivot (x, middle);
    juce::Path bat;
    bat.addLineSegment ({ pivot, tip }, 9.0f);
    g.setColour (juce::Colour (0xff2c2d31));
    g.fillPath (bat);
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (pivot));
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (juce::Rectangle<float> (23.0f, 23.0f).withCentre (tip.translated (0.0f, 3.0f)));
    g.setGradientFill ({ juce::Colour (0xffb9bbc0), tip.translated (-4.0f, -7.0f), juce::Colour (0xff1d1e21), tip.translated (6.0f, 11.0f), true });
    g.fillEllipse (juce::Rectangle<float> (21.0f, 21.0f).withCentre (tip));

    if (hasKeyboardFocus (true))
    {
        g.setColour (colours::lamp);
        g.drawRoundedRectangle (plate.expanded (2.5f), 19.0f, 1.3f);
    }

    for (int i = 0; i < labels.size(); ++i)
    {
        const bool on = i == index;
        FujiLook::drawLamp (g, { x + 30.0f, stopY (i) }, 3.2f, colours::lamp, on ? 1.0f : 0.0f);
        g.setFont (on ? look.strong (13.5f) : look.text (13.5f));
        g.setColour (on ? colours::text : colours::quiet);
        g.drawText (labels[i], juce::Rectangle<float> (x + 41.0f, stopY (i) - 11.0f, (float) getWidth() - x - 41.0f, 22.0f),
                    juce::Justification::centredLeft, false);
    }
}

//==============================================================================
RateSelector::RateSelector (FujiLook& lf) : look (lf)
{
    setTitle ("Converter rate");
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setRange (0.0, 5.0, 1.0);
    setRotaryParameters (juce::degreesToRadians (-125.0f), juce::degreesToRadians (125.0f), true);
    setMouseDragSensitivity (150);
    textFromValueFunction = [] (double v)
    {
        return juce::String (fuji::kRates[(size_t) juce::jlimit (0, 5, juce::roundToInt (v))] / 1000.0, 1) + " kHz";
    };
}

void RateSelector::paint (juce::Graphics& g)
{
    static const char* const names[] = { "44.1", "48", "88.2", "96", "176.4", "192" };
    const auto c = getLocalBounds().toFloat().getCentre().translated (0.0f, 6.0f);
    const auto range = getRotaryParameters();
    const int current = juce::roundToInt (getValue());
    const auto angleOf = [&range] (int i) { return juce::jmap ((float) i, 0.0f, 5.0f, range.startAngleRadians, range.endAngleRadians); };

    for (int i = 0; i < 6; ++i)
    {
        const bool on = i == current;
        FujiLook::drawLamp (g, c.getPointOnCircumference (53.0f, angleOf (i)), 3.2f, colours::lamp, on ? 1.0f : 0.0f);
        const auto p = c.getPointOnCircumference (76.0f, 73.0f, angleOf (i));
        g.setFont (on ? look.strong (13.5f) : look.text (13.5f));
        g.setColour (on ? colours::text : colours::quiet);
        g.drawText (names[i], juce::Rectangle<float> (46.0f, 20.0f).withCentre (p), juce::Justification::centred, false);
    }
    FujiLook::drawKnob (g, c, 39.0f, angleOf (current), isMouseOverOrDragging() || hasKeyboardFocus (true));
}

//==============================================================================
LevelLamps::LevelLamps (FujiProcessor& p, FujiLook& l) : processor (p), look (l)
{
    seenOvers = processor.model.overs.load();
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

void LevelLamps::timerCallback()
{
    for (size_t c = 0; c < 2; ++c)
    {
        const float db = juce::Decibels::gainToDecibels (processor.model.peak[c].exchange (0.0f), -100.0f);
        level[c] = juce::jmax (db, level[c] - 1.1f);
        maximum[c] = juce::jmax (maximum[c], db);
    }
    const auto overs = processor.model.overs.load();
    if (overs != seenOvers) { overSince += overs - seenOvers; seenOvers = overs; overLamp = 45; }
    else if (overLamp > 0) --overLamp;
    repaint();
    if (onUpdate) onUpdate();
}

void LevelLamps::clear()
{
    maximum.fill (-100.0f);
    overSince = 0;
    overLamp = 0;
}

juce::String LevelLamps::peakText() const
{
    const auto one = [] (float db) { return db <= -99.0f ? juce::String ("--") : juce::String (db, 1); };
    return "L " + one (maximum[0]) + "   R " + one (maximum[1]) + " dBFS";
}

void LevelLamps::paint (juce::Graphics& g)
{
    const float step = -floorDb / (float) lampsPerSide;
    g.setFont (look.text (13.0f));
    for (int side = 0; side < 2; ++side)
    {
        const float y = (float) getHeight() * (side == 0 ? 0.28f : 0.72f);
        g.setColour (colours::quiet);
        g.drawText (side == 0 ? "L" : "R", juce::Rectangle<float> (0.0f, y - 9.0f, 14.0f, 18.0f), juce::Justification::centredLeft, false);
        for (int i = 0; i < lampsPerSide; ++i)
        {
            const float lit = juce::jlimit (0.0f, 1.0f, (level[(size_t) side] - (floorDb + step * (float) i)) / step);
            FujiLook::drawLamp (g, { 25.0f + 13.0f * (float) i, y }, 2.6f, colours::lamp, lit);
        }
    }
}

//==============================================================================
FujiEditor::FujiEditor (FujiProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      meter (p, look),
      clockLever (*p.state.getParameter (ids::clock), { "Internal", "10 MHz ext" }, look),
      rateSelector (look)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);

    clockLever.setTooltip ("Clock reference: internal, or the external 10 MHz profile.");

    // Turning the selector by hand turns "Follow session" off.
    rateSelector.onValueChange = [this]
    {
        if (followButton.getToggleState()) followButton.setToggleState (false, juce::sendNotificationSync);
        auto* param = processor.state.getParameter (ids::rate);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) rateSelector.getValue()));
        param->endChangeGesture();
    };

    setupKnob (lineUpKnob, " dBu");
    setupKnob (depthKnob, "x");
    lineUpKnob.setTitle ("Line-up");
    depthKnob.setTitle ("Depth");
    lineUpKnob.setTooltip ("The analogue level that 0 dBFS in your session stands for.");
    depthKnob.setTooltip ("1x is the calibrated model. Higher values exaggerate distortion, clock and crosstalk errors, but not noise.");
    followButton.setTooltip ("Run the converter at the session sample rate.");
    noiseButton.setTooltip ("Converter and input stage noise.");

    readout.setJustificationType (juce::Justification::centredLeft);
    readout.setInterceptsMouseClicks (true, false);
    readout.setTooltip ("Highest level at the converter. Click to clear.");
    readout.addMouseListener (this, false);

    for (auto* c : std::initializer_list<juce::Component*> { &meter, &clockLever, &rateSelector, &followButton,
                                                             &noiseButton, &bypassButton, &lineUpKnob, &depthKnob, &readout })
        canvas.addAndMakeVisible (c);

    lineUpAttachment = std::make_unique<SliderAttachment> (p.state, ids::lineUp, lineUpKnob);
    depthAttachment  = std::make_unique<SliderAttachment> (p.state, ids::depth, depthKnob);
    noiseAttachment  = std::make_unique<ButtonAttachment> (p.state, ids::noise, noiseButton);
    bypassAttachment = std::make_unique<ButtonAttachment> (p.state, ids::bypass, bypassButton);
    followAttachment = std::make_unique<ButtonAttachment> (p.state, ids::follow, followButton);

    meter.onUpdate = [this]
    {
        const auto n = meter.overCount();
        readout.setText (meter.peakText() + (n > 0 ? "   Over " + juce::String (n) : juce::String()), juce::dontSendNotification);
        readout.setColour (juce::Label::textColourId, n > 0 ? colours::lamp : colours::text);
        if (meter.isOver() != overShown)
        {
            overShown = meter.isOver();
            canvas.repaint (overLampArea());
        }
    };

    timerCallback();
    startTimerHz (10);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 2, baseHeight * 2);
    setSize (baseWidth, baseHeight);
}

FujiEditor::~FujiEditor()
{
    readout.removeMouseListener (this);
    setLookAndFeel (nullptr);
}

// Keeps the selector on the rate actually running, whoever changed it.
void FujiEditor::timerCallback()
{
    const int rate = processor.effectiveRateIndex();
    if (shownRate != rate)
    {
        shownRate = rate;
        rateSelector.setValue (rate, juce::dontSendNotification);
    }
    if (readout.isMouseButtonDown()) meter.clear();
}

void FujiEditor::setupKnob (juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 76, 24);
    s.setTextValueSuffix (suffix);
}

void FujiEditor::paint (juce::Graphics& g) { g.fillAll (colours::room); }

void FujiEditor::resized()
{
    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));

    clockLever.setBounds (176, 144, 156, 150);
    rateSelector.setBounds (858, 132, 210, 180);

    meter.setBounds (36, 366, 240, 40);
    readout.setBounds (282, 370, 236, 32);
    lineUpKnob.setBounds (584, 360, 128, 52);
    depthKnob.setBounds (770, 360, 128, 52);
    followButton.setBounds (914, 373, 128, 26);
    noiseButton.setBounds (1042, 373, 72, 26);
    bypassButton.setBounds (1108, 373, 84, 26);

    renderFace();
}

juce::Rectangle<int> FujiEditor::overLampArea() const { return { baseWidth / 2 - 16, 194, 32, 32 }; }

// Snow-capped Mount Fuji in red above two lines of water. The peak is 27 * size above the foot.
void FujiEditor::drawEmblem (juce::Graphics& g, juce::Point<float> position, float size)
{
    juce::Graphics::ScopedSaveState scaled (g);
    g.addTransform (juce::AffineTransform::scale (size).translated (position));
    const juce::Point<float> foot;

    const auto slope = [foot] (float height, float side)
    {
        const float reach = juce::jmap (std::pow (height, 0.6f), 30.0f, 4.5f);
        return foot.translated (side * reach, -27.0f * height);
    };
    juce::Path mountain;
    mountain.startNewSubPath (slope (0.0f, -1.0f));
    for (int i = 1; i <= 30; ++i) mountain.lineTo (slope ((float) i / 30.0f, -1.0f));
    for (int i = 30; i >= 0; --i) mountain.lineTo (slope ((float) i / 30.0f, 1.0f));
    mountain.closeSubPath();
    g.setColour (colours::red);
    g.fillPath (mountain);

    juce::Path snow;
    const auto top = foot.translated (0.0f, -28.0f);
    const float edge[][2] = { { -20, 0 }, { 20, 0 }, { 13, 11 }, { 7, 9 }, { 4, 13 }, { 0, 9 }, { -4, 13 }, { -7, 9 }, { -13, 11 } };
    snow.startNewSubPath (top.translated (edge[0][0], edge[0][1]));
    for (const auto& e : edge) snow.lineTo (top.translated (e[0], e[1]));
    snow.closeSubPath();
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (mountain);
        g.setColour (colours::text);
        g.fillPath (snow);
    }
    g.setColour (colours::text);
    g.fillRoundedRectangle (juce::Rectangle<float> (68.0f, 1.8f).withCentre (foot.translated (0.0f, 3.6f)), 0.9f);
    g.fillRoundedRectangle (juce::Rectangle<float> (34.0f, 1.8f).withCentre (foot.translated (0.0f, 8.0f)), 0.9f);
}

// The metalwork never changes, so it is drawn once, at twice the base size.
void FujiEditor::renderFace()
{
    if (face.isValid()) return;

    constexpr int scale = 2;
    const int w = baseWidth * scale, h = faceHeight * scale;

    // Brushed grain, laid over the front plate at low strength.
    juce::Image brushed (juce::Image::RGB, w, h, false);
    {
        juce::Random random (3776);
        juce::Image::BitmapData pixels (brushed, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
        {
            float streak = 0.0f;
            const float row = random.nextFloat() - 0.5f;
            for (int x = 0; x < w; ++x)
            {
                streak += (random.nextFloat() - 0.5f - streak) * 0.06f;
                pixels.setPixelColour (x, y, juce::Colour::greyLevel (juce::jlimit (0.0f, 1.0f, 0.5f + row * 0.35f + streak * 1.6f)));
            }
        }
    }

    face = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (face);
    g.addTransform (juce::AffineTransform::scale ((float) scale));

    // Lid, seen from slightly above
    juce::Path lid;
    lid.startNewSubPath (168.0f, 0.0f);
    lid.lineTo ((float) baseWidth - 168.0f, 0.0f);
    lid.lineTo ((float) baseWidth - 74.0f, 92.0f);
    lid.lineTo (74.0f, 92.0f);
    lid.closeSubPath();
    g.setGradientFill ({ juce::Colour (0xff1b1c1f), 0.0f, 0.0f, juce::Colour (0xff34363a), 0.0f, 92.0f, false });
    g.fillPath (lid);

    // Chassis front and rack ears
    const juce::Rectangle<float> chassis (20.0f, 92.0f, (float) baseWidth - 40.0f, 240.0f);
    g.setGradientFill ({ colours::edge, chassis.getTopLeft(), juce::Colour (0xff1a1b1e), chassis.getBottomRight(), false });
    g.fillRoundedRectangle (chassis, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillRect (chassis.withHeight (1.0f));
    for (float x : { 42.0f, (float) baseWidth - 42.0f })
        for (float y : { 124.0f, 300.0f })
        {
            const auto slot = juce::Rectangle<float> (24.0f, 13.0f).withCentre ({ x, y });
            g.setColour (colours::recess);
            g.fillRoundedRectangle (slot, 6.5f);
            g.setColour (juce::Colours::white.withAlpha (0.16f));
            g.drawRoundedRectangle (slot, 6.5f, 1.0f);
        }
    for (float x : { 68.0f, (float) baseWidth - 69.0f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (x, chassis.getY(), 1.0f, chassis.getHeight());
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRect (x + 1.0f, chassis.getY(), 1.0f, chassis.getHeight());
    }

    // Front plate
    const juce::Rectangle<float> plate (82.0f, 104.0f, (float) baseWidth - 164.0f, 216.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (plate.expanded (1.5f), 11.0f);
    g.setGradientFill ({ colours::panel, plate.getTopLeft(), colours::panelLow, plate.getBottomRight(), false });
    g.fillRoundedRectangle (plate, 10.0f);
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addRoundedRectangle (plate, 10.0f);
        g.reduceClipRegion (clip);
        g.setOpacity (0.07f);
        g.drawImage (brushed, plate, juce::RectanglePlacement::stretchToFit);
    }
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (plate.reduced (0.5f), 10.0f, 1.0f);

    // Printing
    const auto centred = [&] (const juce::String& s, float cx, float y, float width, juce::Font font, juce::Colour c)
    {
        g.setFont (font);
        g.setColour (c);
        g.drawText (s, juce::Rectangle<float> (width, 40.0f).withCentre ({ cx, y }), juce::Justification::centred, false);
    };
    const float cx = (float) baseWidth * 0.5f;
    // The peak meets the lower edge of the Over lamp.
    constexpr float emblemSize = 2.3f;
    const float peak = (float) overLampArea().getCentreY() + 5.5f;
    drawEmblem (g, { cx, peak + 27.0f * emblemSize }, emblemSize);
    centred ("Fuji", cx, 142.0f, 200.0f, look.strong (34.0f), colours::text);
    centred ("Analogue to Digital Processor", cx, 173.0f, 280.0f, look.text (13.5f), colours::text);
    centred ("Over", cx + 32.0f, 210.0f, 60.0f, look.text (12.0f), colours::quiet);

    centred ("Clock", 240.0f, 132.0f, 120.0f, look.strong (14.0f), colours::text);
    centred ("Sample rate, kHz", 963.0f, 132.0f, 170.0f, look.strong (14.0f), colours::text);
}

void FujiEditor::paintCanvas (juce::Graphics& g)
{
    g.drawImage (face, juce::Rectangle<float> (0.0f, 0.0f, (float) baseWidth, (float) faceHeight), juce::RectanglePlacement::stretchToFit);
    FujiLook::drawLamp (g, overLampArea().toFloat().getCentre(), 4.5f, colours::lamp, overShown ? 1.0f : 0.0f);

    g.setColour (colours::quiet);
    g.setFont (look.text (13.0f));
    g.drawText ("Line-up", 522, 370, 58, 32, juce::Justification::centredRight, false);
    g.drawText ("Depth", 716, 370, 50, 32, juce::Justification::centredRight, false);
}
