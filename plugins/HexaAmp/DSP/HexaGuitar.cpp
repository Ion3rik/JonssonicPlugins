#include "HexaGuitar.h"
#include "guitar_cabinet_data.h"

#include <algorithm>

namespace jnsc::hexa_guitar {
void HexaGuitar::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    sampleRate = utils::detail::clampSampleRate(newSampleRate);

    // Prepare oversampler
    oversampler.prepare(1, newMaxBlockSize);
    oversampledBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);

    // Prepare two sections for pre-filter: highpass, tilt
    preFilter.prepare(1, sampleRate, 2);

    // HIGHPASS
    preFilter.section(0).setResponse(Response::Highpass);
    preFilter.section(0).setFrequency(Frequency<float>::Hertz(PRE_HIGH_PASS_CUTOFF_HZ));

    // TILT
    preFilter.section(1).setResponse(Response::Tilt);
    preFilter.section(1).setFrequency(Frequency<float>::Hertz(PRE_TILT_FREQUENCY_HZ));
    preFilter.section(1).setQ(PRE_TILT_Q);

    // Prepare interstage highpass, lowpass, and mid boost
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 3);
    interstageFilter.section(0).setResponse(Response::Highpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_HIGHPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_HIGHPASS_Q);
    interstageFilter.section(1).setResponse(Response::Lowpass);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(1).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(2).setResponse(Response::Peak);
    interstageFilter.section(2).setQ(MID_BOOST_Q);

    constexpr size_t highpassSection = color_data::numPeaks;
    constexpr size_t firstShelfSection = highpassSection + 1;
    constexpr size_t firstLowpassSection = firstShelfSection + 2;
    constexpr size_t biteComplementSection = firstLowpassSection + 2;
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
    cabinetFilter.section(firstLowpassSection).setResponse(Response::Lowpass);
    cabinetFilter.section(firstLowpassSection).setQ(color_data::lowpassQ[0]);
    cabinetFilter.section(firstLowpassSection + 1).setResponse(Response::Lowpass);
    cabinetFilter.section(firstLowpassSection + 1).setQ(color_data::lowpassQ[1]);
    cabinetFilter.section(biteComplementSection).setResponse(Response::Peak);
    cabinetFilter.section(biteComplementSection).setQ(MID_BOOST_Q);
    cabinetFilter.section(biteComplementSection).setGain(Gain<float>::Decibels(0.0f));
    preAmpCompressor.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpCompressor.setRatio(SQUISH_RATIO, true);
    preAmpCompressor.setKnee(SQUISH_KNEE_DB, true);
    preAmpCompressor.setAttackTimeRange(COMPRESSOR_ATTACK_MIN_MS, COMPRESSOR_ATTACK_MAX_MS);
    preAmpCompressor.setReleaseTimeRange(COMPRESSOR_RELEASE_MIN_MS, COMPRESSOR_RELEASE_MAX_MS);
    preAmpCompressor.setModulationRange(COMPRESSOR_MODULATION_MIN_DB, COMPRESSOR_MODULATION_MAX_DB);

    // SET DSP PARAM SMOOTHING
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    driveCompensation.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    makeupGain.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    driveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    makeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setTarget(0.0f, true);
    powerAmpBias.setTarget(0.0f, true);
    updateDynamicsThresholds(true);
    setMakeup(makeupDb, true);
    setResonance(100.0f, true);
}

void HexaGuitar::reset() {
    preFilter.reset();
    oversampler.reset();
    interstageFilter.reset();
    cabinetFilter.reset();
    preAmpCompressor.reset();
    oversampledBuffer.clear();
    drive.reset();
    driveCompensation.reset();
}

void HexaGuitar::processBlock(const float* input, float* output, size_t numSamples) {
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
        float compressedPreAmpOutput = preAmpCompressor.processSample(0, preAmpOutput, preAmpOutput);
        compressedPreAmpOutput *= makeupGain.getNextValue(0);

        // Interstage filtering
        float interstageOutput = interstageFilter.processSample(0, compressedPreAmpOutput);

        // Process the power stage
        const float driveGain = drive.getNextValue(0);
        float powerAmpIn = interstageOutput * driveGain;
        float shape = powerAmpShape.getNextValue(0);
        const float powerBias = powerAmpBias.getNextValue(0);
        float powerAmpOutput =
            waveshaper.processSample(powerAmpIn + powerBias, shape) - waveshaper.processSample(powerBias, shape);

        powerAmpOutput *= driveCompensation.getNextValue(0);
        oversampledBuffer[0][n] = powerAmpOutput;

        // Apply level gain
        oversampledBuffer[0][n] *= level.getNextValue(0);
    }

    // Downsample
    oversampler.downsample(oversampledBuffer.readPtrs(), outputs, numSamples);

    // Post-filter processing
    cabinetFilter.processBlock(outputs, outputs, numSamples);
}

void HexaGuitar::setDrive(float drivePercent, bool skipSmoothing) {
    // Implementation for setting drive
    float t = drivePercent * 0.01f;
    float driveDb = DRIVE_MIN_DB + (DRIVE_MAX_DB - DRIVE_MIN_DB) * t;
    drive.setTarget(utils::dB2Mag(driveDb), skipSmoothing);
    driveCompensation.setTarget(utils::dB2Mag(-driveDb * DRIVE_COMPENSATION_MODIFIER));
}

void HexaGuitar::setBite(float bitePercent, bool skipSmoothing) {
    // Implementation for setting bite
    float biteDb = MID_BOOST_MIN_DB + (MID_BOOST_MAX_DB - MID_BOOST_MIN_DB) * (bitePercent * 0.01);
    interstageFilter.section(2).setGain(Gain<float>::Decibels(biteDb));
    cabinetFilter.section(color_data::numPeaks + 5)
        .setGain(Gain<float>::Decibels(-biteDb * FOCUS_COMPENSATION_MODIFIER));
}

void HexaGuitar::setSquish(float squishPercent, bool skipSmoothing) {
    squishAmount = squishPercent * 0.01f;
    updateDynamicsThresholds(skipSmoothing);
    setMakeup(makeupDb, skipSmoothing);
}

void HexaGuitar::updateDynamicsThresholds(bool skipSmoothing) {
    const float thresholdLow = std::min(COMPRESSOR_THRESHOLD_MIN_DB, COMPRESSOR_THRESHOLD_MAX_DB);
    const float thresholdHigh = std::max(COMPRESSOR_THRESHOLD_MIN_DB, COMPRESSOR_THRESHOLD_MAX_DB);
    const float thresholdDb = thresholdHigh + (thresholdLow - thresholdHigh) * squishAmount;
    preAmpCompressor.setThreshold(thresholdDb, skipSmoothing);
}

void HexaGuitar::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = gainPercent * 0.01f;
    level.setTarget(t * t, skipSmoothing);
}

void HexaGuitar::setMidBoostFrequency(float hertz, bool /*skipSmoothing*/) {
    interstageFilter.section(2).setFrequency(Frequency<float>::Hertz(hertz));
    cabinetFilter.section(color_data::numPeaks + 5).setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaGuitar::setMakeup(float decibels, bool skipSmoothing) {
    makeupDb = decibels;
    makeupGain.setTarget(utils::dB2Mag(makeupDb * squishAmount), skipSmoothing);
}

void HexaGuitar::setPowerAmpShape(float shape, bool skipSmoothing) {
    powerAmpShape.setTarget(shape, skipSmoothing);
}

void HexaGuitar::setPreAmpBias(float bias, bool skipSmoothing) {
    preAmpBias.setTarget(bias, skipSmoothing);
}

void HexaGuitar::setPowerAmpBias(float bias, bool skipSmoothing) {
    powerAmpBias.setTarget(bias, skipSmoothing);
}

void HexaGuitar::setColor(float colorPercent, bool skipSmoothing) {
    colorPercent = std::clamp(colorPercent, 0.0f, 100.0f);
    colorAmount = colorPercent;
    const float t = colorPercent * 0.01f;
    const auto gain = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };
    for (size_t i = 0; i < color_data::numPeaks; ++i) {
        const auto& p = color_data::peaks[i];
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(gain(p[0], p[1]) * resonanceAmount));
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(geometric(p[2], p[3])));
        cabinetFilter.section(i).setQ(geometric(p[4], p[5]));
    }

    constexpr size_t highpassSection = color_data::numPeaks;
    constexpr size_t firstShelfSection = highpassSection + 1;
    constexpr size_t firstLowpassSection = firstShelfSection + 2;
    cabinetFilter.section(highpassSection).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::highpassFrequencyHz[0], color_data::highpassFrequencyHz[1])));
    const float shelfFrequency = geometric(color_data::shelfFrequencyHz[0], color_data::shelfFrequencyHz[1]);
    const float shelfGain = gain(color_data::shelfGainDb[0], color_data::shelfGainDb[1]);
    for (size_t i = firstShelfSection; i < firstShelfSection + 2; ++i) {
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(shelfFrequency));
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(shelfGain * 0.5f));
    }
    const float lowpassFrequency = geometric(color_data::lowpassFrequencyHz[0], color_data::lowpassFrequencyHz[1]);
    cabinetFilter.section(firstLowpassSection).setFrequency(Frequency<float>::Hertz(lowpassFrequency));
    cabinetFilter.section(firstLowpassSection + 1).setFrequency(Frequency<float>::Hertz(lowpassFrequency));
}

void HexaGuitar::setResonance(float resonancePercent, bool skipSmoothing) {
    resonanceAmount = std::clamp(resonancePercent, 0.0f, 100.0f) * 0.01f;
    setColor(colorAmount, skipSmoothing);
}

void HexaGuitar::setTiltFrequency(float hertz, bool /*skipSmoothing*/) {
    preFilter.section(1).setFrequency(Frequency<float>::Hertz(hertz));
}

void HexaGuitar::setTilt(float tiltPercent, bool skipSmoothing) {
    // Implementation for setting body
    float tiltDb = PRE_TILT_MIN_DB + (PRE_TILT_MAX_DB - PRE_TILT_MIN_DB) * (tiltPercent * 0.01);
    preFilter.section(1).setGain(Gain<float>::Decibels(tiltDb));
}

} // namespace jnsc::hexa_guitar
