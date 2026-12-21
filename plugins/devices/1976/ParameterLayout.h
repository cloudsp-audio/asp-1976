#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace analog::asp_1976::shell {

constexpr const char *inputLevelId = "input_level";
constexpr const char *outputLevelId = "output_level";
constexpr const char *attackTimeId = "attack_time";
constexpr const char *releaseTimeId = "release_time";
constexpr const char *ratioModeId = "ratio_mode";
constexpr const char *meterModeId = "meter_mode";
constexpr const char *attackOffId = "attack_off";
constexpr const char *stereoLinkId = "stereo_link";
constexpr const char *bypassId = "x_bypass";
constexpr const char *inTrimId = "x_trim_in";
constexpr const char *outTrimId = "x_trim_out";
constexpr const char *mixId = "x_mix";

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace analog::asp_1976::shell
