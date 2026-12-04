#include "PluginEditor.h"

ResonanzSteelAudioProcessorEditor::ResonanzSteelAudioProcessorEditor(ResonanzSteelAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 390);
    title.setText("RESONANZ STEEL", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffe9e4d8));
    addAndMakeVisible(title);
    subtitle.setText("PHYSICAL-MODELLED STEEL-STRING GUITAR", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffa9a99f));
    addAndMakeVisible(subtitle);

    setupSlider(decay, sliderLabels[0], "DECAY");
    setupSlider(brightness, sliderLabels[1], "PICK");
    setupSlider(body, sliderLabels[2], "BODY");
    setupSlider(stereo, sliderLabels[3], "WIDTH");
    setupSlider(output, sliderLabels[4], "OUTPUT");
    auto& state = processor.parameters;
    decayAttachment = std::make_unique<Attachment>(state, "decay", decay);
    brightnessAttachment = std::make_unique<Attachment>(state, "brightness", brightness);
    bodyAttachment = std::make_unique<Attachment>(state, "body", body);
    stereoAttachment = std::make_unique<Attachment>(state, "stereo", stereo);
    outputAttachment = std::make_unique<Attachment>(state, "output", output);
    keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xffe8e2d5));
    keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xff252a2d));
    keyboard.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour(0xff5e625e));
    keyboard.setMidiChannel(1);
    addAndMakeVisible(keyboard);
}

void ResonanzSteelAudioProcessorEditor::setupSlider(juce::Slider& s, juce::Label& label, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffc49a62));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe9e4d8));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(s);
    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(0xffb9b5aa));
    label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    addAndMakeVisible(label);
    s.setName(name);
}

void ResonanzSteelAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171b1d));
    g.setColour(juce::Colour(0xff252c2e));
    g.fillRoundedRectangle(22.0f, 92.0f, 716.0f, 168.0f, 12.0f);
    g.setColour(juce::Colour(0xffc49a62));
    g.fillRect(22.0f, 92.0f, 3.0f, 168.0f);
    g.setColour(juce::Colour(0xff62645d));
    g.drawFittedText("STRING ENGINE  /  KARPLUS–STRONG + SOUNDboard RESONANCE", 36, 105, 680, 18, juce::Justification::centredLeft, 1);
}

void ResonanzSteelAudioProcessorEditor::resized()
{
    title.setBounds(26, 16, 420, 38);
    subtitle.setBounds(28, 54, 420, 20);
    const int x0 = 42, y = 132, w = 128;
    juce::Slider* sliders[] = { &decay, &brightness, &body, &stereo, &output };
    for (int i = 0; i < 5; ++i)
    {
        sliders[i]->setBounds(x0 + i * 138, y, w, 112);
        sliderLabels[static_cast<size_t>(i)].setBounds(x0 + i * 138, 112, w, 18);
    }
    keyboard.setBounds(24, 292, 712,  78);
}
