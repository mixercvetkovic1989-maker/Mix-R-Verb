
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace
{
    const juce::Colour background (0xff050d17);
    const juce::Colour metalDark (0xff101d2a);
    const juce::Colour metalMid (0xff263d50);
    const juce::Colour metalLight (0xff718697);
    const juce::Colour cyan (0xff20dfff);
    const juce::Colour blue (0xff258bff);
    const juce::Colour chrome (0xffd6e1e8);
    const juce::Colour amber (0xffffa52b);
    const juce::Colour darkText (0xff071321);

    void drawScrew (juce::Graphics& g, float x, float y)
    {
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillEllipse (x - 7.0f, y - 7.0f, 14.0f, 14.0f);

        juce::ColourGradient screw (
            juce::Colour (0xffe5edf2), x, y - 6.0f,
            juce::Colour (0xff526575), x, y + 6.0f,
            false);

        g.setGradientFill (screw);
        g.fillEllipse (x - 5.5f, y - 5.5f, 11.0f, 11.0f);

        g.setColour (juce::Colour (0xff263746));
        g.drawLine (x - 3.0f, y + 3.0f,
                    x + 3.0f, y - 3.0f, 1.4f);

        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawEllipse (x - 5.5f, y - 5.5f, 11.0f, 11.0f, 0.7f);
    }
}

// ============================================================
// METALNI IZGLED POTENCIOMETARA
// ============================================================

void MixRVerbLookAndFeel::drawRotarySlider (
    juce::Graphics& g,
    int x, int y, int width, int height,
    float sliderPos,
    float rotaryStartAngle,
    float rotaryEndAngle,
    juce::Slider& slider)
{
    const float diameter = juce::jmin (
        (float) width, (float) height) * 0.72f;

    const float radius = diameter * 0.5f;
    const float centreX = (float) x + (float) width * 0.5f;
    const float centreY = (float) y + (float) height * 0.5f;

    const float angle = rotaryStartAngle
                      + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    juce::Rectangle<float> knob (
        centreX - radius,
        centreY - radius,
        diameter,
        diameter);

    // Senka ispod potenciometra
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.fillEllipse (knob.translated (2.0f, 5.0f));

    // Svetleći prsten
    g.setColour (cyan.withAlpha (0.12f));
    g.drawEllipse (knob.expanded (5.0f), 4.0f);

    g.setColour (cyan.withAlpha (0.65f));
    g.drawEllipse (knob.expanded (3.0f), 1.2f);

    // Spoljašnji metalni prsten
    juce::ColourGradient outer (
        juce::Colour (0xfff4f7f9),
        centreX, centreY - radius,
        juce::Colour (0xff344858),
        centreX, centreY + radius,
        false);

    g.setGradientFill (outer);
    g.fillEllipse (knob);

    g.setColour (chrome);
    g.drawEllipse (knob, 1.5f);

    // Unutrašnji metalni deo
    juce::Rectangle<float> inner (
        centreX - radius * 0.79f,
        centreY - radius * 0.79f,
        diameter * 0.79f,
        diameter * 0.79f);

    juce::ColourGradient innerMetal (
        juce::Colour (0xff8fa6b8),
        centreX - radius * 0.3f,
        centreY - radius,
        juce::Colour (0xff152534),
        centreX + radius * 0.2f,
        centreY + radius,
        false);

    g.setGradientFill (innerMetal);
    g.fillEllipse (inner);

    g.setColour (juce::Colour (0xffdce8ef).withAlpha (0.75f));
    g.drawEllipse (inner, 1.2f);

    // Oznaka položaja
    juce::Path pointer;
    pointer.addRoundedRectangle (
        -2.3f, -radius * 0.79f,
        4.6f, radius * 0.29f,
        2.0f);

    g.setColour (cyan);
    g.fillPath (
        pointer,
        juce::AffineTransform::rotation (angle)
            .translated (centreX, centreY));

    // Centralni hromirani detalj
    g.setColour (juce::Colour (0xffe9f0f4));
    g.fillEllipse (
        centreX - radius * 0.17f,
        centreY - radius * 0.17f,
        radius * 0.34f,
        radius * 0.34f);

    g.setColour (juce::Colour (0xff34495a));
    g.drawEllipse (
        centreX - radius * 0.17f,
        centreY - radius * 0.17f,
        radius * 0.34f,
        radius * 0.34f,
        1.0f);

    juce::ignoreUnused (slider);
}

// ============================================================
// KONSTRUKTOR
// ============================================================

MixRVerbAudioProcessorEditor::MixRVerbAudioProcessorEditor (
    MixRVerbAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setSize (920, 620);

    juce::Slider* sliders[] =
    {
        &mix, &decay, &predelay, &damping, &output
    };

    for (auto* slider : sliders)
    {
        slider->setSliderStyle (
            juce::Slider::RotaryHorizontalVerticalDrag);

        slider->setTextBoxStyle (
            juce::Slider::NoTextBox,
            false, 0, 0);

        slider->setLookAndFeel (&customLookAndFeel);

        addAndMakeVisible (slider);
    }

    // Povezivanje sa audio parametrima
    mixAttachment = std::make_unique<Attachment> (
        audioProcessor.parameters, "mix", mix);

    decayAttachment = std::make_unique<Attachment> (
        audioProcessor.parameters, "decay", decay);

    predelayAttachment = std::make_unique<Attachment> (
        audioProcessor.parameters, "predelay", predelay);

    dampingAttachment = std::make_unique<Attachment> (
        audioProcessor.parameters, "damping", damping);

    outputAttachment = std::make_unique<Attachment> (
        audioProcessor.parameters, "output", output);

    // Nazivi potenciometara
    juce::Label* labels[] =
    {
        &mixLabel, &decayLabel, &predelayLabel,
        &dampingLabel, &outputLabel
    };

    const juce::String names[] =
    {
        "MIX", "DECAY", "PRE-DELAY",
        "DAMPING", "OUTPUT"
    };

    for (int i = 0; i < 5; ++i)
    {
        labels[i]->setText (
            names[i], juce::dontSendNotification);

        labels[i]->setJustificationType (
            juce::Justification::centred);

        labels[i]->setColour (
            juce::Label::textColourId, cyan);

        labels[i]->setFont (
            juce::Font (14.0f, juce::Font::bold));

        addAndMakeVisible (labels[i]);
    }

    // LOAD IR
    loadButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff293c4d));

    loadButton.setColour (
        juce::TextButton::textColourOffId, chrome);

    loadButton.setColour (
        juce::TextButton::buttonOnColourId, amber);

    loadButton.setColour (
        juce::TextButton::textColourOnId, darkText);

    loadButton.setClickingTogglesState (false);

    loadButton.onClick = [this]
    {
        fileChooser.launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();

                if (file.existsAsFile()
                    && file.hasFileExtension ("wav"))
                {
                    audioProcessor.loadImpulseResponse (file);
                }
            });
    };

    addAndMakeVisible (loadButton);

    // POWER prekidač
    powerButton.setClickingTogglesState (true);

    powerButton.setToggleState (
        audioProcessor.isPowerEnabled(),
        juce::dontSendNotification);

    powerButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff263b4d));

    powerButton.setColour (
        juce::TextButton::buttonOnColourId,
        amber);

    powerButton.setColour (
        juce::TextButton::textColourOffId, chrome);

    powerButton.setColour (
        juce::TextButton::textColourOnId, darkText);

    powerButton.onClick = [this]
    {
        audioProcessor.setPowerEnabled (
            powerButton.getToggleState());
    };

    addAndMakeVisible (powerButton);

    // Informacije o IR fajlu
    irLabel.setText (
        "IMPULSE RESPONSE",
        juce::dontSendNotification);

    irLabel.setColour (
        juce::Label::textColourId, cyan);

    irLabel.setFont (
        juce::Font (12.0f, juce::Font::bold));

    irInfo.setText (
        "No impulse response loaded",
        juce::dontSendNotification);

    irInfo.setColour (
        juce::Label::textColourId, chrome);

    irInfo.setFont (
        juce::Font (11.0f));

    irInfo.setJustificationType (
        juce::Justification::centredRight);

    addAndMakeVisible (irLabel);
    addAndMakeVisible (irInfo);

    particles.reserve (500);

    startTimerHz (30);
}

// ============================================================
// DESTRUKTOR
// ============================================================

MixRVerbAudioProcessorEditor::~MixRVerbAudioProcessorEditor()
{
    stopTimer();

    mix.setLookAndFeel (nullptr);
    decay.setLookAndFeel (nullptr);
    predelay.setLookAndFeel (nullptr);
    damping.setLookAndFeel (nullptr);
    output.setLookAndFeel (nullptr);
}

// ============================================================
// ANIMACIJA
// ============================================================

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);

    const float signal = juce::jmax (leftLevel, rightLevel);

    pulse += (signal - pulse) * 0.22f;

    if (signal > 0.0015f)
    {
        const int numberOfParticles =
            juce::jlimit (1, 12, (int) (signal * 450.0f));

        for (int i = 0; i < numberOfParticles; ++i)
        {
            Particle particle;

            particle.angle =
                juce::Random::getSystemRandom().nextFloat()
                * juce::MathConstants<float>::twoPi;

            particle.radius = 0.0f;

            particle.speed =
                0.012f
                + juce::Random::getSystemRandom().nextFloat()
                * 0.025f;

            particle.size =
                1.0f
                + juce::Random::getSystemRandom().nextFloat()
                * 2.0f;

            particle.phase =
                juce::Random::getSystemRandom().nextFloat();

            particles.push_back (particle);
        }
    }

    for (auto& particle : particles)
    {
        particle.radius += particle.speed;
        particle.phase += 0.04f;
    }

    particles.erase (
        std::remove_if (
            particles.begin(),
            particles.end(),
            [] (const Particle& particle)
            {
                return particle.radius > 1.0f;
            }),
        particles.end());

    const juce::String irName =
        audioProcessor.getLoadedIRName();

    irInfo.setText (
        irName,
        juce::dontSendNotification);

    const bool irLoaded =
        irName != "No impulse response loaded";

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        irLoaded ? amber : juce::Colour (0xff293c4d));

    powerButton.setToggleState (
        audioProcessor.isPowerEnabled(),
        juce::dontSendNotification);

    repaint();
}

// ============================================================
// CRTANJE REALISTIČNOG METALNOG UREĐAJA
// ============================================================

void MixRVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Osnovna pozadina
    juce::ColourGradient bodyGradient (
        juce::Colour (0xff52697b),
        0.0f, 0.0f,
        juce::Colour (0xff101d2b),
        0.0f, (float) getHeight(),
        false);

    g.setGradientFill (bodyGradient);
    g.fillAll();

    // Glavno metalno kućište
    juce::Rectangle<float> body =
        bounds.reduced (9.0f);

    juce::ColourGradient metal (
        juce::Colour (0xff344c60),
        0.0f, 0.0f,
        juce::Colour (0xff091522),
        0.0f, (float) getHeight(),
        false);

    g.setGradientFill (metal);
    g.fillRoundedRectangle (body, 10.0f);

    g.setColour (chrome.withAlpha (0.9f));
    g.drawRoundedRectangle (body, 10.0f, 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (body.reduced (5.0f), 7.0f, 2.0f);

    g.setColour (cyan.withAlpha (0.18f));
    g.drawRoundedRectangle (body.reduced (8.0f), 6.0f, 1.0f);

    // Suptilne metalne horizontalne linije
    for (int i = 0; i < 9; ++i)
    {
        const float yy = 75.0f + i * 2.0f;

        g.setColour (
            juce::Colours::white.withAlpha (0.018f));

        g.drawLine (25.0f, yy, 895.0f, yy, 1.0f);
    }

    // Šrafovi kućišta
    drawScrew (g, 24.0f, 24.0f);
drawScrew (g, 896.0f, 24.0f);
drawScrew (g, 24.0f, 596.0f);
drawScrew (g, 896.0f, 596.0f);

    // Naziv uređaja
    g.setColour (chrome);
    g.setFont (juce::Font (27.0f, juce::Font::bold));

    g.drawText (
        "Mix-R Verb",
        38, 17, 350, 34,
        juce::Justification::centredLeft);

    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    g.drawText (
        "PROFESSIONAL STEREO CONVOLUTION REVERB",
        40, 49, 390, 17,
        juce::Justification::centredLeft);

    // Oznaka POWER
    g.setColour (chrome.withAlpha (0.8f));
    g.setFont (juce::Font (9.0f, juce::Font::bold));

    g.drawText (
        "POWER",
        820, 13, 70, 12,
        juce::Justification::centred);

    // POWER lampica
    const bool powerOn = audioProcessor.isPowerEnabled();

    g.setColour (
        powerOn ? amber : juce::Colour (0xff34404a));

    g.fillEllipse (883.0f, 40.0f, 9.0f, 9.0f);

    if (powerOn)
    {
        g.setColour (amber.withAlpha (0.30f));
        g.drawEllipse (878.0f, 35.0f, 19.0f, 19.0f, 3.0f);
    }

    // Metalni okvir displeja
    juce::Rectangle<float> display (
        30.0f, 85.0f, 860.0f, 285.0f);

    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.fillRoundedRectangle (
        display.translated (0.0f, 4.0f), 9.0f);

    juce::ColourGradient displayFrame (
        juce::Colour (0xffe0e8ed),
        display.getX(), display.getY(),
        juce::Colour (0xff536b7d),
        display.getRight(), display.getBottom(),
        false);

    g.setGradientFill (displayFrame);
    g.fillRoundedRectangle (display, 9.0f);

    g.setColour (juce::Colour (0xff182a3a));
    g.drawRoundedRectangle (display.reduced (2.5f), 7.0f, 2.0f);

    // Tamno staklo displeja
    juce::Rectangle<float> glass =
        display.reduced (7.0f);

    juce::ColourGradient glassGradient (
        juce::Colour (0xff0b2335),
        glass.getCentreX(), glass.getY(),
        juce::Colour (0xff02070d),
        glass.getCentreX(), glass.getBottom(),
        false);

    g.setGradientFill (glassGradient);
    g.fillRoundedRectangle (glass, 5.0f);

    // Refleksija stakla
    g.setColour (
        juce::Colours::white.withAlpha (0.045f));

    g.fillRoundedRectangle (
        glass.getX() + 2.0f,
        glass.getY() + 2.0f,
        glass.getWidth() - 4.0f,
        37.0f,
        4.0f);

    g.setColour (cyan.withAlpha (0.16f));
    g.drawRoundedRectangle (glass, 5.0f, 1.0f);

    // Svetleći krst
    const float centreX = display.getCentreX();
    const float centreY = display.getCentreY();

    g.setColour (cyan.withAlpha (0.045f));
    g.drawLine (
        centreX, display.getY() + 15.0f,
        centreX, display.getBottom() - 15.0f,
        5.0f);

    g.setColour (cyan.withAlpha (0.15f));
    g.drawLine (
        centreX, display.getY() + 15.0f,
        centreX, display.getBottom() - 15.0f,
        1.0f);

    g.setColour (cyan.withAlpha (0.045f));
    g.drawLine (
        display.getX() + 15.0f, centreY,
        display.getRight() - 15.0f, centreY,
        5.0f);

    g.setColour (cyan.withAlpha (0.15f));
    g.drawLine (
        display.getX() + 15.0f, centreY,
        display.getRight() - 15.0f, centreY,
        1.0f);

    // Radijalne čestice
    for (const auto& particle : particles)
    {
        const float stereoSpread =
            0.75f + rightLevel * 8.0f;

        const float x =
            centreX
            + std::cos (particle.angle)
                * particle.radius
                * 390.0f
                * stereoSpread;

        const float y =
            centreY
            + std::sin (particle.angle)
                * particle.radius
                * 110.0f;

        const float fade =
            juce::jlimit (
                0.0f, 1.0f,
                (1.0f - particle.radius) * 1.8f);

        const float alpha =
            fade * (0.35f + pulse * 8.0f);

        g.setColour (
            cyan.withAlpha (
                juce::jlimit (0.0f, 1.0f, alpha)));

        g.fillEllipse (
            x - particle.size,
            y - particle.size,
            particle.size * 2.0f,
            particle.size * 2.0f);
    }

    // IR waveform
    const auto preview = audioProcessor.getIRPreview();

    if (! preview.empty())
    {
        juce::Path waveform;

        const float waveX = display.getX() + 20.0f;
        const float waveY = display.getBottom() - 48.0f;
        const float waveWidth = display.getWidth() - 40.0f;
        const float waveHeight = 22.0f;

        waveform.startNewSubPath (waveX, waveY);

        for (size_t i = 0; i < preview.size(); ++i)
        {
            const float px =
                waveX + (float) i
                / (float) preview.size() * waveWidth;

            const float py =
                waveY - preview[i] * waveHeight;

            waveform.lineTo (px, py);
        }

        g.setColour (cyan.withAlpha (0.65f));
        g.strokePath (
            waveform,
            juce::PathStrokeType (1.2f));
    }

    // Donja kontrolna zona
    juce::Rectangle<float> controlPanel (
        25.0f, 390.0f, 870.0f, 190.0f);

    juce::ColourGradient controlGradient (
        juce::Colour (0xff1b3043),
        0.0f, 390.0f,
        juce::Colour (0xff07121e),
        0.0f, 580.0f,
        false);

    g.setGradientFill (controlGradient);
    g.fillRoundedRectangle (controlPanel, 8.0f);

    g.setColour (chrome.withAlpha (0.35f));
    g.drawRoundedRectangle (controlPanel, 8.0f, 1.0f);

    g.setColour (cyan.withAlpha (0.30f));
    g.drawLine (35.0f, 395.0f, 885.0f, 395.0f, 1.0f);

    // Oznaka donjeg panela
    g.setColour (chrome.withAlpha (0.55f));
    g.setFont (juce::Font (8.0f, juce::Font::bold));

    g.drawText (
        "MASTER REVERB CONTROLS",
        38, 570, 250, 12,
        juce::Justification::centredLeft);
}

// ============================================================
// RASPORED KONTROLA
// ============================================================

void MixRVerbAudioProcessorEditor::resized()
{
    // LOAD IR i POWER
    loadButton.setBounds (
        680, 24, 125, 34);

    powerButton.setBounds (
        815, 24, 70, 34);

    // Informacije o IR fajlu u donjem delu displeja
    irLabel.setBounds (
        45, 337, 145, 20);

    irInfo.setBounds (
        195, 337, 670, 20);

    // Pet potenciometara
    juce::Slider* sliders[] =
    {
        &mix, &decay, &predelay, &damping, &output
    };

    juce::Label* labels[] =
    {
        &mixLabel, &decayLabel, &predelayLabel,
        &dampingLabel, &outputLabel
    };

    const int left = 35;
    const int availableWidth = getWidth() - 70;
    const int w = availableWidth / 5;

    for (int i = 0; i < 5; ++i)
    {
        const int x = left + i * w;

        sliders[i]->setBounds (
            x, 405, w, 125);

        labels[i]->setBounds (
            x, 530, w, 24);
    }
}
