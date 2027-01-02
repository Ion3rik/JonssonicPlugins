// Jonssonic, 2026
// Guitar amp processing class for the HEXA-AMP plugin
// SPDX-License-Identifier: MIT

#pragma once
#include <jonssonic/core/common/audio_buffer.h>
#include <jonssonic/core/common/dsp_param.h>
#include <jonssonic/core/common/quantities.h>
#include <jonssonic/core/dynamics/gain_computer.h>
#include <jonssonic/core/dynamics/envelope_follower.h>
#include <jonssonic/core/filters/biquad_filter.h>
#include <jonssonic/core/nonlinear/wave_shaper.h>
#include <jonssonic/core/oversampling/oversampler.h>
#include <jonssonic/utils/math_utils.h>
namespace jnsc::hexa_guitar {
/**
 * @brief Abstract Amp-simulation processor for the HexaGuitar plugin.
 */
class HexaGuitar {
    // GENERAL
    static constexpr size_t OVERSAMPLING_FACTOR = 8;
    static constexpr float PARAM_SMOOTH_TIME_MS = 50.0;
    static constexpr float CONTROL_RATE_HZ = 1000.0;

    // PRE FILTER
    static constexpr float PRE_HIGH_PASS_CUTOFF_HZ = 50.0;

    static constexpr float TILT_FREQUENCY_HZ = 800.0;
    static constexpr float TILT_MIN_DB = -9.0;
    static constexpr float TILT_MAX_DB = 9.0;
    static constexpr float TILT_Q = 0.3;

    // INTERSTAGE FILTER

    static constexpr float INTERSTAGE_HIGHPASS_CUTOFF_HZ = 50.0f;
    static constexpr float INTERSTAGE_HIGHPASS_Q = 0.7071068f;
    static constexpr float INTERSTAGE_LOWPASS_CUTOFF_HZ = 10000.0f;
    static constexpr float INTERSTAGE_LOWPASS_Q = 0.7071068f;

    static constexpr float MID_BOOST_Q = 0.7;
    static constexpr float MID_BOOST_MAX_DB = 16.0;

    static constexpr float PRE_AMP_SHAPE = 1.0;

    static constexpr float PRE_AMP_DRIVE_MAX_DB = 12.0f;
    static constexpr float POWER_AMP_DRIVE_MAX_DB = 20.0f;
    static constexpr float PRE_AMP_DRIVE_CURVE = 1.5f;
    static constexpr float POWER_AMP_DRIVE_CURVE = 1.35f;
    static constexpr float DRIVE_COMPENSATION_MODIFIER = 0.5f;
    static constexpr float FOCUS_COMPENSATION_MODIFIER = 0.7f;

    // Dynamics
    static constexpr float SQUISH_COMPRESSION_RATIO = 3.0f;
    static constexpr float SQUISH_COMPRESSION_THRESHOLD_DB = -18.0f;
    static constexpr float SQUISH_COMPRESSION_KNEE_DB = 8.0f;
    static constexpr float SQUISH_MAX_GAIN_REDUCTION_DB = 10.0f;
    static constexpr float SQUISH_FIXED_MAKEUP_MODIFIER = 0.4f;
    static constexpr float SQUISH_GAIN_ATTACK_MS = 12.0f;
    static constexpr float SQUISH_GAIN_RELEASE_MS = 250.0f;
    static constexpr float BIAS_MEMORY_START_DB = -28.0f;
    static constexpr float BIAS_MEMORY_RANGE_DB = 20.0f;
    static constexpr float BIAS_MEMORY_MAX = 0.15f;
    static constexpr float BIAS_MEMORY_ATTACK_MS = 25.0f;
    static constexpr float BIAS_MEMORY_RELEASE_MS = 650.0f;
    static constexpr float SUPPLY_SAG_START_DB = -32.0f;
    static constexpr float SUPPLY_SAG_RANGE_DB = 20.0f;
    static constexpr float SUPPLY_SAG_MAX_DB = 3.5f;
    static constexpr float SUPPLY_SAG_ATTACK_MS = 50.0f;
    static constexpr float SUPPLY_SAG_RELEASE_MS = 800.0f;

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
     */
    void setBite(float bitePercent, bool = false);

    /**
     * @brief Set integrated dynamic response in percent.
     * @param squishPercent Dynamic response amount from 0 to 100 percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setSquish(float squishPercent, bool skipSmoothing = false);
    void setSquishMaxGainReduction(float decibels, bool skipSmoothing = false);
    void setBiasMemoryMax(float bias, bool skipSmoothing = false);
    void setSupplySagMax(float decibels, bool skipSmoothing = false);

    /**
     * @brief Set output level in percent using a squared linear-gain mapping.
     * @param gainPercent Output gain in percent.
     * @param skipSmoothing If true, skip smoothing and set immediately.
     */
    void setLevel(float gainPercent, bool skipSmoothing = false);

    /**
     * @brief Set color amount in percent.
     * @param colorPercent Color amount in percent.
     */
    void setColor(float colorPercent, bool skipSmoothing = false);
    void setResonance(float resonancePercent, bool skipSmoothing = false);
    void setMidBoostFrequency(float hertz, bool skipSmoothing = false);
    void setPowerAmpShape(float shape, bool skipSmoothing = false);
    void setPreAmpBias(float bias, bool skipSmoothing = false);
    void setPowerAmpBias(float bias, bool skipSmoothing = false);

    /**
     * @brief Set tilt amount in percent. (0 = darkest, 100 = brightest)
     * @param tiltPercent Tilt amount in percent.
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
    void updateInterstageBiteFilter(float bitePercent, float hertz, bool skipSmoothing = false);
    void updateCabinetColorFilter(float colorPercent, float resonancePercent, bool skipSmoothing = false);
    void updateCabinetBiteFilter(float bitePercent, float hertz, bool skipSmoothing = false);
    void updatePreTiltFilter(float tiltPercent, float hertz, bool skipSmoothing = false);

    // GLOBAL PARAMETERS
    float sampleRate = 0.0f;
    float bitePercent = 0.0f;
    float midBoostFrequencyHz = 600.0f;
    float cabinetColorPercent = 50.0f;
    float cabinetResonancePercent = 100.0f;
    float cabinetTiltPercent = 50.0f;
    float cabinetTiltFrequencyHz = TILT_FREQUENCY_HZ;

    // OVERSAMPLED BUFFER
    AudioBuffer<float> oversampledBuffer;
    AudioBuffer<float> compressionBuffer;
    AudioBuffer<float> biasDemandBuffer;
    AudioBuffer<float> supplySagDemandBuffer;

    // PARAMS
    DspParam<float> preAmpDrive;
    DspParam<float> drive;
    DspParam<float> level;
    DspParam<float> powerAmpShape;
    DspParam<float> preAmpBias;
    DspParam<float> powerAmpBias;
    DspParam<float> squishIntensity;
    DspParam<float> squishMaxGainReductionDb;
    DspParam<float> biasMemoryMax;
    DspParam<float> supplySagMaxDb;

    EnvelopeFollower<float, EnvelopeType::Peak> compressionFollower;
    EnvelopeFollower<float, EnvelopeType::Peak> biasMemoryFollower;
    EnvelopeFollower<float, EnvelopeType::Peak> supplySagFollower;
    GainComputer<float, CompressorPolicy<float>> compressionGainComputer;
    DspParam<float> driveCompensation;

    // FILTERS
    BiquadFilter<float> preFilter;
    BiquadFilter<float> interstageFilter;
    BiquadFilter<float> cabinetFilter;

    // NON-LINEAR PROCESSING
    Oversampler<float, OVERSAMPLING_FACTOR> oversampler;
    WaveShaper<float, WaveShaperType::Dynamic> waveshaper;
};

} // namespace jnsc::hexa_guitar
