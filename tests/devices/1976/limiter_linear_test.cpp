// SANITY bands for pass 1 (plan task 1976-stage-1-T02): gross-error catchers only, not accuracy
// thresholds. Accuracy limits from dsp-metrics come in pass 2.
#include "devices/1976/LimiterMeter.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace limiter_meter;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kRate = 48000.0;

double gainDb(const Settings &s, double hz, double inputDbu) {
    const double peak = peakForDbu(inputDbu);
    return gainToDb(settledOutputPeak(s, kRate, hz, peak, 1.0) / peak);
}

Settings open(double in, double out) {
    return {.inputLevel = in, .outputLevel = out, .ratio = kRatioNone};
}

} // namespace

TEST_CASE("asp_1976_linear: defaults follow the decisions", "[sanity]") {
    CHECK(LimiterConfig{}.fullScaleVolts == kFullScaleVolts);
    CHECK(analog::asp_1976::parameterInfo[analog::asp_1976::stereoLink].defaultValue == 1.0);
}

TEST_CASE("asp_1976_linear: gain budget at ratio none", "[sanity]") {
    // Plan "Points settled" 3: 45 dB at input 0, output 0, FET at Q-bias, 1 kHz [SVC-1, MFR-1].
    // Gross band +/-3 dB; whether the 45 includes the 1 dB Q-bias loss is not tested here.
    const double full = gainDb(open(0.0, 0.0), 1000.0, -70.0);
    INFO("whole-unit gain " << full << " dB");
    CHECK_THAT(full, WithinAbs(45.0, 3.0));
    // 22 dB of attenuation on each dial sits near 0 dB below threshold (plan T02 note). Since D-228
    // a dial position is not its dB value, so the positions come from the dial tables.
    const Settings unity = open(dialForAttenuation(kInputDial, 22.0), outputDialForGain(22.0));
    CHECK_THAT(gainDb(unity, 1000.0, -20.0), WithinAbs(0.0, 3.0));
}

TEST_CASE("asp_1976_linear: response 20 Hz to 20 kHz", "[sanity]") {
    // The reference plugin is flat within 0.04 dB here; dsp-metrics limit +-0.5 dB.
    const double ref = gainDb(open(22.0, 22.0), 1000.0, -20.0);
    for (const double hz : {20.0, 50.0, 100.0, 5000.0, 10000.0, 20000.0}) {
        INFO(hz << " Hz");
        CHECK_THAT(gainDb(open(22.0, 22.0), hz, -20.0) - ref, WithinAbs(0.0, 0.5));
    }
}

// D-228 replaces "the dials track their dB values". Limit: +-0.3 dB (D-224 level), tighter than the
// +-0.5 dB of the old check.
TEST_CASE("asp_1976_linear: dials follow the D-228 attenuation tables", "[sanity][dials]") {
    constexpr double inputDbu = -70.0; // far below limiting and clipping at full gain
    const double full = gainDb(open(0.0, 0.0), 1000.0, inputDbu);
    INFO("maximum gain " << full << " dB (decided " << kMaximumGainDb << " dB)");
    CHECK_THAT(full, WithinAbs(kMaximumGainDb, 0.3));
    for (const DialPoint &point : kInputDial) {
        INFO("input dial " << point.dial);
        CHECK_THAT(gainDb(open(point.dial, 0.0), 1000.0, inputDbu) - full,
                   WithinAbs(kInputDial[0].attenuationDb - point.attenuationDb, 0.3));
    }
    for (const DialPoint &point : kOutputDial) {
        INFO("output dial " << point.dial);
        CHECK_THAT(gainDb(open(0.0, point.dial), 1000.0, inputDbu) - full,
                   WithinAbs(-point.attenuationDb, 0.3));
    }
}

TEST_CASE("asp_1976_linear: both dials mute fully at 48", "[sanity][dials]") {
    const auto loudest = [](const std::vector<float> &out, std::size_t from) {
        float peak = 0.0f;
        for (std::size_t i = from; i < out.size(); ++i)
            peak = std::max(peak, std::abs(out[i]));
        return peak;
    };
    for (const Settings &s : {open(48.0, 0.0), open(0.0, 48.0)}) {
        INFO("input " << s.inputLevel << ", output " << s.outputLevel);
        const auto device = makeDevice(s, kRate);
        CHECK(loudest(renderTone(*device, kRate, 1000.0, {{peakForDbu(0.0), 0.5}}), 0) == 0.0f);
    }
    // Turned to 48 while audio runs: silent once the glide is over. Limit as in the robustness
    // test (silenceMaxAbs, 1e-6).
    for (const char *id : {"input_level", "output_level"}) {
        INFO(id << " moved to 48");
        const auto device = makeDevice(open(22.0, 22.0), kRate);
        renderTone(*device, kRate, 1000.0, {{peakForDbu(0.0), 0.5}});
        device->setParameter(id, 48.0);
        const auto out = renderTone(*device, kRate, 1000.0, {{peakForDbu(0.0), 1.5}});
        CHECK(loudest(out, samplesFor(kRate, 1.0)) <= 1.0e-6f);
    }
}

TEST_CASE("asp_1976_linear: level controls glide instead of jumping", "[sanity]") {
    constexpr std::size_t change = 24120; // tone at its peak (100 Hz)
    constexpr std::size_t block = 120;
    for (const char *id : {"input_level", "output_level"}) {
        INFO(id);
        const auto device = makeDevice(open(22.0, 22.0), kRate);
        std::vector<float> out = analog_test::sine(kRate, 48000, 100.0, peakForDbu(0.0));
        for (std::size_t done = 0; done < out.size(); done += block) {
            if (done == change)
                device->setParameter(id, 10.0);
            float *channel = out.data() + done;
            device->process(&channel, 1, static_cast<int>(block));
        }
        double jump = 0.0, settled = 0.0;
        for (std::size_t i = change - block; i < 30000; ++i)
            jump = std::max(jump, static_cast<double>(std::abs(out[i] - out[i - 1])));
        for (std::size_t i = 42000; i < 48000; ++i)
            settled = std::max(settled, static_cast<double>(std::abs(out[i] - out[i - 1])));
        CHECK(jump <= 1.2 * settled);
    }
}
