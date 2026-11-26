// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_guitar::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {
    { 4.838248f,   9.156712f,    46.923336f,    55.595319f, 1.032555f, 1.217491f},
    { 2.877768f,   3.822167f,    66.431583f,   110.913007f, 1.931175f, 1.882532f},
    { 4.529553f,   6.639786f,   142.938681f,   162.962944f, 1.681485f, 1.324808f},
    { 3.473868f,   4.103116f,   218.601066f,   278.909918f, 1.931174f, 2.095781f},
    {-3.869098f,   1.969542f,   445.841898f,   377.786004f, 2.475580f, 5.794827f},
    {-7.066297f,   8.710768f,   878.381064f,   903.007370f, 3.147054f, 0.696155f},
    {-4.620674f,  11.919526f,  1212.072852f,  2215.267031f, 6.734739f, 3.962716f},
    {-12.142397f, -23.996416f, 1774.198420f,  2308.917123f, 0.983862f, 0.403222f},
    {23.999886f,  22.498418f,  4305.030601f,  3610.036019f, 0.531027f, 0.511257f},
    {-10.426973f, -15.948832f, 4660.169054f,  6215.895160f, 6.649974f, 3.500765f},
    { 7.399916f,  -8.766644f,  9040.701040f, 14324.818307f, 2.620545f, 0.895283f},
    {-16.661761f, 12.126729f, 10328.721858f, 14834.128907f, 1.988011f, 2.580051f}
};

inline constexpr float highpassFrequencyHz[2] = {22.431367f, 131.659849f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {3668.807654f, 9993.392619f};
inline constexpr float shelfGainDb[2] = {-37.8043833f, -33.2572198f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {20526.697987f, 19238.229693f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_guitar::color_data
