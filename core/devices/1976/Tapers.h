#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// spec §3 dials: attack and release marks to seconds, Input and Output positions to gain.
namespace analog::asp_1976 {

// Dial 1..7 (clamped) to seconds, linear between marks.
inline double secondsAtDial(const std::array<double, 7> &marks, double dial) noexcept {
    const double position = std::clamp(std::isfinite(dial) ? dial : 1.0, 1.0, 7.0) - 1.0;
    const auto lower = static_cast<std::size_t>(std::min(std::floor(position), 5.0));
    const double t = position - static_cast<double>(lower);
    return marks[lower] + t * (marks[lower + 1] - marks[lower]);
}

// spec §3 (S3R2-T04, user decision 5): Input or Output knob position 0..48
// to a linear gain, 6 units per printed mark (0, -6 ... -36, -48 at 42, -inf at 48). The
// attenuation is read from one table per dial, linear in dB between entries, then linear in gain
// from 47 to exactly 0.0 at 48. Both tables are FITTED to a secondary reference's dials (S3R2
// lab, user decision 1), not a hardware pot law; the mute end follows the front panel.
inline constexpr double panelMuteDial = 48.0;

enum class PanelDial { input, output };

// dB of attenuation at dial 0, 3 ... 45, then at 47. The input table's 11.189 dB at the top is a
// fixed loss ahead of the gain cell, paid back by values::lineAmpGainDb.
inline constexpr std::array<double, 17> panelInputAttenuationDb{
    11.189, 11.219, 11.279, 11.609, 15.739, 17.619, 19.209, 20.709, 24.579,
    28.349, 34.399, 36.709, 38.769, 46.389, 49.109, 51.539, 52.606};
inline constexpr std::array<double, 17> panelOutputAttenuationDb{
    0.0,  0.15,  1.53,  3.5,   6.06,  9.24,  12.9,  16.86, 21.81,
    27.2, 33.17, 39.92, 47.99, 56.78, 66.07, 91.94, 97.309};

inline double panelAttenuationGain(double dialValue, PanelDial which) noexcept {
    const double dial = std::clamp(std::isfinite(dialValue) ? dialValue : 0.0, 0.0, panelMuteDial);
    const std::array<double, 17> &table =
        which == PanelDial::input ? panelInputAttenuationDb : panelOutputAttenuationDb;
    constexpr double tableStepDial = 3.0;
    constexpr double lastStepDial = 45.0;
    constexpr double linearTailDial = 47.0;
    if (dial > linearTailDial)
        return std::pow(10.0, -table[16] / 20.0) * (panelMuteDial - dial);
    if (dial >= lastStepDial) {
        const double t = (dial - lastStepDial) / (linearTailDial - lastStepDial);
        return std::pow(10.0, -(table[15] + t * (table[16] - table[15])) / 20.0);
    }
    const double position = dial / tableStepDial;
    const auto lower = static_cast<std::size_t>(std::floor(position));
    const double t = position - static_cast<double>(lower);
    return std::pow(10.0, -(table[lower] + t * (table[lower + 1] - table[lower])) / 20.0);
}

} // namespace analog::asp_1976
