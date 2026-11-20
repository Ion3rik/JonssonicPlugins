#include "HexaBass.h"
#include "color_data.h"

namespace jnsc::hexa_bass {
void HexaBass::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    previousLowOutput = 0.0f;
    previousHighOutput = 0.0f;
    sampleRate = utils::detail::clampSampleRate(newSampleRate);
    stage1CompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    stage1CompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    stage2CompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    stage2CompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    makeupDb = MAKEUP_DEFAULT_DB;

    // Prepare oversampler
    oversampler.prepare(1, newMaxBlockSize);
    oversampledBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);

    // Prepare pre highpass filter
    preFilter.prepare(1, sampleRate);

    // HIGHPASS
    preFilter.setResponse(Response::Highpass);
    preFilter.setFrequency(Frequency<float>::Hertz(PRE_HIGH_PASS_CUTOFF_HZ));

    // Prepare the crossover filter at the same rate where it is processed
    // (inside the oversampled loop).
    xover.prepare(1, OVERSAMPLING_FACTOR * sampleRate);

    // Prepare interstage filtering for the driven high band:
    // section 0 = anti-fizz lowpass, section 1 = Bite (high-mid),
    // section 2 = Color low-mid contour before power-amp saturation.
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 3);
    interstageFilter.section(0).setResponse(Response::Lowpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(1).setResponse(Response::Peak);
    interstageFilter.section(1).setQ(MID_BOOST_Q);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(MID_BOOST_FREQUENCY_HZ));
    interstageFilter.section(2).setResponse(Response::Peak);
    interstageFilter.section(2).setQ(color_data::lowMidQ);

    // Prepare post color filter (low-shelf + low-pass only).
    colorFilter.prepare(1, sampleRate, 2);
    colorFilter.section(0).setResponse(Response::Lowshelf);
    colorFilter.section(0).setQ(color_data::lowShelfQ);
    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(color_data::lowShelfFrequencyHz));

    colorFilter.section(1).setResponse(Response::Lowpass);
    colorFilter.section(1).setQ(color_data::lowpassQ);

    // Prepare envelope follower
    stage1EnvelopeFollower.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    stage1EnvelopeFollower.setAttackTime(Time<float>::Milliseconds(STAGE1_COMPRESSOR_ATTACK_MS), true);
    stage1EnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(STAGE1_COMPRESSOR_RELEASE_MS), true);

    stage1GainComputer.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    stage1GainComputer.setRatio(SQUISH_RATIO, true);
    stage1GainComputer.setKnee(SQUISH_KNEE_DB, true);
    stage1GainComputer.setControlSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    stage2EnvelopeFollower.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    stage2EnvelopeFollower.setAttackTime(Time<float>::Milliseconds(STAGE2_COMPRESSOR_ATTACK_MS), true);
    stage2EnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(STAGE2_COMPRESSOR_RELEASE_MS), true);
    stage2GainComputer.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    stage2GainComputer.setRatio(SQUISH_RATIO, true);
    stage2GainComputer.setKnee(SQUISH_KNEE_DB, true);
    stage2GainComputer.setControlSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    // SET DSP PARAM SMOOTHING
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    makeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    highBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    makeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    highBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    // Set Default Parameters
    setDrive(50.0, true); // 50% drive
    setBite(50.0, true);  // 50% bite
    setSquish(0.0, true); // No compression
    setLevel(50.0, true); // 50% level
    setColor(50.0, true); // 50% color
    setMidBoostFrequency(MID_BOOST_FREQUENCY_HZ, true);
    setTiltFrequency(800.0f, true);
    setTilt(50.0, true); // 50% body
}

void HexaBass::reset() {
    previousLowOutput = 0.0f;
    previousHighOutput = 0.0f;
    preFilter.reset();
    oversampler.reset();
    interstageFilter.reset();
    colorFilter.reset();
    stage1EnvelopeFollower.reset();
    stage2EnvelopeFollower.reset();
    oversampledBuffer.clear();
}

void HexaBass::processBlock(const float* input, float* output, size_t numSamples) {
    const float* inputs[] = {input};
    float* outputs[] = {output};

    // Pre-filter processing
    preFilter.processBlock(inputs, outputs, numSamples);

    // Upsample
    size_t numOversampledSamples = oversampler.upsample(outputs, oversampledBuffer.writePtrs(), numSamples);

    // Distortion processing
    for (size_t n = 0; n < numOversampledSamples; ++n) {

        // Current input
        float in = oversampledBuffer[0][n];

        // Pre amp processing
        float preAmpOutput = waveshaper.processSample(PRE_AMP_GAIN_LIN * in + PRE_AMP_BIAS, PRE_AMP_SHAPE) -
                             waveshaper.processSample(PRE_AMP_BIAS, PRE_AMP_SHAPE);

        // Cascaded linked compression: fast stage catches transients,
        // slower stage adds the LA-2A style recovery tail.
        float stage1Envelope = stage1EnvelopeFollower.processSample(0, preAmpOutput);
        float stage1ReductionDb = stage1GainComputer.processSample(0, stage1Envelope);
        float stage1Output = preAmpOutput * utils::dB2Mag(stage1ReductionDb);

        float stage2Envelope = stage2EnvelopeFollower.processSample(0, stage1Output);
        float stage2ReductionDb = stage2GainComputer.processSample(0, stage2Envelope);
        float linkedReductionDb = stage1ReductionDb + stage2ReductionDb;
        float compressedPreAmpOutput = preAmpOutput * utils::dB2Mag(linkedReductionDb);
        compressedPreAmpOutput *= makeupGain.getNextValue(0);

        // Crossover
        auto xoverout = xover.processSample(0, compressedPreAmpOutput);
        auto lowband = xoverout[0];
        auto highband = xoverout[1];

        previousLowOutput = lowband;
        float compressedLowBand = lowband;

        // Interstage filtering
        float interstageOutput = interstageFilter.processSample(0, highband);

        // Keep the sub band clean and stable; the power amp compressor controls
        // the driven upper band without pumping the fundamental along with it.
        float driveGain = drive.getNextValue(0);
        float compressed = interstageOutput * driveGain;

        float powerAmpIn = compressed;
        float shape = powerAmpShape.getNextValue(0);
        float powerAmpOutput = waveshaper.processSample(powerAmpIn, shape);
        const float driveCompensation = std::pow(driveGain, -DRIVE_COMPENSATION_EXPONENT);
        powerAmpOutput *= driveCompensation;
        previousHighOutput = powerAmpOutput;
        float lowBandOutput = compressedLowBand * lowBandGain.getNextValue(0);
        float highBandOutput = powerAmpOutput * highBandGain.getNextValue(0);
        oversampledBuffer[0][n] = lowBandOutput + highBandOutput;

        // Apply level gain
        oversampledBuffer[0][n] *= level.getNextValue(0);
    }

    // Downsample
    oversampler.downsample(oversampledBuffer.readPtrs(), outputs, numSamples);

    // Post-filter processing
    colorFilter.processBlock(outputs, outputs, numSamples);
}

void HexaBass::setDrive(float drivePercent, bool skipSmoothing) {
    // Implementation for setting drive
    float t = std::clamp(drivePercent * 0.01f, 0.0f, 1.0f);
    float driveDb = DRIVE_MIN_DB + (DRIVE_MAX_DB - DRIVE_MIN_DB) * t;
    drive.setTarget(utils::dB2Mag(driveDb), skipSmoothing);
}

void HexaBass::setBite(float bitePercent, bool skipSmoothing) {
    const float t = std::clamp(bitePercent * 0.01f, 0.0f, 1.0f);
    const float biteDb = MID_BOOST_MIN_DB + (MID_BOOST_MAX_DB - MID_BOOST_MIN_DB) * t;
    interstageFilter.section(1).setGain(Gain<float>::Decibels(biteDb));
}

void HexaBass::setSquish(float squishPercent, bool skipSmoothing) {
    squishAmount = std::clamp(squishPercent * 0.01f, 0.0f, 1.0f);
    updateDynamicsThresholds(skipSmoothing);
    setMakeup(makeupDb, skipSmoothing);
}

void HexaBass::setPreAmpCompressorThresholdMin(float decibels, bool skipSmoothing) {
    stage1CompressorThresholdMinDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setPreAmpCompressorThresholdMax(float decibels, bool skipSmoothing) {
    stage1CompressorThresholdMaxDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::updateDynamicsThresholds(bool skipSmoothing) {
    float stage1Low = std::min(stage1CompressorThresholdMinDb, stage1CompressorThresholdMaxDb);
    float stage1High = std::max(stage1CompressorThresholdMinDb, stage1CompressorThresholdMaxDb);
    float stage1ThresholdDb = stage1High + (stage1Low - stage1High) * squishAmount;
    stage1GainComputer.setThreshold(stage1ThresholdDb, skipSmoothing);

    float stage2Low = std::min(stage2CompressorThresholdMinDb, stage2CompressorThresholdMaxDb);
    float stage2High = std::max(stage2CompressorThresholdMinDb, stage2CompressorThresholdMaxDb);
    float stage2ThresholdDb = stage2High + (stage2Low - stage2High) * squishAmount;
    stage2GainComputer.setThreshold(stage2ThresholdDb, skipSmoothing);
}

void HexaBass::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = std::clamp(gainPercent * 0.01f, 0.0f, 1.0f);
    level.setTarget(t * t, skipSmoothing);
}

void HexaBass::setPreAmpCompressorAttack(float milliseconds, bool skipSmoothing) {
    stage1EnvelopeFollower.setAttackTime(Time<float>::Milliseconds(std::clamp(milliseconds, 0.1f, 100.0f)),
                                         skipSmoothing);
}

void HexaBass::setPreAmpCompressorRelease(float milliseconds, bool skipSmoothing) {
    stage1EnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(std::clamp(milliseconds, 5.0f, 1500.0f)),
                                          skipSmoothing);
}

void HexaBass::setPowerAmpCompressorAttack(float milliseconds, bool skipSmoothing) {
    stage2EnvelopeFollower.setAttackTime(Time<float>::Milliseconds(std::clamp(milliseconds, 0.1f, 200.0f)),
                                         skipSmoothing);
}

void HexaBass::setPowerAmpCompressorRelease(float milliseconds, bool skipSmoothing) {
    stage2EnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(std::clamp(milliseconds, 5.0f, 2000.0f)),
                                          skipSmoothing);
}

void HexaBass::setMidBoostFrequency(float hertz, bool /*skipSmoothing*/) {
    float frequency = std::clamp(hertz, 200.0f, 3000.0f);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(frequency));
}

void HexaBass::setPowerAmpCompressorThresholdMin(float decibels, bool skipSmoothing) {
    stage2CompressorThresholdMinDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setPowerAmpCompressorThresholdMax(float decibels, bool skipSmoothing) {
    stage2CompressorThresholdMaxDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setMakeup(float decibels, bool skipSmoothing) {
    makeupDb = std::clamp(decibels, 0.0f, 48.0f);
    makeupGain.setTarget(utils::dB2Mag(makeupDb * squishAmount), skipSmoothing);
}

void HexaBass::setPowerAmpShape(float shape, bool skipSmoothing) {
    powerAmpShape.setTarget(shape, skipSmoothing);
}

void HexaBass::setColor(float colorPercent, bool /*skipSmoothing*/) {
    const float t = std::clamp(colorPercent * 0.01f, 0.0f, 1.0f);
    const auto lerp = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };

    // Strong vintage (0) -> modern (100) contour.
    // Low-mid shaping happens pre-power-amp; low shelf + lowpass happen post-drive.
    const float lowShelfDb = lerp(color_data::lowShelfGainDb[0], color_data::lowShelfGainDb[1]);
    const float lowMidDb = lerp(color_data::lowMidGainDb[0], color_data::lowMidGainDb[1]);
    const float lowpassHz = geometric(color_data::lowpassFrequencyHz[0], color_data::lowpassFrequencyHz[1]);

    // Pre-power-amp low-mid contour: vintage is fuller, modern is more scooped.
    interstageFilter.section(2).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::lowMidFrequencyHz[0], color_data::lowMidFrequencyHz[1])));
    interstageFilter.section(2).setGain(Gain<float>::Decibels(lowMidDb));

    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(color_data::lowShelfFrequencyHz));
    colorFilter.section(0).setGain(Gain<float>::Decibels(lowShelfDb));
    colorFilter.section(1).setFrequency(Frequency<float>::Hertz(lowpassHz));
}

void HexaBass::setTiltFrequency(float hertz, bool /*skipSmoothing*/) {
    // In bass mode, the tilt pivot is the crossover between the clean and driven bands.
    xover.setFrequency(Frequency<float>::Hertz(std::clamp(hertz, 500.0f, 1500.0f)));
}

void HexaBass::setTilt(float tiltPercent, bool skipSmoothing) {
    // Complementary band gains preserve the center setting while shifting
    // balance toward the lows (dark) or highs (bright). Overall level follows.
    const float t = std::clamp(tiltPercent * 0.01f, 0.0f, 1.0f);
    const float tiltDb = PRE_TILT_MIN_DB + (PRE_TILT_MAX_DB - PRE_TILT_MIN_DB) * t;
    lowBandGain.setTarget(utils::dB2Mag(-tiltDb), skipSmoothing);
    highBandGain.setTarget(utils::dB2Mag(tiltDb), skipSmoothing);
}

} // namespace jnsc::hexa_bass
