
#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour background  (0xff071321);
    const juce::Colour panel       (0xff10243a);
    const juce::Colour panelLight  (0xff19334d);
    const juce::Colour cyan        (0xff20dfff);
    const juce::Colour blue        (0xff258bff);
    const juce::Colour chrome      (0xffc5d4df);
    const juce::Colour amber       (0xffffa52b);
    const juce::Colour darkText    (0xff071321);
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

    const float pointerLength = radius * 0.72f;

    juce::Rectangle<float> knob (
        centreX - radius,
        centreY - radius,
        diameter,
        diameter);

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (knob.translated (2.0f, 4.0f));

    juce::ColourGradient metal (
        juce::Colour (0xfff1f5f7),
        centreX, centreY - radius,
        juce::Colour (0xff384b5b),
        centreX, centreY + radius,
        false);

    g.setGradientFill (metal);
    g.fillEllipse (knob);

    g.setColour (chrome);
    g.drawEllipse (knob, 2.0f);

    juce::Rectangle<float> inner (
        centreX - radius * 0.78f,
        centreY - radius * 0.78f,
        diameter * 0.78f,
        diameter * 0.78f);

    juce::ColourGradient innerMetal (
        juce::Colour (0xff60798c),
        centreX, centreY - radius,
        juce::Colour (0xff101c29),
        centreX, centreY + radius,
        false);

    g.setGradientFill (innerMetal);
    g.fillEllipse (inner);

    g.setColour (juce::Colour (0xffdce8ef).withAlpha (0.7f));
    g.drawEllipse (inner, 1.2f);

    // Oznaka položaja potenciometra
    juce::Path pointer;
    pointer.addRoundedRectangle (
        -2.2f, -radius * 0.78f,
        4.4f, radius * 0.28f,
        2.0f);

    g.setColour (cyan);
    g.fillPath (
        pointer,
        juce::AffineTransform::rotation (angle)
            .translated (centreX, centreY));

    // Centralni metalni deo
    g.setColour (juce::Colour (0xffd5e0e7));
    g.fillEllipse (
        centreX - radius * 0.16f,
        centreY - radius * 0.16f,
        radius * 0.32f,
        radius * 0.32f);

    g.setColour (juce::Colour (0xff34495a));
    g.drawEllipse (
        centreX - radius * 0.16f,
        centreY - radius * 0.16f,
        radius * 0.32f,
        radius * 0.32f,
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

    // Potenciometri
    juce::Slider* sliders[] =
    {
        &mix, &decay, &predelay, &damping, &output
    };

    for (auto* slider : sliders)
    {
        slider->setSliderStyle (
            juce::Slider::RotaryHorizontalVerticalDrag);

        slider->setTextBoxStyle (
            juce::Slider::TextBoxBelow,
            false, 75, 20);

        slider->setLookAndFeel (&customLookAndFeel);

        slider->setColour (
            juce::Slider::textBoxTextColourId, cyan);

        slider->setColour (
            juce::Slider::textBoxBackgroundColourId,
            background);

        slider->setColour (
            juce::Slider::textBoxOutlineColourId,
            chrome);
        
        addAndMakeVisible (slider);
    }

    // Povezivanje potenciometara sa audio parametrima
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

    // LOAD IR dugme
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
        juce::TextButton::textColourOffId,
        chrome);

    powerButton.setColour (
        juce::TextButton::textColourOnId,
        darkText);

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

    // Čestice za animaciju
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
// ANIMACIJA ČESTICA I PRAĆENJE AUDIO SIGNALA
// ============================================================

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);

    const float signal = juce::jmax (leftLevel, rightLevel);

    pulse += (signal - pulse) * 0.22f;

    const float threshold = 0.0015f;

    // Čestice se stvaraju samo kada postoji signal
    if (signal > threshold)
    {
        const int numberOfParticles =
            juce::jlimit (
                1, 12,
                (int) (signal * 450.0f));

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

    // Kretanje i nestajanje čestica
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

    // Ažuriranje naziva IR fajla
    const juce::String irName =
        audioProcessor.getLoadedIRName();

    irInfo.setText (
        irName,
        juce::dontSendNotification);

    const bool irLoaded =
        irName != "No impulse response loaded";

    loadButton.setToggleState (
        irLoaded,
        juce::dontSendNotification);

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        irLoaded ? amber : juce::Colour (0xff293c4d));

    powerButton.setToggleState (
        audioProcessor.isPowerEnabled(),
        juce::dontSendNotification);

    repaint();
}

// ============================================================
// CRTANJE INTERFEJSA
// ============================================================

void MixRVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Metalna pozadina
    juce::ColourGradient backgroundGradient (
        juce::Colour (0xff152b40),
        0.0f, 0.0f,
        background,
        0.0f, (float) getHeight(),
        false);

    g.setGradientFill (backgroundGradient);
    g.fillAll();

    // Spoljašnji metalni okvir
    g.setColour (chrome.withAlpha (0.8f));
    g.drawRoundedRectangle (
        bounds.reduced (8.0f),
        9.0f, 2.0f);

    g.setColour (cyan.withAlpha (0.25f));
    g.drawRoundedRectangle (
        bounds.reduced (12.0f),
        7.0f, 1.0f);

    // Naslov
    g.setColour (chrome);
    g.setFont (juce::Font (27.0f, juce::Font::bold));

    g.drawText (
        "MIX-R VERB",
        30, 19, 350, 35,
        juce::Justification::centredLeft);

    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    g.drawText (
        "STEREO CONVOLUTION REVERB",
        32, 52, 350, 18,
        juce::Justification::centredLeft);

    // POWER lampica
    const bool powerOn = audioProcessor.isPowerEnabled();

    g.setColour (
        powerOn ? amber : juce::Colour (0xff34404a));

    g.fillEllipse (850.0f, 38.0f, 12.0f, 12.0f);

    if (powerOn)
    {
        g.setColour (amber.withAlpha (0.35f));
        g.drawEllipse (846.0f, 34.0f, 20.0f, 20.0f, 3.0f);
    }

    // Ekran
    juce::Rectangle<float> display (
        30.0f, 85.0f, 860.0f, 285.0f);

    g.setColour (juce::Colour (0xff030b12));
    g.fillRoundedRectangle (display, 8.0f);

    g.setColour (chrome.withAlpha (0.8f));
    g.drawRoundedRectangle (display, 8.0f, 2.0f);

    juce::Rectangle<float> glass =
        display.reduced (5.0f);

    juce::ColourGradient glassGradient (
        juce::Colour (0xff071827),
        glass.getCentreX(),
        glass.getY(),
        juce::Colour (0xff02070e),
        glass.getCentreX(),
        glass.getBottom(),
        false);

    g.setGradientFill (glassGradient);
    g.fillRoundedRectangle (glass, 5.0f);

    // Suptilna horizontalna svetlosna refleksija
    g.setColour (
        juce::Colours::white.withAlpha (0.035f));

    g.fillRoundedRectangle (
        glass.removeFromTop (35.0f),
        5.0f);

    // Svetleći krst preko ekrana
    const float centreX = display.getCentreX();
    const float centreY = display.getCentreY();

    g.setColour (cyan.withAlpha (0.12f));
    g.drawLine (
        centreX, display.getY() + 12.0f,
        centreX, display.getBottom() - 12.0f,
        1.0f);

    g.drawLine (
        display.getX() + 12.0f, centreY,
        display.getRight() - 12.0f, centreY,
        1.0f);

    // Radijalna animacija čestica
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

    // IR waveform pregled
    const auto preview = audioProcessor.getIRPreview();

    if (! preview.empty())
    {
        juce::Path waveform;

        const float waveX = display.getX() + 20.0f;
        const float waveY = display.getBottom() - 48.0f;
        const float waveWidth = display.getWidth() - 40.0f;
        const float waveHeight = 22.0f;

        waveform.startNewSubPath (
            waveX, waveY);

        for (size_t i = 0; i < preview.size(); ++i)
        {
            const float px =
                waveX
                + (float) i
                / (float) preview.size()
                * waveWidth;

            const float py =
                waveY - preview[i] * waveHeight;

            waveform.lineTo (px, py);
        }

        g.setColour (cyan.withAlpha (0.65f));
        g.strokePath (
            waveform,
            juce::PathStrokeType (1.2f));
    }

    // Donja linija panela
    g.setColour (cyan.withAlpha (0.35f));
    g.drawLine (
        25.0f, 390.0f,
        895.0f, 390.0f,
        1.0f);
}

// ============================================================
// RASPORED KONTROLA
// ============================================================

void MixRVerbAudioProcessorEditor::resized()
{
    // POWER i LOAD IR
    powerButton.setBounds (
        getWidth() - 105, 27, 70, 30);

    loadButton.setBounds (
        48, 326, 125, 30);

    irLabel.setBounds (
        190, 326, 145, 24);

    irInfo.setBounds (
        340, 326, 525, 24);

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
            x,
            405,
            w,
            105);

        labels[i]->setBounds (
            x,
            510,
            w,
            22);
    }
}
