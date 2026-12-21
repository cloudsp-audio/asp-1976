#include "ParameterLayout.h"

#include "devices/1976/LimiterParameters.h"
#include "dsp/GainTrim.h"
#include "parameters/ParameterText.h"
#include "parameters/ShortNamedParameter.h"

#include <cmath>
#include <memory>
#include <utility>

namespace analog::asp_1976::shell {

namespace {

constexpr int versionHint = 1;

static_assert(parameterInfo[inputLevel].id == inputLevelId);
static_assert(parameterInfo[outputLevel].id == outputLevelId);
static_assert(parameterInfo[attackTime].id == attackTimeId);
static_assert(parameterInfo[releaseTime].id == releaseTimeId);
static_assert(parameterInfo[ratioMode].id == ratioModeId);
static_assert(parameterInfo[meterMode].id == meterModeId);
static_assert(parameterInfo[attackOff].id == attackOffId);
static_assert(parameterInfo[stereoLink].id == stereoLinkId);

using analog::parameters::ShortNamed;
using analog::parameters::ShortNames;
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

// Gentle start setting (D-266). The core keeps its own defaults; the plugin starts here.
double startValue(Parameter parameter, double coreDefault) {
    switch (parameter) {
    case inputLevel:
        return 46.4;
    case outputLevel:
        return 8.3;
    case attackTime:
        return 3.0;
    case releaseTime:
        return 4.0;
    default:
        return coreDefault;
    }
}

void addDial(Layout &layout, Parameter parameter, const juce::String &name, ShortNames shortNames,
             bool whole, float step = 0.1f) {
    const ParameterInfo &info = parameterInfo[parameter];
    const auto minimum = static_cast<float>(info.minimum);
    const auto maximum = static_cast<float>(info.maximum);
    const auto defaultValue = static_cast<float>(startValue(parameter, info.defaultValue));
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        std::move(shortNames),
        juce::ParameterID{juce::String(info.id.data(), info.id.size()), versionHint}, name,
        juce::NormalisableRange<float>(minimum, maximum, whole ? 1.0f : step), defaultValue,
        whole ? analog::parameters::wholeDialAttributes(minimum, maximum, defaultValue)
              : analog::parameters::dialAttributes(minimum, maximum, defaultValue)));
}

// The Input and Output dials read the printed panel scale, not real attenuation: 6 knob units
// per printed mark, with the step doubled from -36 to the muted end (-inf at position 48).
constexpr float lastEvenMark = 36.0f;
constexpr float mutedPosition = 48.0f;

juce::String panelMarkText(float position) {
    if (position >= mutedPosition - 0.05f)
        return "-inf dB";
    const float mark = position <= lastEvenMark
                           ? position
                           : lastEvenMark + 2.0f * (position - lastEvenMark);
    const float rounded = std::round(mark * 10.0f) / 10.0f;
    if (rounded <= 0.0f)
        return "0.0 dB";
    return "-" + juce::String(rounded, 1) + " dB";
}

float panelPositionFromText(const juce::String &text, float fallback) {
    const juce::String cleaned = text.removeCharacters(" ").toLowerCase();
    if (cleaned.contains("inf"))
        return mutedPosition;
    const juce::String digits = cleaned.retainCharacters("0123456789.");
    if (digits.isEmpty())
        return fallback;
    const float mark = digits.getFloatValue();
    const float position =
        mark <= lastEvenMark ? mark : lastEvenMark + 0.5f * (mark - lastEvenMark);
    return juce::jlimit(0.0f, mutedPosition, position);
}

void addPanelDial(Layout &layout, Parameter parameter, const juce::String &name,
                  ShortNames shortNames) {
    const ParameterInfo &info = parameterInfo[parameter];
    const auto minimum = static_cast<float>(info.minimum);
    const auto maximum = static_cast<float>(info.maximum);
    const auto defaultValue = static_cast<float>(startValue(parameter, info.defaultValue));
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        std::move(shortNames),
        juce::ParameterID{juce::String(info.id.data(), info.id.size()), versionHint}, name,
        juce::NormalisableRange<float>(minimum, maximum, 0.1f), defaultValue,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float value, int) { return panelMarkText(value); })
            .withValueFromStringFunction([defaultValue](const juce::String &text) {
                return panelPositionFromText(text, defaultValue);
            })));
}

void addChoice(Layout &layout, Parameter parameter, const juce::String &name, ShortNames shortNames,
               const juce::StringArray &choices) {
    const ParameterInfo &info = parameterInfo[parameter];
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterChoice>>(
        std::move(shortNames),
        juce::ParameterID{juce::String(info.id.data(), info.id.size()), versionHint}, name, choices,
        static_cast<int>(info.defaultValue)));
}

void addSwitch(Layout &layout, Parameter parameter, const juce::String &name, ShortNames shortNames,
               const juce::String &whenOn, const juce::String &whenOff) {
    const ParameterInfo &info = parameterInfo[parameter];
    const bool defaultOn = info.defaultValue >= 0.5;
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterBool>>(
        std::move(shortNames),
        juce::ParameterID{juce::String(info.id.data(), info.id.size()), versionHint}, name,
        defaultOn, analog::parameters::switchAttributes(whenOn, whenOff, defaultOn)));
}

void addTrim(Layout &layout, const char *id, const juce::String &name, ShortNames shortNames) {
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        std::move(shortNames), juce::ParameterID{id, versionHint}, name,
        juce::NormalisableRange<float>(analog::shared::GainTrim::kMinGainDb,
                                       analog::shared::GainTrim::kMaxGainDb, 0.1f),
        0.0f,
        analog::parameters::gainDbAttributes(analog::shared::GainTrim::kMinGainDb,
                                             analog::shared::GainTrim::kMaxGainDb, 0.0f)));
}

} // namespace

Layout createParameterLayout() {
    Layout layout;
    addPanelDial(layout, inputLevel, "Input", {"Input", "Inpt"});
    addPanelDial(layout, outputLevel, "Output", {"Output", "Outp"});
    addDial(layout, attackTime, "Attack", {"Attack", "Atk"}, false, 0.01f);
    addDial(layout, releaseTime, "Release", {"Release", "Rel"}, false, 0.01f);
    addChoice(layout, ratioMode, "Ratio", {"Ratio", "Rtio"},
              juce::StringArray{"4", "8", "12", "20", "All", "None"});
    addChoice(layout, meterMode, "Meter", {"Meter", "Mtr"},
              juce::StringArray{"GR", "+8", "+4"});
    addSwitch(layout, attackOff, "Attack Off", {"Atk Off", "AOff"}, "Attack off", "Normal");
    addSwitch(layout, stereoLink, "Stereo Link", {"Link", "Lnk"}, "Linked", "Independent");
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterBool>>(
        ShortNames{"Bypass", "Byp"}, juce::ParameterID{bypassId, versionHint}, "Bypass", false,
        analog::parameters::switchAttributes("Bypassed", "Active", false)));
    addTrim(layout, inTrimId, "Input Trim", {"In Trim", "InTr"});
    addTrim(layout, outTrimId, "Output Trim", {"Out Trim", "OutT"});
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        ShortNames{"Mix", "Mix"}, juce::ParameterID{mixId, versionHint}, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        analog::parameters::percentAttributes(0.0f, 100.0f, 100.0f)));
    return layout;
}

} // namespace analog::asp_1976::shell
