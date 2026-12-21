#pragma once

#include "devices/1976/InputStage.h"

namespace analog::asp_1976 {

// spec S4 to S6: C9 into the output pot, line amp gain, T2.
class LineAmp {
  public:
    struct State {
        math::DoublePair coupling = math::splat(0.0);
        TransformerCorners::State t2;
    };

    void prepare(double sampleRate) noexcept;
    // outputGain: S4 pot as a linear gain.
    [[nodiscard]] math::DoublePair process(math::DoublePair preampVolts, double outputGain,
                                           State &state) const noexcept {
        const math::DoublePair potVolts =
            math::splat(outputGain) * coupling_.highPass(preampVolts, state.coupling);
        return t2_.process(math::splat(gain_) * potVolts, state.t2);
    }

  private:
    FirstOrderSection coupling_;
    TransformerCorners t2_;
    double gain_ = 1.0;
};

} // namespace analog::asp_1976
