#pragma once

// Drives the spec V1 FET limiter with steady and stepped tones and reads levels back.
// Gain reduction = input level x small-signal gain at ratio none, over the output level at the
// setting under test. The ratio-none gain is measured at a low level because a loud ratio-none
// render clips at the S3 preamp and would understate the reduction.
#include "common/SpectrumAnalysis.h"
#include "devices/1976/FetLimiter.h"
#include "signals/TestSignals.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <vector>

namespace limiter_meter {

using analog::asp_1976::FetLimiter;
using analog::asp_1976::LimiterConfig;
using analog_test::dbToGain;
using analog_test::gainToDb;
using analog_test::samplesFor;

// Plan "Points settled" 1: a full-scale sine is +22 dBu rms, so 1.0 = 13.8 V.
inline constexpr double kFullScaleVolts = 13.8;
inline constexpr double kRatioNone = 5.0;

inline double peakForDbu(double dbu) {
    return 0.7746 * std::numbers::sqrt2 * dbToGain(dbu) / kFullScaleVolts;
}
inline double dbuForPeak(double peak) { return gainToDb(peak / peakForDbu(0.0)); }

struct Settings {
    double inputLevel = 22.0;
    double outputLevel = 22.0;
    double attack = 4.0;
    double release = 4.0;
    double ratio = 0.0; // 0..5 = 4, 8, 12, 20, all, none
    double attackOff = 0.0;
    double stereoLink = 0.0;
};

inline std::unique_ptr<FetLimiter> makeDevice(const Settings &s, double rate, int channels = 1,
                                              LimiterConfig config = {}) {
    auto device = std::make_unique<FetLimiter>(config);
    device->setParameter("input_level", s.inputLevel);
    device->setParameter("output_level", s.outputLevel);
    device->setParameter("attack_time", s.attack);
    device->setParameter("release_time", s.release);
    device->setParameter("ratio_mode", s.ratio);
    device->setParameter("attack_off", s.attackOff);
    device->setParameter("stereo_link", s.stereoLink);
    device->prepare(rate, 512, channels);
    return device;
}

// D-228 dial tables, dB of attenuation at each dial position: the lab's dial_attenuation_db.json,
// copied here and not read from the core. Position 48 is a full mute.
struct DialPoint {
    double dial;
    double attenuationDb;
};
using DialTable = std::array<DialPoint, 18>;
inline constexpr DialTable kInputDial{{{0.0, 11.189},
                                       {3.0, 11.219},
                                       {6.0, 11.279},
                                       {9.0, 11.609},
                                       {12.0, 15.739},
                                       {15.0, 17.619},
                                       {18.0, 19.209},
                                       {21.0, 20.709},
                                       {22.0, 22.0},
                                       {24.0, 24.579},
                                       {27.0, 28.349},
                                       {30.0, 34.399},
                                       {33.0, 36.709},
                                       {36.0, 38.769},
                                       {39.0, 46.389},
                                       {42.0, 49.109},
                                       {45.0, 51.539},
                                       {47.0, 52.606}}};
inline constexpr DialTable kOutputDial{{{0.0, 0.0},
                                        {3.0, 0.15},
                                        {6.0, 1.53},
                                        {9.0, 3.5},
                                        {12.0, 6.06},
                                        {15.0, 9.24},
                                        {18.0, 12.9},
                                        {21.0, 16.86},
                                        {22.0, 18.511},
                                        {24.0, 21.81},
                                        {27.0, 27.2},
                                        {30.0, 33.17},
                                        {33.0, 39.92},
                                        {36.0, 47.99},
                                        {39.0, 56.78},
                                        {42.0, 66.07},
                                        {45.0, 91.94},
                                        {47.0, 97.309}}};

// Dial position that gives this attenuation, so a test can ask for an electrical level.
inline double dialForAttenuation(const DialTable &table, double attenuationDb) {
    std::size_t i = 1;
    while (i + 1 < table.size() && table[i].attenuationDb < attenuationDb)
        ++i;
    const DialPoint &a = table[i - 1], &b = table[i];
    return a.dial + (b.dial - a.dial) * (attenuationDb - a.attenuationDb) /
                        (b.attenuationDb - a.attenuationDb);
}
// Output dial that gives the whole-unit gain of a plain-dB dial on a 45 dB unit (plan "Points
// settled" 3). The maximum gain is 44.2 dB with 11.189 dB lost in the input dial, as measured on
// the reference plugin.
inline constexpr double kMaximumGainDb = 44.2;
inline double outputDialForGain(double plainDb) {
    return dialForAttenuation(kOutputDial,
                              plainDb + kMaximumGainDb + kInputDial[0].attenuationDb - 45.0);
}

struct Section {
    double peak;
    double seconds;
};

// One phase-continuous tone through all sections (a level-step / burst signal).
inline std::vector<float> toneSections(double rate, double hz,
                                       const std::vector<Section> &sections) {
    const double step = 2.0 * std::numbers::pi * hz / rate;
    std::vector<float> samples;
    for (const Section &section : sections) {
        const std::size_t end = samples.size() + samplesFor(rate, section.seconds);
        while (samples.size() < end)
            samples.push_back(static_cast<float>(
                section.peak * std::sin(step * static_cast<double>(samples.size()))));
    }
    return samples;
}

inline void runMono(FetLimiter &device, std::vector<float> &samples, std::size_t block = 512) {
    for (std::size_t done = 0; done < samples.size(); done += block) {
        float *channel = samples.data() + done;
        device.process(&channel, 1, static_cast<int>(std::min(block, samples.size() - done)));
    }
}

inline std::vector<float> renderTone(FetLimiter &device, double rate, double hz,
                                     const std::vector<Section> &sections) {
    std::vector<float> samples = toneSections(rate, hz, sections);
    runMono(device, samples);
    return samples;
}

inline double tonePeak(const std::vector<float> &samples, std::size_t end, double seconds,
                       double hz, double rate) {
    const std::size_t count = samplesFor(rate, seconds);
    return analog_test::fitSine(samples.data(), end - count, count, hz / rate).amplitude;
}

inline double settledOutputPeak(const Settings &s, double rate, double hz, double inputPeak,
                                double seconds = 3.0, LimiterConfig config = {}) {
    const auto device = makeDevice(s, rate, 1, config);
    const std::vector<float> out = renderTone(*device, rate, hz, {{inputPeak, seconds}});
    return tonePeak(out, out.size(), 0.1, hz, rate);
}

inline constexpr double kSmallSignalDbu = -40.0;

inline double smallSignalGain(Settings s, double rate, double hz, LimiterConfig config = {}) {
    s.ratio = kRatioNone;
    const double peak = peakForDbu(kSmallSignalDbu);
    return settledOutputPeak(s, rate, hz, peak, 1.0, config) / peak;
}

inline double settledReductionDb(const Settings &s, double rate, double hz, double inputPeak,
                                 double seconds = 3.0, LimiterConfig config = {}) {
    const double reduced = settledOutputPeak(s, rate, hz, inputPeak, seconds, config);
    return gainToDb(smallSignalGain(s, rate, hz, config) * inputPeak / reduced);
}

// Gain reduction per window of whole cycles: hz * windowSeconds must be an integer.
inline std::vector<double> reductionEnvelopeDb(const Settings &s, double rate, double hz,
                                               const std::vector<Section> &sections,
                                               double windowSeconds, LimiterConfig config = {}) {
    const auto reducedDevice = makeDevice(s, rate, 1, config);
    const std::vector<float> input = toneSections(rate, hz, sections);
    std::vector<float> reduced = input;
    runMono(*reducedDevice, reduced);
    const double gain = smallSignalGain(s, rate, hz, config);
    const std::size_t window = samplesFor(rate, windowSeconds);
    std::vector<double> envelope;
    for (std::size_t end = window; end <= reduced.size(); end += window)
        envelope.push_back(gainToDb(gain * tonePeak(input, end, windowSeconds, hz, rate) /
                                    tonePeak(reduced, end, windowSeconds, hz, rate)));
    return envelope;
}

// Per-sample gain reduction from the device getter, rendered one sample per block: no window
// floor, so attack times shorter than one carrier cycle resolve (round-2 T03).
inline std::vector<double> sampleReductionDb(const Settings &s, double rate, double hz,
                                             const std::vector<Section> &sections,
                                             LimiterConfig config = {}) {
    const auto device = makeDevice(s, rate, 1, config);
    std::vector<float> samples = toneSections(rate, hz, sections);
    std::vector<double> envelope;
    envelope.reserve(samples.size());
    for (float &sample : samples) {
        float *channel = &sample;
        device->process(&channel, 1, 1);
        envelope.push_back(device->getGainReductionDb());
    }
    return envelope;
}

// Seconds after sample `from` until 63 % of the change towards `target`, linearly interpolated
// between samples.
inline double secondsTo63PercentInterpolated(const std::vector<double> &envelope, std::size_t from,
                                             double target, double rate) {
    const double start = envelope[from];
    const double goal = 0.63 * std::abs(target - start);
    for (std::size_t i = from + 1; i < envelope.size(); ++i) {
        const double done = std::abs(envelope[i] - start);
        if (done >= goal) {
            const double before = std::abs(envelope[i - 1] - start);
            const double fraction = done > before ? (goal - before) / (done - before) : 1.0;
            return (static_cast<double>(i - 1 - from) + fraction) / rate;
        }
    }
    return static_cast<double>(envelope.size() - from) / rate;
}

// Seconds after index `from` until 63 % of the change towards `target` is done.
inline double secondsTo63Percent(const std::vector<double> &envelope, std::size_t from,
                                 double target, double windowSeconds) {
    const double start = envelope[from];
    std::size_t i = from + 1;
    while (i < envelope.size() && std::abs(envelope[i] - start) < 0.63 * std::abs(target - start))
        ++i;
    return static_cast<double>(i - from) * windowSeconds;
}

} // namespace limiter_meter
