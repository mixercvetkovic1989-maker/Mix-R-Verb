
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

class MixRVerbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit MixRVerbAudioProcessorEditor (MixRVerbAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MixRVerbAudioProcessor& audioProcessor;

    // Glavne kontrole
    juce::TextButton loadButton { "LOAD IR  +" };
    juce::TextButton powerButton { "POWER" };

    juce::Label irLabel;
    juce::Label irInfo;

    // Audio parametri
    juce::Slider mix;
    juce::Slider decay;
    juce::Slider predelay;
    juce::Slider damping;
    juce::Slider output;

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

    // Animacija čestica na ekranu
    struct Particle
    {
        float angle;
        float radius;
        float speed;
        float size;
        float phase;
    };

    std::vector<Particle> particles;

    float leftLevel = 0.0f;
    float rightLevel = 0.0f;
    float pulse = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR
        (MixRVerbAudioProcessorEditor)
};
