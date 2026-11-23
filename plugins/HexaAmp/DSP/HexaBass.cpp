#include "HexaBass.h"
#include "color_data.h"

namespace jnsc::hexa_bass {
void HexaBass::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    sampleRate = utils::detail::clampSampleRate(newSampleRate);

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

    // Prepare post color filter (highpass + low-pass only).
    colorFilter.prepare(1, sampleRate, 2);
    colorFilter.section(0).setResponse(Response::Highpass);
    colorFilter.section(0).setQ(color_data::highpassQ);
    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(color_data::highpassFrequencyHz[0]));

    colorFilter.section(1).setResponse(Response::Lowpass);
    colorFilter.section(1).setQ(color_data::lowpassQ);

    // One feedforward compressor with program-dependent attack and release.
    preAmpCompressor.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpCompressor.setRatio(SQUISH_RATIO, true);
    preAmpCompressor.setKnee(SQUISH_KNEE_DB, true);
    preAmpCompressor.setAttackTimeRange(COMPRESSOR_ATTACK_MIN_MS, COMPRESSOR_ATTACK_MAX_MS);
    preAmpCompressor.setReleaseTimeRange(COMPRESSOR_RELEASE_MIN_MS, COMPRESSOR_RELEASE_MAX_MS);
    preAmpCompressor.setModulationRange(COMPRESSOR_MODULATION_MIN_DB, COMPRESSOR_MODULATION_MAX_DB);

    // SET DSP PARAM SMOOTHING
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    makeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    colorDriveCompensation.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    levelDriveCompensation.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    highBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    makeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    colorDriveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    levelDriveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    highBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    preAmpBias.setTarget(0.2f, true);
    powerAmpBias.setTarget(0.0f, true);
    colorDriveCompensation.setTarget(1.0f, true);
    levelDriveCompensation.setTarget(1.0f, true);
    updateDynamicsThresholds(true);
    setMakeup(makeupDb, true);
}

void HexaBass::reset() {
    preFilter.reset();
    oversampler.reset();
    interstageFilter.reset();
    colorFilter.reset();
    preAmpCompressor.reset();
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
        const float preBias = preAmpBias.getNextValue(0);
        float preAmpOutput = waveshaper.processSample(PRE_AMP_GAIN_LIN * in + preBias, PRE_AMP_SHAPE) -
                             waveshaper.processSample(preBias, PRE_AMP_SHAPE);

        // Program-dependent recovery: stronger gain reduction selects a longer
        // release, giving the compressor a smooth, opto-inspired recovery tail.
        float compressedPreAmpOutput = preAmpCompressor.processSample(0, preAmpOutput, preAmpOutput);
        compressedPreAmpOutput *= makeupGain.getNextValue(0);

        // Crossover
        auto xoverout = xover.processSample(0, compressedPreAmpOutput);
        auto lowband = xoverout[0];
        auto highband = xoverout[1];

        float compressedLowBand = lowband;

        // Interstage filtering
        float interstageOutput = interstageFilter.processSample(0, highband);

        // Keep the sub band clean and stable; the power amp compressor controls
        // the driven upper band without pumping the fundamental along with it.
        const float driveGain = drive.getNextValue(0);
        const float effectiveDriveGain = driveGain * colorDriveCompensation.getNextValue(0);
        float compressed = interstageOutput * effectiveDriveGain;

        float powerAmpIn = compressed;
        float shape = powerAmpShape.getNextValue(0);
        const float powerBias = powerAmpBias.getNextValue(0);
        float powerAmpOutput =
            waveshaper.processSample(powerAmpIn + powerBias, shape) - waveshaper.processSample(powerBias, shape);

        powerAmpOutput *= levelDriveCompensation.getNextValue(0);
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
    float t = drivePercent * 0.01f;
    float driveDb = DRIVE_MIN_DB + (DRIVE_MAX_DB - DRIVE_MIN_DB) * t;
    float compensationDb = -driveDb * DRIVE_COMPENSATION_MODIFIER;
    drive.setTarget(utils::dB2Mag(driveDb), skipSmoothing);
    levelDriveCompensation.setTarget(utils::dB2Mag(compensationDb), skipSmoothing);
}

void HexaBass::setBite(float bitePercent, bool skipSmoothing) {
    const float t = bitePercent * 0.01f;
    const float biteDb = MID_BOOST_MIN_DB + (MID_BOOST_MAX_DB - MID_BOOST_MIN_DB) * t;
    interstageFilter.section(1).setGain(Gain<float>::Decibels(biteDb));
}

void HexaBass::setSquish(float squishPercent, bool skipSmoothing) {
    squishAmount = squishPercent * 0.01f;
    updateDynamicsThresholds(skipSmoothing);
    setMakeup(makeupDb, skipSmoothing);
}

void HexaBass::updateDynamicsThresholds(bool skipSmoothing) {
    const float thresholdLow = std::min(COMPRESSOR_THRESHOLD_MIN_DB, COMPRESSOR_THRESHOLD_MAX_DB);
    const float thresholdHigh = std::max(COMPRESSOR_THRESHOLD_MIN_DB, COMPRESSOR_THRESHOLD_MAX_DB);
    const float thresholdDb = thresholdHigh + (thresholdLow - thresholdHigh) * squishAmount;
    preAmpCompressor.setThreshold(thresholdDb, skipSmoothing);
}

void HexaBass::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = gainPercent * 0.01f;
    level.setTarget(t * t, skipSmoothing);
}

void HexaBass::setMidBoostFrequency(float hertz, bool /*skipSmoothing*/) {
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaBass::setMakeup(float decibels, bool skipSmoothing) {
    makeupDb = decibels;
    makeupGain.setTarget(utils::dB2Mag(makeupDb * squishAmount), skipSmoothing);
}

void HexaBass::setPreAmpBias(float bias, bool skipSmoothing) {
    preAmpBias.setTarget(bias, skipSmoothing);
}

void HexaBass::setPowerAmpBias(float bias, bool skipSmoothing) {
    powerAmpBias.setTarget(bias, skipSmoothing);
}

void HexaBass::setPowerAmpShape(float shape, bool skipSmoothing) {
    powerAmpShape.setTarget(shape, skipSmoothing);
}

void HexaBass::setColor(float colorPercent, bool skipSmoothing) {
    const float t = colorPercent * 0.01f;
    const auto lerp = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };

    // Strong vintage (0) -> modern (100) contour.
    const float lowMidDb = lerp(color_data::lowMidGainDb[0], color_data::lowMidGainDb[1]);
    const float highpassHz = geometric(color_data::highpassFrequencyHz[0], color_data::highpassFrequencyHz[1]);
    const float lowpassHz = geometric(color_data::lowpassFrequencyHz[0], color_data::lowpassFrequencyHz[1]);

    // Pre-power-amp low-mid contour: vintage is fuller, modern is more scooped.
    interstageFilter.section(2).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::lowMidFrequencyHz[0], color_data::lowMidFrequencyHz[1])));
    interstageFilter.section(2).setGain(Gain<float>::Decibels(lowMidDb));
    float driveCompensationLinear = utils::dB2Mag(-lowMidDb * DRIVE_COMPENSATION_MODIFIER);
    colorDriveCompensation.setTarget(driveCompensationLinear, skipSmoothing);

    colorFilter.section(0).setFrequency(Frequency<float>::Hertz(highpassHz));
    colorFilter.section(1).setFrequency(Frequency<float>::Hertz(lowpassHz));
}

void HexaBass::setTiltFrequency(float hertz, bool /*skipSmoothing*/) {
    // In bass mode, the tilt pivot is the crossover between the clean and driven bands.
    xover.setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaBass::setTilt(float tiltPercent, bool skipSmoothing) {
    const float t = tiltPercent * 0.01f;
    const float lowBandAttenuation = std::max(0.0f, (t - 0.5f) * 2.0f) * BAND_TILT_MAX_DB;
    const float highBandAttenuation = std::max(0.0f, (0.5f - t) * 2.0f) * BAND_TILT_MAX_DB;
    lowBandGain.setTarget(utils::dB2Mag(-lowBandAttenuation), skipSmoothing);
    highBandGain.setTarget(utils::dB2Mag(-highBandAttenuation), skipSmoothing);
}

} // namespace jnsc::hexa_bass
