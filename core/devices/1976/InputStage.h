#pragma once

#include "components/math/DoublePair.h"
#include "devices/1976/LimiterValues.h"

namespace analog::asp_1976 {

// First-order TPT (zero-delay feedback) section; one channel per lane, the caller
// keeps the state.
class FirstOrderSection {
  public:
    void prepare(double cornerHz, double sampleRate) noexcept;
    [[nodiscard]] math::DoublePair lowPass(math::DoublePair input,
                                           math::DoublePair &state) const noexcept {
        const math::DoublePair v = (input - state) * math::splat(gain_);
        const math::DoublePair output = v + state;
        state = output + v;
        return output;
    }
    [[nodiscard]] math::DoublePair highPass(math::DoublePair input,
                                            math::DoublePair &state) const noexcept {
        return input - lowPass(input, state);
    }

  private:
    double gain_ = 0.0;
};

// T1 and T2 placeholder corners (spec S1, S6; values in LimiterValues.h).
class TransformerCorners {
  public:
    struct State {
        math::DoublePair highPass = math::splat(0.0);
        math::DoublePair lowPass = math::splat(0.0);
    };

    // False when the low-pass corner is too close to Nyquist and is left out.
    [[nodiscard]] static bool lowPassRunsAt(double sampleRate) noexcept;

    void prepare(double sampleRate) noexcept;
    [[nodiscard]] math::DoublePair process(math::DoublePair volts, State &state) const noexcept {
        const math::DoublePair high = highPass_.highPass(volts, state.highPass);
        return lowPassActive_ ? lowPass_.lowPass(high, state.lowPass) : high;
    }

  private:
    FirstOrderSection highPass_;
    FirstOrderSection lowPass_;
    bool lowPassActive_ = false;
};

// spec S1: input pad as a gain into T1, then a FITTED curve that bends the two halves unevenly.
class InputStage {
  public:
    using State = TransformerCorners::State;

    void prepare(double sampleRate) noexcept;
    [[nodiscard]] math::DoublePair process(math::DoublePair volts, double padGain,
                                           State &state) const noexcept {
        const math::DoublePair p = t1_.process(volts * math::splat(padGain), state);
        const math::DoublePair q = p / math::splat(values::inputEvenKneeVolts);
        return p +
               math::splat(values::inputEvenPerVolt) * p * p / math::sqrt(math::splat(1.0) + q * q);
    }

  private:
    TransformerCorners t1_;
};

} // namespace analog::asp_1976
