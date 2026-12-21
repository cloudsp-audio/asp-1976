#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// spec §8 parameter IDs (PROPOSED, not frozen).
namespace analog::asp_1976 {

enum Parameter : std::size_t {
    inputLevel,
    outputLevel,
    attackTime,
    releaseTime,
    ratioMode,
    meterMode,
    attackOff,
    stereoLink,
    parameterCount
};

struct ParameterInfo {
    std::string_view id;
    double minimum;
    double maximum;
    double defaultValue;
};

// input_level and output_level as knob marks 0 (fully clockwise) to 48, Tapers.h gives the dB
// (input range ASSUMED, Q1.3); attack and release as dial marks 1 (slowest) to 7; ratio_mode 0..5 =
// 4, 8, 12, 20, all, none; meter_mode 0..3 = gr, plus8, plus4, off (no audio effect); attack_off 1
// = attack OFF (S9), no gain reduction.
inline constexpr std::array<ParameterInfo, parameterCount> parameterInfo{{
    {"input_level", 0.0, 48.0, 39.0},
    {"output_level", 0.0, 48.0, 11.0},
    {"attack_time", 1.0, 7.0, 4.0},
    {"release_time", 1.0, 7.0, 5.0},
    {"ratio_mode", 0.0, 5.0, 0.0},
    {"meter_mode", 0.0, 3.0, 0.0},
    {"attack_off", 0.0, 1.0, 0.0},
    {"stereo_link", 0.0, 1.0, 1.0},
}};

} // namespace analog::asp_1976
