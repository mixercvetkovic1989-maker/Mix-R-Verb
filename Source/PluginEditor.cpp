#include "PluginEditor.h"

namespace
{
    const juce::Colour bg (0xff081321), panel (0xff0d2034), cyan (0xff20dfff), blue (0xff258bff);
}

MixRVerbAudioProcessorEditor::MixRVerbAudioProcessorEditor (MixRVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 570);
    juce::Random random (0x4d495852);
    for (int i = 0; i < 260; ++i)
        particles.push_back ({ random.nextFloat() * juce::MathConstants<float>::twoPi,
                               0.08f + random.nextFloat() * 0.90f,
                               0.15f + random.nextFloat() * 0.75f,
                               0.7f + random.nextFloat() * 2.2f,
                               random.nextFloat() * juce::MathConstants<float>::twoPi });

    auto setup = [this](juce::Slider& s, const juce::String& name, const juce::String& suffix = {})
    {
        addAndMakeVisible (s);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
        s.setColour (juce::Slider::rotarySliderFillColourId, cyan);
        s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff263d55));
        s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd7f7ff));
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff10243a));
        s.setName (name);
        s.setTextValueSuffix (suffix);
    };
    setup (mix, "MIX", " %"); setup (decay, "DECAY", " s");
    setup (predelay, "PRE-DELAY", " ms"); setup (damping, "DAMPING", " %"); setup (output, "OUTPUT", " dB");
    mixAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "mix", mix);
    decayAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "decay", decay);
    predelayAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "predelay", predelay);
    dampingAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "damping", damping);
    outputAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "output", output);

    addAndMakeVisible (loadButton);
    loadButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff123e59));
    loadButton.setColour (juce::TextButton::textColourOffId, cyan);
    loadButton.onClick = [this]
    {
        fileChooser.launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();
                if (file.existsAsFile() && audioProcessor.loadImpulseResponse (file))
                {
                    irLabel.setText (audioProcessor.getLoadedIRName(), juce::dontSendNotification);
                    irInfo.setText ("WAV impulse response loaded", juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible (clearButton);
    clearButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff192b3e));
    clearButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9bb4c8));
    clearButton.onClick = [this] { audioProcessor.clearImpulseResponse(); irLabel.setText ("No impulse response loaded", juce::dontSendNotification); irInfo.setText ("Choose a WAV file to load", juce::dontSendNotification); };
    addAndMakeVisible (irLabel);
    irLabel.setText (audioProcessor.getLoadedIRName(), juce::dontSendNotification);
    irLabel.setJustificationType (juce::Justification::centredLeft);
    irLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe5f7ff));
    addAndMakeVisible (irInfo);
    irInfo.setText ("WAV impulse response", juce::dontSendNotification);
    irInfo.setJustificationType (juce::Justification::centredLeft);
    irInfo.setColour (juce::Label::textColourId, juce::Colour (0xff75a9c4));
    startTimerHz (30);
}

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);
    pulse = juce::jlimit (0.0f, 1.0f, (leftLevel + rightLevel) * 1.7f);
    repaint();
}

void MixRVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto bounds = getLocalBounds().toFloat().reduced (9.0f);
    g.setColour (cyan.withAlpha (0.8f));
    g.drawRoundedRectangle (bounds, 13.0f, 2.0f);

    g.setColour (juce::Colour (0xffd9f7ff));
    g.setFont (juce::Font (25.0f, juce::Font::bold));
    g.drawText ("MIX-R VERB", 22, 12, getWidth()-44, 34, juce::Justification::centred);
    g.setFont (juce::Font (9.5f, juce::Font::bold));
    g.setColour (cyan);
    g.drawText ("STEREO CONVOLUTION REVERB", 22, 43, getWidth()-44, 14, juce::Justification::centred);

    // Radial particle display
    juce::Rectangle<float> display (28.0f, 65.0f, (float)getWidth()-56.0f, 245.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (display, 9.0f);
    g.setColour (cyan.withAlpha (0.65f));
    g.drawRoundedRectangle (display, 9.0f, 1.2f);
    auto centre = display.getCentre();
    const float maxR = display.getHeight() * 0.43f;
    for (int i = 0; i < (int)particles.size(); ++i)
    {
        const auto& p = particles[(size_t)i];
        const float side = (i % 2 == 0 ? -1.0f : 1.0f);
        const float stereo = (side < 0 ? leftLevel : rightLevel);
        const float radius = maxR * p.radius * (0.35f + pulse * 0.9f) + 5.0f * std::sin (p.phase);
        const float x = centre.x + std::cos (p.angle) * radius * (1.0f + side * 0.13f);
        const float y = centre.y + std::sin (p.angle) * radius * 0.70f;
        const float alpha = juce::jlimit (0.18f, 1.0f, 0.32f + pulse * 0.65f + stereo * 0.25f);
        g.setColour ((i % 5 == 0 ? juce::Colours::white : (i % 2 == 0 ? cyan : blue)).withAlpha (alpha));
        const float sz = p.size * (0.7f + pulse * 1.6f);
        g.fillEllipse (x-sz, y-sz, sz*2.0f, sz*2.0f);
    }
    g.setColour (cyan.withAlpha (0.65f));
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("L", 42, 77, 20, 16, juce::Justification::centred);
    g.drawText ("R", getWidth()-62, 77, 20, 16, juce::Justification::centred);
    g.setColour (juce::Colour (0xff799bb4));
    g.setFont (juce::Font (9.0f));
    g.drawText ("RADIAL STEREO PARTICLE DISPLAY", 0, 290, getWidth(), 13, juce::Justification::centred);

    // IR loader panel
    juce::Rectangle<float> irPanel (28.0f, 318.0f, (float)getWidth()-56.0f, 83.0f);
    g.setColour (juce::Colour (0xff0b1b2b));
    g.fillRoundedRectangle (irPanel, 8.0f);
    g.setColour (juce::Colour (0xff28718f));
    g.drawRoundedRectangle (irPanel, 8.0f, 1.0f);
    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("IMPULSE RESPONSE", 42, 326, 150, 16, juce::Justification::left);
    // Draw the real waveform sampled from the loaded impulse response.
    const auto preview = audioProcessor.getIRPreview();
    const float wx = 45.0f, wy = 363.0f, ww = (float)getWidth()-90.0f;
    const float halfHeight = 17.0f;
    g.setColour (juce::Colour (0xff31536b));
    g.drawHorizontalLine ((int) wy, wx, wx + ww);
    if (! preview.empty())
    {
        juce::Path wave;
        for (int i = 0; i < (int) preview.size(); ++i)
        {
            const float x = wx + ww * (float) i / (float) juce::jmax (1, (int) preview.size() - 1);
            const float y = wy - preview[(size_t) i] * halfHeight;
            if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
        }
        g.setColour (cyan.withAlpha (0.95f));
        g.strokePath (wave, juce::PathStrokeType (1.4f));
    }
    else
    {
        g.setColour (cyan.withAlpha (0.35f));
        g.setFont (juce::Font (9.0f));
        g.drawText ("IR WAVEFORM PREVIEW", (int) wx, (int) wy - 8, (int) ww, 16, juce::Justification::centred);
    }
}

void MixRVerbAudioProcessorEditor::resized()
{
    loadButton.setBounds (getWidth()-177, 329, 104, 26);
    clearButton.setBounds (getWidth()-68, 329, 38, 26);
    irLabel.setBounds (42, 346, getWidth()-220, 22);
    irInfo.setBounds (42, 370, getWidth()-84, 18);
    auto area = getLocalBounds().reduced (25);
    area.removeFromTop (408);
    const int w = area.getWidth() / 5;
    juce::Slider* sliders[] = { &mix, &decay, &predelay, &damping, &output };
    for (int i = 0; i < 5; ++i)
        sliders[i]->setBounds (area.getX() + i*w, area.getY(), w, area.getHeight());
}
