#include "PluginEditor.h"
#include "BinaryData.h"

static const juce::Colour kCyan (0xff22e6ff), kMagenta (0xffff3fd2), kBg (0xff07070f);

NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff12121f));
    setColour (juce::ComboBox::outlineColourId, kCyan.withAlpha (0.6f));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, kCyan);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff10101c));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kMagenta.withAlpha (0.5f));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff12121f));
    setColour (juce::TextButton::textColourOffId, kCyan);
    setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.85f));
}

void NeonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    g.setColour (juce::Colour (0xff15152a)); g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);

    juce::Path track; track.addCentredArc (c.x, c.y, r * 0.88f, r * 0.88f, 0.f, start, end, true);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.strokePath (track, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, r * 0.88f, r * 0.88f, 0.f, start, ang, true);
    juce::ColourGradient grad (kCyan, c.x - r, c.y, kMagenta, c.x + r, c.y, false);
    for (int i = 3; i > 0; --i)
    {
        g.setColour (kCyan.withAlpha (0.08f * (float) i));
        g.strokePath (val, juce::PathStrokeType (4.f + 4.f * (float) i, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setGradientFill (grad);
    g.strokePath (val, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Point<float> tip (c.x + r * 0.6f * std::sin (ang), c.y - r * 0.6f * std::cos (ang));
    g.setColour (juce::Colours::white); g.drawLine ({ c, tip }, 2.f);
}

ResonanzEditor::ResonanzEditor (ResonanzProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    guitar = juce::ImageCache::getFromMemory (BinaryData::guitar_png, BinaryData::guitar_pngSize);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.onChange = [this] { int id = presetBox.getSelectedId(); if (id > 0 && id - 1 != proc.getCurrentProgram()) proc.setCurrentProgram (id - 1); };
    prevBtn.onClick = [this] { int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    addAndMakeVisible (presetBox); addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn);

    modelBox.addItemList ({ "Taylor", "Martin" }, 1);
    addAndMakeVisible (modelBox);
    modelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "model", modelBox);

    const std::pair<const char*, const char*> ids[] = {
        { "decay", "SUSTAIN" }, { "bright", "BRILHO" }, { "pick", "PALHETA" }, { "hard", "ATAQUE" }, { "detune", "CHORUS" },
        { "body", "CORPO" }, { "size", "TAMANHO" }, { "reverb", "AMBIENCIA" }, { "gain", "VOLUME" } };
    for (auto& [id, name] : ids)
    {
        Knob k;
        k.s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        k.l = std::make_unique<juce::Label> ("", name);
        k.l->setJustificationType (juce::Justification::centred);
        k.l->setFont (juce::FontOptions (12.f, juce::Font::bold));
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *k.s);
        addAndMakeVisible (*k.s); addAndMakeVisible (*k.l);
        knobs.push_back (std::move (k));
    }

    keyboard.setKeyWidth (16.f);
    keyboard.setAvailableRange (40, 88);
    addAndMakeVisible (keyboard);

    setSize (1100, 700);
    startTimerHz (15);
}

ResonanzEditor::~ResonanzEditor() { setLookAndFeel (nullptr); }

void ResonanzEditor::timerCallback() { refreshPresetBox(); }
void ResonanzEditor::refreshPresetBox()
{
    if (shownProgram != proc.getCurrentProgram())
    {
        shownProgram = proc.getCurrentProgram();
        presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
}

void ResonanzEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    auto area = getLocalBounds().toFloat();

    // Centre: guitar image, cropped to fill the middle panel with a vignette.
    auto centre = juce::Rectangle<float> (230.f, 80.f, area.getWidth() - 460.f, 470.f);
    if (guitar.isValid())
    {
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (centre, 18.f); g.reduceClipRegion (clip);
        g.drawImage (guitar, centre, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        juce::ColourGradient vig (juce::Colours::transparentBlack, centre.getCentreX(), centre.getCentreY(),
                                  kBg.withAlpha (0.85f), centre.getX(), centre.getY(), true);
        g.setGradientFill (vig); g.fillRect (centre);
        g.restoreState();
    }
    for (int i = 3; i > 0; --i)
    {
        g.setColour (kMagenta.withAlpha (0.12f * (float) i));
        g.drawRoundedRectangle (centre.expanded ((float) i * 2.f), 18.f, 1.5f);
    }

    // Side panels
    for (auto r : { juce::Rectangle<float> (20.f, 80.f, 190.f, 470.f), juce::Rectangle<float> (area.getWidth() - 210.f, 80.f, 190.f, 470.f) })
    {
        g.setColour (juce::Colour (0xff0e0e1c)); g.fillRoundedRectangle (r, 14.f);
        g.setColour (kCyan.withAlpha (0.25f)); g.drawRoundedRectangle (r, 14.f, 1.f);
    }

    // Title
    g.setFont (juce::FontOptions (30.f, juce::Font::bold));
    juce::ColourGradient tg (kCyan, 24.f, 0.f, kMagenta, 360.f, 0.f, false);
    g.setGradientFill (tg);
    g.drawText ("RESONANZ", 24, 18, 220, 40, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (juce::FontOptions (30.f));
    g.drawText (juce::String::fromUTF8 ("Viol\xc3\xa3o"), 200, 18, 160, 40, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (11.f));
    g.setColour (kCyan.withAlpha (0.7f));
    g.drawText ("PHYSICAL MODELING STEEL STRING", 26, 52, 300, 16, juce::Justification::centredLeft);

    g.setColour (juce::Colours::white.withAlpha (0.5f)); g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    g.drawText ("CORDAS", 20, 88, 190, 18, juce::Justification::centred);
    g.drawText ("CORPO & SAIDA", (int) area.getWidth() - 210, 88, 190, 18, juce::Justification::centred);
}

void ResonanzEditor::resized()
{
    const int w = getWidth();
    prevBtn.setBounds (w - 470, 24, 30, 30);
    presetBox.setBounds (w - 435, 24, 260, 30);
    nextBtn.setBounds (w - 170, 24, 30, 30);
    modelBox.setBounds (w - 130, 24, 110, 30);

    // Left column: 5 string knobs (2-2-1), right column: 4 body knobs (2-2)
    auto place = [this] (size_t idx, int x, int y)
    {
        knobs[idx].s->setBounds (x, y, 80, 80);
        knobs[idx].l->setBounds (x - 10, y + 80, 100, 16);
    };
    const int lx = 25, rx = w - 205;
    place (0, lx + 5, 115);  place (1, lx + 95, 115);
    place (2, lx + 5, 255);  place (3, lx + 95, 255);
    place (4, lx + 50, 395);
    place (5, rx + 5, 115);  place (6, rx + 95, 115);
    place (7, rx + 5, 255);  place (8, rx + 95, 255);

    keyboard.setBounds (20, 570, w - 40, 110);
}
