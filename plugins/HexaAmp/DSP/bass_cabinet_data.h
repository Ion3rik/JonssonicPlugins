// Jonssonic H E X A - A M P
// Cabinet Color model data.
// SPDX-License-Identifier: MIT

#pragma once

namespace jnsc::hexa_bass::color_data {

// Peak columns: gain at 0/100%, frequency at 0/100%, Q at 0/100%.
inline constexpr int numPeaks = 12;
inline constexpr float peaks[12][6] = {{1.220349f, 11.358471f, 45.554630f, 69.331065f, 2.155911f, 0.579175f},
                                       {2.540006f, 1.106081f, 62.559328f, 130.148679f, 1.613426f, 2.138736f},
                                       {2.199025f, -1.435656f, 83.575099f, 260.583362f, 1.133801f, 3.425851f},
                                       {-1.344740f, -5.038395f, 173.785052f, 457.665700f, 3.536899f, 3.701606f},
                                       {-18.203311f, 2.397318f, 519.360753f, 522.448727f, 0.642579f, 5.403925f},
                                       {23.517019f, -15.580047f, 674.027167f, 754.475041f, 0.587904f, 1.914076f},
                                       {-15.867524f, -7.616018f, 750.216138f, 1431.337903f, 4.456374f, 1.420235f},
                                       {-15.401301f, -21.152554f, 1199.970960f, 2233.752026f, 5.469184f, 3.651832f},
                                       {-13.659390f, 24.000000f, 1870.940293f, 2497.079751f, 0.989867f, 1.061201f},
                                       {-24.000000f, -24.000000f, 4996.435925f, 3306.677996f, 1.418348f, 4.441424f},
                                       {-24.000000f, 5.240899f, 16008.063643f, 13765.728912f, 0.747945f, 0.955024f},
                                       {-24.000000f, -9.185246f, 17963.488072f, 18312.252126f, 0.507107f, 3.299881f}};

inline constexpr float highpassFrequencyHz[2] = {33.259614f, 140.486211f};
inline constexpr float highpassQ = 0.7071067812f;
inline constexpr float shelfFrequencyHz[2] = {4465.972631f, 6038.193515f};
inline constexpr float shelfGainDb[2] = {-25.6251244f, -32.4218209f};
inline constexpr float shelfQ = 0.7071067812f;
inline constexpr float lowpassFrequencyHz[2] = {17502.510347f, 18713.502039f};
inline constexpr float lowpassQ[2] = {0.5411961001f, 1.3065629649f};

} // namespace jnsc::hexa_bass::color_data
