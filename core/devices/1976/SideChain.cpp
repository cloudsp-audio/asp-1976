// spec §4 SC1 detector, attack and release; SC3 stereo link.
#include "devices/1976/SideChain.h"

#include <cmath>

namespace analog::asp_1976 {

void SideChain::prepare(double sampleRate) noexcept {
    sampleSeconds_ = 1.0 / sampleRate;
    setControls({});
}

void SideChain::setControls(const Controls &controls) noexcept {
    detectorGain_ = controls.detectorGain;
    const double threshold = controls.thresholdVolts;
    const double cornerVolts = values::detectorCornerFraction * threshold;
    cornerSquared_ = cornerVolts * cornerVolts;
    cornerRestVolts_ = 0.5 * (std::sqrt(threshold * threshold + cornerSquared_) - threshold);
    chargeStep_ = sampleSeconds_ / controls.attackSeconds;
    const double release = sampleSeconds_ / controls.releaseSeconds;
    restThresholdVolts_ = threshold;
    restRelease_ = release;
    restPullVolts_ = release * controls.releasePullVolts;
    releaseStretch_ = controls.releaseStretchPerVolt;
    thresholdDrop_ = controls.thresholdDropPerVolt;
    thresholdDropSquared_ = controls.thresholdDropPerVoltSquared;
    slowActs_ = releaseStretch_ != 0.0 || thresholdDrop_ != 0.0 || thresholdDropSquared_ != 0.0;
    slowShare_ = controls.slowShare;
    slowRiseStep_ = sampleSeconds_ * controls.slowRiseRatePerSecond;
    slowFallStep_ = sampleSeconds_ * controls.slowFallRatePerSecond;
    detectorSaturation_ = controls.detectorSaturationPerVolt;
    deepestControlVolts_ = controls.deepestControlVolts;
}

} // namespace analog::asp_1976
