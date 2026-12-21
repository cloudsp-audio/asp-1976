#pragma once

#include <array>
#include <cstddef>

// Every constant of the limiter model (spec §3, §4 S1 to S6, SC1) except the Input and Output dial
// tables (Tapers.h). [SCH-4 p54] is printed on the sheet; ASSUMED has no source for this unit;
// FITTED is fitted to a secondary reference, not a circuit value.
namespace analog::asp_1976::values {

// spec §8 Q-LEVEL: dBu reference, volts rms.
inline constexpr double dbuReferenceVolts = 0.7746;

// S1 and S6, T1 and T2 corners: high-pass FITTED; low-pass ASSUMED, -3 dB near 55 kHz on a late
// revision [SVC-2]. A low-pass at or above lowPassBypassRatio * fs is left out.
inline constexpr double transformerHighPassHz = 0.8;
inline constexpr double transformerLowPassHz = 55.0e3;
inline constexpr double lowPassBypassRatio = 0.45;

// S1 uneven curve after T1, FITTED: p + E p^2 / sqrt(1 + (p / P0)^2).
inline constexpr double inputEvenPerVolt = 0.013733414919585813;
inline constexpr double inputEvenKneeVolts = 1.5712764217060784;

// S2 gain law, FITTED: control volts = k GR + b GR^2, GR in dB up to the deepest of all ratios.
inline constexpr double controlVoltsPerDb = 0.0195;
inline constexpr double controlBendVoltsPerDb2 = 0.0004351375815825084;
inline constexpr double deepestReductionDb = 43.0;
// Loss without control: 27 kohm into 360 kohm [SCH-4 p54] and the 1 dB trim [SVC-1 5.3.2].
inline constexpr double restGainDb = -1.6281692855;

// S3 gain, INF; ceiling at the preamp output and knee onset as a fraction of it, FITTED.
inline constexpr double preampGainDb = 45.0;
inline constexpr double preampCeilingVolts = 28.308745375272;
inline constexpr double hardKneeOnsetFraction = 0.725;

// S4 coupling C9 into R27 [SCH-4 p54]; S5 gain FITTED.
inline constexpr double c9Farads = 1.0e-6;
inline constexpr double r27Ohms = 100.0e3;
inline constexpr double lineAmpGainDb = 12.0191692855;

// SC1 per ratio, all FITTED.
struct RatioValues {
    double detectorGain;
    double thresholdVolts;
    double attackScale;  // times attackSeconds
    double releaseScale; // times releaseSeconds
    double releasePullVolts;
    double slowShare; // of the slow follower of the hold voltage, in the control voltage
    double slowRiseRatePerSecond;
    double slowFallRatePerSecond;
    // Slow follower W: release time times 1 + stretch W; threshold over 1 + drop W + dropSquared
    // W^2.
    double releaseStretchPerVolt;
    double thresholdDropPerVolt;
    double thresholdDropPerVoltSquared;
    double detectorSaturationPerVolt; // rectified volts e become e / (1 + s e)
    double deepestReductionDb;        // the hold voltage stops charging here
    double outputGainDb;
};
// ratio_mode 0..5 = 4, 8, 12, 20, all, none.
inline constexpr std::array<RatioValues, 6> ratios{{
    {0.4231971701797398, 0.9594670874267001, 1.0, 1.0, 0.0, 0.41633733843408033, 0.9304080583831154,
     0.9304080583831154, 0.0, 0.0, 0.0, 0.0, 40.5, 0.0},
    {0.8623158928472366, 2.691098957945703, 1.0, 0.98, 0.0, 0.41633733843408033, 0.9304080583831154,
     0.9304080583831154, 0.0, 0.0, 0.0, 0.0, 40.5, 0.0},
    {1.3714303457068322, 5.053198689476283, 1.0, 0.96, 0.0, 0.41633733843408033, 0.9304080583831154,
     0.9304080583831154, 0.0, 0.0, 0.0, 0.0, 40.5, 0.0},
    {2.5928050455925367, 11.585757483804095, 1.0, 0.8637715740142508, 0.0, 0.41633733843408033,
     0.9304080583831154, 0.9304080583831154, 0.0, 0.0, 0.0, 0.0, 40.5, 0.0},
    {0.7735216122616981, 2.2958522501069853, 1.0, 1.0, 0.05398382191919109, 0.0024283560816130783,
     0.6563812012850845, 0.5, 1.293131086402951, 1.3375123949028496, 0.5958341664336295,
     0.02403701955409815, 43.0, 1.2},
    {0.0, 1.0, 1.0, 1.0, 0.0, 0.41633733843408033, 0.9304080583831154, 0.9304080583831154, 0.0, 0.0,
     0.0, 0.0, 40.5, 0.0},
}};

// SC1 detector, FITTED: share of the signal added to its absolute value (uneven halves), and width
// of the soft corner as a fraction of the threshold.
inline constexpr double detectorLean = 0.02585691001470324;
inline constexpr double detectorCornerFraction = 0.024930638613866594;

// SC1 hold capacitor times at dial marks 1 to 7, FITTED. Not the times heard: the loop shortens
// the attack.
inline constexpr std::array<double, 7> attackSeconds{
    0.0070656985011056, 0.0059507265970511, 0.0048357546929965, 0.0037207827889420,
    0.0026058108848874, 0.0014908389808329, 0.0003758670767783};
inline constexpr std::array<double, 7> releaseSeconds{
    0.6342378786540832,  0.5925597234995149,  0.44429759787455364, 0.371992803546221,
    0.18632975580896677, 0.05310148842863212, 0.03599665398113541};

// All buttons has its own hold capacitor times and, to keep its depth alike over the marks, a drive
// and a threshold factor (FetLimiter::readTargets). FITTED at all marks.
inline constexpr std::size_t allButtonsMode = 4;
inline constexpr std::array<double, 7> allButtonsAttackSeconds{
    0.10747352095625848,   0.025146709566846715,  0.014509735539454342,  0.010130087065087267,
    0.0062562824401218055, 0.0039360109428504125, 0.00047878788087992965};
inline constexpr std::array<double, 7> allButtonsReleaseSeconds{
    0.09786676452502786,  0.09045900191659632,  0.06889238513144642, 0.04620161031447313,
    0.028229191650514154, 0.007669315102093003, 0.006041504702680259};
inline constexpr std::array<double, 7> allButtonsThresholdScale{
    1.005583655168006, 1.01355773260559,   1.0668986262292863, 1.0,
    1.200784365073826, 1.4148179451827807, 1.5245108384079227};
inline constexpr double allButtonsDepthCompensation = 1.2100187198222931;

// "Points settled" 8: every user control glides with this one-pole time constant.
inline constexpr double controlSmoothingSeconds = 0.015;

} // namespace analog::asp_1976::values
