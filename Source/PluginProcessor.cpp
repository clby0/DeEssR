/*
  ==============================================================================

    PluginProcessor.cpp

    Implementation of the main audio processor

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Constructor
DeEssRAudioProcessor::DeEssRAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    // Register as listener for all parameters
    apvts.addParameterListener("threshold", this);
    apvts.addParameterListener("frequency", this);
    apvts.addParameterListener("range", this);
    apvts.addParameterListener("reduction", this);
    apvts.addParameterListener("attack", this);
    apvts.addParameterListener("release", this);
    apvts.addParameterListener("listen", this);
}

DeEssRAudioProcessor::~DeEssRAudioProcessor()
{
    // Unregister parameter listeners
    apvts.removeParameterListener("threshold", this);
    apvts.removeParameterListener("frequency", this);
    apvts.removeParameterListener("range", this);
    apvts.removeParameterListener("reduction", this);
    apvts.removeParameterListener("attack", this);
    apvts.removeParameterListener("release", this);
    apvts.removeParameterListener("listen", this);
}

//==============================================================================
// Create all plugin parameters
juce::AudioProcessorValueTreeState::ParameterLayout DeEssRAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Threshold: When sibilance exceeds this level, de-essing activates
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("threshold", 1),   // Parameter ID
        "Threshold",                          // Display name
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),  // Range: -60 to 0 dB
        -20.0f,                               // Default value
        juce::String(),                       // Label
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 1) + " dB"; },  // Value to string
        [](const juce::String& text) { return text.getFloatValue(); }     // String to value
    ));

    // Center Frequency: Where to focus de-essing (sibilance typically 4-10 kHz)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("frequency", 1),
        "Frequency",
        juce::NormalisableRange<float>(2000.0f, 16000.0f, 1.0f, 0.5f),  // Skewed for easier control
        6000.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) {
            if (value >= 1000.0f)
                return juce::String(value / 1000.0f, 1) + " kHz";
            else
                return juce::String(static_cast<int>(value)) + " Hz";
        },
        [](const juce::String& text) { return text.getFloatValue() * (text.contains("k") ? 1000.0f : 1.0f); }
    ));

    // Frequency Range: How wide the de-essing band is
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("range", 1),
        "Range",
        juce::NormalisableRange<float>(500.0f, 8000.0f, 1.0f, 0.5f),
        4000.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value / 1000.0f, 1) + " kHz"; },
        [](const juce::String& text) { return text.getFloatValue() * 1000.0f; }
    ));

    // Max Reduction: Maximum gain reduction applied
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("reduction", 1),
        "Reduction",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.1f),
        12.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 1) + " dB"; },
        [](const juce::String& text) { return text.getFloatValue(); }
    ));

    // Attack: How quickly de-essing engages
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("attack", 1),
        "Attack",
        juce::NormalisableRange<float>(0.1f, 50.0f, 0.1f, 0.5f),
        1.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 1) + " ms"; },
        [](const juce::String& text) { return text.getFloatValue(); }
    ));

    // Release: How quickly de-essing releases
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("release", 1),
        "Release",
        juce::NormalisableRange<float>(10.0f, 500.0f, 1.0f, 0.5f),
        100.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value)) + " ms"; },
        [](const juce::String& text) { return text.getFloatValue(); }
    ));

    // Listen Mode: Solo the sibilance band to hear what's being removed
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("listen", 1),
        "Listen",
        false
    ));

    return { params.begin(), params.end() };
}

//==============================================================================
// Called when a parameter value changes
void DeEssRAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    // Update both de-esser instances with new parameter
    if (parameterID == "threshold")
    {
        deEsserL.setThreshold(newValue);
        deEsserR.setThreshold(newValue);
    }
    else if (parameterID == "frequency")
    {
        deEsserL.setCenterFrequency(newValue);
        deEsserR.setCenterFrequency(newValue);
    }
    else if (parameterID == "range")
    {
        deEsserL.setFrequencyRange(newValue);
        deEsserR.setFrequencyRange(newValue);
    }
    else if (parameterID == "reduction")
    {
        deEsserL.setReduction(newValue);
        deEsserR.setReduction(newValue);
    }
    else if (parameterID == "attack")
    {
        deEsserL.setAttack(newValue);
        deEsserR.setAttack(newValue);
    }
    else if (parameterID == "release")
    {
        deEsserL.setRelease(newValue);
        deEsserR.setRelease(newValue);
    }
    else if (parameterID == "listen")
    {
        deEsserL.setListenMode(newValue > 0.5f);
        deEsserR.setListenMode(newValue > 0.5f);
    }
}

//==============================================================================
// Prepare for playback
void DeEssRAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    // Initialize de-essers with sample rate
    deEsserL.prepare(sampleRate);
    deEsserR.prepare(sampleRate);

    // Apply current parameter values
    deEsserL.setThreshold(*apvts.getRawParameterValue("threshold"));
    deEsserR.setThreshold(*apvts.getRawParameterValue("threshold"));

    deEsserL.setCenterFrequency(*apvts.getRawParameterValue("frequency"));
    deEsserR.setCenterFrequency(*apvts.getRawParameterValue("frequency"));

    deEsserL.setFrequencyRange(*apvts.getRawParameterValue("range"));
    deEsserR.setFrequencyRange(*apvts.getRawParameterValue("range"));

    deEsserL.setReduction(*apvts.getRawParameterValue("reduction"));
    deEsserR.setReduction(*apvts.getRawParameterValue("reduction"));

    deEsserL.setAttack(*apvts.getRawParameterValue("attack"));
    deEsserR.setAttack(*apvts.getRawParameterValue("attack"));

    deEsserL.setRelease(*apvts.getRawParameterValue("release"));
    deEsserR.setRelease(*apvts.getRawParameterValue("release"));

    bool listen = *apvts.getRawParameterValue("listen") > 0.5f;
    deEsserL.setListenMode(listen);
    deEsserR.setListenMode(listen);
}

void DeEssRAudioProcessor::releaseResources()
{
    // Nothing to release in this plugin
}

//==============================================================================
// Check if bus layout is supported
bool DeEssRAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Support mono or stereo
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // Input must match output
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

//==============================================================================
// Main audio processing callback
void DeEssRAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;  // Prevent denormal number slowdowns

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    auto numSamples = buffer.getNumSamples();

    // Clear unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // Calculate input level for metering
    float inputRMS = 0.0f;
    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        inputRMS += buffer.getRMSLevel(channel, 0, numSamples);
    }
    inputRMS /= static_cast<float>(std::max(1, totalNumInputChannels));
    inputLevelMeter.store(inputRMS);

    // Process audio
    if (totalNumInputChannels >= 1)
    {
        // Process left/mono channel
        float* channelData = buffer.getWritePointer(0);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            channelData[sample] = deEsserL.processSample(channelData[sample]);
        }
    }

    if (totalNumInputChannels >= 2)
    {
        // Process right channel
        float* channelData = buffer.getWritePointer(1);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            channelData[sample] = deEsserR.processSample(channelData[sample]);
        }
    }

    // Calculate output level for metering
    float outputRMS = 0.0f;
    for (int channel = 0; channel < totalNumOutputChannels; ++channel)
    {
        outputRMS += buffer.getRMSLevel(channel, 0, numSamples);
    }
    outputRMS /= static_cast<float>(std::max(1, totalNumOutputChannels));
    outputLevelMeter.store(outputRMS);

    // Update gain reduction meter (use left channel)
    gainReductionMeter.store(deEsserL.getCurrentGainReduction());
    sibilanceMeter.store(deEsserL.getSibilanceLevel());
}

//==============================================================================
// Create the GUI editor
juce::AudioProcessorEditor* DeEssRAudioProcessor::createEditor()
{
    return new DeEssRAudioProcessorEditor(*this);
}

//==============================================================================
// Save plugin state
void DeEssRAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Save parameter values to XML
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

// Load plugin state
void DeEssRAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // Load parameter values from XML
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr)
    {
        if (xmlState->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
        }
    }
}

//==============================================================================
// This creates the plugin instance - required by JUCE
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DeEssRAudioProcessor();
}
