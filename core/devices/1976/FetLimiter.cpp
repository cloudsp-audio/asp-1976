// spec §2 signal flow, §3 controls, §4 S1 to S6, SC1, SC2 getters, SC3.
#include "devices/1976/FetLimiter.h"

#include "components/realtime/ScopedDenormalFlush.h"
#include "devices/1976/LimiterValues.h"
#include "devices/1976/Tapers.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace analog::asp_1976 {

namespace {

using math::DoublePair;

constexpr int bothLanes = 3; // math::bitsOf

// +60 dBFS: a broken huge sample would otherwise hold the slow transformer filters for 20 s.
constexpr double inputLimit = 1000.0;
// 16x oversampling at the highest host rate, 768 kHz.
constexpr double highestSampleRate = 12288000.0;
constexpr double silentDbu = -200.0; // meter floor for a silent block
// ln(10^6): time constants to a 120 dB decay ("Points settled" 7).
constexpr double decay120DbInTaus = 13.815510557964274;
constexpr int maxLoopIterations = 12;
constexpr double loopTolerance = 1.0e-9;

// A gain gliding to a muted dial snaps to exact zero below this (-140 dB).
constexpr double muteSnapGain = 1.0e-7;

// A stereo link this close to its switch position jumps there (a step 180 dB below the signal).
constexpr double linkSnap = 1.0e-9;

// Threshold drop per volt this close to its target jumps there.
constexpr double slowLawSnap = 1.0e-3;

double fromDb(double db) noexcept { return std::pow(10.0, db / 20.0); }

// The soft all-buttons loop gets shallower as attack / release grows; this makes up for it, and is
// 1 at marks 4 / 4.
double allButtonsDrive(double attack, double release) noexcept {
    constexpr double q = values::allButtonsDepthCompensation;
    constexpr double atMark4 =
        1.0 + q * values::allButtonsAttackSeconds[3] / values::allButtonsReleaseSeconds[3];
    return (1.0 + q * attack / release) / atMark4;
}

// Plan "Method", loop closure: the new hold voltage V solves V = F(V), with F non-increasing (more
// control, less signal at the tap). Bracket [released, F(released)]; secant (Newton with the slope
// of the last two points) warm-started at the previous hold voltage, bisection when a step leaves
// the bracket, at most maxLoopIterations; the last step is the fallback.
template <typename HoldAfter>
double solveHold(double released, double previous, HoldAfter holdAfter) noexcept {
    double low = released;
    double high = holdAfter(low);
    if (!(high > low))
        return high; // the diode stays off: exact
    double lastX = high;
    double lastResidual = high - holdAfter(high);
    if (lastResidual <= 0.0)
        return high;
    double x = previous > low && previous < high ? previous : 0.5 * (low + high);
    for (int i = 0; i < maxLoopIterations; ++i) {
        const double residual = x - holdAfter(x);
        if (std::abs(residual) <= loopTolerance * (1.0 + std::abs(x)))
            return x;
        (residual < 0.0 ? low : high) = x;
        double next = x - residual * (x - lastX) / (residual - lastResidual);
        if (!(next > low && next < high))
            next = 0.5 * (low + high);
        lastX = x;
        lastResidual = residual;
        x = next;
    }
    return x;
}

// The same solve for two independent nodes, one per lane. A finished lane stays at its solution.
template <typename HoldAfter>
DoublePair solveHoldPair(DoublePair released, DoublePair previous, HoldAfter holdAfter) noexcept {
    const DoublePair half = math::splat(0.5);
    DoublePair low = released;
    DoublePair high = holdAfter(low);
    math::PairMask done = ~(high > low);
    if (math::bitsOf(done) == bothLanes)
        return high;
    DoublePair lastX = high;
    DoublePair lastResidual = high - holdAfter(high);
    done = done | (lastResidual <= math::splat(0.0));
    if (math::bitsOf(done) == bothLanes)
        return high;
    DoublePair x =
        math::select((previous > low) & (previous < high), previous, half * (low + high));
    x = math::select(done, high, x);
    for (int i = 0; i < maxLoopIterations; ++i) {
        const DoublePair residual = x - holdAfter(x);
        done = done | (math::abs(residual) <=
                       math::splat(loopTolerance) * (math::splat(1.0) + math::abs(x)));
        if (math::bitsOf(done) == bothLanes)
            return x;
        const math::PairMask below = residual < math::splat(0.0);
        low = math::select(below, x, low);
        high = math::select(below, high, x);
        DoublePair next = x - residual * (x - lastX) / (residual - lastResidual);
        next = math::select((next > low) & (next < high), next, half * (low + high));
        lastX = x;
        lastResidual = residual;
        x = math::select(done, x, next);
    }
    return x;
}

bool sameValues(DoublePair a, DoublePair b) noexcept {
    return math::bitsOf((a <= b) & (b <= a)) == bothLanes;
}

} // namespace

FetLimiter::FetLimiter(const LimiterConfig &config) : config_(config) {
    if (!(std::isfinite(config.fullScaleVolts) && config.fullScaleVolts > 0.0))
        throw std::invalid_argument("FetLimiter: config value out of range");
    for (std::size_t i = 0; i < parameterCount; ++i)
        targets_[i].store(parameterInfo[i].defaultValue);
    outputLevelDbu_.store(silentDbu);
}

void FetLimiter::prepare(double sampleRate, int maxBlockSize, int numChannels) {
    if (!(sampleRate >= 44100.0 && sampleRate <= highestSampleRate) || maxBlockSize < 1 ||
        numChannels < 1 || numChannels > maxChannels)
        throw std::invalid_argument("FetLimiter: prepare argument out of range");
    sampleRate_ = sampleRate;
    maxBlockSize_ = maxBlockSize;
    numChannels_ = numChannels;
    perFullScaleVolt_ = 1.0 / config_.fullScaleVolts;
    smoothingStep_ = 1.0 - std::exp(-1.0 / (values::controlSmoothingSeconds * sampleRate));
    input_.prepare(sampleRate);
    cell_.prepare();
    preamp_.prepare();
    line_.prepare(sampleRate);
    sideChain_.prepare(sampleRate);
    reset();
}

// stageResetCount_ counts over the instance's life and is not cleared.
void FetLimiter::reset() noexcept {
    state_ = {};
    readTargets();
    controls_ = controlTargets_;
    settled_ = false;
    gainReductionDb_.store(0.0, std::memory_order_relaxed);
    outputLevelDbu_.store(silentDbu, std::memory_order_relaxed);
}

bool FetLimiter::setParameter(std::string_view id, double value) noexcept {
    for (std::size_t i = 0; i < parameterCount; ++i) {
        if (parameterInfo[i].id != id)
            continue;
        if (std::isfinite(value))
            targets_[i].store(
                std::clamp(value, parameterInfo[i].minimum, parameterInfo[i].maximum));
        return true;
    }
    return false;
}

void FetLimiter::readTargets() noexcept {
    Dials dials{};
    for (std::size_t i = 0; i < parameterCount; ++i)
        dials[i] = targets_[i].load();
    if (dials == dials_)
        return;
    dials_ = dials;
    controlTargets_ = controlsFor(dials);
    settled_ = false;
}

// spec §3: dial values to what each control moves.
FetLimiter::Controls FetLimiter::controlsFor(const Dials &dials) noexcept {
    const auto mode = static_cast<std::size_t>(std::lround(dials[ratioMode]));
    const values::RatioValues &ratio = values::ratios[mode];
    const double attackDial = dials[attackTime];
    const double releaseDial = dials[releaseTime];
    double attack = ratio.attackScale * secondsAtDial(values::attackSeconds, attackDial);
    double release = ratio.releaseScale * secondsAtDial(values::releaseSeconds, releaseDial);
    double drive = 1.0;
    double threshold = ratio.thresholdVolts;
    if (mode == values::allButtonsMode) {
        attack = secondsAtDial(values::allButtonsAttackSeconds, attackDial);
        release = secondsAtDial(values::allButtonsReleaseSeconds, releaseDial);
        drive = allButtonsDrive(attack, release);
        threshold *= drive * secondsAtDial(values::allButtonsThresholdScale, attackDial);
    }
    const bool attackIsOff = dials[attackOff] >= 0.5;
    return {panelAttenuationGain(dials[inputLevel], PanelDial::input),
            panelAttenuationGain(dials[outputLevel], PanelDial::output) *
                fromDb(ratio.outputGainDb),
            // No charge while the attack is off, so switching it back on is a normal attack.
            {attackIsOff ? 0.0 : ratio.detectorGain * drive, threshold, attack, release,
             ratio.releasePullVolts, ratio.slowShare, ratio.slowRiseRatePerSecond,
             ratio.slowFallRatePerSecond, ratio.releaseStretchPerVolt, ratio.thresholdDropPerVolt,
             ratio.thresholdDropPerVoltSquared, ratio.detectorSaturationPerVolt,
             GainCell::controlVolts(ratio.deepestReductionDb)},
            attackIsOff ? 0.0 : 1.0,
            dials[stereoLink] >= 0.5 ? 1.0 : 0.0};
}

void FetLimiter::advanceControls(const Controls &targets) noexcept {
    const Controls before = controls_;
    const auto glide = [this](double &value, double target) {
        value += smoothingStep_ * (target - value);
    };
    glide(controls_.padGain, targets.padGain);
    glide(controls_.outputGain, targets.outputGain);
    SideChain::Controls &chain = controls_.sideChain;
    glide(chain.detectorGain, targets.sideChain.detectorGain);
    glide(chain.thresholdVolts, targets.sideChain.thresholdVolts);
    glide(chain.attackSeconds, targets.sideChain.attackSeconds);
    glide(chain.releaseSeconds, targets.sideChain.releaseSeconds);
    glide(chain.releasePullVolts, targets.sideChain.releasePullVolts);
    glide(chain.slowShare, targets.sideChain.slowShare);
    glide(chain.detectorSaturationPerVolt, targets.sideChain.detectorSaturationPerVolt);
    glide(chain.deepestControlVolts, targets.sideChain.deepestControlVolts);
    if (chain.thresholdDropPerVolt != targets.sideChain.thresholdDropPerVolt)
        advanceSlowLaw(targets.sideChain);
    glide(controls_.attackOn, targets.attackOn);
    glide(controls_.stereoLink, targets.stereoLink);
    // The glide alone stalls next to the exact 0 or 1 that solveLoop needs to solve one loop only.
    if (std::abs(targets.stereoLink - controls_.stereoLink) < linkSnap)
        controls_.stereoLink = targets.stereoLink;
    // The glide alone never reaches the mute end's exact zero.
    if (targets.padGain == 0.0 && controls_.padGain < muteSnapGain)
        controls_.padGain = 0.0;
    if (targets.outputGain == 0.0 && controls_.outputGain < muteSnapGain)
        controls_.outputGain = 0.0;
    sideChain_.setControls(controls_.sideChain);
    settled_ = controls_ == before;
}

// Only all buttons differs from the other ratios here, and always in the threshold drop. The slow
// follower keeps its volts over that switch: it follows the hold voltage on both sides, so it is
// already near its new settled value. Emptying it leaves the level too loud for over a second.
void FetLimiter::advanceSlowLaw(const SideChain::Controls &targets) noexcept {
    SideChain::Controls &chain = controls_.sideChain;
    const bool arrived =
        std::abs(targets.thresholdDropPerVolt - chain.thresholdDropPerVolt) < slowLawSnap;
    const double step = arrived ? 1.0 : smoothingStep_;
    const auto glide = [step](double &value, double target) {
        value = step == 1.0 ? target : value + step * (target - value);
    };
    glide(chain.slowRiseRatePerSecond, targets.slowRiseRatePerSecond);
    glide(chain.slowFallRatePerSecond, targets.slowFallRatePerSecond);
    glide(chain.releaseStretchPerVolt, targets.releaseStretchPerVolt);
    glide(chain.thresholdDropPerVolt, targets.thresholdDropPerVolt);
    glide(chain.thresholdDropPerVoltSquared, targets.thresholdDropPerVoltSquared);
}

// S2 then S3: the preamp output is the ladder top the side-chain taps.
FetLimiter::Frame FetLimiter::preampVolts(Frame padded, Frame controlVolts) const noexcept {
    return preamp_.process(padded * cell_.gain(math::splat(controls_.attackOn) * controlVolts));
}

// The same control volts for every lane: one gain serves them all.
FetLimiter::Frame FetLimiter::preampVolts(Frame padded, double controlVolts) const noexcept {
    return preamp_.process(padded * math::splat(cell_.gain(controls_.attackOn * controlVolts)));
}

// SC1 per channel; SC3 runs the shared node beside them and the gain cell sees
// (1 - link) * own + link * shared, so the link switch crossfades. With link at 0 or 1 this is
// exactly the unlinked or linked circuit; one processed channel is never linked.
// A node that no gain cell listens to has no loop to solve: one evaluation is exact.
FetLimiter::Loop FetLimiter::solveLoop(Frame padded, int channels) noexcept {
    const double link = channels == maxChannels ? controls_.stereoLink : 0.0;
    if (link == 1.0)
        return solveLinked(padded);
    const Frame ownPart = math::splat(1.0 - link);
    const Frame linkPart = math::splat(link);
    SideChain::State &own = state_.hold;
    SideChain::State &shared = state_.sharedHold;
    const Frame sharedVolts = linkPart * sideChain_.controlVolts(shared, shared.holdVolts);
    const SideChain::Solve ownSolve = sideChain_.solveFor(own);
    Loop loop{};
    Frame solvedAt = math::splat(0.0); // the hold voltage loop.preamp belongs to
    const auto holdAfter = [&](Frame v) {
        solvedAt = v;
        const Frame control = ownPart * sideChain_.controlVolts(own, v) + sharedVolts;
        loop.preamp = channels == maxChannels ? preampVolts(padded, control)
                                              : preampVolts(padded, math::leftOf(control));
        return sideChain_.holdVoltsAfter(
            ownSolve, sideChain_.rectifiedVolts(ownSolve.thresholdVolts, loop.preamp));
    };
    const Frame hold =
        channels == maxChannels
            ? solveHoldPair(ownSolve.releasedVolts, own.holdVolts, holdAfter)
            : math::splat(
                  solveHold(math::leftOf(ownSolve.releasedVolts), math::leftOf(own.holdVolts),
                            [&](double v) { return math::leftOf(holdAfter(math::splat(v))); }));
    const Frame ownVolts = ownPart * sideChain_.controlVolts(own, hold);
    sideChain_.commit(own, hold);
    loop.control = ownVolts;
    if (link == 0.0 && !sameValues(solvedAt, hold))
        loop.preamp = preampVolts(padded, loop.control);
    if (channels != maxChannels)
        return loop;

    const SideChain::Solve solve = sideChain_.solveFor(shared);
    const auto linkedHold = [&] {
        return sideChain_.linkedHoldVoltsAfter(
            solve, sideChain_.rectifiedVolts(solve.thresholdVolts, loop.preamp));
    };
    if (link == 0.0) {
        sideChain_.commit(shared, math::splat(linkedHold()));
        return loop;
    }
    const double sharedHold =
        solveHold(math::leftOf(solve.releasedVolts), math::leftOf(shared.holdVolts), [&](double v) {
            loop.preamp = preampVolts(
                padded, ownVolts + linkPart * sideChain_.controlVolts(shared, math::splat(v)));
            return linkedHold();
        });
    loop.control = ownVolts + linkPart * sideChain_.controlVolts(shared, math::splat(sharedHold));
    sideChain_.commit(shared, math::splat(sharedHold));
    loop.preamp = preampVolts(padded, loop.control);
    return loop;
}

// Fully linked: both gain cells get the shared node's volts, so one gain serves both lanes. The own
// nodes only listen. Their detectors see the point the shared solve also tries first.
FetLimiter::Loop FetLimiter::solveLinked(Frame padded) noexcept {
    SideChain::State &own = state_.hold;
    SideChain::State &shared = state_.sharedHold;
    const SideChain::Solve ownSolve = sideChain_.solveFor(own);
    const SideChain::Solve solve = sideChain_.solveFor(shared);
    const double previous = math::leftOf(shared.holdVolts);
    const auto preampAt = [&](Frame controlVolts) {
        return preampVolts(padded, math::leftOf(controlVolts));
    };
    const Frame previousPreamp = preampAt(sideChain_.controlVolts(shared, shared.holdVolts));
    const Frame previousSource = sideChain_.rectifiedVolts(ownSolve.thresholdVolts, previousPreamp);
    const bool sameSource = sameValues(ownSolve.thresholdVolts, solve.thresholdVolts);

    Loop loop{};
    double solvedAt = 0.0; // the hold voltage loop.preamp belongs to
    const double hold = solveHold(math::leftOf(solve.releasedVolts), previous, [&](double v) {
        solvedAt = v;
        if (v == previous && sameSource) {
            loop.preamp = previousPreamp;
            return sideChain_.linkedHoldVoltsAfter(solve, previousSource);
        }
        loop.preamp = preampAt(sideChain_.controlVolts(shared, math::splat(v)));
        return sideChain_.linkedHoldVoltsAfter(
            solve, sideChain_.rectifiedVolts(solve.thresholdVolts, loop.preamp));
    });
    loop.control = sideChain_.controlVolts(shared, math::splat(hold));
    if (solvedAt != hold)
        loop.preamp = preampAt(loop.control);
    sideChain_.commit(own, sideChain_.holdVoltsAfter(ownSolve, previousSource));
    sideChain_.commit(shared, math::splat(hold));
    return loop;
}

// A non-finite result resets the channel (and the shared node) and is counted. Returns the gain
// control volts.
FetLimiter::Frame FetLimiter::processFrame(Frame &volts, int channels) noexcept {
    const Frame padded = input_.process(volts, controls_.padGain, state_.input);
    const Loop loop = solveLoop(padded, channels);
    volts = line_.process(loop.preamp, controls_.outputGain, state_.line);
    const Frame largest = math::splat(std::numeric_limits<double>::max());
    const math::PairMask broken =
        ~((math::abs(volts) <= largest) & (math::abs(loop.control) <= largest));
    if (math::bitsOf(broken) != 0) {
        resetLanes(broken);
        volts = math::select(broken, math::splat(0.0), volts);
    }
    return loop.control;
}

void FetLimiter::copyLanes(math::PairMask lanes, const State &from) noexcept {
    const auto copy = [lanes](Frame &to, Frame value) { to = math::select(lanes, value, to); };
    copy(state_.input.highPass, from.input.highPass);
    copy(state_.input.lowPass, from.input.lowPass);
    copy(state_.line.coupling, from.line.coupling);
    copy(state_.line.t2.highPass, from.line.t2.highPass);
    copy(state_.line.t2.lowPass, from.line.t2.lowPass);
    copy(state_.hold.holdVolts, from.hold.holdVolts);
    copy(state_.hold.slowVolts, from.hold.slowVolts);
}

void FetLimiter::resetLanes(math::PairMask broken) noexcept {
    copyLanes(broken, {});
    state_.sharedHold = {};
    const int lanes = math::bitsOf(broken);
    stageResetCount_ += static_cast<std::uint64_t>((lanes & 1) + (lanes >> 1));
}

// SC2 getter: the deeper channel, from the control volts at the end of the block.
void FetLimiter::storeGainReduction(Frame controlVolts, int channels) noexcept {
    const Frame gateVolts = math::splat(controls_.attackOn) * controlVolts;
    double deepest = 0.0;
    for (int c = 0; c < channels; ++c) {
        const double reduction =
            GainCell::reductionDb(c == 0 ? math::leftOf(gateVolts) : math::rightOf(gateVolts));
        if (std::isfinite(reduction))
            deepest = std::max(deepest, reduction);
    }
    gainReductionDb_.store(deepest, std::memory_order_relaxed);
}

void FetLimiter::process(float *const *io, int numChannels, int numSamples) noexcept {
    const analog::realtime::ScopedDenormalFlush denormalGuard;

    if (io == nullptr)
        return;
    const int channels = std::min(numChannels, numChannels_);
    const int samples = std::clamp(numSamples, 0, maxBlockSize_);
    readTargets();
    if (samples == 0)
        return;
    float *const left = channels > 0 ? io[0] : nullptr;
    float *const right = channels == maxChannels ? io[1] : nullptr;
    const auto voltsAt = [this](const float *data, int i) {
        const float input = data != nullptr ? data[i] : 0.0f;
        return std::isfinite(input)
                   ? std::clamp<double>(input, -inputLimit, inputLimit) * config_.fullScaleVolts
                   : 0.0;
    };
    const State atStart = state_;
    Frame sumSquares = math::splat(0.0);
    Frame control = math::splat(0.0);
    State before;
    Frame restingVolts = math::splat(0.0);
    bool resting = false; // silence in, and the last frame changed no state: every next one repeats
    for (int i = 0; i < samples; ++i) {
        Frame volts = math::pairOf(voltsAt(left, i), voltsAt(right, i));
        const bool silent = sameValues(volts, math::splat(0.0));
        if (resting && silent) {
            volts = restingVolts;
        } else {
            const bool mayRest = i == 0 && silent && settled_;
            if (!settled_)
                advanceControls(controlTargets_);
            if (mayRest)
                before = state_;
            control = processFrame(volts, channels);
            resting = mayRest && std::memcmp(&before, &state_, sizeof(State)) == 0;
            restingVolts = volts;
        }
        sumSquares = sumSquares + volts * volts;
        const Frame samplesOut = volts * math::splat(perFullScaleVolt_);
        if (left != nullptr)
            left[i] = static_cast<float>(math::leftOf(samplesOut));
        if (right != nullptr)
            right[i] = static_cast<float>(math::rightOf(samplesOut));
    }
    if (channels != maxChannels)
        copyLanes(math::maskOf(channels > 0 ? 2 : 3), atStart); // unused lanes stand still
    storeGainReduction(control, channels);
    const double loudest = std::max(channels > 0 ? math::leftOf(sumSquares) : 0.0,
                                    channels == maxChannels ? math::rightOf(sumSquares) : 0.0);
    const double rmsVolts = std::sqrt(loudest / samples);
    outputLevelDbu_.store(rmsVolts > 0.0 ? 20.0 * std::log10(rmsVolts / values::dbuReferenceVolts)
                                         : silentDbu,
                          std::memory_order_relaxed);
}

int FetLimiter::getLatencySamples() const noexcept { return 0; }

// Slowest audio-path filter: T1 and T2.
int FetLimiter::getTailSamples() const noexcept {
    const double tau = 1.0 / (2.0 * std::numbers::pi * values::transformerHighPassHz);
    return static_cast<int>(std::ceil(decay120DbInTaus * tau * sampleRate_));
}

// "Points settled" 7: the slowest ratio, its hold node falling by 120 dB at release mark 1 (the
// release pull shortens that, the full slow follower stretches it) and then its slow stage, or the
// audio path if that is longer.
int FetLimiter::getSettleSamples() const noexcept {
    double seconds = 0.0;
    for (std::size_t mode = 0; mode < values::ratios.size(); ++mode) {
        const values::RatioValues &ratio = values::ratios[mode];
        const double slowestRelease = mode == values::allButtonsMode
                                          ? values::allButtonsReleaseSeconds.front()
                                          : ratio.releaseScale * values::releaseSeconds.front();
        const double deepest = GainCell::controlVolts(ratio.deepestReductionDb);
        const double fall = std::log((deepest + ratio.releasePullVolts) /
                                     (1.0e-6 * deepest + ratio.releasePullVolts));
        const double release = slowestRelease * (1.0 + ratio.releaseStretchPerVolt * deepest);
        seconds =
            std::max(seconds, release * fall + decay120DbInTaus / ratio.slowFallRatePerSecond);
    }
    return std::max(getTailSamples(), static_cast<int>(std::ceil(seconds * sampleRate_)));
}

// spec S1 and S6: the T1 and T2 low-passes. Each bilinear one-pole delays low frequencies by
// 1 / (2 tan(pi fc / fs)) samples, so the pair adds up to 1 / tan(pi fc / fs).
double FetLimiter::getFilterDelaySamples() const noexcept {
    if (!TransformerCorners::lowPassRunsAt(sampleRate_))
        return 0.0;
    return 1.0 / std::tan(std::numbers::pi * values::transformerLowPassHz / sampleRate_);
}

std::uint64_t FetLimiter::getStageResetCount() const noexcept { return stageResetCount_; }

double FetLimiter::getGainReductionDb() const noexcept {
    return gainReductionDb_.load(std::memory_order_relaxed);
}

double FetLimiter::getOutputLevelDbu() const noexcept {
    return outputLevelDbu_.load(std::memory_order_relaxed);
}

} // namespace analog::asp_1976
