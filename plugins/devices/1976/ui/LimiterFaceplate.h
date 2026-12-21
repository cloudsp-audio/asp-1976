#pragma once

#include "LimiterArt.h"
#include "LimiterControls.h"
#include "VuMeter.h"
#include "ui/topbar/TopBarFonts.h"
#include "ui/topbar/TopBarTheme.h"
#include "ui/topbar/ValueEntry.h"
#include "ui/topbar/ValueReadout.h"

#include <cstdint>
#include <functional>
#include <memory>

namespace analog::limiter {

// What the panel's meter needs from the plugin. All are called on the message thread and must be
// safe while audio runs.
struct MeterSource {
    std::function<double()> gainReductionDb;    // 0 or more
    std::function<double()> outputLevel;        // 1 is a full-scale sine
    std::function<std::uint32_t()> audioBlocks; // counts the processed blocks, may wrap
};

// The 1000x276 hardware front.
class LimiterFaceplate final : public juce::Component {
  public:
    static constexpr int width = LimiterArt::plateWidth;
    static constexpr int height = LimiterArt::plateHeight;

    LimiterFaceplate(juce::AudioProcessorValueTreeState &state, MeterSource meterSource,
                     const topbar::Theme &theme);

    // Call at the meter's frame rate while the panel is on screen.
    void refresh();

    void paint(juce::Graphics &graphics) override;

  private:
    PanelControl::ReadoutCallback readoutCallback();
    DialKnob::TypeInCallback typeInCallback();
    juce::Rectangle<int> readoutBounds(const PanelControl &anchor, const juce::String &text) const;
    void openTypeIn(DialKnob &knob);
    void showAttackMenu();
    bool isPowered() const { return bypass_.getValue() < 0.5f; }
    int meterMode() const;
    double meterDeflection(bool audioRuns) const;
    double gainReductionDeflection() const;
    void followGainReduction(double gainReductionDb, double nowMs);

    const topbar::Theme theme_;
    MeterSource meterSource_;
    juce::SharedResourcePointer<LimiterArt> art_;
    juce::SharedResourcePointer<topbar::TopBarFonts> fonts_;
    PlateHolder plate_;
    topbar::ValueReadout readout_;
    VuMeter meter_;
    DialKnob input_, output_, attack_, release_;
    ButtonColumn ratio_, meterButtons_;
    juce::RangedAudioParameter &bypass_, &meterMode_, &attackOff_, &stereoLink_;
    std::unique_ptr<topbar::ValueEntryBox> typeInBox_;
    std::uint32_t lastAudioBlocks_;
    double lastAudioMs_;
    double lastFollowerMs_ = 0.0;
    double slowGainReductionDb_ = 0.0;
};

} // namespace analog::limiter
