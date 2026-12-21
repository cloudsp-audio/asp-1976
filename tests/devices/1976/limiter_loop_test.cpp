// SANITY bands for pass 1 (plan task 1976-stage-1-T03): gross-error catchers only, not accuracy
// thresholds. Ratio order, time order and rough sizes only.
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
constexpr double kHz = 1000.0;
constexpr double kRatio4 = 0.0, kRatio8 = 1.0, kRatio12 = 2.0, kRatio20 = 3.0, kRatioAll = 4.0;

// Input in dBu for a given drive above the default settings' small-signal level.
double reduction(const Settings &s, double inputDbu) {
    return settledReductionDb(s, kRate, kHz, peakForDbu(inputDbu));
}

double outputDbu(const Settings &s, double inputDbu) {
    return dbuForPeak(settledOutputPeak(s, kRate, kHz, peakForDbu(inputDbu)));
}

} // namespace

TEST_CASE("asp_1976_loop: no gain reduction at -18 dBFS, 1 kHz, unity defaults", "[sanity]") {
    // The reference plugin reaches 1 dB of reduction at -33.87 dBFS with the input dial at 24
    // (24.579 dB), 4:1. The input dial here moves that point to 2 dB above -18 dBFS (+4 dBu), and
    // the output dial brings the whole unit back to unity.
    const double inputDb = 24.579 + 33.87 - 16.0;
    const Settings s{.inputLevel = dialForAttenuation(kInputDial, inputDb),
                     .outputLevel = outputDialForGain(45.0 - inputDb)};
    const double gain = gainToDb(smallSignalGain(s, kRate, kHz));
    INFO("input dial " << s.inputLevel << ", output dial " << s.outputLevel << ", gain " << gain
                       << " dB");
    CHECK_THAT(gain, WithinAbs(0.0, 3.0));
    CHECK(reduction(s, 4.0) < 0.5);
}

TEST_CASE("asp_1976_loop: gain reduction rises with level", "[sanity]") {
    std::vector<double> byLevel;
    for (double dbu = -10.0; dbu <= 20.0; dbu += 5.0)
        byLevel.push_back(reduction({.inputLevel = 10.0}, dbu));
    for (std::size_t i = 1; i < byLevel.size(); ++i) {
        INFO("step " << i << ": " << byLevel[i - 1] << " -> " << byLevel[i] << " dB");
        CHECK(byLevel[i] >= byLevel[i - 1] - 0.05);
    }
    CHECK(byLevel.back() > 6.0);
}

TEST_CASE("asp_1976_loop: higher ratio gives a flatter curve", "[sanity]") {
    // Output rise over 10 dB of input well above threshold: 4 > 8 > 12 > 20.
    std::vector<double> rise;
    for (const double ratio : {kRatio4, kRatio8, kRatio12, kRatio20}) {
        const Settings s{.inputLevel = 10.0, .ratio = ratio};
        rise.push_back(outputDbu(s, 15.0) - outputDbu(s, 5.0));
        INFO("ratio index " << ratio << " output rise " << rise.back() << " dB");
        CHECK(rise.back() < 10.0);
    }
    for (std::size_t i = 1; i < rise.size(); ++i)
        CHECK(rise[i] < rise[i - 1]);
}

TEST_CASE("asp_1976_loop: ratio none and attack_off 1 give no gain reduction", "[sanity]") {
    const auto device = makeDevice({.inputLevel = 0.0, .ratio = kRatioNone}, kRate);
    renderTone(*device, kRate, kHz, {{peakForDbu(0.0), 1.0}});
    CHECK(device->getGainReductionDb() < 0.05);
    const auto off = makeDevice({.inputLevel = 0.0, .ratio = kRatio20, .attackOff = 1.0}, kRate);
    renderTone(*off, kRate, kHz, {{peakForDbu(0.0), 1.0}});
    CHECK(off->getGainReductionDb() < 0.05);
}

TEST_CASE("asp_1976_loop: output_level leaves gain reduction unchanged", "[sanity]") {
    const double at22 = reduction({.inputLevel = 10.0, .outputLevel = 22.0}, 10.0);
    const double at30 = reduction({.inputLevel = 10.0, .outputLevel = 30.0}, 10.0);
    CHECK(at22 > 3.0);
    CHECK_THAT(at30, WithinAbs(at22, 0.1));
}

TEST_CASE("asp_1976_loop: attack 7 faster than 1, release 7 faster than 1", "[sanity]") {
    // Spec attack range is 20 to 800 us: one-cycle windows of 125 us at 8 kHz resolve the slow end.
    // Step from 10 dB below to 10 dB above the -20 dBu onset (plan anchor at input 10): a larger
    // overdrive reaches 63 % of the dB change within one window at any attack setting.
    constexpr double window = 0.000125;
    constexpr double lead = 1.0;
    const auto times = [&](double dial) {
        const Settings s{.inputLevel = 10.0, .attack = dial, .release = dial};
        const std::vector<double> env = reductionEnvelopeDb(
            s, kRate, 8000.0,
            {{peakForDbu(-30.0), lead}, {peakForDbu(-10.0), 0.5}, {peakForDbu(-30.0), 3.0}},
            window);
        const std::size_t start = static_cast<std::size_t>(lead / window) - 1;
        const std::size_t stop = static_cast<std::size_t>((lead + 0.5) / window) - 1;
        // Round-2 T03: the window reading floors at one window (125 us) for every dial, so attack
        // is read per sample from the GR getter; release keeps the window reading.
        const std::vector<double> perSample = sampleReductionDb(
            s, kRate, 8000.0, {{peakForDbu(-30.0), lead}, {peakForDbu(-10.0), 0.5}});
        const auto stepSample = static_cast<std::size_t>(std::lround(lead * kRate)) - 1;
        const double attack =
            secondsTo63PercentInterpolated(perSample, stepSample, perSample.back(), kRate);
        const double release = secondsTo63Percent(env, stop, env[start], window);
        INFO("dial " << dial << ": attack " << attack << " s, release " << release << " s");
        return std::pair{attack, release};
    };
    const auto [attack1, release1] = times(1.0);
    const auto [attack7, release7] = times(7.0);
    INFO("attack 1/7 " << attack1 << " / " << attack7 << ", release 1/7 " << release1 << " / "
                       << release7);
    CHECK(attack7 < attack1);
    CHECK(release7 < release1);
}

TEST_CASE("asp_1976_loop: all-buttons reduces more than 4:1 at high level", "[sanity]") {
    // The output gain that all-buttons adds is not less reduction, so it is measured far below the
    // threshold and left out.
    const Settings allButtons{.inputLevel = 10.0, .ratio = kRatioAll};
    const double quiet = peakForDbu(kSmallSignalDbu);
    const double modeGainDb = gainToDb(settledOutputPeak(allButtons, kRate, kHz, quiet) /
                                       (smallSignalGain(allButtons, kRate, kHz) * quiet));
    const double all = reduction(allButtons, 15.0) + modeGainDb;
    const double r4 = reduction({.inputLevel = 10.0, .ratio = kRatio4}, 15.0);
    INFO("all " << all << " dB, ratio 4 " << r4 << " dB, all-buttons output gain " << modeGainDb
                << " dB");
    CHECK(all > r4);
}

TEST_CASE("asp_1976_loop: stereo link gives equal gain reduction", "[sanity]") {
    // Left driven hard at 1 kHz, right a quiet 3 kHz tone: linked, both sides lose the same dB.
    const Settings s{.inputLevel = 10.0, .ratio = kRatio4, .stereoLink = 1.0};
    const auto device = makeDevice(s, kRate, 2);
    std::vector<float> l = toneSections(kRate, kHz, {{peakForDbu(15.0), 2.0}});
    std::vector<float> r = toneSections(kRate, 3000.0, {{peakForDbu(-20.0), 2.0}});
    for (std::size_t done = 0; done < l.size(); done += 512) {
        float *channels[] = {l.data() + done, r.data() + done};
        device->process(channels, 2, static_cast<int>(std::min<std::size_t>(512, l.size() - done)));
    }
    const double openL = smallSignalGain(s, kRate, kHz) * peakForDbu(15.0);
    const double openR = smallSignalGain(s, kRate, 3000.0) * peakForDbu(-20.0);
    const double leftDb = gainToDb(openL / tonePeak(l, l.size(), 0.1, kHz, kRate));
    const double rightDb = gainToDb(openR / tonePeak(r, r.size(), 0.1, 3000.0, kRate));
    INFO("left " << leftDb << " dB, right " << rightDb << " dB");
    CHECK(leftDb > 3.0);
    CHECK_THAT(rightDb, WithinAbs(leftDb, 1.0));
}

TEST_CASE("asp_1976_loop: settled, steady and equal at 44.1, 96 and 192 kHz", "[sanity]") {
    for (const double ratio : {kRatio4, kRatio20, kRatioAll}) {
        INFO("ratio index " << ratio);
        const Settings s{.inputLevel = 10.0, .attack = 7.0, .ratio = ratio};
        std::vector<double> reductions;
        for (const double rate : {44100.0, 96000.0, 192000.0}) {
            INFO("rate " << rate);
            reductions.push_back(settledReductionDb(s, rate, kHz, peakForDbu(15.0)));
            const auto device = makeDevice(s, rate);
            const auto out = renderTone(*device, rate, kHz, {{peakForDbu(15.0), 3.0}});
            const double tone = tonePeak(out, out.size(), 0.1, kHz, rate);
            const double mirror = tonePeak(out, out.size(), 0.1, 0.5 * rate - kHz, rate);
            CHECK(mirror <= 0.001 * tone);
        }
        INFO("reduction " << reductions[0] << ", " << reductions[1] << ", " << reductions[2]);
        CHECK_THAT(reductions[0], WithinAbs(reductions[2], 1.0));
        CHECK_THAT(reductions[1], WithinAbs(reductions[2], 1.0));
    }
}
