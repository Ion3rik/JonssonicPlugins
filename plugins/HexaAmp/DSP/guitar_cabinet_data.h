// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_guitar::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {
    {-8.998861f, -6.662882f, 23.721761f, 47.053441f, 1.213999f, 0.932858f},
    {-20.090242f, -11.768601f, 32.672830f, 22.604962f, 0.460812f, 1.429027f},
    { 11.304856f,  20.876473f, 49.478952f, 112.443595f, 0.795191f, 0.250232f},
    {-23.999974f, -8.257835f, 5604.839345f, 386.971931f, 0.260323f, 1.196667f},
    { 1.269971f, -4.234825f, 129.782925f, 588.295490f, 2.300205f, 2.853899f},
    { 2.458938f, -7.043306f, 774.001082f, 6298.012502f, 3.600136f, 5.493915f},
    { 6.411142f,  5.135577f, 80.106370f, 2383.053626f, 0.928479f, 5.755719f},
    { 7.069758f, -6.719472f, 329.722421f, 220.133836f, 0.632023f, 1.234693f},
    { 24.000000f, -4.476358f, 2411.693253f, 933.302100f, 0.661336f, 3.562290f},
    { 9.827318f, -2.259827f, 4169.268565f, 1846.966195f, 1.701411f, 10.334558f},
    {-5.686583f,  5.519625f, 8280.864007f, 3582.684244f, 8.693618f, 5.973705f},
    { 8.209598f,  6.719225f, 19000.000000f, 4640.439410f, 2.823018f, 2.853837f}
};

inline constexpr float highpassFrequencyHz[2] = {35.928619f, 204.701604f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {718.315475f, 11747.062664f};
inline constexpr float shelfGainDb[2] = {-3.5101750f, -52.9190658f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {10116.634145f, 23520.000000f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_guitar::color_data
