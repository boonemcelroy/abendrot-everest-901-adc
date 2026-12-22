#include "PluginEditor.h"
#include <FujiAssets.h>

namespace colours
{
    const juce::Colour indigo   { 0xff2b4079 };
    const juce::Colour indigoLo { 0xff1c2b57 };
    const juce::Colour tray     { 0xff131c38 };
    const juce::Colour recess   { 0xff0c1226 };
    const juce::Colour metal    { 0xffc3c8d1 };
    const juce::Colour metalLo  { 0xff8a92a1 };
    const juce::Colour ink      { 0xff1a2445 };
    const juce::Colour text     { 0xffeaf0fb };
    const juce::Colour quiet    { 0xffa9b7d8 };
    const juce::Colour ice      { 0xffbfeaff };
    const juce::Colour dawn     { 0xffff7d6b };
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
    setColour (juce::Slider::textBoxHighlightColourId, colours::ice.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, colours::ice);
    setColour (juce::Label::textColourId, colours::text);
    setColour (juce::TooltipWindow::backgroundColourId, colours::recess);
    setColour (juce::TooltipWindow::textColourId, colours::text);
    setColour (juce::TooltipWindow::outlineColourId, colours::indigo);
}

juce::Font FujiLook::text (float h) const   { return juce::Font (juce::FontOptions (medium).withHeight (h)); }
juce::Font FujiLook::strong (float h) const { return juce::Font (juce::FontOptions (semiBold).withHeight (h)); }
juce::Font FujiLook::getLabelFont (juce::Label&) { return strong (17.0f); }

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
    g.setGradientFill ({ colours::metal, c.translated (0.0f, -r), colours::metalLo.darker (0.5f), c.translated (0.0f, r), false });
    g.fillPath (skirt);

    // Turned cap
    g.setGradientFill ({ juce::Colours::white.interpolatedWith (colours::metal, lit ? 0.35f : 0.6f), c.translated (-r * 0.4f, -r * 0.7f),
                         colours::metalLo, c.translated (r * 0.4f, r * 0.8f), false });
    g.fillEllipse (disc (r * 0.8f));
    g.setColour (colours::ink.withAlpha (0.25f));
    g.drawEllipse (disc (r * 0.8f), 0.8f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-r * 0.05f - 0.6f, -r * 0.76f, r * 0.1f + 1.2f, r * 0.42f, 1.0f);
    g.setColour (colours::ink);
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
    g.setColour (colours::indigo);
    g.strokePath (track, stroke);
    g.setColour (colours::ice);
    g.strokePath (value, stroke);
    drawKnob (g, c, r - 5.0f, angle, s.isMouseOverOrDragging() || s.hasKeyboardFocus (true));
}

void FujiLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const auto lamp = r.removeFromLeft (26.0f).getCentre();
    drawLamp (g, lamp, 3.9f, colours::ice, b.getToggleState() ? 1.0f : 0.0f);
    g.setFont (text (17.0f));
    g.setColour (over ? juce::Colours::white : colours::text);
    const auto words = r;
    g.drawText (b.getButtonText(), words, juce::Justification::centredLeft, false);
    if (b.hasKeyboardFocus (true))
    {
        g.setColour (colours::ice);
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
    g.setGradientFill ({ colours::metal, plate.getTopLeft(), colours::metalLo, plate.getBottomLeft(), false });
    g.fillRoundedRectangle (plate, 17.0f);
    g.setColour (colours::recess);
    g.fillRoundedRectangle (plate.withSizeKeepingCentre (9.0f, plate.getHeight() - 26.0f), 4.5f);

    // Lever: pivots at the middle, so the bat leans toward its stop
    const juce::Point<float> tip (x, stopY (index)), pivot (x, middle);
    juce::Path bat;
    bat.addLineSegment ({ pivot, tip }, 9.0f);
    g.setColour (colours::metalLo.darker (0.45f));
    g.fillPath (bat);
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (pivot));
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (juce::Rectangle<float> (23.0f, 23.0f).withCentre (tip.translated (0.0f, 3.0f)));
    g.setGradientFill ({ juce::Colours::white, tip.translated (-4.0f, -7.0f), colours::metalLo.darker (0.2f), tip.translated (6.0f, 11.0f), true });
    g.fillEllipse (juce::Rectangle<float> (21.0f, 21.0f).withCentre (tip));

    if (hasKeyboardFocus (true))
    {
        g.setColour (colours::ice);
        g.drawRoundedRectangle (plate.expanded (2.5f), 19.0f, 1.3f);
    }

    for (int i = 0; i < labels.size(); ++i)
    {
        const bool on = i == index;
        FujiLook::drawLamp (g, { x + 30.0f, stopY (i) }, 3.2f, colours::ice, on ? 1.0f : 0.0f);
        g.setFont (on ? look.strong (17.0f) : look.text (17.0f));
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
        FujiLook::drawLamp (g, c.getPointOnCircumference (53.0f, angleOf (i)), 3.2f, colours::ice, on ? 1.0f : 0.0f);
        const auto p = c.getPointOnCircumference (76.0f, 73.0f, angleOf (i));
        g.setFont (on ? look.strong (17.0f) : look.text (17.0f));
        g.setColour (on ? colours::text : colours::quiet);
        g.drawText (names[i], juce::Rectangle<float> (46.0f, 20.0f).withCentre (p), juce::Justification::centred, false);
    }
    FujiLook::drawKnob (g, c, 39.0f, angleOf (current), isMouseOverOrDragging() || hasKeyboardFocus (true));
}

//==============================================================================
SlopeMeter::SlopeMeter (FujiProcessor& p) : processor (p)
{
    seenOvers = processor.model.overs.load();
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

juce::Point<float> SlopeMeter::slopePoint (float height, bool rightSide) const
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const float top = 26.0f, foot = h - 4.0f, flat = 15.0f;           // half width of the summit
    const float along = std::pow (height, 0.58f);                     // concave slopes
    const float reach = juce::jmap (along, w * 0.5f - 6.0f, flat);
    return { w * 0.5f + (rightSide ? reach : -reach), juce::jmap (height, foot, top) };
}

juce::Path SlopeMeter::outline() const
{
    juce::Path p;
    p.startNewSubPath (slopePoint (0.0f, false));
    for (int i = 1; i <= 60; ++i) p.lineTo (slopePoint ((float) i / 60.0f, false));
    for (int i = 60; i >= 0; --i) p.lineTo (slopePoint ((float) i / 60.0f, true));
    p.closeSubPath();
    return p;
}

void SlopeMeter::timerCallback()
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

void SlopeMeter::clear()
{
    maximum.fill (-100.0f);
    overSince = 0;
    overLamp = 0;
}

juce::String SlopeMeter::peakText() const
{
    const auto one = [] (float db) { return db <= -99.0f ? juce::String ("--") : juce::String (db, 1); };
    return "L " + one (maximum[0]) + "   R " + one (maximum[1]) + " dBFS";
}

void SlopeMeter::paint (juce::Graphics& g)
{
    const float step = -floorDb / (float) lampsPerSide;
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < lampsPerSide; ++i)
        {
            const float threshold = floorDb + step * (float) i;
            const auto p = slopePoint (((float) i + 0.4f) / (float) lampsPerSide, side == 1).translated (side == 1 ? 6.0f : -6.0f, -7.0f);
            const float lit = juce::jlimit (0.0f, 1.0f, (level[(size_t) side] - threshold) / step);
            FujiLook::drawLamp (g, p, 2.7f, colours::ice, lit);
        }
    FujiLook::drawLamp (g, { (float) getWidth() * 0.5f, 13.0f }, 5.0f, colours::dawn, overLamp > 0 ? 1.0f : 0.0f);
}

//==============================================================================
FujiEditor::FujiEditor (FujiProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      meter (p),
      clockLever (*p.state.getParameter (ids::clock), { "Internal", "10 MHz ext" }, look),
      sensitivityLever (*p.state.getParameter (ids::sensitivity), { "+16 dBu", "+18 dBu", "+20 dBu" }, look),
      rateSelector (look)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);

    clockLever.setTooltip ("Clock reference: internal, or the external 10 MHz profile.");
    sensitivityLever.setTooltip ("The analogue level that reaches 0 dBFS.");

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

    for (auto* c : std::initializer_list<juce::Component*> { &meter, &clockLever, &sensitivityLever, &rateSelector, &followButton,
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
        readout.setText (meter.peakText() + (n > 0 ? "   Over: " + juce::String (n) : juce::String()), juce::dontSendNotification);
        readout.setColour (juce::Label::textColourId, n > 0 ? colours::dawn : colours::text);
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
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 72, 24);
    s.setTextValueSuffix (suffix);
}

void FujiEditor::paint (juce::Graphics& g) { g.fillAll (colours::tray); }

void FujiEditor::resized()
{
    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));

    clockLever.setBounds (58, 64, 140, 150);
    sensitivityLever.setBounds (196, 64, 130, 150);
    meter.setBounds (300, 32, 380, 206);
    rateSelector.setBounds (722, 56, 200, 180);

    readout.setBounds (24, 290, 220, 32);
    lineUpKnob.setBounds (322, 280, 124, 52);
    depthKnob.setBounds (500, 280, 124, 52);
    followButton.setBounds (640, 293, 124, 26);
    noiseButton.setBounds (770, 293, 106, 26);
    bypassButton.setBounds (882, 293, 84, 26);

    renderFace();
}

// The metalwork never changes, so it is drawn once, at twice the base size.
void FujiEditor::renderFace()
{
    if (face.isValid()) return;

    constexpr int scale = 2;
    const int w = baseWidth * scale, h = faceHeight * scale;

    // Brushed aluminium: every row gets its own slowly varying streaks.
    juce::Image brushed (juce::Image::RGB, w, h, false);
    {
        juce::Random random (3776);
        juce::Image::BitmapData pixels (brushed, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
        {
            float streak = 0.0f;
            const float row = random.nextFloat() - 0.5f;
            const float shade = juce::jmap ((float) y / (float) h, 0.06f, -0.14f);
            for (int x = 0; x < w; ++x)
            {
                streak += (random.nextFloat() - 0.5f - streak) * 0.06f;
                pixels.setPixelColour (x, y, colours::metal.withMultipliedBrightness (juce::jlimit (0.0f, 1.3f, 1.0f + shade + row * 0.05f + streak * 0.22f)));
            }
        }
    }

    face = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (face);
    g.addTransform (juce::AffineTransform::scale ((float) scale));

    // Aluminium chassis edge with an indigo anodised face set into it
    const juce::Rectangle<float> body (0.0f, 0.0f, (float) baseWidth, (float) faceHeight);
    const auto drawBrushed = [&]
    {
        g.drawImage (brushed, body, juce::RectanglePlacement::stretchToFit);
    };
    drawBrushed();

    const auto panel = body.reduced (7.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (panel.expanded (1.0f), 11.0f);
    g.setGradientFill ({ colours::indigo, 0.0f, panel.getY(), colours::indigoLo, 0.0f, panel.getBottom(), false });
    g.fillRoundedRectangle (panel, 10.0f);
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addRoundedRectangle (panel, 10.0f);
        g.reduceClipRegion (clip);
        g.setOpacity (0.07f);
        drawBrushed();
        g.setOpacity (1.0f);
    }

    // Hex bolts in the corners
    for (auto corner : { juce::Point<float> (28.0f, 28.0f), { baseWidth - 28.0f, 28.0f },
                         { 28.0f, faceHeight - 28.0f }, { baseWidth - 28.0f, faceHeight - 28.0f } })
    {
        g.setGradientFill ({ colours::metal, corner.translated (0.0f, -7.0f), colours::metalLo.darker (0.4f), corner.translated (0.0f, 7.0f), false });
        g.fillEllipse (juce::Rectangle<float> (15.0f, 15.0f).withCentre (corner));
        juce::Path hex;
        hex.addPolygon (corner, 6, 3.8f, 0.3f);
        g.setColour (colours::recess);
        g.fillPath (hex);
    }

    // The mountain, inlaid in bare metal
    auto mountain = meter.outline();
    mountain.applyTransform (juce::AffineTransform::translation (meter.getPosition().toFloat()));
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.strokePath (mountain, juce::PathStrokeType (3.0f));
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (mountain);
        g.setOpacity (1.0f);
        drawBrushed();

        // Snow line: the cap is polished brighter than the slopes
        const float cx = (float) meter.getBounds().getCentreX(), top = (float) meter.getY() + 26.0f;
        juce::Path snow;
        snow.startNewSubPath (cx - 90.0f, top - 4.0f);
        snow.lineTo (cx + 90.0f, top - 4.0f);
        const float edge[][2] = { { 78, 54 }, { 40, 44 }, { 27, 62 }, { 14, 46 }, { 2, 66 }, { -12, 48 }, { -24, 60 }, { -38, 43 }, { -78, 54 } };
        for (const auto& e : edge) snow.lineTo (cx + e[0], top + e[1]);
        snow.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.72f));
        g.fillPath (snow);
    }
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.strokePath (mountain, juce::PathStrokeType (0.8f));

    // Engraving
    const auto centred = [&] (const juce::String& s, float cx, float y, float width, juce::Font font, juce::Colour c)
    {
        g.setFont (font);
        g.setColour (c);
        g.drawText (s, juce::Rectangle<float> (width, 40.0f).withCentre ({ cx, y }), juce::Justification::centred, false);
    };
    const float cx = (float) meter.getBounds().getCentreX();
    centred ("Fuji", cx, 163.0f, 160.0f, look.strong (46.0f), colours::ink);
    centred ("24-bit multi-bit converter", cx, 199.0f, 240.0f, look.text (17.0f), colours::ink);
    centred ("L", 322.0f, 206.0f, 20.0f, look.strong (16.0f), colours::quiet);
    centred ("R", 658.0f, 206.0f, 20.0f, look.strong (16.0f), colours::quiet);

    centred ("Clock", 112.0f, 45.0f, 120.0f, look.strong (18.0f), colours::text);
    centred ("Sensitivity", 246.0f, 45.0f, 120.0f, look.strong (18.0f), colours::text);
    centred ("Converter rate, kHz", 822.0f, 45.0f, 170.0f, look.strong (18.0f), colours::text);
}

void FujiEditor::paintCanvas (juce::Graphics& g)
{
    g.drawImage (face, juce::Rectangle<float> (0.0f, 0.0f, (float) baseWidth, (float) faceHeight), juce::RectanglePlacement::stretchToFit);

    // Shadow the rack unit casts on the control tray
    g.setGradientFill ({ juce::Colours::black.withAlpha (0.5f), 0.0f, (float) faceHeight,
                         juce::Colours::transparentBlack, 0.0f, (float) faceHeight + 12.0f, false });
    g.fillRect (0, faceHeight, baseWidth, 12);

    g.setColour (colours::quiet);
    g.setFont (look.text (17.0f));
    g.drawText ("Line-up", 262, 290, 56, 32, juce::Justification::centredRight, false);
    g.drawText ("Depth", 448, 290, 48, 32, juce::Justification::centredRight, false);
}
