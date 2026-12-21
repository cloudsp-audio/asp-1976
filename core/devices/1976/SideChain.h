#pragma once

#include "components/math/DoublePair.h"
#include "devices/1976/LimiterValues.h"

#include <algorithm>

namespace analog::asp_1976 {

// spec SC1: full-wave detector with a gain and threshold per ratio -> one hold node -> control
// volts, a mix of the hold voltage and a slow follower of it. With all buttons in, the follower
// also lowers the threshold and slows the release. All values FITTED (LimiterValues.h). Implicit
// (backward Euler) per-sample update, closed form per conduction state. Linked (SC3): one node with
// twice the capacitance, both detectors, both release resistors ("Points settled" 9).
// Every value is a pair: one node per lane, or the linked node in both lanes.
class SideChain {
  public:
    struct State {
        math::DoublePair holdVolts = math::splat(0.0);
        math::DoublePair slowVolts = math::splat(0.0);
    };

    struct Controls {
        bool operator==(const Controls &) const = default;

        double detectorGain = 0.0; // 0 = ratio none
        double thresholdVolts = 1.0;
        double attackSeconds = 1.0;
        double releaseSeconds = 1.0;
        double releasePullVolts = 0.0;
        double slowShare = 0.0;
        double slowRiseRatePerSecond = 1.0;
        double slowFallRatePerSecond = 1.0;
        double releaseStretchPerVolt = 0.0;
        double thresholdDropPerVolt = 0.0;
        double thresholdDropPerVoltSquared = 0.0;
        double detectorSaturationPerVolt = 0.0; // rectified e becomes e / (1 + s e)
        double deepestControlVolts = 1.0;       // the hold stops charging at these control volts
    };

    // Everything that is constant inside one sample's loop solve.
    struct Solve {
        math::DoublePair thresholdVolts;
        math::DoublePair keptVolts;     // hold voltage less the release pull
        math::DoublePair releasedVolts; // hold voltage one sample on without any charge
        math::DoublePair deepestPart;   // deepest GR's control volts less the slow follower's part
        math::DoublePair release;       // T / release seconds
    };

    void prepare(double sampleRate) noexcept;
    void setControls(const Controls &controls) noexcept;

    [[nodiscard]] Solve solveFor(const State &state) const noexcept {
        const Step step = stepFor(state);
        const math::DoublePair one = math::splat(1.0);
        const math::DoublePair kept = state.holdVolts - step.pullVolts;
        return {step.thresholdVolts, kept,
                math::maxPair(kept / (one + step.release), math::splat(0.0)),
                math::splat(deepestControlVolts_) - math::splat(slowShare_) * state.slowVolts,
                step.release};
    }

    // Detector output above the threshold for the ladder-top (preamp output) volts, with a soft
    // corner (its width stays that of the rest threshold). Its soft ceiling limits how fast the
    // hold charges when the loop starts wide open.
    [[nodiscard]] math::DoublePair rectifiedVolts(math::DoublePair thresholdVolts,
                                                  math::DoublePair ladderVolts) const noexcept {
        const math::DoublePair x =
            math::splat(detectorGain_) *
                (math::abs(ladderVolts) + math::splat(values::detectorLean) * ladderVolts) -
            thresholdVolts;
        const math::DoublePair volts =
            math::splat(0.5) * (x + math::sqrt(x * x + math::splat(cornerSquared_))) -
            math::splat(cornerRestVolts_);
        if (detectorSaturation_ == 0.0)
            return volts;
        return volts / (math::splat(1.0) +
                        math::splat(detectorSaturation_) * math::maxPair(volts, math::splat(0.0)));
    }

    // Hold voltage one sample on, given the rectified volts e. Backward Euler on
    // dV/dt = (e - V) / attack [conducting] - (V + pull) / release. The diode conducts only if e
    // stays above the new hold voltage, which holds exactly when e is above the released value.
    [[nodiscard]] math::DoublePair holdVoltsAfter(const Solve &solve,
                                                  math::DoublePair source) const noexcept {
        const math::PairMask off = source <= solve.releasedVolts;
        if (math::bitsOf(off) == 3) // saves the division
            return solve.releasedVolts;
        const math::DoublePair charge = math::splat(chargeStep_);
        const math::DoublePair charged =
            limitedHold(solve, (solve.keptVolts + charge * source) /
                                   (math::splat(1.0 + chargeStep_) + solve.release));
        return math::select(off, solve.releasedVolts, charged);
    }

    // Linked node driven by both channels; symmetric in the two inputs. Twice the capacitance and
    // half the release resistance keep the release step; each detector charges at half the step.
    [[nodiscard]] double linkedHoldVoltsAfter(const Solve &solve,
                                              math::DoublePair source) const noexcept {
        const double high = std::max(math::leftOf(source), math::rightOf(source));
        const double low = std::min(math::leftOf(source), math::rightOf(source));
        const double released = math::leftOf(solve.releasedVolts);
        if (high <= released)
            return released;
        const double kept = math::leftOf(solve.keptVolts);
        const double release = math::leftOf(solve.release);
        const double halfStep = 0.5 * chargeStep_;
        const auto limited = [&](double holdVolts) {
            return math::leftOf(limitedHold(solve, math::splat(holdVolts)));
        };
        const double oneDiode = limited((kept + halfStep * high) / (1.0 + halfStep + release));
        if (low <= oneDiode)
            return oneDiode;
        return limited((kept + halfStep * (high + low)) / (1.0 + chargeStep_ + release));
    }

    // Gain control volts for a hold voltage, with the slow follower as committed.
    [[nodiscard]] math::DoublePair controlVolts(const State &state,
                                                math::DoublePair holdVolts) const noexcept {
        return math::splat(1.0 - slowShare_) * holdVolts +
               math::splat(slowShare_) * state.slowVolts;
    }

    void commit(State &state, math::DoublePair holdVolts) const noexcept {
        state.holdVolts = holdVolts;
        const math::DoublePair slowStep = math::select(
            holdVolts > state.slowVolts, math::splat(slowRiseStep_), math::splat(slowFallStep_));
        state.slowVolts = (state.slowVolts + slowStep * holdVolts) / (math::splat(1.0) + slowStep);
    }

  private:
    // What the slow follower sets for one sample.
    struct Step {
        math::DoublePair thresholdVolts;
        math::DoublePair release;   // T / release seconds
        math::DoublePair pullVolts; // release * release pull
    };

    [[nodiscard]] Step stepFor(const State &state) const noexcept {
        const Step rest{math::splat(restThresholdVolts_), math::splat(restRelease_),
                        math::splat(restPullVolts_)};
        if (!slowActs_)
            return rest;
        const math::DoublePair one = math::splat(1.0);
        const math::DoublePair slow = state.slowVolts;
        const math::DoublePair slowing = one / (one + math::splat(releaseStretch_) * slow);
        return {rest.thresholdVolts / (one + slow * (math::splat(thresholdDrop_) +
                                                     slow * math::splat(thresholdDropSquared_))),
                rest.release * slowing, rest.pullVolts * slowing};
    }

    // Hold voltage after a charging step, between 0 and the one that gives the deepest GR.
    [[nodiscard]] math::DoublePair limitedHold(const Solve &solve,
                                               math::DoublePair holdVolts) const noexcept {
        const math::DoublePair holdShare = math::splat(1.0 - slowShare_);
        const math::DoublePair zero = math::splat(0.0);
        // Clearly below the limit, beyond any rounding of the division: saves the division.
        if (math::bitsOf(holdVolts * holdShare < math::splat(0.999) * solve.deepestPart) == 3)
            return math::maxPair(holdVolts, zero);
        return math::maxPair(math::minPair(holdVolts, solve.deepestPart / holdShare), zero);
    }

    double sampleSeconds_ = 1.0 / 48000.0;
    double detectorGain_ = 0.0;
    double cornerSquared_ = 0.0;
    double cornerRestVolts_ = 0.0; // soft corner at zero signal, taken off so silence gives 0
    double chargeStep_ = 0.0;      // T / attack seconds
    // With the slow follower at zero.
    double restThresholdVolts_ = 1.0;
    double restRelease_ = 0.0;
    double restPullVolts_ = 0.0;
    double releaseStretch_ = 0.0;
    double thresholdDrop_ = 0.0;
    double thresholdDropSquared_ = 0.0;
    bool slowActs_ = false;
    double slowShare_ = 0.0;
    double slowRiseStep_ = 0.0; // T * slow rate
    double slowFallStep_ = 0.0;
    double detectorSaturation_ = 0.0;
    double deepestControlVolts_ = 1.0;
};

} // namespace analog::asp_1976
