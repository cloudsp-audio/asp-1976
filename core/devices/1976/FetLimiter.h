#pragma once

#include "components/DeviceProcessor.h"
#include "components/math/DoublePair.h"
#include "devices/1976/GainCell.h"
#include "devices/1976/InputStage.h"
#include "devices/1976/LimiterConfig.h"
#include "devices/1976/LimiterParameters.h"
#include "devices/1976/LineAmp.h"
#include "devices/1976/Preamp.h"
#include "devices/1976/SideChain.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace analog::asp_1976 {

// Spec V1 FET limiter, spec §2: S1 (InputStage), S2 (GainCell), S3 (Preamp), S4 to S6 (LineAmp),
// SC1 and SC3 (SideChain) closing the feedback loop from the preamp output to the gain cell.
class FetLimiter final : public analog::DeviceProcessor {
  public:
    // Throws std::invalid_argument if the config is out of range.
    explicit FetLimiter(const LimiterConfig &config = {});

    // sampleRate 44100..12288000, maxBlockSize >= 1, numChannels 1..2. Throws std::invalid_argument
    // outside these ranges.
    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() noexcept override;
    // numSamples 0..maxBlockSize; numChannels <= the prepared count.
    void process(float *const *io, int numChannels, int numSamples) noexcept override;
    // IDs and units: LimiterParameters.h. Values are clamped. Safe from any thread.
    bool setParameter(std::string_view id, double value) noexcept override;

    [[nodiscard]] int getLatencySamples() const noexcept override;
    [[nodiscard]] int getTailSamples() const noexcept override;
    [[nodiscard]] int getSettleSamples() const noexcept override;
    [[nodiscard]] double getFilterDelaySamples() const noexcept override;
    [[nodiscard]] std::uint64_t getStageResetCount() const noexcept override;
    // >= 0, the deeper channel at the end of the last block. Safe from any thread.
    [[nodiscard]] double getGainReductionDb() const noexcept;
    // rms of the last block at the output (louder channel), for the +4/+8 meter modes.
    [[nodiscard]] double getOutputLevelDbu() const noexcept;

  private:
    static constexpr int maxChannels = 2;

    // Left and right channel in the two lanes; a single channel leaves the right lane unused.
    using Frame = math::DoublePair;

    struct State {
        InputStage::State input;
        LineAmp::State line;
        SideChain::State hold;
        SideChain::State sharedHold; // SC3 linked node, the same in both lanes
    };

    using Dials = std::array<double, parameterCount>;

    // "Points settled" 8: what each control moves, smoothed per sample.
    struct Controls {
        bool operator==(const Controls &) const = default;

        double padGain = 1.0;
        double outputGain = 1.0;
        SideChain::Controls sideChain;
        double attackOn = 1.0; // 1 - attack_off: crossfade of the control voltage
        double stereoLink = 1.0;
    };

    // The control each dial asks for, worked out again only when a dial has moved.
    void readTargets() noexcept;
    [[nodiscard]] static Controls controlsFor(const Dials &dials) noexcept;
    void advanceControls(const Controls &targets) noexcept;
    void advanceSlowLaw(const SideChain::Controls &targets) noexcept;
    [[nodiscard]] Frame preampVolts(Frame padded, Frame controlVolts) const noexcept;
    [[nodiscard]] Frame preampVolts(Frame padded, double controlVolts) const noexcept;
    struct Loop {
        Frame control; // gain control volts per channel
        Frame preamp;  // preamp output at those volts
    };
    // Each commits the hold states.
    [[nodiscard]] Loop solveLoop(Frame padded, int channels) noexcept;
    [[nodiscard]] Loop solveLinked(Frame padded) noexcept;
    [[nodiscard]] Frame processFrame(Frame &volts, int channels) noexcept;
    // The channels' own states only, not the shared node.
    void copyLanes(math::PairMask lanes, const State &from) noexcept;
    void resetLanes(math::PairMask broken) noexcept;
    void storeGainReduction(Frame controlVolts, int channels) noexcept;

    LimiterConfig config_;
    InputStage input_;
    GainCell cell_;
    Preamp preamp_;
    LineAmp line_;
    SideChain sideChain_;
    State state_;
    std::array<std::atomic<double>, parameterCount> targets_;
    Dials dials_{};           // the targets_ that controlTargets_ was worked out from
    Controls controlTargets_; // audio thread
    std::atomic<double> gainReductionDb_{0.0};
    std::atomic<double> outputLevelDbu_;
    Controls controls_;
    bool settled_ = false; // another glide step would change nothing
    double smoothingStep_ = 1.0;
    double perFullScaleVolt_ = 1.0;
    double sampleRate_ = 48000.0;
    int maxBlockSize_ = 0;
    int numChannels_ = 0;
    std::uint64_t stageResetCount_ = 0;
};

} // namespace analog::asp_1976
