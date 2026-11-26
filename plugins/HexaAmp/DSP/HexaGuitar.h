// Jonssonic, 2026
// Guitar amp processing class for the HEXA-AMP plugin
// SPDX-License-Identifier: MIT

#pragma once
#include <array>
#include <jonssonic/core/common/audio_buffer.h>
#include <jonssonic/core/common/dsp_param.h>
#include <jonssonic/core/common/quantities.h>
#include <jonssonic/core/filters/biquad_filter.h>
#include <jonssonic/core/nonlinear/wave_shaper.h>
#include <jonssonic/core/oversampling/oversampler.h>
#include <jonssonic/models/dynamics/program_dependent_compressor.h>
#include <jonssonic/utils/math_utils.h>
namespace jnsc::hexa_guitar {
/**
 * @brief Abstract Amp-simulation processor for the HexaGuitar plugin.
 */
class HexaGuitar {
    /**
     * @brief Tunable constants for the HexaGuitar.
     * @param OVERSAMPLING_FACTOR Oversampling factor for waveshaping.
     * @param PARAM_SMOOTH_TIME_MS Smoothing time for parameter changes in milliseconds.
     * @param SHAPE_MIN Minimum shape parameter value (soft clipping).
     * @param SHAPE_MAX Maximum shape parameter value (hard clipping).
     * @param HIGH_PASS_CUTOFF_HZ Cutoff frequency for highpass filters.
     */

    // GENERAL
    static constexpr size_t OVERSAMPLING_FACTOR = 8;
    static constexpr float PARAM_SMOOTH_TIME_MS = 50.0;

    // PRE FILTER
    static constexpr float PRE_HIGH_PASS_CUTOFF_HZ = 50.0;

    static constexpr float PRE_TILT_FREQUENCY_HZ = 800.0;
    static constexpr float PRE_TILT_MIN_DB = -16.0;
    static constexpr float PRE_TILT_MAX_DB = 16.0;
    static constexpr float PRE_TILT_Q = 0.3;

    // INTERSTAGE FILTER

    static constexpr float INTERSTAGE_HIGHPASS_CUTOFF_HZ = 50.0f;
    static constexpr float INTERSTAGE_HIGHPASS_Q = 0.7071068f;
    static constexpr float INTERSTAGE_LOWPASS_CUTOFF_HZ = 10000.0f;
    static constexpr float INTERSTAGE_LOWPASS_Q = 0.7071068f;

    static constexpr float MID_BOOST_Q = 0.7;
    static constexpr float MID_BOOST_MIN_DB = 0.0;
    static constexpr float MID_BOOST_MAX_DB = 16.0;

    static constexpr float PRE_AMP_GAIN_LIN = 1.5;
    static constexpr float PRE_AMP_SHAPE = 2.0;

    static constexpr float DRIVE_MIN_DB = 0.0;
    static constexpr float DRIVE_MAX_DB = 32.0;
    static constexpr float DRIVE_COMPENSATION_MODIFIER = 0.4f;
    static constexpr float FOCUS_COMPENSATION_MODIFIER = 0.7f;

    // Dynamics
    static constexpr float SQUISH_RATIO = 3.0f;
    static constexpr float SQUISH_KNEE_DB = 8.0f;
    static constexpr float COMPRESSOR_THRESHOLD_MIN_DB = -40.0f;
    static constexpr float COMPRESSOR_THRESHOLD_MAX_DB = -12.0f;
    static constexpr float COMPRESSOR_ATTACK_MIN_MS = 8.0f;
    static constexpr float COMPRESSOR_ATTACK_MAX_MS = 15.0f;
    static constexpr float COMPRESSOR_RELEASE_MIN_MS = 120.0f;
    static constexpr float COMPRESSOR_RELEASE_MAX_MS = 1000.0f;
    static constexpr float COMPRESSOR_MODULATION_MIN_DB = 0.0f;
    static constexpr float COMPRESSOR_MODULATION_MAX_DB = 12.0f;

  public:
    /// Default constructor.
    HexaGuitar() = default;

    /**
     * @brief Parameterized constructor that calls @ref prepare.
     * @param newMaxBlockSize Maximum block size for processing (at base sample rate)
     * @param newSampleRate Sample rate in Hz
     */
    HexaGuitar(size_t newMaxBlockSize, float newSampleRate) { prepare(newMaxBlockSize, newSampleRate); }

    /// Default destructor.
    ~HexaGuitar() = default;

    /// No copy nor move semantics
    HexaGuitar(const HexaGuitar&) = delete;
    HexaGuitar& operator=(const HexaGuitar&) = delete;
    HexaGuitar(HexaGuitar&&) = delete;
    HexaGuitar& operator=(HexaGuitar&&) = delete;

    /**
     * @brief Prepare the HexaGuitar effect for processing.
     * @param newMaxBlockSize Maximum block size for processing (at base sample rate)
     * @param newSampleRate Sample rate in Hz
     */
    void prepare(size_t newMaxBlockSize, float newSampleRate);

    /**
     * @brief Reset the HexaGuitar effect to its initial state.
     */
    void reset();

    /**
     * @brief Process a mono block of samples.
     * @param input Input buffer (numSamples)
     * @param output Output buffer (numSamples)
     * @param numSamples Number of samples to process
     */
    void processBlock(const float* input, float* output, size_t numSamples);

    // SETTERS FOR PARAMETERS

    /**
     * @brief Set drive in percent.
     * @param drivePercent Drive amount in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setDrive(float drivePercent, bool skipSmoothing = false);

    /**
     * @brief Set bite amount in percent.
     * @param bitePercent Bite amount in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setBite(float bitePercent, bool skipSmoothing = false);

    /**
     * @brief Set squish amount in percent.
     * @param squishPercent Compression amount from 0 to 100 percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setSquish(float squishPercent, bool skipSmoothing = false);

    /**
     * @brief Set output level in percent using a squared linear-gain mapping.
     * @param gainPercent Output gain in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setLevel(float gainPercent, bool skipSmoothing = false);

    /**
     * @brief Set color amount in percent.
     * @param colorPercent Color amount in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setColor(float colorPercent, bool skipSmoothing = false);
    void setResonance(float resonancePercent, bool skipSmoothing = false);
    void setMidBoostFrequency(float hertz, bool skipSmoothing = false);
    void setMakeup(float decibels, bool skipSmoothing = false);
    void setPowerAmpShape(float shape, bool skipSmoothing = false);
    void setPreAmpBias(float bias, bool skipSmoothing = false);
    void setPowerAmpBias(float bias, bool skipSmoothing = false);

    /**
     * @brief Set tilt amount in percent. (0 = darkest, 100 = brightest)
     * @param tilPercent Tilt amount in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setTilt(float tiltPercent, bool skipSmoothing = false);
    void setTiltFrequency(float hertz, bool skipSmoothing = false);

    /// Get number of channels.
    size_t getNumChannels() const { return 1; }

    /// Get sample rate.
    float getSampleRate() const { return sampleRate; }

    /// Get latency in samples at base sample rate.
    size_t getLatencySamples() const { return oversampler.getLatencySamples(); }

  private:
    void updateDynamicsThresholds(bool skipSmoothing);

    // GLOBAL PARAMETERS
    float sampleRate = 0.0f;
    float squishAmount = 0.0f;
    float makeupDb = 14.0f;
    float colorAmount = 50.0f;
    float resonanceAmount = 1.0f;

    // OVERSAMPLED BUFFER
    AudioBuffer<float> oversampledBuffer;

    // PARAMS
    DspParam<float> drive;
    DspParam<float> level;
    DspParam<float> makeupGain;
    DspParam<float> powerAmpShape;
    DspParam<float> preAmpBias;
    DspParam<float> powerAmpBias;
    DspParam<float> driveCompensation;

    // FILTERS
    BiquadFilter<float> preFilter;
    BiquadFilter<float> interstageFilter;
    BiquadFilter<float> cabinetFilter;

    // DYNAMICS
    models::ProgramDependentCompressor<float> preAmpCompressor;

    // NON-LINEAR PROCESSING
    Oversampler<float, OVERSAMPLING_FACTOR> oversampler;
    WaveShaper<float, WaveShaperType::Dynamic> waveshaper;
};

} // namespace jnsc::hexa_guitar
