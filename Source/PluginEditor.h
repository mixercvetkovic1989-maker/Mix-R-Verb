
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

// Poseban metalni izgled potenciometara
class MixRVerbLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class MixRVerbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit MixRVerbAudioProcessorEditor (MixRVerbAudioProcessor&);
    ~MixRVerbAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MixRVerbAudioProcessor& audioProcessor;

    // LookAndFeel je deklarisan pre potenciometara
    MixRVerbLookAndFeel customLookAndFeel;

    juce::TextButton loadButton { "LOAD IR  +" };
    juce::TextButton powerButton { "POWER" };

    juce::Label irLabel, irInfo;

    juce::Slider mix, decay, predelay, damping, output;

    // Nazivi funkcija ispod potenciometara
    juce::Label mixLabel, decayLabel, predelayLabel,
                dampingLabel, outputLabel;

    using Attachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<Attachment> mixAttachment;
    std::unique_ptr<Attachment> decayAttachment;
    std::unique_ptr<Attachment> predelayAttachment;
    std::unique_ptr<Attachment> dampingAttachment;
    std::unique_ptr<Attachment> outputAttachment;

    juce::FileChooser fileChooser {
        "Choose a WAV impulse response"
    };

    struct Particle
    {
        float angle, radius, speed, size, phase;
    };

    std::vector<Particle> particles;

    float leftLevel = 0.0f;
    float rightLevel = 0.0f;
    float pulse = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR
        (MixRVerbAudioProcessorEditor)
};
