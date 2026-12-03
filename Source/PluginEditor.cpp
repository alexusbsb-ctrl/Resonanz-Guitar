#include "PluginEditor.h"
#include "BinaryData.h"

namespace col
{
    const juce::Colour bg (0xff0d0b0e), panel (0xff17141a), accent (0xffff6a1a), accent2 (0xffffc23a), text (0xffece6dc), dim (0xff7d7480);
}

ResonanzLookAndFeel::ResonanzLookAndFeel()
{
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void ResonanzLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                            float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) / 2.0f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    juce::Path track; track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    g.setColour (col::dim.withAlpha (0.35f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, r, r, 0, start, ang, true);
    g.setGradientFill (juce::ColourGradient (col::accent, c.x - r, c.y, col::accent2, c.x + r, c.y, false));
    g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = r * 0.72f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2530), c.x, c.y - kr, juce::Colour (0xff121014), c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

    juce::Path ptr; ptr.addRoundedRectangle (-1.5f, -kr + 4.0f, 3.0f, kr * 0.45f, 1.5f);
    g.setColour (col::accent2);
    g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (c));
}

ResonanzEditor::ResonanzEditor (ResonanzProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    guitar = juce::ImageCache::getFromMemory (BinaryData::guitar_jpg, BinaryData::guitar_jpgSize);

    const char* ids[]   = { "pluck", "bright", "decay", "damp", "pickup", "body", "drive", "tone", "reverb", "volume" };
    const char* names[] = { "PLUCK", "BRIGHT", "SUSTAIN", "DAMP", "PICKUP", "BODY", "DRIVE", "TONE", "ROOM", "VOLUME" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.slider.setPopupDisplayEnabled (true, true, this);
        addAndMakeVisible (k.slider);
        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        k.label.setColour (juce::Label::textColourId, col::dim.brighter (0.6f));
        addAndMakeVisible (k.label);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
    }
    keyboard.setLowestVisibleKey (40);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, col::accent);
    addAndMakeVisible (keyboard);

    setResizable (true, true);
    setResizeLimits (900, 560, 1800, 1120);
    setSize (1000, 620);
    startTimerHz (30);
}

ResonanzEditor::~ResonanzEditor() { setLookAndFeel (nullptr); }

void ResonanzEditor::timerCallback()
{
    meter = meter * 0.8f + proc.outputLevel.load() * 0.2f;
    repaint (getLocalBounds().removeFromTop (60));
}

void ResonanzEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    auto b = getLocalBounds();

    // Header
    auto header = b.removeFromTop (60).reduced (24, 0);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("RESONANZ", header.removeFromLeft (170), juce::Justification::centredLeft);
    g.setColour (col::accent);
    g.setFont (juce::FontOptions (26.0f));
    g.drawText ("GUITAR", header.removeFromLeft (120), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("PHYSICAL MODELING SYNTHESIS", header.removeFromLeft (240), juce::Justification::centredLeft);

    auto m = header.removeFromRight (160).withSizeKeepingCentre (160, 6).toFloat();
    g.setColour (col::panel.brighter (0.2f)); g.fillRoundedRectangle (m, 3.0f);
    g.setGradientFill (juce::ColourGradient (col::accent, m.getX(), 0, col::accent2, m.getRight(), 0, false));
    g.fillRoundedRectangle (m.withWidth (m.getWidth() * juce::jlimit (0.0f, 1.0f, meter)), 3.0f);

    // Central guitar image
    auto area = getLocalBounds().withTrimmedTop (60).withTrimmedBottom (90 + 110).reduced (24, 8).toFloat();
    auto stage = area.reduced (140, 0);
    g.setColour (col::panel); g.fillRoundedRectangle (stage, 14.0f);
    if (guitar.isValid())
    {
        juce::Path clip; clip.addRoundedRectangle (stage, 14.0f);
        g.saveState(); g.reduceClipRegion (clip);
        g.drawImage (guitar, stage, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0, stage.getCentreY(), col::bg.withAlpha (0.85f), 0, stage.getBottom(), false));
        g.fillRect (stage);
        g.restoreState();
    }
    g.setColour (col::accent.withAlpha (0.4f)); g.drawRoundedRectangle (stage, 14.0f, 1.0f);

    // Knob panel
    auto kp = getLocalBounds().withTrimmedBottom (90).removeFromBottom (110).reduced (24, 6).toFloat();
    g.setColour (col::panel); g.fillRoundedRectangle (kp, 10.0f);
}

void ResonanzEditor::resized()
{
    auto b = getLocalBounds();
    keyboard.setBounds (b.removeFromBottom (90).reduced (24, 8));
    auto kp = b.removeFromBottom (110).reduced (34, 12);
    auto mid = b.withTrimmedTop (60).reduced (24, 8);

    // 4 knobs on left/right of the guitar (string + pickup), 6 in bottom row
    auto left = mid.removeFromLeft (130), right = mid.removeFromRight (130);
    auto place = [] (Knob& k, juce::Rectangle<int> r)
    { k.label.setBounds (r.removeFromBottom (16)); k.slider.setBounds (r); };
    const int lh = left.getHeight() / 2;
    place (knobs[0], left.removeFromTop (lh).reduced (12));
    place (knobs[1], left.reduced (12));
    place (knobs[2], right.removeFromTop (lh).reduced (12));
    place (knobs[3], right.reduced (12));
    const int w = kp.getWidth() / 6;
    for (size_t i = 4; i < 10; ++i) place (knobs[i], kp.removeFromLeft (w).reduced (8, 0));
}
