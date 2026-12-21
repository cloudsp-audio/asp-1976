// spec §4 S4 output pot, S5 line amplifier, S6 output transformer T2.
#include "devices/1976/LineAmp.h"

#include "devices/1976/LimiterValues.h"

#include <cmath>
#include <numbers>

namespace analog::asp_1976 {

void LineAmp::prepare(double sampleRate) noexcept {
    const double couplingHz = 1.0 / (2.0 * std::numbers::pi * values::r27Ohms * values::c9Farads);
    coupling_.prepare(couplingHz, sampleRate);
    t2_.prepare(sampleRate);
    gain_ = std::pow(10.0, values::lineAmpGainDb / 20.0);
}

} // namespace analog::asp_1976
