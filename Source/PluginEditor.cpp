
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cmath>

namespace
{
    const juce::Colour bg       (0xff071321);
    const juce::Colour panel    (0xff0b1b2b);
    const juce::Colour cyan     (0xff20dfff);
    const juce::Colour blue     (0xff258bff);
    const juce::Colour amber    (0xffffb52e);
    const juce::Colour silver   (0xffaebdca);
}

MixRVerbAudioProcessorEditor::MixRVerbAudioProcessorEditor (MixRVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 570);

    juce::Random random (0x4d495852);

    for (int i = 0; i < 260; ++i)
    {
        particles.push_back ({
            random.nextFloat() * juce::MathConstants<float>::twoPi,
            0.08f + random.nextFloat() * 0.90f,
            0.15f + random.nextFloat() * 0.75f,
            0.7f + random.nextFloat() * 2.2f,
            random.nextFloat() * juce::MathConstants<float>::twoPi
        });
    }

    auto setup = [this] (juce::Slider& s,
                         const juce::String& name,
                         const juce::String& suffix = {})
    {
        addAndMakeVisible (s);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
        s.setColour (juce::Slider::rotarySliderFillColourId, cyan);
        s.setColour (juce::Slider::rotarySliderOutlineColourId,
                     juce::Colour (0xff263d55));
        s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxTextColourId,
                     juce::Colour (0xffd7f7ff));
        s.setColour (juce::Slider::textBoxBackgroundColourId,
                     juce::Colour (0xff10243a));
        s.setName (name);
        s.setTextValueSuffix (suffix);
    };

    setup (mix, "MIX", " %");
    setup (decay, "DECAY", " s");
    setup (predelay, "PRE-DELAY", " ms");
    setup (damping, "DAMPING", " %");
    setup (output, "OUTPUT", " dB");

    mixAttachment = std::make_unique<Attachment> (audioProcessor.parameters, "mix", mix);
    decayAttachment = std::make_unique<Attachment> (audioProcessor.parameters, "decay", decay);
    predelayAttachment = std::make_unique<Attachment> (audioProcessor.parameters, "predelay", predelay);
    dampingAttachment = std::make_unique<Attachment> (audioProcessor.parameters, "damping", damping);
    outputAttachment = std::make_unique<Attachment> (audioProcessor.parameters, "output", output);

    // LOAD IR button
    addAndMakeVisible (loadButton);
    loadButton.setColour (juce::TextButton::buttonColourId,
                          juce::Colour (0xff172b3d));
    loadButton.setColour (juce::TextButton::textColourOffId, silver);
    loadButton.setButtonText ("LOAD IR  +");

    loadButton.onClick = [this]
    {
        fileChooser.launchAsync (
            juce::FileBrowserComponent::openMode |
            juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();

                if (file.existsAsFile() && audioProcessor.loadImpulseResponse (file))
                {
                    irLabel.setText (audioProcessor.getLoadedIRName(),
                                     juce::dontSendNotification);
                    irInfo.setText ("WAV impulse response loaded",
                                    juce::dontSendNotification);
                }

                repaint();
            });
    };

    // POWER switch
    addAndMakeVisible (powerButton);
    powerButton.setClickingTogglesState (true);
    powerButton.setToggleState (audioProcessor.isPowerEnabled(),
                                juce::dontSendNotification);
    powerButton.setColour (juce::TextButton::buttonColourId,
                           juce::Colour (0xff172b3d));
    powerButton.setColour (juce::TextButton::buttonOnColourId,
                           juce::Colour (0xff59401b));
    powerButton.setColour (juce::TextButton::textColourOffId, silver);
    powerButton.setColour (juce::TextButton::textColourOnId, amber);

    powerButton.onClick = [this]
    {
        audioProcessor.setPowerEnabled (powerButton.getToggleState());
        repaint();
    };

    // IR information
    addAndMakeVisible (irLabel);
    irLabel.setText ("", juce::dontSendNotification);
    irLabel.setJustificationType (juce::Justification::centredLeft);
    irLabel.setColour (juce::Label::textColourId,
                       juce::Colour (0xffe5f7ff));

    addAndMakeVisible (irInfo);
    irInfo.setText ("Choose a WAV impulse response",
                    juce::dontSendNotification);
    irInfo.setJustificationType (juce::Justification::centredLeft);
    irInfo.setColour (juce::Label::textColourId,
                      juce::Colour (0xff75a9c4));

    startTimerHz (30);
}

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);

    const float target = juce::jlimit (
        0.0f, 1.0f, (leftLevel + rightLevel) * 1.7f);

    // Smooth movement of the particle display.
    pulse += (target - pulse) * 0.28f;

    // Update the LOAD IR button illumination.
    const bool loaded =
        audioProcessor.getLoadedIRName() != "No impulse response loaded";

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        loaded ? juce::Colour (0xff704511)
               : juce::Colour (0xff172b3d));

    loadButton.setColour (
        juce::TextButton::textColourOffId,
        loaded ? amber : silver);

    repaint();
}

void MixRVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    auto bounds = getLocalBounds().toFloat().reduced (9.0f);

    // Outer metallic panel
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff526779), 0.0f, 0.0f,
        juce::Colour (0xff172b40), 0.0f, (float) getHeight(),
        false));

    g.fillRoundedRectangle (bounds, 13.0f);

    g.setColour (juce::Colour (0xff9aabba));
    g.drawRoundedRectangle (bounds, 13.0f, 1.5f);

    g.setColour (cyan.withAlpha (0.45f));
    g.drawRoundedRectangle (bounds.reduced (3.0f), 11.0f, 1.0f);

    // Main title
    g.setColour (juce::Colour (0xffe5f5ff));
    g.setFont (juce::Font (25.0f, juce::Font::bold));
    g.drawText ("MIX-R VERB", 22, 10, getWidth() - 44, 34,
                juce::Justification::centred);

    g.setFont (juce::Font (9.5f, juce::Font::bold));
    g.setColour (cyan);
    g.drawText ("STEREO CONVOLUTION REVERB", 22, 42,
                getWidth() - 44, 14, juce::Justification::centred);

    // POWER indicator lamp
    const float lampX = 748.0f;
    const float lampY = 27.0f;

    if (audioProcessor.isPowerEnabled())
    {
        g.setColour (amber.withAlpha (0.20f));
        g.fillEllipse (lampX - 10.0f, lampY - 10.0f, 20.0f, 20.0f);
        g.setColour (amber);
        g.fillEllipse (lampX - 5.0f, lampY - 5.0f, 10.0f, 10.0f);
    }
    else
    {
        g.setColour (juce::Colour (0xff493b2b));
        g.fillEllipse (lampX - 5.0f, lampY - 5.0f, 10.0f, 10.0f);
    }

    // Radial particle display
    juce::Rectangle<float> display (
        28.0f, 65.0f, (float) getWidth() - 56.0f, 235.0f);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff020a13), display.getCentreX(), display.getY(),
        juce::Colour (0xff10283c), display.getCentreX(), display.getBottom(),
        false));

    g.fillRoundedRectangle (display, 9.0f);

    // Chrome frame
    g.setColour (silver.withAlpha (0.85f));
    g.drawRoundedRectangle (display, 9.0f, 2.0f);

    g.setColour (cyan.withAlpha (0.35f));
    g.drawRoundedRectangle (display.reduced (3.0f), 7.0f, 1.0f);

    const auto centre = display.getCentre();

    // Glowing horizontal and vertical cross
    g.setColour (cyan.withAlpha (0.045f));
    g.fillRect (display.getX() + 2.0f, centre.y - 9.0f,
                display.getWidth() - 4.0f, 18.0f);

    g.fillRect (centre.x - 5.0f, display.getY() + 2.0f,
                10.0f, display.getHeight() - 4.0f);

    g.setColour (cyan.withAlpha (0.20f));
    g.drawLine (display.getX() + 12.0f, centre.y,
                display.getRight() - 12.0f, centre.y, 0.7f);

    g.drawLine (centre.x, display.getY() + 10.0f,
                centre.x, display.getBottom() - 10.0f, 0.7f);

    // Particles appear only when an audio signal is present.
    if (pulse > 0.003f)
    {
        const float maxR = display.getHeight() * 0.43f;

        for (int i = 0; i < (int) particles.size(); ++i)
        {
            const auto& p = particles[(size_t) i];

            const float side = (i % 2 == 0 ? -1.0f : 1.0f);
            const float stereo = (side < 0.0f ? leftLevel : rightLevel);

            const float radius =
                maxR * p.radius * (0.10f + pulse * 1.05f)
                + 3.0f * std::sin (p.phase + pulse * 3.0f);

            const float x = centre.x
                + std::cos (p.angle) * radius * (1.0f + side * 0.13f);

            const float y = centre.y
                + std::sin (p.angle) * radius * 0.70f;

            const float alpha = juce::jlimit (
                0.0f, 1.0f, pulse * 1.3f + stereo * 0.35f);

            const auto particleColour =
                (i % 5 == 0 ? juce::Colours::white
                            : (i % 2 == 0 ? cyan : blue));

            g.setColour (particleColour.withAlpha (alpha));

            const float size = p.size * (0.55f + pulse * 1.5f);

            g.fillEllipse (x - size, y - size,
                           size * 2.0f, size * 2.0f);
        }
    }

    // Subtle glass reflection
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0x16ffffff), display.getX(), display.getY(),
        juce::Colour (0x00ffffff),
        display.getX() + display.getWidth() * 0.72f,
        display.getBottom(), false));

    g.fillRoundedRectangle (display.reduced (2.0f), 8.0f);

    g.setColour (cyan.withAlpha (0.65f));
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("L", 42, 77, 20, 16, juce::Justification::centred);
    g.drawText ("R", getWidth() - 62, 77, 20, 16,
                juce::Justification::centred);

    // Loaded IR filename in lower-right corner of the display
    const auto irName = audioProcessor.getLoadedIRName();

    if (irName != "No impulse response loaded")
    {
        g.setColour (amber.withAlpha (0.95f));
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText (irName,
                    display.getX() + 300.0f,
                    display.getBottom() - 24.0f,
                    display.getWidth() - 320.0f,
                    16.0f,
                    juce::Justification::centredRight,
                    true);
    }

    g.setColour (juce::Colour (0xff799bb4));
    g.setFont (juce::Font (9.0f));
    g.drawText ("RADIAL STEREO PARTICLE DISPLAY",
                0, 288, getWidth(), 13, juce::Justification::centred);

    // IR loader panel
    juce::Rectangle<float> irPanel (
        28.0f, 314.0f, (float) getWidth() - 56.0f, 88.0f);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff172d40), irPanel.getX(), irPanel.getY(),
        juce::Colour (0xff081725), irPanel.getX(), irPanel.getBottom(),
        false));

    g.fillRoundedRectangle (irPanel, 8.0f);

    g.setColour (silver.withAlpha (0.65f));
    g.drawRoundedRectangle (irPanel, 8.0f, 1.2f);

    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("IMPULSE RESPONSE", 42, 320, 150, 16,
                juce::Justification::left);

    // IR waveform preview
    const auto preview = audioProcessor.getIRPreview();

    const float wx = 45.0f;
    const float wy = 370.0f;
    const float ww = (float) getWidth() - 90.0f;
    const float halfHeight = 15.0f;

    g.setColour (juce::Colour (0xff31536b));
    g.drawHorizontalLine ((int) wy, wx, wx + ww);

    if (! preview.empty())
    {
        juce::Path wave;

        for (int i = 0; i < (int) preview.size(); ++i)
        {
            const float x = wx + ww * (float) i
                / (float) juce::jmax (1, (int) preview.size() - 1);

            const float y = wy - preview[(size_t) i] * halfHeight;

            if (i == 0)
                wave.startNewSubPath (x, y);
            else
                wave.lineTo (x, y);
        }

        g.setColour (cyan.withAlpha (0.95f));
        g.strokePath (wave, juce::PathStrokeType (1.4f));
    }
    else
    {
        g.setColour (cyan.withAlpha (0.35f));
        g.setFont (juce::Font (9.0f));
        g.drawText ("IR WAVEFORM PREVIEW",
                    (int) wx, (int) wy - 8,
                    (int) ww, 16, juce::Justification::centred);
    }

    // Engraved control section
    g.setColour (silver.withAlpha (0.65f));
    g.drawLine (28.0f, 410.0f, (float) getWidth() - 28.0f, 410.0f, 1.0f);
}

void MixRVerbAudioProcessorEditor::resized()
{
    loadButton.setBounds (getWidth() - 165, 323, 125, 27);
    powerButton.setBounds (getWidth() - 145, 12, 78, 28);

    irLabel.setBounds (42, 345, getWidth() - 220, 20);
    irInfo.setBounds (42, 372, getWidth() - 84, 17);

    auto area = getLocalBounds().reduced (25);
    area.removeFromTop (414);

    const int w = area.getWidth() / 5;

    juce::Slider* sliders[] = {
        &mix, &decay, &predelay, &damping, &output
    };

    for (int i = 0; i < 5; ++i)
        sliders[i]->setBounds (
            area.getX() + i * w,
            area.getY(),
            w,
            area.getHeight());
}
