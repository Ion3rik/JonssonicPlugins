#include "HexaBass.h"
#include "bass_cabinet_data.h"

#include <algorithm>

namespace jnsc::hexa_bass {
void HexaBass::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    sampleRate = utils::detail::clampSampleRate(newSampleRate);

    // Prepare oversampler
    oversampler.prepare(1, newMaxBlockSize);
    oversampledBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);
    lowBandBuffer.resize(1, newMaxBlockSize);

    // Split at the host rate so the low band bypasses oversampling.
    xover.prepare(1, sampleRate);

    // Prepare interstage filtering for the driven high band:
    // section 0 = anti-fizz lowpass, section 1 = Bite, section 2 = post-preamp highpass.
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 3);
    interstageFilter.section(0).setResponse(Response::Lowpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(1).setResponse(Response::Peak);
    interstageFilter.section(1).setQ(MID_BOOST_Q);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(MID_BOOST_FREQUENCY_HZ));
    interstageFilter.section(2).setResponse(Response::Highpass);
    interstageFilter.section(2).setFrequency(Frequency<float>::Hertz(INTERSTAGE_HIGHPASS_CUTOFF_HZ));
    interstageFilter.section(2).setQ(INTERSTAGE_LOWPASS_Q);
    // Prepare the cabinet filter: peaks, highpass, two shelves, and the Bite complement peak.
    constexpr size_t highpassSection = color_data::numPeaks;
    constexpr size_t firstShelfSection = highpassSection + 1;
    constexpr size_t biteComplementSection = firstShelfSection + 2;
    cabinetFilter.prepare(1, sampleRate, biteComplementSection + 1);
    for (size_t i = 0; i < color_data::numPeaks; ++i) {
        cabinetFilter.section(i).setResponse(Response::Peak);
        cabinetFilter.section(i).setQ(color_data::peaks[i][4]);
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(color_data::peaks[i][2]));
    }
    cabinetFilter.section(highpassSection).setResponse(Response::Highpass);
    cabinetFilter.section(highpassSection).setQ(color_data::highpassQ);
    for (size_t i = firstShelfSection; i < firstShelfSection + 2; ++i) {
        cabinetFilter.section(i).setResponse(Response::Highshelf);
        cabinetFilter.section(i).setQ(color_data::shelfQ);
    }
    cabinetFilter.section(biteComplementSection).setResponse(Response::Peak);
    cabinetFilter.section(biteComplementSection).setQ(MID_BOOST_Q);
    cabinetFilter.section(biteComplementSection).setGain(Gain<float>::Decibels(0.0f));
    // One feedforward compressor with program-dependent attack and release.
    preAmpCompressor.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpCompressor.setRatio(SQUISH_RATIO, true);
    preAmpCompressor.setKnee(SQUISH_KNEE_DB, true);
    preAmpCompressor.setAttackTimeRange(COMPRESSOR_ATTACK_MIN_MS, COMPRESSOR_ATTACK_MAX_MS);
    preAmpCompressor.setReleaseTimeRange(COMPRESSOR_RELEASE_MIN_MS, COMPRESSOR_RELEASE_MAX_MS);
    preAmpCompressor.setModulationRange(COMPRESSOR_MODULATION_MIN_DB, COMPRESSOR_MODULATION_MAX_DB);

    lowBandCompressor.prepare(1, sampleRate);
    lowBandCompressor.setThreshold(LOW_BAND_COMPRESSOR_THRESHOLD_DB, true);
    lowBandCompressor.setRatio(LOW_BAND_COMPRESSOR_RATIO, true);
    lowBandCompressor.setKnee(LOW_BAND_COMPRESSOR_KNEE_DB, true);
    lowBandCompressor.setAttackTime(LOW_BAND_COMPRESSOR_ATTACK_MS);
    lowBandCompressor.setReleaseTime(LOW_BAND_COMPRESSOR_RELEASE_MS);

    const auto oversamplerLatency = static_cast<float>(oversampler.getLatencySamples());
    lowBandDelay.prepare(1, sampleRate, Time<float>::Samples(oversamplerLatency));
    lowBandDelay.setDelay(Time<float>::Samples(oversamplerLatency), true);

    // SET DSP PARAM SMOOTHING
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, sampleRate);
    makeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    levelDriveCompensation.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    lowBandGain.prepare(1, sampleRate);
    lowBandMakeupGain.prepare(1, sampleRate);
    highBandGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    makeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    levelDriveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandMakeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    highBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    preAmpBias.setTarget(0.2f, true);
    powerAmpBias.setTarget(0.0f, true);
    lowBandMakeupGain.setTarget(1.0f, true);
    levelDriveCompensation.setTarget(1.0f, true);
    updateDynamicsThresholds(true);
    setMakeup(makeupDb, true);
    setResonance(100.0f, true);
}

void HexaBass::reset() {
    oversampler.reset();
    interstageFilter.reset();
    cabinetFilter.reset();
    preAmpCompressor.reset();
    lowBandCompressor.reset();
    lowBandDelay.reset();
    oversampledBuffer.clear();
    lowBandBuffer.clear();
}

void HexaBass::processBlock(const float* input, float* output, size_t numSamples) {
    float* outputs[] = {output};

    // Split before the nonlinear amp path.
    for (size_t n = 0; n < numSamples; ++n) {
        const auto bands = xover.processSample(0, input[n]);
        const float lowBand = lowBandCompressor.processSample(0, bands[0], bands[0]);
        const float lowBandMakeup = lowBandMakeupGain.getNextValue(0);
        lowBandBuffer[0][n] =
            lowBandDelay.processSample(0, lowBand * lowBandMakeup * lowBandGain.getNextValue(0));
        outputs[0][n] = bands[1];
    }

    // Only the driven high band enters the oversampled amp path.
    const float* highBandInput[] = {output};
    size_t numOversampledSamples =
        oversampler.upsample(highBandInput, oversampledBuffer.writePtrs(), numSamples);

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

        // Interstage filtering
        float interstageOutput = interstageFilter.processSample(0, compressedPreAmpOutput);

        // The power-amp stage processes only the driven upper band.
        const float driveGain = drive.getNextValue(0);
        const float effectiveDriveGain = driveGain;
        float compressed = interstageOutput * effectiveDriveGain;

        float powerAmpIn = compressed;
        float shape = powerAmpShape.getNextValue(0);
        const float powerBias = powerAmpBias.getNextValue(0);
        float powerAmpOutput =
            waveshaper.processSample(powerAmpIn + powerBias, shape) - waveshaper.processSample(powerBias, shape);

        powerAmpOutput *= levelDriveCompensation.getNextValue(0);
        oversampledBuffer[0][n] = powerAmpOutput * highBandGain.getNextValue(0);
    }

    // Downsample
    oversampler.downsample(oversampledBuffer.readPtrs(), outputs, numSamples);

    // Post-filter processing
    cabinetFilter.processBlock(outputs, outputs, numSamples);
    for (size_t n = 0; n < numSamples; ++n)
        outputs[0][n] = (outputs[0][n] + lowBandBuffer[0][n]) * level.getNextValue(0);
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
    cabinetFilter.section(color_data::numPeaks + 3)
        .setGain(Gain<float>::Decibels(-biteDb * FOCUS_COMPENSATION_MODIFIER));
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
    cabinetFilter.section(color_data::numPeaks + 3).setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaBass::setMakeup(float decibels, bool skipSmoothing) {
    makeupDb = decibels;
    makeupGain.setTarget(utils::dB2Mag(makeupDb * squishAmount), skipSmoothing);
}

void HexaBass::setLowBandMakeup(float decibels, bool skipSmoothing) {
    lowBandMakeupGain.setTarget(utils::dB2Mag(decibels), skipSmoothing);
}

void HexaBass::setLowBandThreshold(float decibels, bool skipSmoothing) {
    lowBandCompressor.setThreshold(decibels, skipSmoothing);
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
    colorPercent = std::clamp(colorPercent, 0.0f, 100.0f);
    this->colorAmount = colorPercent;
    const float t = colorPercent * 0.01f;
    const auto lerp = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };

    const float highpassHz = geometric(color_data::highpassFrequencyHz[0], color_data::highpassFrequencyHz[1]);
    for (size_t i = 0; i < color_data::numPeaks; ++i) {
        const auto& p = color_data::peaks[i];
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(lerp(p[0], p[1]) * resonanceAmount));
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(geometric(p[2], p[3])));
        cabinetFilter.section(i).setQ(geometric(p[4], p[5]));
    }

    constexpr size_t highpassSection = color_data::numPeaks;
    constexpr size_t firstShelfSection = highpassSection + 1;
    cabinetFilter.section(highpassSection).setFrequency(Frequency<float>::Hertz(highpassHz));
    const float shelfFrequency = geometric(color_data::shelfFrequencyHz[0], color_data::shelfFrequencyHz[1]);
    const float shelfGain = lerp(color_data::shelfGainDb[0], color_data::shelfGainDb[1]);
    for (size_t i = firstShelfSection; i < firstShelfSection + 2; ++i) {
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(shelfFrequency));
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(shelfGain * 0.5f));
    }
}

void HexaBass::setResonance(float resonancePercent, bool skipSmoothing) {
    resonanceAmount = std::clamp(resonancePercent, 0.0f, 100.0f) * 0.01f;
    setColor(colorAmount, skipSmoothing);
}

void HexaBass::setTiltFrequency(float hertz, bool /*skipSmoothing*/) {
    // In bass mode, the tilt pivot is the crossover between the clean and driven bands.
    xover.setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaBass::setTilt(float tiltPercent, bool skipSmoothing) {
    const float t = std::clamp(tiltPercent * 0.01f, 0.0f, 1.0f);
    const float angle = t * utils::pi_over_2<float>;
    lowBandGain.setTarget(std::cos(angle), skipSmoothing);
    highBandGain.setTarget(std::sin(angle), skipSmoothing);
}

} // namespace jnsc::hexa_bass
