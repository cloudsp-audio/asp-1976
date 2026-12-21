#pragma once

#include "components/math/DoublePair.h"
#include "devices/1976/LimiterValues.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace analog::asp_1976 {

// spec S2: control volts to gain, FITTED law (LimiterValues.h). GR in dB is
// (sqrt(k^2 + 4 b u) - k) / (2 b), held at the deepest GR.
class GainCell {
  public:
    // Builds the table on the first call in the process; every instance reads the same one.
    void prepare() noexcept;
    // Linear gain including the loss at rest; controlVolts >= 0. Straight lines between entries.
    [[nodiscard]] double gain(double controlVolts) const noexcept {
        const double position = std::min(static_cast<double>(steps), controlVolts * stepsPerVolt);
        const std::size_t lower = std::min(static_cast<std::size_t>(position), steps - 1);
        const double t = position - static_cast<double>(lower);
        return gains_[lower] + t * (gains_[lower + 1] - gains_[lower]);
    }
    [[nodiscard]] math::DoublePair gain(math::DoublePair controlVolts) const noexcept {
        return math::pairOf(gain(math::leftOf(controlVolts)), gain(math::rightOf(controlVolts)));
    }
    // Control volts that give a GR in dB; the inverse of reductionDb.
    [[nodiscard]] static constexpr double controlVolts(double reductionDb) noexcept {
        return reductionDb *
               (values::controlVoltsPerDb + values::controlBendVoltsPerDb2 * reductionDb);
    }
    [[nodiscard]] static double reductionDb(double controlVolts) noexcept;

  private:
    static constexpr std::size_t steps = 4096;

    static constexpr double stepsPerVolt =
        static_cast<double>(steps) /
        (values::deepestReductionDb *
         (values::controlVoltsPerDb + values::controlBendVoltsPerDb2 * values::deepestReductionDb));
    using Table = std::array<double, steps + 1>; // 0 V to the voltage of the deepest GR

    [[nodiscard]] static Table makeTable() noexcept;

    const double *gains_ = nullptr;
};

} // namespace analog::asp_1976
