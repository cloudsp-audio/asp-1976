#pragma once

#include "components/math/DoublePair.h"
#include "devices/1976/LimiterValues.h"

namespace analog::asp_1976 {

// spec S3 static clip ("Points settled" 4), one channel per lane: odd, monotone, continuous first
// derivative, flat at +-ceilingVolts. Linear to the knee a, then y = x - (x - a)^2 / (4 (1 - a)),
// which reaches 1 with zero slope at x = 2 - a.
[[nodiscard]] inline math::DoublePair clip(math::DoublePair volts, double ceilingVolts) noexcept {
    constexpr double knee = values::hardKneeOnsetFraction;
    const math::DoublePair size = math::abs(volts);
    // Just under the knee, so the rounding of the division below cannot matter: saves the division.
    if (math::bitsOf(size < math::splat(0.99 * knee * ceilingVolts)) == 3)
        return volts;
    const math::DoublePair x = size / math::splat(ceilingVolts);
    const math::DoublePair over = x - math::splat(knee);
    const math::DoublePair bent = math::select(math::splat(2.0 - knee) <= x, math::splat(1.0),
                                               x - over * over / math::splat(4.0 * (1.0 - knee)));
    const math::DoublePair clipped = math::splat(ceilingVolts) * bent;
    const math::DoublePair zero = math::splat(0.0);
    return math::select(x <= math::splat(knee), volts,
                        math::select(volts < zero, zero - clipped, clipped));
}

} // namespace analog::asp_1976
