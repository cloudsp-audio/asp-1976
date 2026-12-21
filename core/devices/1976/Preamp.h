#pragma once

#include "devices/1976/ClipCurve.h"
#include "devices/1976/LimiterValues.h"

namespace analog::asp_1976 {

// spec S3: fixed gain behind the gain cell with the unit's only clip (Q3.2).
class Preamp {
  public:
    void prepare() noexcept;
    [[nodiscard]] math::DoublePair process(math::DoublePair volts) const noexcept {
        return clip(math::splat(gain_) * volts, values::preampCeilingVolts);
    }

  private:
    double gain_ = 1.0;
};

} // namespace analog::asp_1976
