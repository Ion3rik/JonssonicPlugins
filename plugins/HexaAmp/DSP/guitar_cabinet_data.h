// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_guitar::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {
    {-8.148665f,  3.607026f, 20.869106f, 79.139503f, 0.310105f, 3.119414f},
    { 8.054189f,  6.318357f, 39.731336f, 110.099265f, 0.798513f, 1.703887f},
    { 2.915452f,  6.539875f, 134.330800f, 155.631739f, 0.671646f, 1.317146f},
    { 2.871594f,  1.437324f, 237.885151f, 273.361723f, 1.170312f, 2.873605f},
    { 3.814107f,  4.477718f, 354.104896f, 759.182554f, 2.409450f, 3.273879f},
    { 0.523309f, -5.197274f, 434.546550f, 921.712376f, 3.006003f, 1.158110f},
    { 11.624214f,  7.622384f, 792.108588f, 1266.443295f, 0.737794f, 1.431088f},
    {-23.999999f,  8.481040f, 1157.338772f, 2375.032217f, 0.690044f, 3.717541f},
    { 18.110225f,  7.420186f, 1347.847289f, 3562.234785f, 1.118023f, 4.387661f},
    { 10.800087f,  15.344768f, 4538.062605f, 4775.390803f, 4.303240f, 1.716122f},
    {-10.451215f, -23.999228f, 6540.987756f, 6413.511159f, 5.602511f, 0.572069f},
    { 7.379849f,  15.831505f, 8850.766851f, 8297.411230f, 3.587054f, 0.646486f}
};

inline constexpr float highpassFrequencyHz[2] = {65.168115f, 133.152621f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {5723.961821f, 11781.996939f};
inline constexpr float shelfGainDb[2] = {-22.8002180f, -53.3348108f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {12543.207885f, 23484.273537f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_guitar::color_data
