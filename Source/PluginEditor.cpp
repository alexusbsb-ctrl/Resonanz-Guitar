/*
    Resonanz Steel — physical modelling acoustic guitar
    PluginEditor.cpp
*/
#include "PluginEditor.h"

#include <cmath>

namespace
{
    const juce::Colour cream      { 0xffefe3cf };
    const juce::Colour creamDim   { 0xffa08c74 };
    const juce::Colour amber      { 0xffd99a4e };
    const juce::Colour amberHot   { 0xfff2bb6d };
    const juce::Colour panelDark  { 0xff1c120d };
    const juce::Colour woodTop    { 0xff4a2f1f };
    const juce::Colour woodBottom { 0xff2a1a12 };
}

//==============================================================================
ResonanzAudioProcessorEditor::Knob::Knob (ResonanzAudioProcessor& p,
                                         const juce::String& parameterID,
                                         const juce::String& displayName,
                                         const juce::String& suffix)
{
    nameLabel.setText (displayName, juce::dontSendNotification);
    nameLabel.setJustificationType (juce::Justification::centred);
    nameLabel.setFont (juce::Font (11.0f));
    nameLabel.setColour (juce::Label::textColourId, creamDim);
    nameLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (nameLabel);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 15);
    slider.setTextValueSuffix (suffix);
    slider.setDoubleClickReturnValue (true, 0.0);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a2a20));
    slider.setColour (juce::Slider::rotarySliderFillColourId, amber);
    slider.setColour (juce::Slider::thumbColourId, cream);
    slider.setColour (juce::Slider::textBoxTextColourId, cream);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        p.apvts, parameterID, slider);
}

void ResonanzAudioProcessorEditor::Knob::resized()
{
    auto r = getLocalBounds();
    nameLabel.setBounds (r.removeFromTop (15));
    slider.setBounds (r);
}

//==============================================================================
void ResonanzAudioProcessorEditor::ResonanzLookAndFeel::drawRotarySlider (
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    const float radius = (float) juce::jmin (width, height) * 0.5f - 5.0f;
    const float centreX = (float) x + (float) width * 0.5f;
    const float centreY = (float) y + (float) height * 0.5f;

    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // track
    juce::Path track;
    track.addCentredArc (centreX, centreY, radius - 2.0f, radius - 2.0f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff38261b));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // value arc
    if (sliderPos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centreX, centreY, radius - 2.0f, radius - 2.0f, 0.0f,
                             rotaryStartAngle, angle, true);

        juce::ColourGradient grad (amber, centreX - radius, centreY + radius,
                                   amberHot, centreX + radius, centreY - radius, false);
        g.setGradientFill (grad);
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // knob body
    const float bodyR = radius * 0.70f;
    juce::ColourGradient body (juce::Colour (0xff523a2b), centreX, centreY - bodyR,
                               juce::Colour (0xff150d09), centreX, centreY + bodyR, false);
    g.setGradientFill (body);
    g.fillEllipse (centreX - bodyR, centreY - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setColour (juce::Colour (0x44ffffff));
    g.drawEllipse (centreX - bodyR, centreY - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // pointer
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -bodyR * 0.86f, 3.0f, bodyR * 0.42f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
    g.setColour (cream);
    g.fillPath (pointer);
}

//==============================================================================
ResonanzAudioProcessorEditor::ResonanzAudioProcessorEditor (ResonanzAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lookAndFeel);
    setWantsKeyboardFocus (true);

    auto addKnob = [this] (const char* id, const char* name, const char* suffix, int row, int col)
    {
        auto k = std::make_unique<Knob> (processor, id, name, suffix);
        addAndMakeVisible (*k);
        knobs.push_back ({ std::move (k), row, col });
    };

    addKnob (ParamID::pickPos,     "PICK POSITION", "",    0, 0);
    addKnob (ParamID::pickHard,    "PICK HARDNESS", "",    0, 1);
    addKnob (ParamID::damping,     "STRING DECAY",  " s",  0, 2);
    addKnob (ParamID::brightness,  "BRIGHTNESS",    "",    0, 3);

    addKnob (ParamID::inharm,      "INHARMONIC",    "",    1, 0);
    addKnob (ParamID::body,        "BODY",          "",    1, 1);
    addKnob (ParamID::bodyChar,    "BODY SIZE",     "",    1, 2);
    addKnob (ParamID::sympathetic, "SYMPATHETIC",   "",    1, 3);

    addKnob (ParamID::drive,       "DRIVE",         "",    2, 0);
    addKnob (ParamID::width,       "WIDTH",         "",    2, 1);
    addKnob (ParamID::reverb,      "ROOM",          "",    2, 2);
    addKnob (ParamID::strum,       "STRUM SPREAD",  " ms", 2, 3);

    addKnob (ParamID::velSens,     "VELOCITY",      "",    3, 0);
    addKnob (ParamID::output,      "OUTPUT",        " dB", 3, 1);

    tuningLabel.setText ("TUNING", juce::dontSendNotification);
    tuningLabel.setFont (juce::Font (10.0f));
    tuningLabel.setColour (juce::Label::textColourId, creamDim);
    addAndMakeVisible (tuningLabel);

    tuningBox.addItemList ({ "Standard E", "Drop D", "DADGAD", "Open G", "Open D", "Eb Standard" }, 1);
    tuningBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff251710));
    tuningBox.setColour (juce::ComboBox::textColourId, cream);
    tuningBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0x33d9b98a));
    tuningBox.setColour (juce::ComboBox::arrowColourId, amber);
    addAndMakeVisible (tuningBox);
    tuningAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, ParamID::tuning, tuningBox);

    capoLabel.setText ("CAPO", juce::dontSendNotification);
    capoLabel.setFont (juce::Font (10.0f));
    capoLabel.setColour (juce::Label::textColourId, creamDim);
    addAndMakeVisible (capoLabel);

    capoBox.addItem ("No capo", 1);
    for (int i = 1; i <= 7; ++i)
        capoBox.addItem ("Fret " + juce::String (i), i + 1);

    capoBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff251710));
    capoBox.setColour (juce::ComboBox::textColourId, cream);
    capoBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0x33d9b98a));
    capoBox.setColour (juce::ComboBox::arrowColourId, amber);
    addAndMakeVisible (capoBox);
    capoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, ParamID::capo, capoBox);

    programLabel.setText ("PRESET", juce::dontSendNotification);
    programLabel.setFont (juce::Font (10.0f));
    programLabel.setColour (juce::Label::textColourId, creamDim);
    addAndMakeVisible (programLabel);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        programBox.addItem (processor.getProgramName (i), i + 1);

    programBox.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
    programBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff251710));
    programBox.setColour (juce::ComboBox::textColourId, cream);
    programBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0x33d9b98a));
    programBox.setColour (juce::ComboBox::arrowColourId, amber);
    programBox.onChange = [this]
    {
        processor.setCurrentProgram (programBox.getSelectedItemIndex());
    };
    addAndMakeVisible (programBox);

    keyboard.setAvailableRange (36, 84);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (24.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe5d8c2));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff17100b));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0x44000000));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x33d99a4e));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0x99d99a4e));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x33000000));
    addAndMakeVisible (keyboard);

    setSize (880, 640);
    setResizable (false, false);

    startTimerHz (30);
}

ResonanzAudioProcessorEditor::~ResonanzAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ResonanzAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    area.removeFromTop (58);            // header
    auto footer = area.removeFromBottom (80);
    keyboard.setBounds (footer.reduced (0, 4));
    area.removeFromBottom (8);

    auto left = area.removeFromLeft (300);
    stringArea = left.removeFromTop (278);

    left.removeFromTop (10);
    tuningLabel.setBounds (left.removeFromTop (13));
    tuningBox.setBounds (left.removeFromTop (28).reduced (0, 1));

    left.removeFromTop (8);
    capoLabel.setBounds (left.removeFromTop (13));
    capoBox.setBounds (left.removeFromTop (28).reduced (0, 1));

    left.removeFromTop (8);
    programLabel.setBounds (left.removeFromTop (13));
    programBox.setBounds (left.removeFromTop (28).reduced (0, 1));

    area.removeFromLeft (20);

    const int cols = 4;
    const int rows = 4;
    const int cellW = area.getWidth() / cols;
    const int cellH = area.getHeight() / rows;

    for (auto& entry : knobs)
    {
        const int x = area.getX() + entry.column * cellW;
        const int y = area.getY() + entry.row * cellH;
        entry.knob->setBounds (x + 6, y + 4, cellW - 12, cellH - 8);
    }
}

void ResonanzAudioProcessorEditor::timerCallback()
{
    for (int i = 0; i < 6; ++i)
    {
        phases[i] += 0.055f + (float) i * 0.004f;

        if (phases[i] > 1000.0f)
            phases[i] -= 1000.0f;
    }

    if (programBox.getSelectedItemIndex() != processor.getCurrentProgram())
        programBox.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);

    repaint (stringArea);
}

//==============================================================================
void ResonanzAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient background (juce::Colour (0xff2a1b13), 0.0f, 0.0f,
                                     juce::Colour (0xff0e0907), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (background);
    g.fillAll();

    // header
    g.setColour (cream);
    g.setFont (juce::Font (26.0f, juce::Font::bold));
    g.drawText ("L U T H I E R", 22, 12, 420, 32, juce::Justification::centredLeft);

    g.setColour (creamDim);
    g.setFont (juce::Font (9.5f));
    g.drawText ("PHYSICAL MODELLING  ·  ACOUSTIC GUITAR", 24, 44, 420, 14,
                juce::Justification::centredLeft);

    g.setColour (juce::Colour (0x22d9b98a));
    g.drawText ("v1.0.0", getWidth() - 90, 22, 68, 14, juce::Justification::centredRight);

    g.setColour (juce::Colour (0x26ffffff));
    g.fillRect (20.0f, 66.0f, (float) getWidth() - 40.0f, 1.0f);

    // ------------------------------------------------------------ body panel
    const auto panel = stringArea.toFloat();

    juce::ColourGradient wood (woodTop, panel.getX(), panel.getY(),
                               woodBottom, panel.getX(), panel.getBottom(), false);
    g.setGradientFill (wood);
    g.fillRoundedRectangle (panel, 10.0f);

    g.setColour (juce::Colour (0x1affffff));
    g.drawRoundedRectangle (panel.reduced (0.5f), 10.0f, 1.0f);

    // grain
    {
        juce::Random rng (17);

        for (int i = 0; i < 26; ++i)
        {
            const float y = panel.getY() + 8.0f + (panel.getHeight() - 16.0f) * (float) i / 25.0f;
            juce::Path grain;
            grain.startNewSubPath (panel.getX() + 6.0f, y);

            for (float x = panel.getX() + 6.0f; x < panel.getRight() - 6.0f; x += 18.0f)
                grain.lineTo (x, y + (rng.nextFloat() - 0.5f) * 1.6f);

            g.setColour (juce::Colour (0x14000000));
            g.strokePath (grain, juce::PathStrokeType (0.8f));
        }
    }

    // sound hole
    const float cx = panel.getX() + panel.getWidth() * 0.46f;
    const float cy = panel.getCentreY();
    const float holeR = juce::jmin (panel.getHeight() * 0.27f, panel.getWidth() * 0.20f);

    juce::ColourGradient hole (juce::Colour (0xff050302), cx, cy,
                               juce::Colour (0xff241409), cx + holeR, cy, true);
    g.setGradientFill (hole);
    g.fillEllipse (cx - holeR, cy - holeR, holeR * 2.0f, holeR * 2.0f);

    g.setColour (juce::Colour (0x55d9b98a));
    g.drawEllipse (cx - holeR - 4.0f, cy - holeR - 4.0f, holeR * 2.0f + 8.0f, holeR * 2.0f + 8.0f, 1.0f);
    g.setColour (juce::Colour (0x33d9b98a));
    g.drawEllipse (cx - holeR - 8.0f, cy - holeR - 8.0f, holeR * 2.0f + 16.0f, holeR * 2.0f + 16.0f, 1.0f);

    // bridge
    const float bridgeX = panel.getX() + panel.getWidth() * 0.80f;
    const float bridgeH = panel.getHeight() * 0.44f;
    g.setColour (juce::Colour (0xff1a0f09));
    g.fillRoundedRectangle (bridgeX, cy - bridgeH * 0.5f, 14.0f, bridgeH, 4.0f);
    g.setColour (juce::Colour (0x33ffffff));
    g.drawRoundedRectangle (bridgeX, cy - bridgeH * 0.5f, 14.0f, bridgeH, 4.0f, 0.8f);

    // nut
    g.setColour (juce::Colour (0xffd8c7a8));
    g.fillRoundedRectangle (panel.getX() + 16.0f, cy - bridgeH * 0.5f, 5.0f, bridgeH, 2.0f);

    // strings
    const float stringTop = cy - 62.0f;
    const float stringGap = 25.0f;
    const float x0 = panel.getX() + 22.0f;
    const float x1 = bridgeX + 12.0f;

    for (int s = 0; s < 6; ++s)
    {
        const float energy = juce::jlimit (0.0f, 1.0f, std::sqrt (processor.getStringEnergy (s)) * 3.5f);
        const float y = stringTop + (float) s * stringGap;
        const float amp = energy * 9.0f;

        juce::Path p;
        p.startNewSubPath (x0, y);

        const int steps = 42;

        for (int i = 1; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const float envelope = std::sin (t * 3.14159265f);
            const float wobble = std::sin (t * 17.0f + phases[s]) * amplitudeScale (amp, energy);
            p.lineTo (x0 + (x1 - x0) * t, y + envelope * wobble);
        }

        const float thickness = 0.9f + (float) (5 - s) * 0.18f;

        g.setColour (juce::Colour (0xffd8c7a8).withAlpha (0.30f + 0.6f * energy));
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved));

        if (energy > 0.02f)
        {
            g.setColour (amber.withAlpha (0.10f + 0.25f * energy));
            g.strokePath (p, juce::PathStrokeType (thickness + 3.5f, juce::PathStrokeType::curved));
        }
    }
}

float ResonanzAudioProcessorEditor::amplitudeScale (float amp, float energy)
{
    return amp * (0.35f + 0.65f * energy);
}
