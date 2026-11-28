
#pragma once
#include <JuceHeader.h>
#include <vector>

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

    juce::TextButton loadButton { "LOAD IR  +" };
    juce::TextButton powerButton { "POWER" };

    juce::Label irLabel, irInfo;

    juce::Slider mix, decay, predelay, damping, output;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<Attachment> mixAttachment, decayAttachment,
                                predelayAttachment, dampingAttachment,
                                outputAttachment;

    juce::FileChooser fileChooser { "Choose a WAV impulse response" };

    struct Particle
    {
        float angle, radius, speed, size, phase;
    };

    std::vector<Particle> particles;

    float leftLevel = 0.0f;
    float rightLevel = 0.0f;
    float pulse = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixRVerbAudioProcessorEditor)
};
