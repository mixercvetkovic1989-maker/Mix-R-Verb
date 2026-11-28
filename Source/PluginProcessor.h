
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>

class MixRVerbAudioProcessor : public juce::AudioProcessor
{
public:
    MixRVerbAudioProcessor();
    ~MixRVerbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Mix-R Verb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool loadImpulseResponse (const juce::File& file);
    void clearImpulseResponse();

    void setPowerEnabled (bool enabled) noexcept
    {
        powerEnabled.store (enabled);
    }

    bool isPowerEnabled() const noexcept
    {
        return powerEnabled.load();
    }

    float getInputLevel (int channel) const noexcept
    {
        return inputLevels[(size_t) juce::jlimit (0, 1, channel)].load();
    }

    juce::String getLoadedIRName() const { return loadedIRName; }
    std::vector<float> getIRPreview() const { return irPreview; }

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::dsp::Convolution convolution;

    using Delay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>;

    std::array<Delay, 2> preDelayLines;
    std::array<Delay, 2> decayLines;
    std::array<float, 2> dampingState { 0.0f, 0.0f };

    juce::AudioBuffer<float> dryBuffer;

    std::atomic<bool> irLoaded { false };
    std::atomic<bool> powerEnabled { true };

    std::array<std::atomic<float>, 2> inputLevels { 0.0f, 0.0f };

    juce::String loadedIRName { "No impulse response loaded" };
    std::vector<float> irPreview;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixRVerbAudioProcessor)
};
