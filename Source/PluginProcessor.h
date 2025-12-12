/*
  ==============================================================================

    PluginProcessor.h

    This is the main audio processor class for the DeEssR plugin.

    Think of this as the "brain" of the plugin - it handles:
    - Audio processing (calling our de-esser algorithm)
    - Parameter management (saving/loading settings)
    - Communication between the DAW and our code

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DeEsser.h"

/**
 * DeEssRAudioProcessor
 *
 * The main audio processor class. JUCE uses this to:
 * - Process audio blocks from the DAW
 * - Manage plugin parameters
 * - Save/load plugin state
 */
class DeEssRAudioProcessor : public juce::AudioProcessor,
                              public juce::AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    DeEssRAudioProcessor();
    ~DeEssRAudioProcessor() override;

    //==============================================================================
    // Audio Processing Methods
    // These are called by the DAW/host

    /**
     * Called before playback starts
     * Use this to prepare for audio processing
     */
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;

    /**
     * Called when playback stops
     * Use this to free resources
     */
    void releaseResources() override;

    /**
     * Check if a particular bus layout is supported
     * We support mono and stereo
     */
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    /**
     * The main audio processing callback
     * This is called continuously during playback with blocks of audio
     */
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    // GUI Methods

    /**
     * Create the plugin editor (GUI window)
     */
    juce::AudioProcessorEditor* createEditor() override;

    /**
     * Does this plugin have a GUI?
     */
    bool hasEditor() const override { return true; }

    //==============================================================================
    // Plugin Information

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    // Program/Preset Methods (not used in this plugin)

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    //==============================================================================
    // State Management
    // Used to save/load plugin settings with your DAW project

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    // Parameter Management

    /**
     * Get the parameter tree state
     * This manages all our plugin parameters
     */
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    /**
     * Called when a parameter changes
     */
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    //==============================================================================
    // Metering (for GUI display)

    float getGainReduction() const { return gainReductionMeter.load(); }
    float getSibilanceLevel() const { return sibilanceMeter.load(); }
    float getInputLevel() const { return inputLevelMeter.load(); }
    float getOutputLevel() const { return outputLevelMeter.load(); }

    // Get spectrum data for visualization
    const SpectralDeEsser& getDeEsser() const { return deEsserL; }

private:
    //==============================================================================
    // Create the parameter layout
    // This defines all the knobs/sliders the user can adjust
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //==============================================================================
    // De-Esser instances (one per channel for stereo)
    SpectralDeEsser deEsserL;
    SpectralDeEsser deEsserR;

    // Parameter tree state
    juce::AudioProcessorValueTreeState apvts;

    // Atomic meters for thread-safe GUI updates
    std::atomic<float> gainReductionMeter { 0.0f };
    std::atomic<float> sibilanceMeter { 0.0f };
    std::atomic<float> inputLevelMeter { 0.0f };
    std::atomic<float> outputLevelMeter { 0.0f };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeEssRAudioProcessor)
};
