// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_bass::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {
    { 3.627203f,  2.873637f, 65.515151f, 79.963119f, 2.157144f, 1.529522f},
    { 3.007544f,  3.573960f, 94.215832f, 121.328096f, 1.528127f, 0.966654f},
    { 2.113676f,  7.318063f, 143.393043f, 255.996584f, 1.714023f, 0.492039f},
    { 1.637218f, -1.973889f, 216.121122f, 509.021794f, 4.696791f, 2.539673f},
    {-2.455474f, -23.915226f, 466.414460f, 888.321281f, 6.078287f, 0.539976f},
    { 3.862094f, -10.440542f, 632.810145f, 1009.608223f, 3.453652f, 4.178433f},
    {-3.024232f,  24.000000f, 788.349001f, 1093.407101f, 0.704415f, 0.820537f},
    { 6.270977f, -4.119277f, 2452.311992f, 1726.850217f, 1.318441f, 3.492792f},
    { 18.154498f,  8.545468f, 3909.019905f, 2936.490984f, 2.195909f, 9.547648f},
    {-24.000000f,  2.182094f, 4296.695456f, 3842.834783f, 2.086593f, 11.999680f},
    {-5.671710f,  11.814075f, 6319.067655f, 5829.321299f, 6.285755f, 2.269279f},
    { 7.337722f, -10.133565f, 8323.041312f, 7928.931244f, 2.256894f, 1.886868f}
};

inline constexpr float highpassFrequencyHz[2] = {91.524042f, 81.770101f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {4152.386386f, 7169.262493f};
inline constexpr float shelfGainDb[2] = {-45.6465807f, -32.8148832f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {12579.431728f, 16458.662865f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_bass::color_data
