
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cmath>

namespace
{
    const juce::Colour bg     (0xff071321);
    const juce::Colour cyan   (0xff20dfff);
    const juce::Colour blue   (0xff258bff);
    const juce::Colour amber  (0xffffb52e);
    const juce::Colour silver (0xffc5d1dc);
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
    juce::ignoreUnused (slider);

    const float size = juce::jmin (
        (float) width - 12.0f,
        (float) height - 30.0f);

    const float cx = (float) x + (float) width * 0.5f;
    const float cy = (float) y + size * 0.5f + 3.0f;
    const float radius = size * 0.5f;

    const float angle =
        rotaryStartAngle
        + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Senka ispod potenciometra
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (
        cx - radius + 2.0f,
        cy - radius + 5.0f,
        radius * 2.0f,
        radius * 2.0f);

    // Spoljni hromirani prsten
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xfff1f6fa),
        cx - radius, cy - radius,
        juce::Colour (0xff526477),
        cx + radius, cy + radius,
        false));

    g.fillEllipse (
        cx - radius,
        cy - radius,
        radius * 2.0f,
        radius * 2.0f);

    // Unutrašnji metalni prsten
    const float innerRadius = radius * 0.87f;

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xffdce5ec),
        cx - innerRadius, cy - innerRadius,
        juce::Colour (0xff66798a),
        cx + innerRadius, cy + innerRadius,
        false));

    g.fillEllipse (
        cx - innerRadius,
        cy - innerRadius,
        innerRadius * 2.0f,
        innerRadius * 2.0f);

    // Tamno kućište
    const float knobRadius = radius * 0.74f;

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff536a7d),
        cx - knobRadius, cy - knobRadius,
        juce::Colour (0xff101e2c),
        cx + knobRadius, cy + knobRadius,
        false));

    g.fillEllipse (
        cx - knobRadius,
        cy - knobRadius,
        knobRadius * 2.0f,
        knobRadius * 2.0f);

    // Metalni luk oko potenciometra
    juce::Path arc;
    arc.addCentredArc (
        cx, cy,
        radius * 0.91f, radius * 0.91f,
        0.0f,
        rotaryStartAngle,
        rotaryEndAngle,
        true);

    g.setColour (juce::Colour (0xff354c60));
    g.strokePath (
        arc,
        juce::PathStrokeType (2.5f));

    // Svetleći pokazivač
    const float pointerLength = knobRadius * 0.72f;

    const float pointerX =
        cx + std::sin (angle) * pointerLength;

    const float pointerY =
        cy - std::cos (angle) * pointerLength;

    g.setColour (cyan.withAlpha (0.25f));
    g.drawLine (
        cx, cy,
        pointerX, pointerY,
        5.0f);

    g.setColour (cyan);
    g.drawLine (
        cx, cy,
        pointerX, pointerY,
        2.0f);

    // Centralni metalni poklopac
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xfff2f7fa),
        cx - 5.0f, cy - 5.0f,
        juce::Colour (0xff687d90),
        cx + 5.0f, cy + 5.0f,
        false));

    g.fillEllipse (
        cx - 5.0f,
        cy - 5.0f,
        10.0f,
        10.0f);
}

// ============================================================
// KONSTRUKTOR
// ============================================================

MixRVerbAudioProcessorEditor::MixRVerbAudioProcessorEditor (
    MixRVerbAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setSize (820, 570);

    setResizable (false, false);

    // Nasumične čestice displeja
    juce::Random random (0x4d495852);

    for (int i = 0; i < 260; ++i)
    {
        particles.push_back ({
            random.nextFloat()
                * juce::MathConstants<float>::twoPi,
            0.08f + random.nextFloat() * 0.90f,
            0.15f + random.nextFloat() * 0.75f,
            0.7f + random.nextFloat() * 2.2f,
            random.nextFloat()
                * juce::MathConstants<float>::twoPi
        });
    }

    // Podešavanje potenciometara
    auto setupSlider = [this] (juce::Slider& s,
                               const juce::String& name,
                               const juce::String& suffix)
    {
        addAndMakeVisible (s);

        s.setLookAndFeel (&customLookAndFeel);

        s.setSliderStyle (
            juce::Slider::RotaryHorizontalVerticalDrag);

        s.setTextBoxStyle (
            juce::Slider::TextBoxBelow,
            false,
            72,
            18);

        s.setColour (
            juce::Slider::textBoxTextColourId,
            juce::Colour (0xffe0f5ff));

        s.setColour (
            juce::Slider::textBoxBackgroundColourId,
            juce::Colour (0xff10243a));

        s.setColour (
            juce::Slider::textBoxOutlineColourId,
            juce::Colour (0xff526779));

        s.setName (name);
        s.setTextValueSuffix (suffix);
    };

    setupSlider (mix, "MIX", " %");
    setupSlider (decay, "DECAY", " s");
    setupSlider (predelay, "PRE-DELAY", " ms");
    setupSlider (damping, "DAMPING", " %");
    setupSlider (output, "OUTPUT", " dB");

    // Povezivanje sa parametrima audio procesora
    mixAttachment =
        std::make_unique<Attachment> (
            audioProcessor.parameters, "mix", mix);

    decayAttachment =
        std::make_unique<Attachment> (
            audioProcessor.parameters, "decay", decay);

    predelayAttachment =
        std::make_unique<Attachment> (
            audioProcessor.parameters, "predelay", predelay);

    dampingAttachment =
        std::make_unique<Attachment> (
            audioProcessor.parameters, "damping", damping);

    outputAttachment =
        std::make_unique<Attachment> (
            audioProcessor.parameters, "output", output);

    // Nazivi funkcija ispod potenciometara
    auto setupLabel = [this] (juce::Label& label,
                              const juce::String& name)
    {
        addAndMakeVisible (label);

        label.setText (
            name,
            juce::dontSendNotification);

        label.setJustificationType (
            juce::Justification::centred);

        label.setFont (
            juce::Font (11.0f, juce::Font::bold));

        label.setColour (
            juce::Label::textColourId,
            cyan);
    };

    setupLabel (mixLabel, "MIX");
    setupLabel (decayLabel, "DECAY");
    setupLabel (predelayLabel, "PRE-DELAY");
    setupLabel (dampingLabel, "DAMPING");
    setupLabel (outputLabel, "OUTPUT");

    // LOAD IR dugme
    addAndMakeVisible (loadButton);

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff172b3d));

    loadButton.setColour (
        juce::TextButton::textColourOffId,
        silver);

    loadButton.setButtonText ("LOAD IR  +");

    loadButton.onClick = [this]
    {
        fileChooser.launchAsync (
            juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();

                if (file.existsAsFile()
                    && audioProcessor.loadImpulseResponse (file))
                {
                    irLabel.setText (
                        audioProcessor.getLoadedIRName(),
                        juce::dontSendNotification);

                    irInfo.setText (
                        "WAV impulse response loaded",
                        juce::dontSendNotification);
                }

                repaint();
            });
    };

    // POWER prekidac - ispod displeja, levo
    addAndMakeVisible (powerButton);

    powerButton.setClickingTogglesState (true);

    powerButton.setToggleState (
        audioProcessor.isPowerEnabled(),
        juce::dontSendNotification);

    powerButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff172b3d));

    powerButton.setColour (
        juce::TextButton::buttonOnColourId,
        juce::Colour (0xff59401b));

    powerButton.setColour (
        juce::TextButton::textColourOffId,
        silver);

    powerButton.setColour (
        juce::TextButton::textColourOnId,
        amber);

    powerButton.onClick = [this]
    {
        audioProcessor.setPowerEnabled (
            powerButton.getToggleState());

        repaint();
    };

    // Informacije o IR fajlu
    addAndMakeVisible (irLabel);

    irLabel.setText (
        "",
        juce::dontSendNotification);

    irLabel.setJustificationType (
        juce::Justification::centredLeft);

    irLabel.setColour (
        juce::Label::textColourId,
        juce::Colour (0xffe5f7ff));

    addAndMakeVisible (irInfo);

    irInfo.setText (
        "Choose a WAV impulse response",
        juce::dontSendNotification);

    irInfo.setJustificationType (
        juce::Justification::centredLeft);

    irInfo.setColour (
        juce::Label::textColourId,
        juce::Colour (0xff75a9c4));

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
// TAJMER
// ============================================================

void MixRVerbAudioProcessorEditor::timerCallback()
{
    leftLevel = audioProcessor.getInputLevel (0);
    rightLevel = audioProcessor.getInputLevel (1);

    const float target = juce::jlimit (
        0.0f,
        1.0f,
        (leftLevel + rightLevel) * 1.7f);

    pulse += (target - pulse) * 0.28f;

    // LOAD IR svetli kada je WAV učitan
    const bool loaded =
        audioProcessor.getLoadedIRName()
        != "No impulse response loaded";

    loadButton.setColour (
        juce::TextButton::buttonColourId,
        loaded
            ? juce::Colour (0xff704511)
            : juce::Colour (0xff172b3d));

    loadButton.setColour (
        juce::TextButton::textColourOffId,
        loaded ? amber : silver);

    repaint();
}

// ============================================================
// CRTANJE INTERFEJSA
// ============================================================

void MixRVerbAudioProcessorEditor::paint (
    juce::Graphics& g)
{
    g.fillAll (bg);

    auto bounds =
        getLocalBounds().toFloat().reduced (9.0f);

    // Spoljašnji metalni panel
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff526779),
        0.0f, 0.0f,
        juce::Colour (0xff172b40),
        0.0f, (float) getHeight(),
        false));

    g.fillRoundedRectangle (bounds, 13.0f);

    g.setColour (juce::Colour (0xff9aabba));
    g.drawRoundedRectangle (bounds, 13.0f, 1.5f);

    g.setColour (cyan.withAlpha (0.45f));
    g.drawRoundedRectangle (
        bounds.reduced (3.0f), 11.0f, 1.0f);

    // Naslov
    g.setColour (juce::Colour (0xffe5f5ff));
    g.setFont (juce::Font (25.0f, juce::Font::bold));

    g.drawText (
        "MIX-R VERB",
        22, 10, getWidth() - 44, 34,
        juce::Justification::centred);

    g.setFont (juce::Font (9.5f, juce::Font::bold));
    g.setColour (cyan);

    g.drawText (
        "STEREO CONVOLUTION REVERB",
        22, 42, getWidth() - 44, 14,
        juce::Justification::centred);

    // POWER lampica
    const float lampX = 145.0f;
    const float lampY = 337.0f;

    if (audioProcessor.isPowerEnabled())
    {
        g.setColour (amber.withAlpha (0.20f));

        g.fillEllipse (
            lampX - 10.0f,
            lampY - 10.0f,
            20.0f,
            20.0f);

        g.setColour (amber);

        g.fillEllipse (
            lampX - 5.0f,
            lampY - 5.0f,
            10.0f,
            10.0f);
    }
    else
    {
        g.setColour (juce::Colour (0xff493b2b));

        g.fillEllipse (
            lampX - 5.0f,
            lampY - 5.0f,
            10.0f,
            10.0f);
    }

    // Gornji displej
    juce::Rectangle<float> display (
        28.0f,
        65.0f,
        (float) getWidth() - 56.0f,
        235.0f);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff020a13),
        display.getCentreX(), display.getY(),
        juce::Colour (0xff10283c),
        display.getCentreX(), display.getBottom(),
        false));

    g.fillRoundedRectangle (display, 9.0f);

    // Hromirani okvir displeja
    g.setColour (silver.withAlpha (0.85f));
    g.drawRoundedRectangle (display, 9.0f, 2.0f);

    g.setColour (cyan.withAlpha (0.35f));
    g.drawRoundedRectangle (
        display.reduced (3.0f), 7.0f, 1.0f);

    const auto centre = display.getCentre();

    // Svetleći krst
    g.setColour (cyan.withAlpha (0.045f));

    g.fillRect (
        display.getX() + 2.0f,
        centre.y - 9.0f,
        display.getWidth() - 4.0f,
        18.0f);

    g.fillRect (
        centre.x - 5.0f,
        display.getY() + 2.0f,
        10.0f,
        display.getHeight() - 4.0f);

    g.setColour (cyan.withAlpha (0.20f));

    g.drawLine (
        display.getX() + 12.0f,
        centre.y,
        display.getRight() - 12.0f,
        centre.y,
        0.7f);

    g.drawLine (
        centre.x,
        display.getY() + 10.0f,
        centre.x,
        display.getBottom() - 10.0f,
        0.7f);

    // Radijalne čestice - reaguju na audio signal
    if (pulse > 0.003f)
    {
        const float maxR =
            display.getHeight() * 0.43f;

        for (int i = 0; i < (int) particles.size(); ++i)
        {
            const auto& p = particles[(size_t) i];

            const float side =
                (i % 2 == 0 ? -1.0f : 1.0f);

            const float stereo =
                (side < 0.0f ? leftLevel : rightLevel);

            const float radius =
                maxR * p.radius * (0.10f + pulse * 1.05f)
                + 3.0f * std::sin (
                    p.phase + pulse * 3.0f);

            const float px =
                centre.x
                + std::cos (p.angle)
                * radius * (1.0f + side * 0.13f);

            const float py =
                centre.y
                + std::sin (p.angle)
                * radius * 0.70f;

            const float alpha = juce::jlimit (
                0.0f,
                1.0f,
                pulse * 1.3f + stereo * 0.35f);

            const auto particleColour =
                (i % 5 == 0
                    ? juce::Colours::white
                    : (i % 2 == 0 ? cyan : blue));

            g.setColour (
                particleColour.withAlpha (alpha));

            const float particleSize =
                p.size * (0.55f + pulse * 1.5f);

            g.fillEllipse (
                px - particleSize,
                py - particleSize,
                particleSize * 2.0f,
                particleSize * 2.0f);
        }
    }

    // Stakleni odsjaj
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0x16ffffff),
        display.getX(), display.getY(),
        juce::Colour (0x00ffffff),
        display.getX() + display.getWidth() * 0.72f,
        display.getBottom(),
        false));

    g.fillRoundedRectangle (
        display.reduced (2.0f), 8.0f);

    g.setColour (cyan.withAlpha (0.65f));
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    g.drawText (
        "L", 42, 77, 20, 16,
        juce::Justification::centred);

    g.drawText (
        "R", getWidth() - 62, 77, 20, 16,
        juce::Justification::centred);

    // Naziv učitanog IR fajla
    const auto irName =
        audioProcessor.getLoadedIRName();

    if (irName != "No impulse response loaded")
    {
        g.setColour (amber.withAlpha (0.95f));
        g.setFont (juce::Font (10.0f, juce::Font::bold));

        g.drawText (
            irName,
            display.getX() + 300.0f,
            display.getBottom() - 24.0f,
            display.getWidth() - 320.0f,
            16.0f,
            juce::Justification::centredRight,
            true);
    }

    g.setColour (juce::Colour (0xff799bb4));
    g.setFont (juce::Font (9.0f));

    g.drawText (
        "RADIAL STEREO PARTICLE DISPLAY",
        0, 288, getWidth(), 13,
        juce::Justification::centred);

    // Donji IR panel
    juce::Rectangle<float> irPanel (
        28.0f,
        314.0f,
        (float) getWidth() - 56.0f,
        88.0f);

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff172d40),
        irPanel.getX(), irPanel.getY(),
        juce::Colour (0xff081725),
        irPanel.getX(), irPanel.getBottom(),
        false));

    g.fillRoundedRectangle (irPanel, 8.0f);

    g.setColour (silver.withAlpha (0.65f));
    g.drawRoundedRectangle (irPanel, 8.0f, 1.2f);

    g.setColour (cyan);
    g.setFont (juce::Font (10.0f, juce::Font::bold));

    g.drawText (
        "IMPULSE RESPONSE",
        150, 320, 180, 16,
        juce::Justification::left);

    // IR waveform
    const auto preview =
        audioProcessor.getIRPreview();

    const float wx = 150.0f;
    const float wy = 382.0f;
    const float ww = (float) getWidth() - 195.0f;
    const float halfHeight = 12.0f;

    g.setColour (juce::Colour (0xff31536b));

    g.drawHorizontalLine (
        (int) wy, wx, wx + ww);

    if (! preview.empty())
    {
        juce::Path wave;

        for (int i = 0; i < (int) preview.size(); ++i)
        {
            const float px =
                wx + ww * (float) i
                / (float) juce::jmax (
                    1, (int) preview.size() - 1);

            const float py =
                wy - preview[(size_t) i] * halfHeight;

            if (i == 0)
                wave.startNewSubPath (px, py);
            else
                wave.lineTo (px, py);
        }

        g.setColour (cyan.withAlpha (0.95f));

        g.strokePath (
            wave,
            juce::PathStrokeType (1.4f));
    }
    else
    {
        g.setColour (cyan.withAlpha (0.35f));
        g.setFont (juce::Font (9.0f));

        g.drawText (
            "IR WAVEFORM PREVIEW",
            (int) wx,
            (int) wy - 8,
            (int) ww,
            16,
            juce::Justification::centred);
    }

    // Razdelna linija iznad kontrola
    g.setColour (silver.withAlpha (0.65f));

    g.drawLine (
        28.0f, 410.0f,
        (float) getWidth() - 28.0f,
        410.0f,
        1.0f);
}

// ============================================================
// RASPORED KONTROLA
// ============================================================

void MixRVerbAudioProcessorEditor::resized()
{
    // POWER ispod displeja, sa leve strane
    powerButton.setBounds (42, 323, 90, 28);

    // LOAD IR sa desne strane IR panela
    loadButton.setBounds (
        getWidth() - 165,
        323,
        125,
        27);

    irLabel.setBounds (
        150, 340,
        getWidth() - 340,
        20);

    irInfo.setBounds (
        150, 358,
        getWidth() - 195,
        17);

    // Donji deo - pet potenciometara
    auto area = getLocalBounds().reduced (25);

    area.removeFromTop (414);

    const int w = area.getWidth() / 5;

    juce::Slider* sliders[] =
    {
        &mix,
        &decay,
        &predelay,
        &damping,
        &output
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
        const int x = area.getX() + i * w;
      sliders[i]->setBounds (
            x,
            area.getY(),
            w,
            105);

        labels[i]->setBounds (
            x,
            area.getY() + 105,
            w,
            18);
    }

