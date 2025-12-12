# DeEssR - Transparent Spectral De-Esser VST3 Plugin

A high-quality, maximum transparency FFT-based de-esser plugin for FL Studio and other DAWs.

## Features
- **Spectral (FFT) Processing**: Analyzes audio in the frequency domain for surgical de-essing
- **Maximum Transparency**: Only affects sibilant frequencies, preserving overall audio quality
- **Real-time Visualization**: See the frequency spectrum and gain reduction in action
- **Intuitive Controls**: Easy-to-use knobs and numeric input fields

## Controls
- **Threshold** (-60 to 0 dB): Level above which de-essing activates
- **Frequency** (2-16 kHz): Center frequency for sibilance detection
- **Range** (1-8 kHz): Width of the frequency band to process
- **Reduction** (0-24 dB): Maximum amount of gain reduction
- **Attack** (0.1-50 ms): How quickly de-essing engages
- **Release** (10-500 ms): How quickly de-essing releases
- **Listen Mode**: Solo the sibilance band to hear what's being reduced

---

## Setup Guide for Beginners

### Step 1: Install Required Software

You'll need to install these tools (all free):

#### 1.1 Install CMake
- Download from: https://cmake.org/download/
- Choose "Windows x64 Installer"
- During install, select "Add CMake to system PATH"

#### 1.2 Install Visual Studio Build Tools
You already have Visual Studio! Make sure you have:
- "Desktop development with C++" workload installed
- Open Visual Studio Installer → Modify → Check "Desktop development with C++"

#### 1.3 Download JUCE
- Go to: https://juce.com/get-juce/download
- Download JUCE (it's free for open-source projects)
- Extract to `C:\JUCE` (or remember where you put it)

### Step 2: Configure the Project

Open a **Developer Command Prompt for VS** (search for it in Start menu), then:

```bash
# Navigate to the project folder
cd C:\path\to\DeEssR

# Create a build directory
mkdir build
cd build

# Configure with CMake (adjust JUCE path if needed)
cmake .. -DJUCE_DIR="C:/JUCE/cmake"

# Build the plugin
cmake --build . --config Release
```

### Step 3: Install the Plugin

After building, copy the VST3 file:
- From: `build/DeEssR_artefacts/Release/VST3/DeEssR.vst3`
- To: `C:\Program Files\Common Files\VST3\`

### Step 4: Use in FL Studio

1. Open FL Studio
2. Go to Options → Manage plugins
3. Click "Start scan" to find new plugins
4. Add DeEssR to your mixer channel!

---

## How the De-Esser Works

### The Algorithm (Simplified)

1. **FFT Analysis**: Audio is converted to frequency spectrum using Fast Fourier Transform
2. **Sibilance Detection**: Identifies energy in the "ess" frequency range (typically 4-10 kHz)
3. **Dynamic Gain Calculation**: When sibilance exceeds threshold, calculates reduction amount
4. **Transparent Reduction**: Only reduces the problematic frequencies, leaving everything else untouched
5. **Smooth Transitions**: Attack/release controls ensure natural-sounding reduction

### Why FFT-Based?

Traditional de-essers use broadband compression which can affect the entire signal. Our FFT approach:
- Only touches the exact frequencies causing sibilance
- Preserves the natural character of the voice
- Provides more transparent results
- Allows visual feedback of what's being processed

---

## Project Structure

```
DeEssR/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
└── Source/
    ├── PluginProcessor.h   # Audio processing header
    ├── PluginProcessor.cpp # Audio processing (DSP)
    ├── PluginEditor.h      # GUI header
    ├── PluginEditor.cpp    # GUI implementation
    └── DeEsser.h           # FFT de-essing algorithm
```

## License

MIT License - Free to use and modify!
