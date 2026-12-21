// Plan 1976-stage-1-T04, harness device_robustness on the spec V1 FET limiter.
#include "common/DeviceHarness.h"
#include "devices/1976/FetLimiter.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <type_traits>

using analog::asp_1976::FetLimiter;
using analog::asp_1976::LimiterConfig;

static_assert(std::is_base_of_v<analog::DeviceProcessor, FetLimiter>);
static_assert(std::is_final_v<FetLimiter>);
static_assert(std::is_default_constructible_v<FetLimiter>);
static_assert(!std::is_convertible_v<LimiterConfig, FetLimiter>, "constructor must be explicit");

namespace {

analog_test::DeviceUnderTest fetLimiterUnderTest(double stereoLink) {
    analog_test::DeviceUnderTest dut;
    dut.make = [stereoLink] {
        auto device = std::make_unique<FetLimiter>();
        // Limiting settings, so the hold node and the loop are exercised.
        device->setParameter("input_level", 10.0);
        device->setParameter("ratio_mode", 0.0);
        device->setParameter("stereo_link", stereoLink);
        return device;
    };
    dut.numChannels = 2;
    dut.channelsSymmetric = true;
    dut.channelsLinked = stereoLink > 0.5;
    // Self-noise is not modelled in pass 1 (plan "Not in scope"); silence must stay near zero.
    dut.silenceMaxAbs = 1.0e-6f;
    dut.programMemory = true;
    dut.dcFromInversePair = true;
    // Plan "Points settled" 7: settle = 120 dB decay of the slowest hold node, about 18 s.
    FetLimiter probe;
    probe.prepare(48000.0, 512, 2);
    dut.recoverySeconds = static_cast<double>(probe.getSettleSamples()) / 48000.0;
    return dut;
}

} // namespace

TEST_CASE("device_robustness: 1976, limiting, unlinked", "[device_robustness]") {
    analog_test::runDeviceRobustness(fetLimiterUnderTest(0.0));
}

TEST_CASE("device_robustness: 1976, limiting, linked", "[device_robustness]") {
    analog_test::runDeviceRobustness(fetLimiterUnderTest(1.0));
}

TEST_CASE("device_robustness: 1976 latency, tail and settle", "[device_robustness]") {
    for (const double rate : {44100.0, 192000.0}) {
        INFO("rate " << rate);
        FetLimiter device;
        device.prepare(rate, 512, 2);
        CHECK(device.getLatencySamples() == 0);
        CHECK(device.getTailSamples() > 0);
        // About 18 s by the plan's calculation; gross band 5 s to 60 s.
        CHECK(device.getSettleSamples() >= static_cast<int>(5.0 * rate));
        CHECK(device.getSettleSamples() <= static_cast<int>(60.0 * rate));
        CHECK(device.getStageResetCount() == 0u);
    }
}
