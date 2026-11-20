// Jonssonic, 2026
// Bass amp processing class for the HEXA-AMP plugin
// SPDX-License-Identifier: MIT

#pragma once
#include <jonssonic/core/common/audio_buffer.h>
#include <jonssonic/core/common/dsp_param.h>
#include <jonssonic/core/common/quantities.h>
#include <jonssonic/core/dynamics/envelope_follower.h>
#include <jonssonic/core/dynamics/gain_computer.h>
#include <jonssonic/core/filters/biquad_filter.h>
#include <jonssonic/core/nonlinear/wave_shaper.h>
#include <jonssonic/core/oversampling/oversampler.h>
#include <jonssonic/models/filters/linkwitz_riley_crossover.h>
#include <jonssonic/utils/buffer_utils.h>
#include <jonssonic/utils/math_utils.h>
namespace jnsc::hexa_bass {
/**
 * @brief Abstract Amp-simulation processor for the HexaBass plugin.
 */
class HexaBass {
    /**
     * @brief Tunable constants for the HexaBass.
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
    static constexpr float PRE_HIGH_PASS_CUTOFF_HZ = 20.0;

    static constexpr float PRE_TILT_MIN_DB = -9.0;
    static constexpr float PRE_TILT_MAX_DB = 9.0;

    // INTERSTAGE FILTER

    static constexpr float INTERSTAGE_LOWPASS_CUTOFF_HZ = 10000.0f;
    static constexpr float INTERSTAGE_LOWPASS_Q = 0.7071068f;

    static constexpr float MID_BOOST_FREQUENCY_HZ = 1100.0;
    static constexpr float MID_BOOST_Q = 0.7;
    static constexpr float MID_BOOST_MIN_DB = -16.0;
    static constexpr float MID_BOOST_MAX_DB = 16.0;

    static constexpr float PRE_AMP_GAIN_LIN = 1.5;
    static constexpr float PRE_AMP_BIAS = 0.2;
    static constexpr float PRE_AMP_SHAPE = 2.0;

    static constexpr float DRIVE_MIN_DB = 0.0;
    static constexpr float DRIVE_MAX_DB = 32.0;
    static constexpr float DRIVE_COMPENSATION_EXPONENT = 0.85f;

    // Dynamics
    static constexpr float STAGE1_COMPRESSOR_ATTACK_MS = 8.0f;
    static constexpr float STAGE1_COMPRESSOR_RELEASE_MS = 120.0f;
    static constexpr float SQUISH_THRESHOLD_MIN_DB = -30.0f;
    static constexpr float SQUISH_THRESHOLD_MAX_DB = -12.0f;
    static constexpr float SQUISH_RATIO = 4.0f;
    static constexpr float SQUISH_KNEE_DB = 6.0f;
    static constexpr float MAKEUP_DEFAULT_DB = 10.0f;
    static constexpr float STAGE2_COMPRESSOR_ATTACK_MS = 25.0f;
    static constexpr float STAGE2_COMPRESSOR_RELEASE_MS = 900.0f;

  public:
    /// Default constructor.
    HexaBass() = default;

    /**
     * @brief Parameterized constructor that calls @ref prepare.
     * @param newMaxBlockSize Maximum block size for processing (at base sample rate)
     * @param newSampleRate Sample rate in Hz
     */
    HexaBass(size_t newMaxBlockSize, float newSampleRate) { prepare(newMaxBlockSize, newSampleRate); }

    /// Default destructor.
    ~HexaBass() = default;

    /// No copy nor move semantics
    HexaBass(const HexaBass&) = delete;
    HexaBass& operator=(const HexaBass&) = delete;
    HexaBass(HexaBass&&) = delete;
    HexaBass& operator=(HexaBass&&) = delete;

    /**
     * @brief Prepare the HexaBass effect for processing.
     * @param newMaxBlockSize Maximum block size for processing (at base sample rate)
     * @param newSampleRate Sample rate in Hz
     */
    void prepare(size_t newMaxBlockSize, float newSampleRate);

    /**
     * @brief Reset the HexaBass effect to its initial state.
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
    void setPreAmpCompressorThresholdMin(float decibels, bool skipSmoothing = false);
    void setPreAmpCompressorThresholdMax(float decibels, bool skipSmoothing = false);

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
    void setPreAmpCompressorAttack(float milliseconds, bool skipSmoothing = false);
    void setPreAmpCompressorRelease(float milliseconds, bool skipSmoothing = false);
    void setPowerAmpCompressorAttack(float milliseconds, bool skipSmoothing = false);
    void setPowerAmpCompressorRelease(float milliseconds, bool skipSmoothing = false);
    void setMidBoostFrequency(float hertz, bool skipSmoothing = false);
    void setPowerAmpCompressorThresholdMin(float decibels, bool skipSmoothing = false);
    void setPowerAmpCompressorThresholdMax(float decibels, bool skipSmoothing = false);
    void setMakeup(float decibels, bool skipSmoothing = false);
    void setPowerAmpShape(float shape, bool skipSmoothing = false);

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
    float previousLowOutput = 0.0f;
    float previousHighOutput = 0.0f;
    float stage1CompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    float stage1CompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    float stage2CompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    float stage2CompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    float makeupDb = MAKEUP_DEFAULT_DB;

    // OVERSAMPLED BUFFER
    AudioBuffer<float> oversampledBuffer;

    // PARAMS
    DspParam<float> drive;
    DspParam<float> level;
    DspParam<float> makeupGain;
    DspParam<float> powerAmpShape;
    DspParam<float> lowBandGain;
    DspParam<float> highBandGain;

    // FILTERS
    models::LinkwitzRileyCrossover<float> xover;
    BiquadFilter<float> preFilter;
    BiquadFilter<float> interstageFilter;
    BiquadFilter<float> colorFilter;

    // DYNAMICS
    EnvelopeFollower<float, EnvelopeType::RMS> stage1EnvelopeFollower;
    GainComputer<float, CompressorPolicy<float>> stage1GainComputer;
    EnvelopeFollower<float, EnvelopeType::RMS> stage2EnvelopeFollower;
    GainComputer<float, CompressorPolicy<float>> stage2GainComputer;

    // NON-LINEAR PROCESSING
    Oversampler<float, OVERSAMPLING_FACTOR> oversampler;
    WaveShaper<float, WaveShaperType::Dynamic> waveshaper;
};

} // namespace jnsc::hexa_bass
