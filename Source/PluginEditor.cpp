
#include "PluginEditor.h"

namespace
{
    const juce::Colour background (0xff07111d);
    const juce::Colour panel       (0xff10243a);
    const juce::Colour panelLight  (0xff19334c);
    const juce::Colour cyan        (0xff25dfff);
    const juce::Colour amber       (0xffffad36);
    const juce::Colour chrome      (0xffc6d3dc);
}

void MixRVerbLookAndFeel::drawRotarySlider (
    juce::Graphics& g,
    int x, int y, int width, int height,
    float sliderPos,
    float rotaryStartAngle,
    float rotaryEndAngle,
    juce::Slider&)
{
    const float size = juce::jmin (
        (float) width, (float) height) * 0.70f;

    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;

    const float radius = size * 0.5f;
    const float angle = rotaryStartAngle
                      + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Spoljni metalni prsten
    g.setColour (juce::Colour (0xff05090e));
    g.fillEllipse (cx - radius - 5, cy - radius - 5,
                   size + 10, size + 10);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xfff0f5f8),
        cx, cy - radius,
        juce::Colour (0xff566879),
        cx, cy + radius, false));

    g.fillEllipse (cx - radius - 3, cy - radius - 3,
                   size + 6, size + 6);

    // Hromirana površina potenciometra
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xffe9f0f4),
        cx - radius * 0.5f, cy - radius,
        juce::Colour (0xff71889b),
        cx + radius * 0.6f, cy + radius, false));

    g.fillEllipse (cx - radius, cy - radius,
                   size, size);

    // Unutrašnji tamni prsten
    g.setColour (juce::Colour (0xff263b4d));
    g.fillEllipse (cx - radius * 0.77f,
                   cy - radius * 0.77f,
                   size * 0.77f, size * 0.77f);

    // Metalno jezgro
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xffdce6ed),
        cx - radius * 0.3f, cy - radius * 0.6f,
        juce::Colour (0xff687d8e),
        cx + radius * 0.4f, cy + radius * 0.7f, false));

    g.fillEllipse (cx - radius * 0.65f,
                   cy - radius * 0.65f,
                   size * 0.65f, size * 0.65f);

    // Pokazivač
    juce::Path pointer;
    pointer.addRoundedRectangle (
        -2.0f, -radius * 0.57f,
        4.0f, radius * 0.30f,
        2.0f);

    g.setColour (cyan);
    g.addTransform (juce::AffineTransform::rotation (
        angle).translated (cx, cy));

    g.fillPath (pointer);

    // Centralni metalni detalj
    g.setColour (juce::Colour (0xff263b4c));
    g.fillEllipse (cx - 4, cy - 4, 8, 8);
}

MixRVerbAudioProcessorEditor::MixRVerbAudioProcessorEditor (
    MixRVerbAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setSize (920, 620);

    setLookAndFeel (&customLookAndFeel);

    // Naslovni tasteri
    addAndMakeVisible (powerButton);
    addAndMakeVisible (loadButton);

    powerButton.setClickingTogglesState (true);
    powerButton.setToggleState (
        audioProcessor.isPowerEnabled(),
        juce::dontSendNotification);

    powerButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff172b3e));

    powerButton.setColour (
        juce::TextButton::textColourOffId,
        chrome);

    powerButton.setColour (
        juce::TextButton::textColourOnId,
        amber);

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff263b4d));

    loadButton.setColour (
        juce::TextButton::textColourOffId,
        amber);

    powerButton.onClick = [this]
    {
        audioProcessor.setPowerEnabled (
            powerButton.getToggleState());

        repaint();
    };

    loadButton.onClick = [this]
    {
        fileChooser.launchAsync (
            juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();

                if (file.existsAsFile())
                    audioProcessor.loadImpulseResponse (file);

                repaint();
            });
    };

    // Informacije o IR fajlu
    addAndMakeVisible (irLabel);
    addAndMakeVisible (irInfo);

    irLabel.setText (
        "NO IR LOADED",
        juce::dontSendNotification);

    irLabel.setColour (
        juce::Label::textColourId,
        juce::Colour (0xff71899e));

    irLabel.setJustificationType (
        juce::Justification::centredRight);

    irInfo.setText (
        "STEREO CONVOLUTION REVERB",
        juce::dontSendNotification);

    irInfo.setColour (
        juce::Label::textColourId,
        cyan);

    irInfo.setJustificationType (
        juce::Justification::centred);

    // Nazivi potenciometara
    juce::Label* labels[] =
    {
        &mixLabel,
        &decayLabel,
        &predelayLabel,
        &dampingLabel,
        &outputLabel
    };

    const juce::String names[] =
    {
        "MIX",
        "DECAY",
        "PRE-DELAY",
        "DAMPING",
        "OUTPUT"
    };

    juce::Slider* sliders[] =
    {
        &mix,
        &decay,
        &predelay,
        &damping,
        &output
    };

    for (int i = 0; i < 5; ++i)
    {
        addAndMakeVisible (*labels[i]);

        labels[i]->setText (
            names[i],
            juce::dontSendNotification);

        labels[i]->setColour (
            juce::Label::textColourId,
            chrome);

        labels[i]->setJustificationType (
            juce::Justification::centred);

        labels[i]->setFont (
            juce::Font (15.0f, juce::Font::bold));

        addAndMakeVisible (*sliders[i]);

        sliders[i]->setSliderStyle (
            juce::Slider::RotaryHorizontalVerticalDrag);

        sliders[i]->setTextBoxStyle (
            juce::Slider::NoTextBox,
            false, 0, 0);

        sliders[i]->setRotaryParameters (
            juce::MathConstants<float>::pi * 1.25f,
            juce::MathConstants<float>::pi * 2.75f,
            true);
    }

    auto& params = audioProcessor.parameters;

    mixAttachment = std::make_unique<Attachment> (
        params, "mix", mix);

    decayAttachment = std::make_unique<Attachment> (
        params, "decay", decay);

    predelayAttachment = std::make_unique<Attachment> (
        params, "predelay", predelay);

    dampingAttachment = std::make_unique<Attachment> (
        params, "damping", damping);

    outputAttachment = std::make_unique<Attachment> (
        params, "output", output);

    // Čestice
    juce::Random random;

    for (int i = 0; i < 180; ++i)
    {
        Particle particle;

        particle.angle = random.nextFloat()
                       * juce::MathConstants<float>::twoPi;

        particle.radius = random.nextFloat();

        particle.speed = 0.5f + random.nextFloat() * 1.5f;

        particle.size = 0.7f + random.nextFloat() * 2.0f;

        particle.phase = random.nextFloat()
                       * juce::MathConstants<float>::twoPi;

        particles.push_back (particle);
    }

    startTimerHz (30);
}

MixRVerbAudioProcessorEditor::~MixRVerbAudioProcessorEditor()
{
    stopTimer();

    setLookAndFeel (nullptr);
}

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);

    pulse = juce::jmax (
        leftLevel, rightLevel);

    const float signal = juce::jlimit (
        0.0f, 1.0f, pulse * 9.0f);

    for (auto& particle : particles)
    {
        particle.radius += particle.speed * 0.009f
                         * (0.15f + signal);

        if (particle.radius > 1.0f)
            particle.radius = 0.0f;
    }

    const bool loaded =
        audioProcessor.getLoadedIRName()
        != "No impulse response loaded";

    loadButton.setColour (
        juce::TextButton::textColourOffId,
        loaded ? amber : juce::Colour (0xff71899e));

    irLabel.setText (
        loaded ? audioProcessor.getLoadedIRName()
               : "NO IR LOADED",
        juce::dontSendNotification);

    irLabel.setColour (
        juce::Label::textColourId,
        loaded ? amber : juce::Colour (0xff71899e));

    repaint();
}

void MixRVerbAudioProcessorEditor::paint (
    juce::Graphics& g)
{
    const float w = (float) getWidth();
    const float h = (float) getHeight();

    // Glavna metalna ploča
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff1b344a),
        0.0f, 0.0f,
        background,
        w, h, false));

    g.fillAll();

    g.setColour (juce::Colour (0xff354e63));
    g.drawRect (1, 1, getWidth() - 2,
                getHeight() - 2, 2);

    g.setColour (juce::Colour (0xff07101a));
    g.drawRect (7, 7, getWidth() - 14,
                getHeight() - 14, 2);

    // Naziv uređaja
    g.setColour (chrome);
    g.setFont (juce::Font (27.0f, juce::Font::bold));

    g.drawText (
        "MIX-R VERB",
        265, 20, 390, 35,
        juce::Justification::centred);

    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    g.drawText (
        "STEREO CONVOLUTION REVERB",
        265, 53, 390, 18,
        juce::Justification::centred);

    // Ekran
    const juce::Rectangle<float> screen (
        55.0f, 91.0f, 810.0f, 260.0f);

    g.setColour (juce::Colour (0xff03080d));
    g.fillRoundedRectangle (
        screen.expanded (7.0f), 9.0f);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff102438),
        screen.getX(), screen.getY(),
        juce::Colour (0xff030a12),
        screen.getRight(), screen.getBottom(), false));

    g.fillRoundedRectangle (screen, 5.0f);

    // Središte ekrana
    const float cx = screen.getCentreX();
    const float cy = screen.getCentreY();

    const float maxRadius = 350.0f;

    const float signal = juce::jlimit (
        0.0f, 1.0f, pulse * 9.0f);

    // Horizontalni i vertikalni svetleći krst
    g.setColour (
        cyan.withAlpha (0.09f + signal * 0.15f));

    g.drawLine (
        screen.getX() + 15.0f,
        cy,
        screen.getRight() - 15.0f,
        cy, 1.2f);

    g.drawLine (
        cx,
        screen.getY() + 12.0f,
        cx,
        screen.getBottom() - 12.0f, 1.2f);

    // Radijalne čestice
    if (signal > 0.005f)
    {
        for (const auto& particle : particles)
        {
            const float radius =
                particle.radius * maxRadius * signal;

            const float x =
                cx + std::cos (particle.angle) * radius;

            const float y =
                cy + std::sin (particle.angle) * radius;

            const float size = particle.size
                             * (0.4f + signal);

            const float alpha = juce::jlimit (
                0.0f, 1.0f,
                signal * (1.0f - particle.radius * 0.35f));

            g.setColour (
                cyan.withAlpha (alpha * 0.65f));

            g.fillEllipse (
                x - size * 2.0f,
                y - size * 2.0f,
                size * 4.0f,
                size * 4.0f);

            g.setColour (
                juce::Colours::white.withAlpha (alpha));

            g.fillEllipse (
                x - size * 0.5f,
                y - size * 0.5f,
                size, size);
        }
    }

    // Suptilna refleksija stakla
    juce::Path reflection;

    reflection.startNewSubPath (
        screen.getX() + 5.0f,
        screen.getY() + 5.0f);

    reflection.lineTo (
        screen.getRight() - 5.0f,
        screen.getY() + 5.0f);

    reflection.lineTo (
        screen.getRight() - 150.0f,
        screen.getY() + 70.0f);

    reflection.lineTo (
        screen.getX() + 5.0f,
        screen.getY() + 70.0f);

    reflection.closeSubPath();

    g.setColour (
        juce::Colours::white.withAlpha (0.025f));

    g.fillPath (reflection);

    // Hromirani okvir ekrana
    g.setColour (chrome.withAlpha (0.65f));

    g.drawRoundedRectangle (
        screen, 5.0f, 1.5f);

    // Natpis donjeg dela
    g.setColour (juce::Colour (0xff63798c));
    g.setFont (juce::Font (10.0f));

    g.drawText (
        "ANALOG SPATIAL PROCESSING",
        60, 363, 300, 18,
        juce::Justification::centredLeft);

    g.drawText (
        "MIX-R AUDIO  |  STUDIO SERIES",
        560, 363, 300, 18,
        juce::Justification::centredRight);

    // Donja metalna kontrolna ploča
    g.setColour (juce::Colour (0xff263c50));
    g.drawLine (35.0f, 385.0f,
                w - 35.0f, 385.0f, 1.0f);

    // Donja dekorativna linija
    g.setColour (cyan.withAlpha (0.18f));
    g.drawLine (55.0f, 578.0f,
                w - 55.0f, 578.0f, 1.0f);

    // POWER lampica
    const bool power = audioProcessor.isPowerEnabled();

    const float lampX = 115.0f;
    const float lampY = 55.0f;

    g.setColour (juce::Colour (0xff05090d));
    g.fillEllipse (lampX - 8.0f,
                   lampY - 8.0f, 16.0f, 16.0f);

    g.setColour (
        power ? amber : juce::Colour (0xff303840));

    g.fillEllipse (lampX - 5.0f,
                   lampY - 5.0f, 10.0f, 10.0f);

    if (power)
    {
        g.setColour (amber.withAlpha (0.25f));
        g.fillEllipse (lampX - 12.0f,
                       lampY - 12.0f, 24.0f, 24.0f);
    }

    // Metalni šrafovi
    const juce::Point<float> screws[] =
    {
        { 25.0f, 25.0f },
        { 895.0f, 25.0f },
        { 25.0f, 595.0f },
        { 895.0f, 595.0f }
    };

    for (auto point : screws)
    {
        g.setColour (juce::Colour (0xff05090d));

        g.fillEllipse (
            point.x - 5.0f,
            point.y - 5.0f,
            10.0f, 10.0f);

        g.setColour (chrome.withAlpha (0.7f));

        g.drawLine (
            point.x - 3.0f, point.y,
            point.x + 3.0f, point.y, 1.0f);
    }
}

void MixRVerbAudioProcessorEditor::resized()
{
    powerButton.setBounds (65, 38, 88, 34);

    loadButton.setBounds (745, 38, 115, 34);

    irInfo.setBounds (320, 300, 280, 18);

    irLabel.setBounds (540, 321, 305, 20);

    const int startX = 70;
    const int gap = 164;
    const int knobY = 420;

    juce::Slider* sliders[] =
    {
        &mix, &decay, &predelay, &damping, &output
    };

    juce::Label* labels[] =
    {
        &mixLabel,
        &decayLabel,
        &predelayLabel,
        &dampingLabel,
        &outputLabel
    };

    for (int i = 0; i < 5; ++i)
    {
        const int x = startX + i * gap;

        labels[i]->setBounds (
            x, 395, 120, 24);

        sliders[i]->setBounds (
            x, knobY, 120, 120);
    }
}
