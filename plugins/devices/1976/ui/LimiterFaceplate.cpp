#include "LimiterFaceplate.h"

#include "ParameterLayout.h"
#include "devices/1976/LimiterConfig.h"
#include "devices/1976/LimiterParameters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace analog::limiter {

namespace {

constexpr juce::Point<int> inputCentre{140, 138}, outputCentre{345, 138}, attackCentre{500, 90};
// The artwork has Release at y 186.5; the knob sits on whole pixels like the other parts.
constexpr juce::Point<int> releaseCentre{500, 187};
constexpr float ratioColumnX = 630.0f, meterColumnX = 880.0f;
constexpr std::array<float, ButtonColumn::rows> buttonRowYs{68.0f, 114.857752f, 162.0f,
                                                            208.845817f};

constexpr int primaryHitDiameter = 120;
constexpr int secondaryHitDiameter = 55;
// The printed 0 is fully clockwise and the parameter counts up toward the mute end.
constexpr DialKnob::Look levelLook{LimiterArt::Part::KnobPrimary, 160.0f, -160.0f, 3.0};
constexpr DialKnob::Look timeLook{LimiterArt::Part::KnobSecondary, -150.0f, 150.0f, 1.0};

enum MeterMode { gainReduction, outputPlus8, outputPlus4 };

// Gain reduction needle, fitted to the reference plugin's film. m is the gain reduction in dB plus
// k times its lead over a slow follower of itself; the points are m against deflection. Every
// ratio, all buttons in included, uses it.
constexpr std::array<std::array<double, 2>, 5> gainReductionPoints{
    {{0.0, 1.0}, {1.2, 0.63}, {5.7, 0.474}, {10.1, 0.29}, {12.7, 0.0}}};
constexpr double leadFactor = 0.9, followerSeconds = 0.8;

constexpr float mutedPosition = 48.0f;

constexpr int readoutMinWidth = 72;
constexpr int readoutPadding = 12;

// Longer than the largest usual audio block, 8192 samples at 44.1 kHz.
constexpr double audioGoneMs = 300.0;

double gainFor(double decibels) { return std::pow(10.0, decibels / 20.0); }

template <std::size_t count>
double straightLines(double x, const std::array<std::array<double, 2>, count> &points,
                     double tailSlope) {
    if (x <= points.front()[0])
        return points.front()[1];
    for (std::size_t i = 1; i < count; ++i)
        if (x < points[i][0]) {
            const double along = (x - points[i - 1][0]) / (points[i][0] - points[i - 1][0]);
            return points[i - 1][1] + along * (points[i][1] - points[i - 1][1]);
        }
    return points.back()[1] + tailSlope * (x - points.back()[0]);
}

constexpr std::array<std::array<double, 2>, 7> outputPoints{{{0.0, 0.0},
                                                             {0.142, 0.233},
                                                             {0.225, 0.34},
                                                             {0.45, 0.50},
                                                             {0.71, 0.69},
                                                             {0.87, 0.80},
                                                             {1.4125, 1.4125}}};

// What a full-scale sine puts out, with 0 VU at `zeroVuDbu`; 1 is 0 VU.
double fullScaleDeflection(double zeroVuDbu) {
    constexpr double zeroDbuVolts = 0.7746;
    const double sineVolts = analog::asp_1976::LimiterConfig{}.fullScaleVolts / std::sqrt(2.0);
    return sineVolts / (zeroDbuVolts * gainFor(zeroVuDbu));
}

juce::RangedAudioParameter &find(juce::AudioProcessorValueTreeState &state, std::string_view id) {
    auto *parameter = state.getParameter(juce::String(id.data(), id.size()));
    jassert(parameter != nullptr);
    return *parameter;
}

juce::RangedAudioParameter &find(juce::AudioProcessorValueTreeState &state,
                                 analog::asp_1976::Parameter parameter) {
    return find(state, analog::asp_1976::parameterInfo[parameter].id);
}

void toggle(juce::RangedAudioParameter &parameter) {
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getValue() < 0.5f ? 1.0f : 0.0f);
    parameter.endChangeGesture();
}

// The level knobs' parameter is a knob position; its own parser reads the printed mark.
void applyTypedLevel(juce::RangedAudioParameter &parameter, const juce::String &typed) {
    if (!typed.containsAnyOf("0123456789") && !typed.containsIgnoreCase("inf"))
        return;
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getValueForText(typed));
    parameter.endChangeGesture();
}

} // namespace

LimiterFaceplate::LimiterFaceplate(juce::AudioProcessorValueTreeState &state,
                                   MeterSource meterSource, const topbar::Theme &theme)
    : theme_(theme), meterSource_(std::move(meterSource)), plate_(*art_), readout_(theme_),
      meter_(*art_), input_(*art_, inputCentre, primaryHitDiameter, readoutCallback(),
                            typeInCallback(), find(state, analog::asp_1976::inputLevel), levelLook),
      output_(*art_, outputCentre, primaryHitDiameter, readoutCallback(), typeInCallback(),
              find(state, analog::asp_1976::outputLevel), levelLook),
      attack_(*art_, attackCentre, secondaryHitDiameter, readoutCallback(), typeInCallback(),
              find(state, analog::asp_1976::attackTime), timeLook),
      release_(*art_, releaseCentre, secondaryHitDiameter, readoutCallback(), typeInCallback(),
               find(state, analog::asp_1976::releaseTime), timeLook),
      ratio_(*art_, ratioColumnX, buttonRowYs, readoutCallback(),
             find(state, analog::asp_1976::ratioMode), ButtonColumn::Kind::Ratio),
      meterButtons_(*art_, meterColumnX, buttonRowYs, readoutCallback(),
                    find(state, analog::asp_1976::meterMode), ButtonColumn::Kind::Meter,
                    &find(state, analog::asp_1976::shell::bypassId)),
      bypass_(find(state, analog::asp_1976::shell::bypassId)),
      meterMode_(find(state, analog::asp_1976::meterMode)),
      attackOff_(find(state, analog::asp_1976::attackOff)),
      stereoLink_(find(state, analog::asp_1976::stereoLink)),
      lastAudioBlocks_(meterSource_.audioBlocks()),
      lastAudioMs_(juce::Time::getMillisecondCounterHiRes()) {
    setOpaque(true);
    setSize(width, height);
    for (juce::Component *part : std::initializer_list<juce::Component *>{
             &meter_, &input_, &output_, &attack_, &release_, &ratio_, &meterButtons_})
        addAndMakeVisible(part);
    addChildComponent(readout_);
    attack_.onPanelMenu = [this] { showAttackMenu(); };
    meter_.setLamp(isPowered());
    meter_.jumpTo(meterDeflection(true));
}

void LimiterFaceplate::refresh() {
    const double now = juce::Time::getMillisecondCounterHiRes();
    const auto audioBlocks = meterSource_.audioBlocks();
    if (audioBlocks != lastAudioBlocks_) {
        lastAudioBlocks_ = audioBlocks;
        lastAudioMs_ = now;
    }
    const bool audioRuns = now - lastAudioMs_ < audioGoneMs;
    followGainReduction(audioRuns ? meterSource_.gainReductionDb() : 0.0, now);
    meter_.setLamp(isPowered());
    meter_.follow(meterDeflection(audioRuns));
}

int LimiterFaceplate::meterMode() const {
    return juce::roundToInt(meterMode_.convertFrom0to1(meterMode_.getValue()));
}

void LimiterFaceplate::followGainReduction(double gainReductionDb, double nowMs) {
    const double seconds = std::clamp((nowMs - lastFollowerMs_) / 1000.0, 0.0, 0.25);
    lastFollowerMs_ = nowMs;
    slowGainReductionDb_ +=
        (1.0 - std::exp(-seconds / followerSeconds)) * (gainReductionDb - slowGainReductionDb_);
}

// Gain reduction rests at 0 VU and falls to the left; the output rests at the left stop, where OFF
// parks the needle. When the host stops sending audio the last readings stay behind, so the needle
// goes to rest. Bypassed, the meter is dead in every mode.
double LimiterFaceplate::gainReductionDeflection() const {
    const double reduction = meterSource_.gainReductionDb();
    const double m = std::max(0.0, reduction + leadFactor * (reduction - slowGainReductionDb_));
    return straightLines(m, gainReductionPoints, 0.0);
}

double LimiterFaceplate::meterDeflection(bool audioRuns) const {
    const int mode = meterMode();
    if (!isPowered())
        return 0.0;
    if (mode == gainReduction)
        return audioRuns ? gainReductionDeflection() : 1.0;
    const double zeroVuDbu = mode == outputPlus8 ? 8.0 : 4.0;
    return audioRuns ? straightLines(meterSource_.outputLevel() * fullScaleDeflection(zeroVuDbu),
                                     outputPoints, 1.129)
                     : 0.0;
}

void LimiterFaceplate::paint(juce::Graphics &graphics) {
    const double physicalScale = graphics.getInternalContext().getPhysicalPixelScaleFactor();
    plate_.useScale(physicalScale);
    graphics.fillAll(plate_.plate().edgeColour);
    // One plate pixel per device pixel: no resampling.
    const juce::Graphics::ScopedSaveState state(graphics);
    graphics.addTransform(juce::AffineTransform::scale(static_cast<float>(1.0 / physicalScale)));
    graphics.drawImageAt(plate_.plate().image, 0, 0);
}

// The two settings the panel has no control for.
void LimiterFaceplate::showAttackMenu() {
    juce::PopupMenu menu;
    const SafePointer self(this);
    menu.addItem("Attack Off", true, attackOff_.getValue() >= 0.5f, [self] {
        if (self != nullptr)
            toggle(self->attackOff_);
    });
    menu.addItem("Stereo Link", true, stereoLink_.getValue() >= 0.5f, [self] {
        if (self != nullptr)
            toggle(self->stereoLink_);
    });
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(attack_).withParentComponent(
        getTopLevelComponent()));
}

PanelControl::ReadoutCallback LimiterFaceplate::readoutCallback() {
    return [this](const PanelControl &anchor, const juce::String &text) {
        if (text.isEmpty())
            readout_.hide();
        else if (typeInBox_ == nullptr)
            readout_.show(readoutBounds(anchor, text), text);
    };
}

DialKnob::TypeInCallback LimiterFaceplate::typeInCallback() {
    return [this](DialKnob &knob) { openTypeIn(knob); };
}

void LimiterFaceplate::openTypeIn(DialKnob &knob) {
    if (typeInBox_ != nullptr)
        return;
    readout_.hide();
    const bool isLevelKnob = &knob == &input_ || &knob == &output_;
    const bool muted = isLevelKnob && knob.parameter().convertFrom0to1(knob.parameter().getValue()) >=
                                          mutedPosition - 0.05f;
    // "-inf dB" splits badly in the entry box; "-60 dB" parses back to the muted end.
    const auto text = muted ? juce::String("-60 dB") : topbar::displayText(knob.parameter());
    // Deleted later: the box is still running when it reports.
    typeInBox_ = std::make_unique<topbar::ValueEntryBox>(
        theme_, text,
        [self = SafePointer(this), &knob, isLevelKnob](bool accepted, const juce::String &typed) {
            if (accepted && isLevelKnob)
                applyTypedLevel(knob.parameter(), typed);
            else if (accepted)
                topbar::applyTypedText(knob.parameter(), typed);
            juce::MessageManager::callAsync([self, &knob] {
                if (self == nullptr)
                    return;
                self->typeInBox_.reset();
                knob.refreshReadout();
            });
        });
    typeInBox_->setBounds(readoutBounds(knob, text));
    addAndMakeVisible(*typeInBox_);
    typeInBox_->focusAndSelectAll();
}

juce::Rectangle<int> LimiterFaceplate::readoutBounds(const PanelControl &anchor,
                                                     const juce::String &text) const {
    const float textWidth =
        fonts_->textWidth(topbar::Weight::regular, topbar::metrics::fontSize, text);
    const int tagWidth =
        std::max(readoutMinWidth, static_cast<int>(std::ceil(textWidth)) + readoutPadding);
    const auto centre = anchor.getBounds().getCentre();
    return juce::Rectangle<int>(centre.x - tagWidth / 2, centre.y + anchor.readoutDrop(), tagWidth,
                                topbar::ValueReadout::height)
        .constrainedWithin({width, height});
}

} // namespace analog::limiter
