#pragma once

namespace analog::asp_1976 {

// Fixed per instance; not a plugin parameter.
struct LimiterConfig {
    // > 0; sample value 1.0 in volts. A full-scale sine is +22 dBu rms ("Points settled" 1).
    double fullScaleVolts = 13.8;
};

} // namespace analog::asp_1976
