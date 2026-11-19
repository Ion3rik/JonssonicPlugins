#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

HexaAmpAudioProcessor::HexaAmpAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::mono(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameterManager(HexaAmpParams().createParams(), *this) {
    // Register callbacks for parameter changes
    using ID = HexaAmpParams::ID;

    parameterManager.on(ID::AmpMode, [this](float value, bool) { bassMode = value >= 0.5f; });

    parameterManager.on(ID::Drive, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setDrive(value, skipSmoothing);
    });

    parameterManager.on(ID::Bite, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setBite(value, skipSmoothing);
    });

    parameterManager.on(ID::Squish, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setSquish(value, skipSmoothing);
    });

    parameterManager.on(ID::Level, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setLevel(value, skipSmoothing);
    });

    parameterManager.on(ID::Color, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setColor(value, skipSmoothing);
    });

    parameterManager.on(ID::Tilt, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setTilt(value, skipSmoothing);
    });
    parameterManager.on(ID::TiltFrequency, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setTiltFrequency(value, skipSmoothing);
    });
    parameterManager.on(ID::PreAmpCompressorAttack, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPreAmpCompressorAttack(value, skipSmoothing);
    });
    parameterManager.on(ID::PreAmpCompressorRelease, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPreAmpCompressorRelease(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpCompressorAttack, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpCompressorAttack(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpCompressorRelease, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpCompressorRelease(value, skipSmoothing);
    });
    parameterManager.on(ID::MidBoostFrequency, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setMidBoostFrequency(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpShape, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpShape(value, skipSmoothing);
    });
    parameterManager.on(ID::PreAmpCompressorThresholdMin, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPreAmpCompressorThresholdMin(value, skipSmoothing);
    });
    parameterManager.on(ID::PreAmpCompressorThresholdMax, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPreAmpCompressorThresholdMax(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpCompressorThresholdMin, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpCompressorThresholdMin(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpCompressorThresholdMax, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpCompressorThresholdMax(value, skipSmoothing);
    });
    parameterManager.on(ID::PreAmpMakeup, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPreAmpMakeup(value, skipSmoothing);
    });
    parameterManager.on(ID::PowerAmpMakeup, [this](float value, bool skipSmoothing) {
        if (effectPrepared)
            hexaGuitar.setPowerAmpMakeup(value, skipSmoothing);
    });

    const auto bindBass = [this](ID id, auto setter) {
        parameterManager.on(id, [this, setter](float value, bool skipSmoothing) {
            if (effectPrepared)
                setter(hexaBass, value, skipSmoothing);
        });
    };
    bindBass(ID::BassDrive, [](auto& dsp, float value, bool skip) { dsp.setDrive(value, skip); });
    bindBass(ID::BassBite, [](auto& dsp, float value, bool skip) { dsp.setBite(value, skip); });
    bindBass(ID::BassSquish, [](auto& dsp, float value, bool skip) { dsp.setSquish(value, skip); });
    bindBass(ID::BassLevel, [](auto& dsp, float value, bool skip) { dsp.setLevel(value, skip); });
    bindBass(ID::BassColor, [](auto& dsp, float value, bool skip) { dsp.setColor(value, skip); });
    bindBass(ID::BassTilt, [](auto& dsp, float value, bool skip) { dsp.setTilt(value, skip); });
    bindBass(ID::BassTiltFrequency, [](auto& dsp, float value, bool skip) { dsp.setTiltFrequency(value, skip); });
    bindBass(ID::BassPreAmpCompressorAttack,
             [](auto& dsp, float value, bool skip) { dsp.setPreAmpCompressorAttack(value, skip); });
    bindBass(ID::BassPreAmpCompressorRelease,
             [](auto& dsp, float value, bool skip) { dsp.setPreAmpCompressorRelease(value, skip); });
    bindBass(ID::BassPowerAmpCompressorAttack,
             [](auto& dsp, float value, bool skip) { dsp.setPowerAmpCompressorAttack(value, skip); });
    bindBass(ID::BassPowerAmpCompressorRelease,
             [](auto& dsp, float value, bool skip) { dsp.setPowerAmpCompressorRelease(value, skip); });
    bindBass(ID::BassMidBoostFrequency,
             [](auto& dsp, float value, bool skip) { dsp.setMidBoostFrequency(value, skip); });
    bindBass(ID::BassPowerAmpShape,
             [](auto& dsp, float value, bool skip) { dsp.setPowerAmpShape(value, skip); });
    bindBass(ID::BassPreAmpCompressorThresholdMin,
             [](auto& dsp, float value, bool skip) { dsp.setPreAmpCompressorThresholdMin(value, skip); });
    bindBass(ID::BassPreAmpCompressorThresholdMax,
             [](auto& dsp, float value, bool skip) { dsp.setPreAmpCompressorThresholdMax(value, skip); });
    bindBass(ID::BassPowerAmpCompressorThresholdMin,
             [](auto& dsp, float value, bool skip) { dsp.setPowerAmpCompressorThresholdMin(value, skip); });
    bindBass(ID::BassPowerAmpCompressorThresholdMax,
             [](auto& dsp, float value, bool skip) { dsp.setPowerAmpCompressorThresholdMax(value, skip); });
    bindBass(ID::BassPreAmpMakeup, [](auto& dsp, float value, bool skip) { dsp.setPreAmpMakeup(value, skip); });
    bindBass(ID::BassPowerAmpMakeup, [](auto& dsp, float value, bool skip) { dsp.setPowerAmpMakeup(value, skip); });
}

HexaAmpAudioProcessor::~HexaAmpAudioProcessor() {}

bool HexaAmpAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    if (layouts.inputBuses.size() != 1 || layouts.outputBuses.size() != 1)
        return false;

    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::mono() &&
           (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono() ||
            layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}

void HexaAmpAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    effectPrepared = false;
    // Prepare all DSP objects and buffers here
    hexaGuitar.prepare(static_cast<size_t>(samplesPerBlock), static_cast<float>(sampleRate));
    hexaBass.prepare(static_cast<size_t>(samplesPerBlock), static_cast<float>(sampleRate));

    // Set latency
    auto latencyGuitar = hexaGuitar.getLatencySamples();
    auto latencyBass = hexaBass.getLatencySamples();
    assert(latencyGuitar == latencyBass);
    setLatencySamples(static_cast<int>(latencyBass));
    effectPrepared = true;

    // Initialize DSP with current parameter values (skip smoothing for instant setup)
    parameterManager.syncAll(true);
}

void HexaAmpAudioProcessor::releaseResources() {
    // Release DSP resources here
    effectPrepared = false;
    hexaGuitar.reset();
    hexaBass.reset();
}

void HexaAmpAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    // Get audio buffer info
    const int numInputChannels = getTotalNumInputChannels();
    const int numOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Early return if no audio to process
    if (numInputChannels == 0 || numOutputChannels == 0 || numSamples == 0)
        return;
    // Update all parameters from FIFO (GUI thread → Audio thread)
    parameterManager.update();

    // Handle denormals
    juce::ScopedNoDenormals noDenormals;

    if (!effectPrepared)
        return;

    // Processing
    if (bassMode)
        hexaBass.processBlock(buffer.getReadPointer(0), buffer.getWritePointer(0), static_cast<size_t>(numSamples));
    else
        hexaGuitar.processBlock(buffer.getReadPointer(0), buffer.getWritePointer(0), static_cast<size_t>(numSamples));

    // Copy mono output to othre channels
    for (int channel = 1; channel < numOutputChannels; ++channel)
        std::copy_n(buffer.getReadPointer(0), numSamples, buffer.getWritePointer(channel));
}

void HexaAmpAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    // This is taken care of by the parameter manager automatically
    parameterManager.saveState(destData);
}

void HexaAmpAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    // This is taken care of by the parameter manager automatically
    parameterManager.loadState(data, sizeInBytes);
}

bool HexaAmpAudioProcessor::acceptsMidi() const {
    return true;
}

//==============================================================================
const juce::String HexaAmpAudioProcessor::getName() const {
    return JucePlugin_Name;
}
bool HexaAmpAudioProcessor::producesMidi() const {
    return false;
}
bool HexaAmpAudioProcessor::isMidiEffect() const {
    return false;
}
double HexaAmpAudioProcessor::getTailLengthSeconds() const {
    return 0.0;
}
int HexaAmpAudioProcessor::getNumPrograms() {
    return 1;
}
int HexaAmpAudioProcessor::getCurrentProgram() {
    return 0;
}
void HexaAmpAudioProcessor::setCurrentProgram(int) {}
const juce::String HexaAmpAudioProcessor::getProgramName(int) {
    return {};
}
void HexaAmpAudioProcessor::changeProgramName(int, const juce::String&) {}
bool HexaAmpAudioProcessor::hasEditor() const {
    return true;
}
juce::AudioProcessorEditor* HexaAmpAudioProcessor::createEditor() {
    return new HexaAmpAudioProcessorEditor(*this);
}
//==============================================================================

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new HexaAmpAudioProcessor();
}
