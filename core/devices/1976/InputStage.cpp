// spec §4 S1 input pad, T1 and the uneven curve.
#include "devices/1976/InputStage.h"

#include "devices/1976/LimiterValues.h"

#include <cmath>
#include <numbers>

namespace analog::asp_1976 {

void FirstOrderSection::prepare(double cornerHz, double sampleRate) noexcept {
    const double g = std::tan(std::numbers::pi * cornerHz / sampleRate);
    gain_ = g / (1.0 + g);
}

bool TransformerCorners::lowPassRunsAt(double sampleRate) noexcept {
    return values::transformerLowPassHz < values::lowPassBypassRatio * sampleRate;
}

void TransformerCorners::prepare(double sampleRate) noexcept {
    highPass_.prepare(values::transformerHighPassHz, sampleRate);
    lowPassActive_ = lowPassRunsAt(sampleRate);
    if (lowPassActive_)
        lowPass_.prepare(values::transformerLowPassHz, sampleRate);
}

void InputStage::prepare(double sampleRate) noexcept { t1_.prepare(sampleRate); }

} // namespace analog::asp_1976
