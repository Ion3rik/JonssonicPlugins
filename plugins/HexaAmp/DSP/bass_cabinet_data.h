// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_bass::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {
    {-3.570546f,  -8.369424f, 25.146562f, 26.547429f, 0.400567f, 1.297960f},
    {-11.877458f,  3.205177f, 30.690111f, 79.940793f, 1.338855f, 1.139188f},
    { 4.008343f,   4.881224f, 67.472490f, 125.478951f, 0.544765f, 0.882601f},
    { 5.088630f,   3.362424f, 389.561680f, 230.449394f, 3.285153f, 0.977840f},
    {-20.620649f,  1.157956f, 428.236260f, 356.104212f, 0.831860f, 2.038493f},
    {23.999831f,  -4.596020f, 703.363351f, 601.790351f, 0.407963f, 1.171323f},
    {-12.514356f, -4.469683f, 819.144268f, 867.129291f, 1.395956f, 4.486627f},
    {-6.862539f,  -6.108868f, 1325.080223f, 994.288992f, 1.237507f, 10.876906f},
    { 6.986923f,  18.830631f, 3830.354194f, 6092.931755f, 4.651473f, 1.467584f},
    {-24.000000f, -12.831752f, 4388.878740f, 7351.952134f, 1.727270f, 1.441316f},
    {-13.852054f, -7.809002f, 6311.502690f, 9411.441101f, 2.759053f, 1.088327f},
    {16.696338f,  -6.496329f, 19000.000000f, 16818.995702f, 2.218178f, 7.590725f}
};

inline constexpr float highpassFrequencyHz[2] = {61.840177f, 71.252096f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {4548.923079f, 6331.393731f};
inline constexpr float shelfGainDb[2] = {-26.4118632f, -24.6828389f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {7530.083900f, 15264.078883f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_bass::color_data
