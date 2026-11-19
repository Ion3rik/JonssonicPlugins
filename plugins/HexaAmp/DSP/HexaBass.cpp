#include "HexaBass.h"
#include "color_data.h"

namespace jnsc::hexa_bass {
void HexaBass::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    previousLowBandOutput = 0.0f;
    previousHighBandOutput = 0.0f;
    sampleRate = utils::detail::clampSampleRate(newSampleRate);
    lowBandCompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    lowBandCompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    highBandCompressorThresholdMinDb = SQUISH_THRESHOLD_MIN_DB;
    highBandCompressorThresholdMaxDb = SQUISH_THRESHOLD_MAX_DB;
    preAmpMakeupDb = MAKEUP_DEFAULT_DB;
    powerAmpMakeupDb = MAKEUP_DEFAULT_DB;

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

    // Prepare interstage highpass, lowpass, and mid boost
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 2);
    interstageFilter.section(0).setResponse(Response::Lowpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(1).setResponse(Response::Peak);
    interstageFilter.section(1).setQ(MID_BOOST_Q);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(MID_BOOST_FREQUENCY_HZ));

    // Prepare color filter (low-shelf, peak, peak, high-shelf)
    colorFilter.prepare(1, sampleRate, 4);
    colorFilter.section(0).setResponse(Response::Lowshelf);
    colorFilter.section(0).setQ(color_data::lowShelfQ);
    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(color_data::lowShelfFrequencyHz));

    colorFilter.section(1).setResponse(Response::Peak);
    colorFilter.section(1).setQ(color_data::lowMidQ);

    colorFilter.section(2).setResponse(Response::Peak);
    colorFilter.section(2).setQ(color_data::highMidQ);

    colorFilter.section(3).setResponse(Response::Highshelf);
    colorFilter.section(3).setQ(color_data::highShelfQ);

    // Prepare envelope follower
    lowBandEnvelopeFollower.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandEnvelopeFollower.setAttackTime(Time<float>::Milliseconds(LOW_BAND_COMPRESSOR_ATTACK_MS), true);
    lowBandEnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(LOW_BAND_COMPRESSOR_RELEASE_MS), true);

    lowBandGainComputer.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandGainComputer.setRatio(SQUISH_RATIO, true);
    lowBandGainComputer.setKnee(SQUISH_KNEE_DB, true);
    lowBandGainComputer.setControlSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    highBandEnvelopeFollower.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    highBandEnvelopeFollower.setAttackTime(Time<float>::Milliseconds(HIGH_BAND_COMPRESSOR_ATTACK_MS), true);
    highBandEnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(HIGH_BAND_COMPRESSOR_RELEASE_MS), true);
    highBandGainComputer.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    highBandGainComputer.setRatio(SQUISH_RATIO, true);
    highBandGainComputer.setKnee(SQUISH_KNEE_DB, true);
    highBandGainComputer.setControlSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    // SET DSP PARAM SMOOTHING
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpMakeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpMakeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    highBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.setBounds(POWER_AMP_SHAPE_MIN, POWER_AMP_SHAPE_MAX);
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpMakeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpMakeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    highBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    // Set Default Parameters
    setDrive(50.0, true); // 50% drive
    setBite(50.0, true);  // 50% bite
    setSquish(0.0, true); // No compression
    setLevel(50.0, true); // 50% level
    setColor(50.0, true); // 50% color
    setPowerAmpShape(POWER_AMP_SHAPE_DEFAULT, true);
    setMidBoostFrequency(MID_BOOST_FREQUENCY_HZ, true);
    setTiltFrequency(800.0f, true);
    setTilt(50.0, true); // 50% body
}

void HexaBass::reset() {
    previousLowBandOutput = 0.0f;
    previousHighBandOutput = 0.0f;
    preFilter.reset();
    oversampler.reset();
    interstageFilter.reset();
    colorFilter.reset();
    lowBandEnvelopeFollower.reset();
    highBandEnvelopeFollower.reset();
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

        // Crossover
        auto xoverout = xover.processSample(0, preAmpOutput);
        auto lowband = xoverout[0];
        auto highband = xoverout[1];

        float lowBandEnvelope = lowBandEnvelopeFollower.processSample(0, previousLowBandOutput);
        float lowBandReductionDb = lowBandGainComputer.processSample(0, lowBandEnvelope);
        previousLowBandOutput = lowband;
        float compressedLowBand = lowband * utils::dB2Mag(lowBandReductionDb);
        compressedLowBand *= preAmpMakeupGain.getNextValue(0);

        // Interstage filtering
        float interstageOutput = interstageFilter.processSample(0, highband);

        // Keep the sub band clean and stable; the power amp compressor controls
        // the driven upper band without pumping the fundamental along with it.
        float driveGain = drive.getNextValue(0);
        float highBandEnvelope = highBandEnvelopeFollower.processSample(0, previousHighBandOutput);
        float highBandReductionDb = highBandGainComputer.processSample(0, highBandEnvelope);

        float compressed = interstageOutput * driveGain;
        compressed *= utils::dB2Mag(highBandReductionDb);
        compressed *= powerAmpMakeupGain.getNextValue(0);

        float powerAmpIn = compressed;
        float shape = powerAmpShape.getNextValue(0);
        float powerAmpOutput = waveshaper.processSample(powerAmpIn, shape);
        previousHighBandOutput = powerAmpOutput;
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
    setPreAmpMakeup(preAmpMakeupDb, skipSmoothing);
    setPowerAmpMakeup(powerAmpMakeupDb, skipSmoothing);
}

void HexaBass::setPreAmpCompressorThresholdMin(float decibels, bool skipSmoothing) {
    lowBandCompressorThresholdMinDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setPreAmpCompressorThresholdMax(float decibels, bool skipSmoothing) {
    lowBandCompressorThresholdMaxDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::updateDynamicsThresholds(bool skipSmoothing) {
    float low = std::min(lowBandCompressorThresholdMinDb, lowBandCompressorThresholdMaxDb);
    float high = std::max(lowBandCompressorThresholdMinDb, lowBandCompressorThresholdMaxDb);
    float thresholdDb = high + (low - high) * squishAmount;
    lowBandGainComputer.setThreshold(thresholdDb, skipSmoothing);
    float highLow = std::min(highBandCompressorThresholdMinDb, highBandCompressorThresholdMaxDb);
    float highHigh = std::max(highBandCompressorThresholdMinDb, highBandCompressorThresholdMaxDb);
    highBandGainComputer.setThreshold(highHigh + (highLow - highHigh) * squishAmount, skipSmoothing);
}

void HexaBass::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = std::clamp(gainPercent * 0.01f, 0.0f, 1.0f);
    level.setTarget(t * t, skipSmoothing);
}

void HexaBass::setPreAmpCompressorAttack(float milliseconds, bool skipSmoothing) {
    lowBandEnvelopeFollower.setAttackTime(Time<float>::Milliseconds(std::clamp(milliseconds, 0.1f, 100.0f)),
                                          skipSmoothing);
}

void HexaBass::setPreAmpCompressorRelease(float milliseconds, bool skipSmoothing) {
    lowBandEnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(std::clamp(milliseconds, 5.0f, 1500.0f)),
                                           skipSmoothing);
}

void HexaBass::setPowerAmpCompressorAttack(float milliseconds, bool skipSmoothing) {
    highBandEnvelopeFollower.setAttackTime(Time<float>::Milliseconds(std::clamp(milliseconds, 0.1f, 200.0f)),
                                           skipSmoothing);
}

void HexaBass::setPowerAmpCompressorRelease(float milliseconds, bool skipSmoothing) {
    highBandEnvelopeFollower.setReleaseTime(Time<float>::Milliseconds(std::clamp(milliseconds, 5.0f, 2000.0f)),
                                            skipSmoothing);
}

void HexaBass::setMidBoostFrequency(float hertz, bool /*skipSmoothing*/) {
    float frequency = std::clamp(hertz, 200.0f, 3000.0f);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(frequency));
}

void HexaBass::setPowerAmpCompressorThresholdMin(float decibels, bool skipSmoothing) {
    highBandCompressorThresholdMinDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setPowerAmpCompressorThresholdMax(float decibels, bool skipSmoothing) {
    highBandCompressorThresholdMaxDb = std::clamp(decibels, -60.0f, 0.0f);
    updateDynamicsThresholds(skipSmoothing);
}

void HexaBass::setPreAmpMakeup(float decibels, bool skipSmoothing) {
    preAmpMakeupDb = std::clamp(decibels, 0.0f, 48.0f);
    preAmpMakeupGain.setTarget(utils::dB2Mag(preAmpMakeupDb * squishAmount), skipSmoothing);
}

void HexaBass::setPowerAmpMakeup(float decibels, bool skipSmoothing) {
    powerAmpMakeupDb = std::clamp(decibels, 0.0f, 48.0f);
    powerAmpMakeupGain.setTarget(utils::dB2Mag(powerAmpMakeupDb * squishAmount), skipSmoothing);
}

void HexaBass::setPowerAmpShape(float shape, bool skipSmoothing) {
    powerAmpShape.setTarget(std::clamp(shape, POWER_AMP_SHAPE_MIN, POWER_AMP_SHAPE_MAX), skipSmoothing);
}

void HexaBass::setColor(float colorPercent, bool /*skipSmoothing*/) {
    const float t = std::clamp(colorPercent * 0.01f, 0.0f, 1.0f);
    const auto gain = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };
    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(color_data::lowShelfFrequencyHz));
    colorFilter.section(0).setGain(
        Gain<float>::Decibels(gain(color_data::lowShelfGainDb[0], color_data::lowShelfGainDb[1])));
    colorFilter.section(1).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::lowMidFrequencyHz[0], color_data::lowMidFrequencyHz[1])));
    colorFilter.section(1).setGain(
        Gain<float>::Decibels(gain(color_data::lowMidGainDb[0], color_data::lowMidGainDb[1])));
    colorFilter.section(2).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::highMidFrequencyHz[0], color_data::highMidFrequencyHz[1])));
    colorFilter.section(2).setGain(
        Gain<float>::Decibels(gain(color_data::highMidGainDb[0], color_data::highMidGainDb[1])));
    colorFilter.section(3).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::highShelfFrequencyHz[0], color_data::highShelfFrequencyHz[1])));
    colorFilter.section(3).setGain(
        Gain<float>::Decibels(gain(color_data::highShelfGainDb[0], color_data::highShelfGainDb[1])));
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
