#include "PluginProcessor.h"
#include "PluginEditor.h"

MixRVerbAudioProcessor::MixRVerbAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MixRVerbAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<APF>("mix", "MIX", juce::NormalisableRange<float>(0.0f, 1.0f), 0.25f));
    layout.add (std::make_unique<APF>("decay", "DECAY", juce::NormalisableRange<float>(0.1f, 2.0f), 1.0f));
    layout.add (std::make_unique<APF>("predelay", "PRE-DELAY", juce::NormalisableRange<float>(0.0f, 250.0f), 20.0f, "ms"));
    layout.add (std::make_unique<APF>("damping", "DAMPING", juce::NormalisableRange<float>(0.0f, 1.0f), 0.35f));
    layout.add (std::make_unique<APF>("output", "OUTPUT", juce::NormalisableRange<float>(-24.0f, 12.0f), 0.0f, "dB"));
    return layout;
}

void MixRVerbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                       (juce::uint32) getTotalNumOutputChannels() };
    convolution.prepare (spec);
    for (int ch = 0; ch < 2; ++ch)
    {
        preDelayLines[(size_t) ch].setMaximumDelayInSamples ((int) (sampleRate * 0.251) + 2);
        preDelayLines[(size_t) ch].prepare (spec);
        preDelayLines[(size_t) ch].reset();
        decayLines[(size_t) ch].setMaximumDelayInSamples ((int) (sampleRate * 0.501) + 2);
        decayLines[(size_t) ch].prepare (spec);
        decayLines[(size_t) ch].reset();
        dampingState[(size_t) ch] = 0.0f;
    }
    dryBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);
}

void MixRVerbAudioProcessor::releaseResources() {}

bool MixRVerbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();
    return input == output && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void MixRVerbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    for (int ch = 0; ch < channels; ++ch)
        inputLevels[(size_t) ch].store (buffer.getRMSLevel (ch, 0, samples));

    dryBuffer.setSize (buffer.getNumChannels(), samples, false, false, true);
    dryBuffer.makeCopyOf (buffer, true);

    const float mix = *parameters.getRawParameterValue ("mix");
    const float decay = *parameters.getRawParameterValue ("decay");
    const float preDelayMs = *parameters.getRawParameterValue ("predelay");
    const float damping = *parameters.getRawParameterValue ("damping");
    const float outputGain = juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("output")->load());

    const float delaySamples = (float) (preDelayMs * 0.001 * currentSampleRate);
    const float feedbackDelaySamples = (float) (0.35 * currentSampleRate);
    const float feedback = std::pow (0.001f, 0.35f / juce::jmax (0.1f, decay));
    const float cutoffHz = 18000.0f * std::pow (1200.0f / 18000.0f, damping);
    const float filterCoefficient = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoffHz
                                                      / (float) currentSampleRate);

    // Apply pre-delay before convolution, then add a controlled feedback tail and damping.
    for (int ch = 0; ch < channels; ++ch)
    {
        preDelayLines[(size_t) ch].setDelay (delaySamples);
        decayLines[(size_t) ch].setDelay (feedbackDelaySamples);
    }

    if (irLoaded.load())
    {
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < samples; ++i)
            {
                const float delayedInput = preDelayLines[(size_t) ch].popSample (0, true);
                preDelayLines[(size_t) ch].pushSample (0, data[i]);
                data[i] = delayedInput;
            }
        }
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        convolution.process (context);
    }
    else
    {
        buffer.clear();
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        const auto* dry = dryBuffer.getReadPointer (ch);
        if (ch < 2)
        {
            auto& state = dampingState[(size_t) ch];
            for (int i = 0; i < samples; ++i)
            {
                float wetSample = irLoaded.load() ? wet[i] : 0.0f;
                const float delayedTail = decayLines[(size_t) ch].popSample (0, true);
                decayLines[(size_t) ch].pushSample (0, wetSample + delayedTail * feedback);
                wetSample += delayedTail * 0.35f;
                state += filterCoefficient * (wetSample - state);
                wet[i] = (dry[i] * (1.0f - mix) + state * mix) * outputGain;
            }
        }
        else
        {
            for (int i = 0; i < samples; ++i)
                wet[i] = dry[i] * (1.0f - mix) * outputGain;
        }
    }
}

bool MixRVerbAudioProcessor::loadImpulseResponse (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    convolution.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::yes,
                                     juce::dsp::Convolution::Trim::yes, 0);
    irLoaded.store (true);
    loadedIRName = file.getFileName();

    // Build a compact display waveform from the actual selected WAV/AIFF audio.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    irPreview.clear();
    if (reader != nullptr && reader->lengthInSamples > 0)
    {
        constexpr int previewPoints = 220;
        juce::AudioBuffer<float> chunk (1, 1);
        const auto total = (int64) reader->lengthInSamples;
        for (int i = 0; i < previewPoints; ++i)
        {
            const int64 position = juce::jlimit ((int64) 0, total - 1,
                (int64) ((double) i * (double) total / (double) previewPoints));
            reader->read (&chunk, 0, 1, position, true, true);
            irPreview.push_back (chunk.getSample (0, 0));
        }
    }
    return true;
}

void MixRVerbAudioProcessor::clearImpulseResponse()
{
    irLoaded.store (false);
    convolution.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        preDelayLines[(size_t) ch].reset();
        decayLines[(size_t) ch].reset();
        dampingState[(size_t) ch] = 0.0f;
    }
    loadedIRName = "No impulse response loaded";
    irPreview.clear();
}

void MixRVerbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MixRVerbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MixRVerbAudioProcessor();
}
juce::AudioProcessorEditor* MixRVerbAudioProcessor::createEditor()
{
    return new MixRVerbAudioProcessorEditor (*this);
}
