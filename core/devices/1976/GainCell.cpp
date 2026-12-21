// spec §4 S2 gain element.
#include "devices/1976/GainCell.h"

#include <cmath>

namespace analog::asp_1976 {

GainCell::Table GainCell::makeTable() noexcept {
    Table gains{};
    for (std::size_t i = 0; i <= steps; ++i) {
        const double volts = static_cast<double>(i) / stepsPerVolt;
        gains[i] = std::pow(10.0, (values::restGainDb - reductionDb(volts)) / 20.0);
    }
    return gains;
}

void GainCell::prepare() noexcept {
    static const Table table = makeTable();
    gains_ = table.data();
}

double GainCell::reductionDb(double controlVolts) noexcept {
    constexpr double k = values::controlVoltsPerDb;
    constexpr double b = values::controlBendVoltsPerDb2;
    return std::min((std::sqrt(k * k + 4.0 * b * controlVolts) - k) / (2.0 * b),
                    values::deepestReductionDb);
}

} // namespace analog::asp_1976
