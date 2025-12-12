/*
  ==============================================================================

    PluginEditor.h

    The graphical user interface for DeEssR

    This file defines the visual appearance and interactive controls
    that you'll see when you open the plugin in FL Studio.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
 * Custom rotary knob with value display
 *
 * A nice-looking knob that shows its current value
 */
class DeEssRKnob : public juce::Component
{
public:
    DeEssRKnob(const juce::String& labelText)
    {
        // Configure the slider (knob)
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFF4ECDC4));
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xFF2C3E50));
        slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xFFFFFFFF));
        addAndMakeVisible(slider);

        // Configure the label
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xFFECF0F1));
        label.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(label);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();
        label.setBounds(bounds.removeFromTop(20));
        slider.setBounds(bounds);
    }

    juce::Slider& getSlider() { return slider; }

private:
    juce::Slider slider;
    juce::Label label;
};

//==============================================================================
/**
 * Level meter component
 *
 * Displays audio levels or gain reduction
 */
class LevelMeter : public juce::Component, public juce::Timer
{
public:
    LevelMeter(const juce::String& labelText, bool isReductionMeter = false)
        : reduction(isReductionMeter)
    {
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xFFECF0F1));
        label.setFont(juce::Font(12.0f));
        addAndMakeVisible(label);

        startTimerHz(30);  // Update at 30 FPS
    }

    void setLevel(float newLevel) { level = newLevel; }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced(2);
        bounds.removeFromTop(18);

        // Background
        g.setColour(juce::Colour(0xFF1A1A2E));
        g.fillRoundedRectangle(bounds.toFloat(), 3.0f);

        // Calculate meter height
        float normalizedLevel = reduction ?
            juce::jlimit(0.0f, 1.0f, level / 24.0f) :  // 0-24 dB for reduction
            juce::jlimit(0.0f, 1.0f, level);           // 0-1 for levels

        int meterHeight = static_cast<int>(bounds.getHeight() * normalizedLevel);

        // Meter fill
        juce::Rectangle<int> meterBounds;
        if (reduction)
        {
            // Reduction meter fills from top
            meterBounds = bounds.withHeight(meterHeight);
            g.setColour(juce::Colour(0xFFE74C3C));  // Red for reduction
        }
        else
        {
            // Level meter fills from bottom
            meterBounds = bounds.withTop(bounds.getBottom() - meterHeight);
            g.setColour(juce::Colour(0xFF2ECC71));  // Green for level
        }
        g.fillRoundedRectangle(meterBounds.toFloat(), 3.0f);

        // Border
        g.setColour(juce::Colour(0xFF4ECDC4));
        g.drawRoundedRectangle(bounds.toFloat(), 3.0f, 1.0f);
    }

    void resized() override
    {
        label.setBounds(getLocalBounds().removeFromTop(18));
    }

    void timerCallback() override { repaint(); }

private:
    juce::Label label;
    float level = 0.0f;
    bool reduction;
};

//==============================================================================
/**
 * Spectrum display component
 *
 * Shows the frequency spectrum and gain reduction curve
 */
class SpectrumDisplay : public juce::Component, public juce::Timer
{
public:
    SpectrumDisplay(DeEssRAudioProcessor& p) : processor(p)
    {
        startTimerHz(30);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().reduced(2);

        // Background
        g.setColour(juce::Colour(0xFF1A1A2E));
        g.fillRoundedRectangle(bounds.toFloat(), 5.0f);

        // Draw grid lines
        g.setColour(juce::Colour(0x30FFFFFF));
        for (int i = 1; i < 4; ++i)
        {
            int y = bounds.getY() + bounds.getHeight() * i / 4;
            g.drawHorizontalLine(y, static_cast<float>(bounds.getX()), static_cast<float>(bounds.getRight()));
        }

        // Frequency markers
        g.setFont(10.0f);
        g.setColour(juce::Colour(0x80FFFFFF));
        drawFrequencyMarker(g, bounds, 100.0f, "100");
        drawFrequencyMarker(g, bounds, 1000.0f, "1k");
        drawFrequencyMarker(g, bounds, 5000.0f, "5k");
        drawFrequencyMarker(g, bounds, 10000.0f, "10k");
        drawFrequencyMarker(g, bounds, 20000.0f, "20k");

        // Get spectrum data
        const auto& deEsser = processor.getDeEsser();
        const auto& magnitudes = deEsser.getMagnitudes();
        const auto& gainReduction = deEsser.getGainReduction();

        if (magnitudes.empty()) return;

        // Draw spectrum
        juce::Path spectrumPath;
        bool pathStarted = false;

        float binFreq = static_cast<float>(deEsser.getBinFrequency());
        int numBins = static_cast<int>(magnitudes.size());

        for (int i = 1; i < numBins; ++i)
        {
            float freq = i * binFreq;
            if (freq < 20.0f || freq > 20000.0f) continue;

            float x = frequencyToX(freq, bounds);
            float mag = magnitudes[i];
            float db = 20.0f * std::log10(std::max(0.0001f, mag));
            float normalizedDb = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            float y = bounds.getBottom() - normalizedDb * bounds.getHeight();

            if (!pathStarted)
            {
                spectrumPath.startNewSubPath(x, y);
                pathStarted = true;
            }
            else
            {
                spectrumPath.lineTo(x, y);
            }
        }

        g.setColour(juce::Colour(0xFF4ECDC4));
        g.strokePath(spectrumPath, juce::PathStrokeType(1.5f));

        // Draw gain reduction overlay
        juce::Path reductionPath;
        pathStarted = false;

        for (int i = 1; i < numBins && i < static_cast<int>(gainReduction.size()); ++i)
        {
            float freq = i * binFreq;
            if (freq < 20.0f || freq > 20000.0f) continue;

            float x = frequencyToX(freq, bounds);
            float gr = gainReduction[i];
            float reductionDb = -20.0f * std::log10(std::max(0.001f, gr));
            float normalizedGr = juce::jlimit(0.0f, 1.0f, reductionDb / 24.0f);
            float y = bounds.getY() + normalizedGr * bounds.getHeight() * 0.5f;

            if (!pathStarted)
            {
                reductionPath.startNewSubPath(x, y);
                pathStarted = true;
            }
            else
            {
                reductionPath.lineTo(x, y);
            }
        }

        g.setColour(juce::Colour(0x80E74C3C));
        g.strokePath(reductionPath, juce::PathStrokeType(2.0f));

        // Border
        g.setColour(juce::Colour(0xFF4ECDC4));
        g.drawRoundedRectangle(bounds.toFloat(), 5.0f, 1.0f);
    }

    void timerCallback() override { repaint(); }

private:
    DeEssRAudioProcessor& processor;

    float frequencyToX(float freq, const juce::Rectangle<int>& bounds)
    {
        // Logarithmic frequency scale (20 Hz to 20 kHz)
        float normalizedFreq = (std::log10(freq) - std::log10(20.0f)) /
                               (std::log10(20000.0f) - std::log10(20.0f));
        return bounds.getX() + normalizedFreq * bounds.getWidth();
    }

    void drawFrequencyMarker(juce::Graphics& g, const juce::Rectangle<int>& bounds,
                              float freq, const juce::String& text)
    {
        float x = frequencyToX(freq, bounds);
        g.drawVerticalLine(static_cast<int>(x), static_cast<float>(bounds.getY()),
                          static_cast<float>(bounds.getBottom()));
        g.drawText(text, static_cast<int>(x) - 15, bounds.getBottom() - 15, 30, 12,
                  juce::Justification::centred);
    }
};

//==============================================================================
/**
 * DeEssRAudioProcessorEditor
 *
 * The main GUI window for the plugin
 */
class DeEssRAudioProcessorEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    DeEssRAudioProcessorEditor(DeEssRAudioProcessor&);
    ~DeEssRAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    DeEssRAudioProcessor& audioProcessor;

    // Title
    juce::Label titleLabel;

    // Knobs
    DeEssRKnob thresholdKnob { "THRESHOLD" };
    DeEssRKnob frequencyKnob { "FREQUENCY" };
    DeEssRKnob rangeKnob { "RANGE" };
    DeEssRKnob reductionKnob { "REDUCTION" };
    DeEssRKnob attackKnob { "ATTACK" };
    DeEssRKnob releaseKnob { "RELEASE" };

    // Listen button
    juce::TextButton listenButton { "LISTEN" };

    // Meters
    LevelMeter inputMeter { "IN", false };
    LevelMeter outputMeter { "OUT", false };
    LevelMeter reductionMeter { "GR", true };

    // Spectrum display
    SpectrumDisplay spectrumDisplay;

    // Parameter attachments (connect GUI to audio parameters)
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rangeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reductionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> listenAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeEssRAudioProcessorEditor)
};
