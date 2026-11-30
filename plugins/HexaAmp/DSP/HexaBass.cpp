#include "HexaBass.h"
#include "bass_cabinet_data.h"

#include <algorithm>
#include <cmath>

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
    xover.setFrequency(Frequency<float>::Hertz(180.0f));

    // Prepare interstage filtering for the driven high band:
    // section 0 = anti-fizz lowpass, section 1 = Bite (high-mid).
    interstageFilter.prepare(1, OVERSAMPLING_FACTOR * sampleRate, 2);
    interstageFilter.section(0).setResponse(Response::Lowpass);
    interstageFilter.section(0).setFrequency(Frequency<float>::Hertz(INTERSTAGE_LOWPASS_CUTOFF_HZ));
    interstageFilter.section(0).setQ(INTERSTAGE_LOWPASS_Q);
    interstageFilter.section(1).setResponse(Response::Peak);
    interstageFilter.section(1).setQ(MID_BOOST_Q);
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(MID_BOOST_FREQUENCY_HZ));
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
    lowBandCompressor.prepare(1, sampleRate);
    lowBandCompressor.setThreshold(COMPRESSOR_THRESHOLD_DB, true);
    lowBandCompressor.setRatio(LOW_BAND_COMPRESSOR_RATIO, true);
    lowBandCompressor.setKnee(LOW_BAND_COMPRESSOR_KNEE_DB, true);
    lowBandCompressor.setAttackTime(LOW_BAND_COMPRESSOR_ATTACK_MS);
    lowBandCompressor.setReleaseTime(LOW_BAND_COMPRESSOR_RELEASE_MS);

    const auto oversamplerLatency = static_cast<float>(oversampler.getLatencySamples());
    lowBandDelay.prepare(1, sampleRate, Time<float>::Samples(oversamplerLatency));
    lowBandDelay.setDelay(Time<float>::Samples(oversamplerLatency), true);

    // SET DSP PARAM SMOOTHING
    const float oversampledRate = OVERSAMPLING_FACTOR * sampleRate;
    preAmpDrive.prepare(1, oversampledRate);
    drive.prepare(1, oversampledRate);
    level.prepare(1, sampleRate);
    powerAmpShape.prepare(1, oversampledRate);
    driveCompensation.prepare(1, oversampledRate);
    preAmpBias.prepare(1, oversampledRate);
    powerAmpBias.prepare(1, oversampledRate);
    squishIntensity.prepare(1, oversampledRate);
    squishMaxGainReductionDb.prepare(1, oversampledRate);
    biasMemoryMax.prepare(1, oversampledRate);
    supplySagMaxDb.prepare(1, oversampledRate);
    lowBandCompressionInputGain.prepare(1, sampleRate);
    lowBandGain.prepare(1, sampleRate);
    lowBandMakeupGain.prepare(1, sampleRate);
    highBandGain.prepare(1, oversampledRate);
    preAmpDrive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    drive.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    level.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpShape.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    driveCompensation.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    preAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    powerAmpBias.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    squishIntensity.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    squishMaxGainReductionDb.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    biasMemoryMax.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    supplySagMaxDb.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandCompressionInputGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    lowBandMakeupGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));
    highBandGain.setSmoothingTime(Time<float>::Milliseconds(PARAM_SMOOTH_TIME_MS));

    const auto smoothingCoefficient = [oversampledRate](float timeMs) {
        const float timeSeconds = timeMs * 0.001f;
        return 1.0f - std::exp(-1.0f / (timeSeconds * oversampledRate));
    };
    compressionAttackCoefficient = smoothingCoefficient(SQUISH_GAIN_ATTACK_MS);
    compressionReleaseCoefficient = smoothingCoefficient(SQUISH_GAIN_RELEASE_MS);
    biasAttackCoefficient = smoothingCoefficient(BIAS_MEMORY_ATTACK_MS);
    biasReleaseCoefficient = smoothingCoefficient(BIAS_MEMORY_RELEASE_MS);
    sagAttackCoefficient = smoothingCoefficient(SUPPLY_SAG_ATTACK_MS);
    sagReleaseCoefficient = smoothingCoefficient(SUPPLY_SAG_RELEASE_MS);

    preAmpBias.setTarget(0.0f, true);
    powerAmpBias.setTarget(0.0f, true);
    preAmpDrive.setTarget(1.0f, true);
    drive.setTarget(1.0f, true);
    driveCompensation.setTarget(1.0f, true);
    squishMaxGainReductionDb.setTarget(SQUISH_MAX_GAIN_REDUCTION_DB, true);
    biasMemoryMax.setTarget(BIAS_MEMORY_MAX, true);
    supplySagMaxDb.setTarget(SUPPLY_SAG_MAX_DB, true);
    setColor(50.0f, true);
    setResonance(100.0f, true);
    setBite(50.0f, true);
    setMidBoostFrequency(MID_BOOST_FREQUENCY_HZ, true);
    setTiltFrequency(180.0f, true);
    setSquish(squishAmount * 100.0f, true);
    setTilt(50.0f, true);
}

void HexaBass::reset() {
    oversampler.reset();
    xover.reset();
    interstageFilter.reset();
    cabinetFilter.reset();
    lowBandCompressor.reset();
    lowBandDelay.reset();
    oversampledBuffer.clear();
    lowBandBuffer.clear();
    compressionEnvelope = 0.0f;
    biasMemory = 0.0f;
    supplySag = 0.0f;
    preAmpDrive.reset();
    drive.reset();
    driveCompensation.reset();
    squishIntensity.reset();
    squishMaxGainReductionDb.reset();
    biasMemoryMax.reset();
    supplySagMaxDb.reset();
}

void HexaBass::processBlock(const float* input, float* output, size_t numSamples) {
    float* outputs[] = {output};

    // Split before the nonlinear amp path.
    for (size_t n = 0; n < numSamples; ++n) {
        const auto bands = xover.processSample(0, input[n]);
        const float lowBandInput = bands[0] * lowBandCompressionInputGain.getNextValue(0);
        const float lowBand = lowBandCompressor.processSample(0, lowBandInput, lowBandInput);
        const float lowBandMakeup = lowBandMakeupGain.getNextValue(0);
        lowBandBuffer[0][n] = lowBandDelay.processSample(0, lowBand * lowBandMakeup * lowBandGain.getNextValue(0));
        outputs[0][n] = bands[1];
    }

    // Only the driven high band enters the oversampled amp path.
    const float* highBandInput[] = {output};
    size_t numOversampledSamples = oversampler.upsample(highBandInput, oversampledBuffer.writePtrs(), numSamples);

    // Distortion processing
    for (size_t n = 0; n < numOversampledSamples; ++n) {

        // Current input
        float in = oversampledBuffer[0][n];

        // Pre amp processing
        const float preBias = preAmpBias.getNextValue(0);
        const float preAmpGain = preAmpDrive.getNextValue(0);
        const float preAmpOutput = waveshaper.processSample(preAmpGain * in + preBias, PRE_AMP_SHAPE) -
                             waveshaper.processSample(preBias, PRE_AMP_SHAPE);

        // Interstage filtering
        const float interstageOutput = interstageFilter.processSample(0, preAmpOutput);

        // Squish adds envelope-driven compression, bias memory, and supply sag to the driven high band.
        const float squish = squishIntensity.getNextValue(0);
        compressionEnvelope = followEnvelope(compressionEnvelope,
                                             std::abs(interstageOutput),
                                             compressionAttackCoefficient,
                                             compressionReleaseCoefficient);
        const float envelopeDb = utils::mag2dB(std::max(compressionEnvelope, 1.0e-6f));
        const float overThresholdDb = envelopeDb - SQUISH_COMPRESSION_THRESHOLD_DB;
        const float halfKneeDb = SQUISH_COMPRESSION_KNEE_DB * 0.5f;
        float compressedOverDb = 0.0f;
        if (overThresholdDb > -halfKneeDb) {
            if (overThresholdDb < halfKneeDb) {
                const float kneePositionDb = overThresholdDb + halfKneeDb;
                compressedOverDb = kneePositionDb * kneePositionDb / (2.0f * SQUISH_COMPRESSION_KNEE_DB);
            } else {
                compressedOverDb = overThresholdDb;
            }
        }
        const float compressionSlope = 1.0f - 1.0f / SQUISH_COMPRESSION_RATIO;
        const float maxGainReductionDb = squishMaxGainReductionDb.getNextValue(0);
        const float gainReductionDb = std::min(maxGainReductionDb, compressedOverDb * compressionSlope * squish);

        const float biasDemand =
            std::clamp((envelopeDb - BIAS_MEMORY_START_DB) / BIAS_MEMORY_RANGE_DB, 0.0f, 1.0f);
        biasMemory = followEnvelope(biasMemory, biasDemand, biasAttackCoefficient, biasReleaseCoefficient);
        const float maxBiasMemory = biasMemoryMax.getNextValue(0);
        const float dynamicBias = -maxBiasMemory * squish * biasMemory;

        const float sagDemand =
            std::clamp((envelopeDb - SUPPLY_SAG_START_DB) / SUPPLY_SAG_RANGE_DB, 0.0f, 1.0f);
        supplySag = followEnvelope(supplySag, sagDemand, sagAttackCoefficient, sagReleaseCoefficient);
        const float maxSupplySagDb = supplySagMaxDb.getNextValue(0);
        const float headroomReductionDb = maxSupplySagDb * squish * supplySag;
        const float compressionGain = utils::dB2Mag(-gainReductionDb);
        const float supplyHeadroom = utils::dB2Mag(-headroomReductionDb);

        // The power-amp stage processes only the driven upper band.
        const float driveGain = drive.getNextValue(0);
        const float powerAmpIn = interstageOutput * driveGain * compressionGain;
        const float shape = powerAmpShape.getNextValue(0);
        const float powerBias = powerAmpBias.getNextValue(0);
        const float effectivePowerBias = powerBias + dynamicBias;
        const float headroomScaledInput = powerAmpIn / supplyHeadroom;
        const float headroomScaledBias = effectivePowerBias / supplyHeadroom;
        float powerAmpOutput = supplyHeadroom *
                               (waveshaper.processSample(headroomScaledInput + headroomScaledBias, shape) -
                                waveshaper.processSample(headroomScaledBias, shape));

        const float fixedMakeupDb = SQUISH_FIXED_MAKEUP_MODIFIER * maxGainReductionDb * squish;
        powerAmpOutput *= utils::dB2Mag(fixedMakeupDb);
        powerAmpOutput *= driveCompensation.getNextValue(0);
        oversampledBuffer[0][n] = powerAmpOutput * highBandGain.getNextValue(0);
    }

    // Downsample
    oversampler.downsample(oversampledBuffer.readPtrs(), outputs, numSamples);

    const float* cabinetInput[] = {output};
    cabinetFilter.processBlock(cabinetInput, outputs, numSamples);

    // Post-filter processing
    for (size_t n = 0; n < numSamples; ++n) {
        outputs[0][n] = (outputs[0][n] + lowBandBuffer[0][n]) * level.getNextValue(0);
    }
}

void HexaBass::setDrive(float drivePercent, bool skipSmoothing) {
    const float t = std::clamp(drivePercent * 0.01f, 0.0f, 1.0f);
    const float preAmpDriveDb = PRE_AMP_DRIVE_MAX_DB * std::pow(t, PRE_AMP_DRIVE_CURVE);
    const float powerAmpDriveDb = POWER_AMP_DRIVE_MAX_DB * std::pow(t, POWER_AMP_DRIVE_CURVE);
    preAmpDrive.setTarget(utils::dB2Mag(preAmpDriveDb), skipSmoothing);
    drive.setTarget(utils::dB2Mag(powerAmpDriveDb), skipSmoothing);
    const float combinedDriveDb = preAmpDriveDb + powerAmpDriveDb;
    driveCompensation.setTarget(
        utils::dB2Mag(-combinedDriveDb * DRIVE_COMPENSATION_MODIFIER), skipSmoothing);
}

void HexaBass::setBite(float biteValue, bool) {
    bitePercent = std::clamp(biteValue, 0.0f, 100.0f);
    if (sampleRate <= 0.0f)
        return;
    updateInterstageBiteFilter(bitePercent, midBoostFrequencyHz);
    updateCabinetFilter(cabinetColorPercent, cabinetResonancePercent, bitePercent, midBoostFrequencyHz);
}

void HexaBass::setSquish(float squishPercent, bool skipSmoothing) {
    squishAmount = std::clamp(squishPercent * 0.01f, 0.0f, 1.0f);
    squishIntensity.setTarget(squishAmount * squishAmount, skipSmoothing);
    const float inputGainDb = SQUISH_INPUT_GAIN_MAX_DB * squishAmount;
    const float inputGain = utils::dB2Mag(inputGainDb);
    lowBandCompressionInputGain.setTarget(inputGain, skipSmoothing);
    setLowBandMakeup(lowBandMakeupDb, skipSmoothing);
}

void HexaBass::setSquishMaxGainReduction(float decibels, bool skipSmoothing) {
    squishMaxGainReductionDb.setTarget(decibels, skipSmoothing);
}

void HexaBass::setBiasMemoryMax(float bias, bool skipSmoothing) {
    biasMemoryMax.setTarget(bias, skipSmoothing);
}

void HexaBass::setSupplySagMax(float decibels, bool skipSmoothing) {
    supplySagMaxDb.setTarget(decibels, skipSmoothing);
}

void HexaBass::setLevel(float gainPercent, bool skipSmoothing) {
    // Implementation for setting level
    float t = gainPercent * 0.01f;
    level.setTarget(t * t, skipSmoothing);
}

void HexaBass::setMidBoostFrequency(float hertz, bool) {
    midBoostFrequencyHz = std::max(hertz, 1.0e-3f);
    if (sampleRate <= 0.0f)
        return;
    updateInterstageBiteFilter(bitePercent, midBoostFrequencyHz);
    updateCabinetFilter(cabinetColorPercent, cabinetResonancePercent, bitePercent, midBoostFrequencyHz);
}

void HexaBass::setLowBandMakeup(float decibels, bool skipSmoothing) {
    lowBandMakeupDb = decibels;
    const float inputGainDb = SQUISH_INPUT_GAIN_MAX_DB * squishAmount;
    const float totalGainDb = LOW_BAND_BASE_BOOST_DB + lowBandMakeupDb * squishAmount -
                              inputGainDb * COMPRESSION_COMPENSATION_MODIFIER_LOW;
    lowBandMakeupGain.setTarget(utils::dB2Mag(totalGainDb), skipSmoothing);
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

void HexaBass::setColor(float colorValue, bool) {
    cabinetColorPercent = std::clamp(colorValue, 0.0f, 100.0f);
    if (sampleRate > 0.0f)
        updateCabinetFilter(cabinetColorPercent, cabinetResonancePercent, bitePercent, midBoostFrequencyHz);
}

void HexaBass::setResonance(float resonanceValue, bool) {
    cabinetResonancePercent = std::clamp(resonanceValue, 0.0f, 100.0f);
    if (sampleRate > 0.0f)
        updateCabinetFilter(cabinetColorPercent, cabinetResonancePercent, bitePercent, midBoostFrequencyHz);
}

void HexaBass::setTiltFrequency(float hertz, bool) {
    if (sampleRate > 0.0f)
        xover.setFrequency(Frequency<float>::Hertz(std::max(hertz, 1.0e-3f)));
}

void HexaBass::updateInterstageBiteFilter(float bitePercent, float hertz) {
    const float t = std::clamp(bitePercent * 0.01f, 0.0f, 1.0f);
    const float biteDb = MID_BOOST_MIN_DB + (MID_BOOST_MAX_DB - MID_BOOST_MIN_DB) * t;
    interstageFilter.section(1).setFrequency(Frequency<float>::Hertz(hertz));
    interstageFilter.section(1).setGain(Gain<float>::Decibels(biteDb));
}

void HexaBass::updateCabinetFilter(float colorPercent,
                                   float resonancePercent,
                                   float bitePercent,
                                   float biteFrequency) {
    const float t = std::clamp(colorPercent * 0.01f, 0.0f, 1.0f);
    const float resonance = std::clamp(resonancePercent * 0.01f, 0.0f, 1.0f);
    const auto lerp = [t](float a, float b) { return a + t * (b - a); };
    const auto geometric = [t](float a, float b) { return std::exp(std::log(a) + t * (std::log(b) - std::log(a))); };

    const float highpassHz = geometric(color_data::highpassFrequencyHz[0], color_data::highpassFrequencyHz[1]);
    for (size_t i = 0; i < color_data::numPeaks; ++i) {
        const auto& p = color_data::peaks[i];
        cabinetFilter.section(i).setGain(Gain<float>::Decibels(lerp(p[0], p[1]) * resonance));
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
    const float biteT = std::clamp(bitePercent * 0.01f, 0.0f, 1.0f);
    const float biteDb = MID_BOOST_MIN_DB + (MID_BOOST_MAX_DB - MID_BOOST_MIN_DB) * biteT;
    cabinetFilter.section(color_data::numPeaks + 3).setFrequency(Frequency<float>::Hertz(biteFrequency));
    cabinetFilter.section(color_data::numPeaks + 3)
        .setGain(Gain<float>::Decibels(-biteDb * FOCUS_COMPENSATION_MODIFIER));
}

void HexaBass::setTilt(float tiltPercent, bool skipSmoothing) {
    const float t = std::clamp(tiltPercent * 0.01f, 0.0f, 1.0f);
    const float angle = t * utils::pi_over_2<float>;
    lowBandGain.setTarget(std::cos(angle), skipSmoothing);
    highBandGain.setTarget(std::sin(angle), skipSmoothing);
}

} // namespace jnsc::hexa_bass
