/*
  ==============================================================================

    DeEsser.h

    FFT-based De-Essing Algorithm

    This is the core DSP (Digital Signal Processing) code that does the actual
    de-essing. It uses FFT (Fast Fourier Transform) to analyze audio in the
    frequency domain and selectively reduce sibilant frequencies.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <algorithm>

/**
 * SpectralDeEsser
 *
 * A high-quality, transparent de-esser that works in the frequency domain.
 *
 * How it works:
 * 1. Audio comes in as time-domain samples (the waveform you see in your DAW)
 * 2. FFT converts it to frequency-domain (shows energy at each frequency)
 * 3. We analyze the sibilant frequency range (typically 4-10 kHz)
 * 4. If energy in that range exceeds threshold, we reduce those frequencies
 * 5. Inverse FFT converts back to time-domain
 * 6. Overlap-add ensures smooth, artifact-free output
 */
class SpectralDeEsser
{
public:
    SpectralDeEsser()
        : fft(fftOrder),                    // FFT processor
          window(fftSize),                   // Analysis window
          fftBuffer(fftSize * 2),           // Buffer for FFT (real + imaginary)
          magnitudes(fftSize / 2 + 1),      // Magnitude spectrum
          phases(fftSize / 2 + 1),          // Phase spectrum
          gainReduction(fftSize / 2 + 1, 1.0f),  // Gain reduction per bin
          inputFifo(fftSize),               // Input sample buffer
          outputFifo(fftSize * 2),          // Output sample buffer
          currentGainReduction(0.0f),       // For metering
          sibilanceLevel(0.0f)              // For metering
    {
        // Initialize Hann window for smooth analysis
        // The window prevents spectral leakage (artifacts from FFT)
        for (int i = 0; i < fftSize; ++i)
        {
            window[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (fftSize - 1)));
        }

        // Clear buffers
        std::fill(inputFifo.begin(), inputFifo.end(), 0.0f);
        std::fill(outputFifo.begin(), outputFifo.end(), 0.0f);
        fifoIndex = 0;
    }

    /**
     * Prepare the de-esser for playback
     * Called when the plugin starts or settings change
     */
    void prepare(double newSampleRate)
    {
        sampleRate = newSampleRate;

        // Reset state
        fifoIndex = 0;
        std::fill(inputFifo.begin(), inputFifo.end(), 0.0f);
        std::fill(outputFifo.begin(), outputFifo.end(), 0.0f);
        std::fill(gainReduction.begin(), gainReduction.end(), 1.0f);

        // Calculate frequency resolution
        // Each FFT bin represents sampleRate/fftSize Hz
        binFrequency = sampleRate / static_cast<double>(fftSize);

        // Initialize envelope followers for smooth gain changes
        currentGainReduction = 0.0f;
        sibilanceLevel = 0.0f;
    }

    /**
     * Process a single audio sample
     *
     * We use overlap-add processing:
     * - Collect samples into a buffer
     * - When buffer is full, process with FFT
     * - Overlap output with previous frame for smooth transitions
     */
    float processSample(float inputSample)
    {
        // Add input to FIFO
        inputFifo[fifoIndex] = inputSample;

        // Get output from FIFO (with latency compensation)
        float outputSample = outputFifo[fifoIndex];
        outputFifo[fifoIndex] = 0.0f;  // Clear for next overlap-add

        fifoIndex++;

        // When we've collected enough samples, process a frame
        if (fifoIndex >= hopSize)
        {
            processFrame();
            fifoIndex = 0;

            // Shift input FIFO (keep overlap)
            std::rotate(inputFifo.begin(), inputFifo.begin() + hopSize, inputFifo.end());
        }

        return outputSample;
    }

    /**
     * Set de-esser parameters
     * All parameters are normalized 0-1 for easy GUI integration
     */
    void setThreshold(float thresholdDb)
    {
        // Convert dB to linear amplitude
        threshold = std::pow(10.0f, thresholdDb / 20.0f);
    }

    void setCenterFrequency(float freqHz)
    {
        centerFrequency = juce::jlimit(2000.0f, 16000.0f, freqHz);
        updateFrequencyBins();
    }

    void setFrequencyRange(float rangeHz)
    {
        frequencyRange = juce::jlimit(500.0f, 8000.0f, rangeHz);
        updateFrequencyBins();
    }

    void setReduction(float reductionDb)
    {
        maxReduction = std::pow(10.0f, -reductionDb / 20.0f);
    }

    void setAttack(float attackMs)
    {
        // Convert ms to coefficient for exponential smoothing
        float attackSamples = (attackMs / 1000.0f) * static_cast<float>(sampleRate);
        attackCoef = std::exp(-1.0f / std::max(1.0f, attackSamples));
    }

    void setRelease(float releaseMs)
    {
        float releaseSamples = (releaseMs / 1000.0f) * static_cast<float>(sampleRate);
        releaseCoef = std::exp(-1.0f / std::max(1.0f, releaseSamples));
    }

    void setListenMode(bool enabled)
    {
        listenMode = enabled;
    }

    // Getters for metering
    float getCurrentGainReduction() const { return currentGainReduction; }
    float getSibilanceLevel() const { return sibilanceLevel; }

    // Get the magnitude spectrum for visualization
    const std::vector<float>& getMagnitudes() const { return magnitudes; }
    const std::vector<float>& getGainReduction() const { return gainReduction; }

    int getFFTSize() const { return fftSize; }
    double getBinFrequency() const { return binFrequency; }

private:
    // FFT parameters
    static constexpr int fftOrder = 11;                    // 2^11 = 2048 samples
    static constexpr int fftSize = 1 << fftOrder;          // 2048 samples
    static constexpr int hopSize = fftSize / 4;            // 75% overlap for quality

    // JUCE FFT processor
    juce::dsp::FFT fft;

    // Buffers
    std::vector<float> window;          // Hann window
    std::vector<float> fftBuffer;       // FFT working buffer
    std::vector<float> magnitudes;      // Magnitude spectrum
    std::vector<float> phases;          // Phase spectrum
    std::vector<float> gainReduction;   // Gain per frequency bin
    std::vector<float> inputFifo;       // Input sample buffer
    std::vector<float> outputFifo;      // Output overlap-add buffer

    int fifoIndex = 0;
    double sampleRate = 44100.0;
    double binFrequency = 44100.0 / fftSize;

    // De-esser parameters
    float threshold = 0.1f;             // Linear threshold
    float centerFrequency = 6000.0f;    // Hz
    float frequencyRange = 4000.0f;     // Hz
    float maxReduction = 0.25f;         // Linear (12dB)
    float attackCoef = 0.9f;            // Smoothing coefficient
    float releaseCoef = 0.995f;         // Smoothing coefficient
    bool listenMode = false;            // Solo sibilance band

    // Frequency bin range for processing
    int lowBin = 0;
    int highBin = 0;

    // Metering
    float currentGainReduction = 0.0f;
    float sibilanceLevel = 0.0f;
    float smoothedGain = 1.0f;

    /**
     * Update which FFT bins to process based on frequency settings
     */
    void updateFrequencyBins()
    {
        float lowFreq = centerFrequency - frequencyRange / 2.0f;
        float highFreq = centerFrequency + frequencyRange / 2.0f;

        lowBin = static_cast<int>(std::max(1.0f, lowFreq / static_cast<float>(binFrequency)));
        highBin = static_cast<int>(std::min(static_cast<float>(fftSize / 2), highFreq / static_cast<float>(binFrequency)));
    }

    /**
     * Process one FFT frame
     * This is where the magic happens!
     */
    void processFrame()
    {
        // Step 1: Apply window and prepare for FFT
        for (int i = 0; i < fftSize; ++i)
        {
            // Get sample with wraparound
            int idx = (fifoIndex + i) % fftSize;
            fftBuffer[i] = inputFifo[idx] * window[i];
        }

        // Zero the imaginary part
        for (int i = fftSize; i < fftSize * 2; ++i)
        {
            fftBuffer[i] = 0.0f;
        }

        // Step 2: Perform FFT (time domain → frequency domain)
        fft.performRealOnlyForwardTransform(fftBuffer.data(), true);

        // Step 3: Convert to magnitude and phase
        float sibilanceEnergy = 0.0f;

        for (int i = 0; i <= fftSize / 2; ++i)
        {
            float real = fftBuffer[i * 2];
            float imag = fftBuffer[i * 2 + 1];

            magnitudes[i] = std::sqrt(real * real + imag * imag);
            phases[i] = std::atan2(imag, real);

            // Accumulate energy in sibilance band
            if (i >= lowBin && i <= highBin)
            {
                sibilanceEnergy += magnitudes[i] * magnitudes[i];
            }
        }

        // Step 4: Calculate sibilance level (RMS in the band)
        float numBins = static_cast<float>(std::max(1, highBin - lowBin + 1));
        float rmsLevel = std::sqrt(sibilanceEnergy / numBins);

        // Smooth the sibilance level for display
        sibilanceLevel = sibilanceLevel * 0.9f + rmsLevel * 0.1f;

        // Step 5: Calculate gain reduction
        float targetGain = 1.0f;

        if (rmsLevel > threshold)
        {
            // How much over threshold (in linear terms)
            float overThreshold = rmsLevel / threshold;

            // Soft-knee compression calculation
            // This creates smooth, musical gain reduction
            float reductionAmount = 1.0f - (1.0f - maxReduction) * std::tanh(overThreshold - 1.0f);
            targetGain = std::max(maxReduction, reductionAmount);
        }

        // Step 6: Smooth gain changes (attack/release)
        if (targetGain < smoothedGain)
        {
            // Attacking (reducing gain)
            smoothedGain = attackCoef * smoothedGain + (1.0f - attackCoef) * targetGain;
        }
        else
        {
            // Releasing (restoring gain)
            smoothedGain = releaseCoef * smoothedGain + (1.0f - releaseCoef) * targetGain;
        }

        // Update metering (convert to positive dB value)
        currentGainReduction = -20.0f * std::log10(std::max(0.001f, smoothedGain));

        // Step 7: Apply frequency-selective gain reduction
        for (int i = 0; i <= fftSize / 2; ++i)
        {
            float binGain = 1.0f;

            if (i >= lowBin && i <= highBin)
            {
                // Inside sibilance band - apply reduction with smooth rolloff at edges
                float normalizedPos = static_cast<float>(i - lowBin) / std::max(1.0f, static_cast<float>(highBin - lowBin));

                // Bell-shaped curve - strongest reduction in center
                float bellShape = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * normalizedPos));

                // Blend between full reduction and unity gain based on bell shape
                binGain = 1.0f - (1.0f - smoothedGain) * bellShape;

                // Store for visualization
                gainReduction[i] = binGain;

                if (listenMode)
                {
                    // In listen mode, ONLY output the sibilance band (inverted)
                    binGain = 1.0f - binGain;  // Invert so we hear what's being removed
                }
            }
            else
            {
                gainReduction[i] = 1.0f;

                if (listenMode)
                {
                    // In listen mode, mute everything outside sibilance band
                    binGain = 0.0f;
                }
            }

            // Apply gain to complex spectrum
            fftBuffer[i * 2] = magnitudes[i] * binGain * std::cos(phases[i]);
            fftBuffer[i * 2 + 1] = magnitudes[i] * binGain * std::sin(phases[i]);
        }

        // Step 8: Inverse FFT (frequency domain → time domain)
        fft.performRealOnlyInverseTransform(fftBuffer.data());

        // Step 9: Overlap-add to output
        // This is crucial for artifact-free reconstruction
        float windowSum = 0.0f;
        for (int i = 0; i < fftSize; ++i)
        {
            windowSum += window[i] * window[i];
        }
        float normalization = hopSize / windowSum;  // Normalize for overlap-add

        for (int i = 0; i < fftSize; ++i)
        {
            int outIdx = (fifoIndex + i) % (fftSize * 2);
            outputFifo[outIdx] += fftBuffer[i] * window[i] * normalization;
        }
    }
};
