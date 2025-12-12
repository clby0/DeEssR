/*
  ==============================================================================

    PluginEditor.cpp

    Implementation of the plugin GUI

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
DeEssRAudioProcessorEditor::DeEssRAudioProcessorEditor(DeEssRAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      spectrumDisplay(p)
{
    // Set plugin window size
    setSize(600, 450);

    // Configure title
    titleLabel.setText("DeEssR", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xFF4ECDC4));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    // Add knobs
    addAndMakeVisible(thresholdKnob);
    addAndMakeVisible(frequencyKnob);
    addAndMakeVisible(rangeKnob);
    addAndMakeVisible(reductionKnob);
    addAndMakeVisible(attackKnob);
    addAndMakeVisible(releaseKnob);

    // Configure listen button
    listenButton.setClickingTogglesState(true);
    listenButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF2C3E50));
    listenButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFFE74C3C));
    listenButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFECF0F1));
    listenButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xFFFFFFFF));
    addAndMakeVisible(listenButton);

    // Add meters
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    addAndMakeVisible(reductionMeter);

    // Add spectrum display
    addAndMakeVisible(spectrumDisplay);

    // Create parameter attachments
    // These connect the GUI controls to the audio processor parameters
    auto& apvts = audioProcessor.getAPVTS();

    thresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "threshold", thresholdKnob.getSlider());

    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "frequency", frequencyKnob.getSlider());

    rangeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "range", rangeKnob.getSlider());

    reductionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "reduction", reductionKnob.getSlider());

    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "attack", attackKnob.getSlider());

    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "release", releaseKnob.getSlider());

    listenAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, "listen", listenButton);

    // Start timer for meter updates
    startTimerHz(30);
}

DeEssRAudioProcessorEditor::~DeEssRAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void DeEssRAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Background gradient
    juce::ColourGradient gradient(
        juce::Colour(0xFF1A1A2E),  // Dark blue-black
        0.0f, 0.0f,
        juce::Colour(0xFF16213E),  // Slightly lighter
        0.0f, static_cast<float>(getHeight()),
        false
    );
    g.setGradientFill(gradient);
    g.fillAll();

    // Decorative elements
    g.setColour(juce::Colour(0x20FFFFFF));

    // Top line
    g.fillRect(20, 50, getWidth() - 40, 1);

    // Section dividers
    g.fillRect(20, 220, getWidth() - 40, 1);
}

void DeEssRAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();

    // Title area
    titleLabel.setBounds(bounds.removeFromTop(50));

    // Main content area
    auto contentBounds = bounds.reduced(20, 10);

    // Spectrum display (top section)
    spectrumDisplay.setBounds(contentBounds.removeFromTop(150));

    contentBounds.removeFromTop(15);  // Spacing

    // Meters on the right
    auto meterArea = contentBounds.removeFromRight(100);
    int meterWidth = 30;
    int meterSpacing = 5;

    auto metersRow = meterArea.withHeight(meterArea.getHeight() - 40);
    inputMeter.setBounds(metersRow.removeFromLeft(meterWidth));
    metersRow.removeFromLeft(meterSpacing);
    reductionMeter.setBounds(metersRow.removeFromLeft(meterWidth));
    metersRow.removeFromLeft(meterSpacing);
    outputMeter.setBounds(metersRow.removeFromLeft(meterWidth));

    contentBounds.removeFromRight(15);  // Spacing

    // Knobs area
    auto knobArea = contentBounds;
    int knobWidth = 85;
    int knobHeight = 100;

    // Top row of knobs
    auto topRow = knobArea.removeFromTop(knobHeight);
    thresholdKnob.setBounds(topRow.removeFromLeft(knobWidth));
    topRow.removeFromLeft(10);
    frequencyKnob.setBounds(topRow.removeFromLeft(knobWidth));
    topRow.removeFromLeft(10);
    rangeKnob.setBounds(topRow.removeFromLeft(knobWidth));
    topRow.removeFromLeft(10);
    reductionKnob.setBounds(topRow.removeFromLeft(knobWidth));

    knobArea.removeFromTop(10);  // Spacing

    // Bottom row
    auto bottomRow = knobArea.removeFromTop(knobHeight);
    attackKnob.setBounds(bottomRow.removeFromLeft(knobWidth));
    bottomRow.removeFromLeft(10);
    releaseKnob.setBounds(bottomRow.removeFromLeft(knobWidth));
    bottomRow.removeFromLeft(20);

    // Listen button
    listenButton.setBounds(bottomRow.removeFromLeft(100).withHeight(40).withY(bottomRow.getY() + 30));
}

void DeEssRAudioProcessorEditor::timerCallback()
{
    // Update meters with current values from the processor
    inputMeter.setLevel(audioProcessor.getInputLevel());
    outputMeter.setLevel(audioProcessor.getOutputLevel());
    reductionMeter.setLevel(audioProcessor.getGainReduction());
}
