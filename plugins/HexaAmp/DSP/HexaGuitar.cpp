#include "HexaGuitar.h"
#include "guitar_cabinet_data.h"

#include <algorithm>
#include <cmath>

namespace jnsc::hexa_guitar {
namespace {
constexpr size_t highpassSection = color_data::numPeaks;
constexpr size_t firstShelfSection = highpassSection + 1;
constexpr size_t firstLowpassSection = firstShelfSection + 2;
constexpr size_t biteComplementSection = firstLowpassSection + 2;

template <typename T> const T* const* mono(const T*& channel) {
    return &channel;
}

template <typename T> T* const* mono(T*& channel) {
    return &channel;
}
} // namespace

void HexaGuitar::prepare(size_t newMaxBlockSize, float newSampleRate) {
    using Response = BiquadFilter<float>::Response;

    // Store global parameters
    sampleRate = utils::detail::clampSampleRate(newSampleRate);

    // Prepare oversampler
    oversampler.prepare(1, newMaxBlockSize);
    oversampledBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);
    compressionBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);
    biasDemandBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);
    supplySagDemandBuffer.resize(1, OVERSAMPLING_FACTOR * newMaxBlockSize);

    // Pre-filter the input and apply the global tilt before the amp stages.
    preFilter.prepare(1, sampleRate, 2, CONTROL_RATE_HZ);

    preFilter.section(0).setResponse(Response::Highpass);
    preFilter.section(0).setFrequency(Frequency<float>::Hertz(PRE_HIGH_PASS_CUTOFF_HZ));
    preFilter.section(1).setResponse(Response::Tilt);
    preFilter.section(1).setFrequency(Frequency<float>::Hertz(TILT_FREQUENCY_HZ));
    preFilter.section(1).setQ(TILT_Q);
    preFilter.section(1).setGain(Gain<float>::Decibels(0.0f));
    preFilter.setParameterSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    // Prepare interstage highpass, lowpass, and mid boost
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 3, OVERSAMPLING_FACTOR * CONTROL_RATE_HZ);
    interstageFilter.section(0).setResponse(Response::Highpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_HIGHPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_HIGHPASS_Q);
    interstageFilter.section(1).setResponse(Response::Lowpass);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(1).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(2).setResponse(Response::Peak);
    interstageFilter.section(2).setQ(MID_BOOST_Q);
    interstageFilter.setParameterSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    cabinetFilter.prepare(1, sampleRate, biteComplementSection + 1, CONTROL_RATE_HZ);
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
    cabinetFilter.setParameterSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    // SET DSP PARAM SMOOTHING
    const float oversampledRate = OVERSAMPLING_FACTOR * sampleRate;
    preAmpDrive.prepare(1, oversampledRate);
    drive.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    driveCompensation.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    level.prepare(1, sampleRate);
    squishIntensity.prepare(1, oversampledRate);
    powerAmpShape.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    preAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    powerAmpBias.prepare(1, OVERSAMPLING_FACTOR * sampleRate);
    squishMaxGainReductionDb.prepare(1, oversampledRate);
    biasMemoryMax.prepare(1, oversampledRate);
    supplySagMaxDb.prepare(1, oversampledRate);
    preAmpDrive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    driveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    squishIntensity.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    squishMaxGainReductionDb.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    biasMemoryMax.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    supplySagMaxDb.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    compressionFollower.prepare(1, oversampledRate);
    compressionFollower.setAttackTime(Time<float>::Milliseconds(SQUISH_GAIN_ATTACK_MS), true);
    compressionFollower.setReleaseTime(Time<float>::Milliseconds(SQUISH_GAIN_RELEASE_MS), true);
    compressionGainComputer.prepare(1, oversampledRate);
    compressionGainComputer.setThreshold(SQUISH_COMPRESSION_THRESHOLD_DB, true);
    compressionGainComputer.setRatio(SQUISH_COMPRESSION_RATIO, true);
    compressionGainComputer.setKnee(SQUISH_COMPRESSION_KNEE_DB, true);
    biasMemoryFollower.prepare(1, oversampledRate);
    biasMemoryFollower.setAttackTime(Time<float>::Milliseconds(BIAS_MEMORY_ATTACK_MS), true);
    biasMemoryFollower.setReleaseTime(Time<float>::Milliseconds(BIAS_MEMORY_RELEASE_MS), true);
    supplySagFollower.prepare(1, oversampledRate);
    supplySagFollower.setAttackTime(Time<float>::Milliseconds(SUPPLY_SAG_ATTACK_MS), true);
    supplySagFollower.setReleaseTime(Time<float>::Milliseconds(SUPPLY_SAG_RELEASE_MS), true);

    preAmpBias.setTarget(0.0f, true);
    powerAmpBias.setTarget(0.0f, true);
    squishMaxGainReductionDb.setTarget(SQUISH_MAX_GAIN_REDUCTION_DB, true);
    biasMemoryMax.setTarget(BIAS_MEMORY_MAX, true);
    supplySagMaxDb.setTarget(SUPPLY_SAG_MAX_DB, true);
    preAmpDrive.setTarget(1.0f, true);
    drive.setTarget(1.0f, true);
    driveCompensation.setTarget(1.0f, true);
    setSquish(0.0f, true);
    setColor(50.0f, true);
    setResonance(100.0f, true);
    setBite(0.0f, true);
    setMidBoostFrequency(600.0f, true);
    setTilt(50.0f, true);
    setTiltFrequency(TILT_FREQUENCY_HZ, true);
}

void HexaGuitar::reset() {
    preFilter.reset();
    oversampler.reset();
    interstageFilter.reset();
    cabinetFilter.reset();
    oversampledBuffer.clear();
    compressionBuffer.clear();
    biasDemandBuffer.clear();
    supplySagDemandBuffer.clear();
    compressionFollower.reset();
    biasMemoryFollower.reset();
    supplySagFollower.reset();
    preAmpDrive.reset();
    drive.reset();
    driveCompensation.reset();
    squishIntensity.reset();
    squishMaxGainReductionDb.reset();
    biasMemoryMax.reset();
    supplySagMaxDb.reset();
}

void HexaGuitar::processBlock(const float* input, float* output, size_t numSamples) {
    // Pre-filter processing
    preFilter.processBlock(mono(input), mono(output), numSamples);

    // Upsample
    size_t numOversampledSamples =
        oversampler.upsample(mono(output), oversampledBuffer.writePtrs(), numSamples);

    // Pre amp processing
    for (size_t n = 0; n < numOversampledSamples; ++n) {
        const float in = oversampledBuffer[0][n];
        const float preBias = preAmpBias.getNextValue(0);
        const float preAmpGain = preAmpDrive.getNextValue(0);
        oversampledBuffer[0][n] =
            waveshaper.processSample(preAmpGain * in + preBias, PRE_AMP_SHAPE) -
            waveshaper.processSample(preBias, PRE_AMP_SHAPE);
    }

    // Interstage filtering
    interstageFilter.processBlock(
        oversampledBuffer.readPtrs(), oversampledBuffer.writePtrs(), numOversampledSamples);

    // Compression envelope
    compressionFollower.processBlock(
        oversampledBuffer.readPtrs(), compressionBuffer.writePtrs(), numOversampledSamples);

    // Bias memory and supply sag demands
    for (size_t n = 0; n < numOversampledSamples; ++n) {
        const float compressionEnvelope =
            std::max(compressionBuffer[0][n], 1.0e-6f);
        const float envelopeDb = utils::mag2dB(compressionEnvelope);
        biasDemandBuffer[0][n] =
            std::clamp((envelopeDb - BIAS_MEMORY_START_DB) / BIAS_MEMORY_RANGE_DB, 0.0f, 1.0f);
        supplySagDemandBuffer[0][n] =
            std::clamp((envelopeDb - SUPPLY_SAG_START_DB) / SUPPLY_SAG_RANGE_DB, 0.0f, 1.0f);
    }

    biasMemoryFollower.processBlock(
        biasDemandBuffer.readPtrs(), biasDemandBuffer.writePtrs(), numOversampledSamples);

    supplySagFollower.processBlock(supplySagDemandBuffer.readPtrs(),
                                   supplySagDemandBuffer.writePtrs(),
                                   numOversampledSamples);

    // Convert the compression envelope to gain reduction in dB.
    compressionGainComputer.processBlock(
        compressionBuffer.readPtrs(), compressionBuffer.writePtrs(), numOversampledSamples);

    // Power stage with envelope-driven compression, bias memory, and supply sag.
    for (size_t n = 0; n < numOversampledSamples; ++n) {
        const float interstageOutput = oversampledBuffer[0][n];
        const float squish = squishIntensity.getNextValue(0);
        const float maxGainReductionDb = squishMaxGainReductionDb.getNextValue(0);
        const float gainReductionDb =
            std::min(maxGainReductionDb, -compressionBuffer[0][n] * squish);

        const float biasMemory = biasDemandBuffer[0][n];
        const float maxBiasMemory = biasMemoryMax.getNextValue(0);
        const float dynamicBias = -maxBiasMemory * squish * biasMemory;

        const float supplySag = supplySagDemandBuffer[0][n];
        const float maxSupplySagDb = supplySagMaxDb.getNextValue(0);
        const float headroomReductionDb = maxSupplySagDb * squish * supplySag;
        const float compressionGain = utils::dB2Mag(-gainReductionDb);
        const float supplyHeadroom = utils::dB2Mag(-headroomReductionDb);

        // Process the power stage with the original user bias plus slow bias memory.
        const float driveGain = drive.getNextValue(0);
        const float powerAmpIn = interstageOutput * driveGain * compressionGain;
        const float shape = powerAmpShape.getNextValue(0);
        const float powerBias = powerAmpBias.getNextValue(0);
        const float effectivePowerBias = powerBias + dynamicBias;
        // Lower headroom drives the shaper harder while lowering its output ceiling.
        const float headroomScaledInput = powerAmpIn / supplyHeadroom;
        const float headroomScaledBias = effectivePowerBias / supplyHeadroom;
        float powerAmpOutput = supplyHeadroom *
                               (waveshaper.processSample(headroomScaledInput + headroomScaledBias, shape) -
                                waveshaper.processSample(headroomScaledBias, shape));

        const float fixedMakeupDb = SQUISH_FIXED_MAKEUP_MODIFIER * maxGainReductionDb * squish;
        powerAmpOutput *= utils::dB2Mag(fixedMakeupDb);
        powerAmpOutput *= driveCompensation.getNextValue(0);
        oversampledBuffer[0][n] = powerAmpOutput;
    }

    // Downsample
    oversampler.downsample(oversampledBuffer.readPtrs(), mono(output), numSamples);

    const float* cabinetInput = output;
    cabinetFilter.processBlock(mono(cabinetInput), mono(output), numSamples);

    // Post-filter processing
    level.applyToBuffer(mono(output), numSamples);
}

void HexaGuitar::setDrive(float drivePercent, bool skipSmoothing) {
    const float t = std::clamp(drivePercent * 0.01f, 0.0f, 1.0f);
    const float preAmpDriveDb = PRE_AMP_DRIVE_MAX_DB * std::pow(t, PRE_AMP_DRIVE_CURVE);
    const float powerAmpDriveDb = POWER_AMP_DRIVE_MAX_DB * std::pow(t, POWER_AMP_DRIVE_CURVE);
    preAmpDrive.setTarget(utils::dB2Mag(preAmpDriveDb), skipSmoothing);
    drive.setTarget(utils::dB2Mag(powerAmpDriveDb), skipSmoothing);
    const float combinedDriveDb = preAmpDriveDb + powerAmpDriveDb;
    driveCompensation.setTarget(
        utils::dB2Mag(-combinedDriveDb * DRIVE_COMPENSATION_MODIFIER), skipSmoothing);
}

void HexaGuitar::setBite(float biteValue, bool skipSmoothing) {
    bitePercent = std::clamp(biteValue, 0.0f, 100.0f);
    if (sampleRate <= 0.0f)
        return;
    updateInterstageBiteFilter(bitePercent, midBoostFrequencyHz, skipSmoothing);
    updateCabinetBiteFilter(bitePercent, midBoostFrequencyHz, skipSmoothing);
}

void HexaGuitar::setSquish(float squishPercent, bool skipSmoothing) {
    const float t = std::clamp(squishPercent * 0.01f, 0.0f, 1.0f);
    squishIntensity.setTarget(t * t, skipSmoothing);
}

void HexaGuitar::setSquishMaxGainReduction(float decibels, bool skipSmoothing) {
    squishMaxGainReductionDb.setTarget(decibels, skipSmoothing);
}

void HexaGuitar::setBiasMemoryMax(float bias, bool skipSmoothing) {
    biasMemoryMax.setTarget(bias, skipSmoothing);
}

void HexaGuitar::setSupplySagMax(float decibels, bool skipSmoothing) {
    supplySagMaxDb.setTarget(decibels, skipSmoothing);
}

void HexaGuitar::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = gainPercent * 0.01f;
    level.setTarget(t * t, skipSmoothing);
}

void HexaGuitar::setMidBoostFrequency(float hertz, bool skipSmoothing) {
    midBoostFrequencyHz = std::max(hertz, 1.0e-3f);
    if (sampleRate <= 0.0f)
        return;
    updateInterstageBiteFilter(bitePercent, midBoostFrequencyHz, skipSmoothing);
    updateCabinetBiteFilter(bitePercent, midBoostFrequencyHz, skipSmoothing);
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

void HexaGuitar::setColor(float colorValue, bool skipSmoothing) {
    cabinetColorPercent = std::clamp(colorValue, 0.0f, 100.0f);
    if (sampleRate > 0.0f)
        updateCabinetColorFilter(cabinetColorPercent, cabinetResonancePercent, skipSmoothing);
}

void HexaGuitar::setResonance(float resonanceValue, bool skipSmoothing) {
    cabinetResonancePercent = std::clamp(resonanceValue, 0.0f, 100.0f);
    if (sampleRate > 0.0f)
        updateCabinetColorFilter(cabinetColorPercent, cabinetResonancePercent, skipSmoothing);
}

void HexaGuitar::setTiltFrequency(float hertz, bool skipSmoothing) {
    cabinetTiltFrequencyHz = std::max(hertz, 1.0e-3f);
    if (sampleRate > 0.0f)
        updatePreTiltFilter(cabinetTiltPercent, cabinetTiltFrequencyHz, skipSmoothing);
}

void HexaGuitar::setTilt(float tiltValue, bool skipSmoothing) {
    cabinetTiltPercent = std::clamp(tiltValue, 0.0f, 100.0f);
    if (sampleRate > 0.0f)
        updatePreTiltFilter(cabinetTiltPercent, cabinetTiltFrequencyHz, skipSmoothing);
}

void HexaGuitar::updateInterstageBiteFilter(float bitePercent, float hertz, bool skipSmoothing) {
    const float biteDb = MID_BOOST_MAX_DB * (bitePercent * 0.01f);
    interstageFilter.section(2).setFrequency(Frequency<float>::Hertz(hertz), skipSmoothing);
    interstageFilter.section(2).setGain(Gain<float>::Decibels(biteDb), skipSmoothing);
}

void HexaGuitar::updateCabinetColorFilter(float colorPercent, float resonancePercent, bool skipSmoothing) {
    const float t = std::clamp(colorPercent * 0.01f, 0.0f, 1.0f);
    const float resonance = std::clamp(resonancePercent * 0.01f, 0.0f, 1.0f);
    const auto gain = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };
    for (size_t i = 0; i < color_data::numPeaks; ++i) {
        const auto& p = color_data::peaks[i];
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(gain(p[0], p[1]) * resonance), skipSmoothing);
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(geometric(p[2], p[3])), skipSmoothing);
        cabinetFilter.section(i).setQ(geometric(p[4], p[5]), skipSmoothing);
    }

    cabinetFilter.section(highpassSection).setFrequency(
        Frequency<float>::Hertz(geometric(color_data::highpassFrequencyHz[0], color_data::highpassFrequencyHz[1])), skipSmoothing);
    const float shelfFrequency = geometric(color_data::shelfFrequencyHz[0], color_data::shelfFrequencyHz[1]);
    const float shelfGain = gain(color_data::shelfGainDb[0], color_data::shelfGainDb[1]);
    for (size_t i = firstShelfSection; i < firstShelfSection + 2; ++i) {
        cabinetFilter.section(i).setFrequency(Frequency<float>::Hertz(shelfFrequency), skipSmoothing);
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(shelfGain * 0.5f), skipSmoothing);
    }
    const float lowpassFrequency = geometric(color_data::lowpassFrequencyHz[0], color_data::lowpassFrequencyHz[1]);
    cabinetFilter.section(firstLowpassSection).setFrequency(Frequency<float>::Hertz(lowpassFrequency), skipSmoothing);
    cabinetFilter.section(firstLowpassSection + 1).setFrequency(Frequency<float>::Hertz(lowpassFrequency), skipSmoothing);
}

void HexaGuitar::updateCabinetBiteFilter(float bitePercent, float hertz, bool skipSmoothing) {
    const float biteDb = MID_BOOST_MAX_DB * (bitePercent * 0.01f);
    cabinetFilter.section(biteComplementSection).setFrequency(Frequency<float>::Hertz(hertz), skipSmoothing);
    cabinetFilter.section(biteComplementSection).setGain(Gain<float>::Decibels(-biteDb * FOCUS_COMPENSATION_MODIFIER), skipSmoothing);
}

void HexaGuitar::updatePreTiltFilter(float tiltPercent, float hertz, bool skipSmoothing) {
    const float t = std::clamp(tiltPercent * 0.01f, 0.0f, 1.0f);
    const float tiltDb = TILT_MIN_DB + (TILT_MAX_DB - TILT_MIN_DB) * t;
    preFilter.section(1).setFrequency(Frequency<float>::Hertz(hertz), skipSmoothing);
    preFilter.section(1).setGain(Gain<float>::Decibels(tiltDb), skipSmoothing);
}

} // namespace jnsc::hexa_guitar
