#pragma once

#include "DSP/HexaBass.h"
#include "DSP/HexaGuitar.h"
#include "Params.h"
#include <MinimalJuceHeader.h>
#include <parameters/ParameterManager.h>

class HexaAmpAudioProcessor : public juce::AudioProcessor {
  public:
    HexaAmpAudioProcessor();
    ~HexaAmpAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override;
    //==============================================================================

    // Parameter access for editor
    juce::AudioProcessorValueTreeState& getAPVTS() { return parameterManager.getAPVTS(); }

  private:
    // DSP objects and buffers
    jnsc::hexa_guitar::HexaGuitar hexaGuitar;
    jnsc::hexa_bass::HexaBass hexaBass;
    bool effectPrepared = false;
    bool bassMode = false;

    // Parameter manager
    jnsc::juce_interface::ParameterManager<HexaAmpParams::ID> parameterManager;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexaAmpAudioProcessor)
};
