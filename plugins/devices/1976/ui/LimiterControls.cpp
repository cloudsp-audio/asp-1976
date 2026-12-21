#include "LimiterControls.h"

#include "ui/topbar/ValueEntry.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace analog::limiter {

namespace {

constexpr int dragStartPixels = 5;
constexpr float wheelStepFraction = 0.01f;

constexpr int columnHalfWidth = 22;
constexpr int columnMargin = 34;
constexpr float keyHitHalfWidth = 12.5f;
constexpr float keyHitHalfHeight = 23.25f;

constexpr int ratioAll = 4;
constexpr int ratioNone = 5;
constexpr int ratioTopRow = 3; // ratio 20
constexpr int meterOffRow = 3;

int wheelDirection(const juce::MouseWheelDetails &wheel) {
    if (wheel.deltaY == 0.0f)
        return 0;
    return (wheel.deltaY > 0.0f) != wheel.isReversed ? 1 : -1;
}

juce::Rectangle<int> columnBounds(float centreX, const std::array<float, ButtonColumn::rows> &ys) {
    const int top = juce::roundToInt(ys.front()) - columnMargin;
    const int bottom = juce::roundToInt(ys.back()) + columnMargin;
    return {juce::roundToInt(centreX) - columnHalfWidth, top, 2 * columnHalfWidth, bottom - top};
}

} // namespace

PanelControl::PanelControl(const LimiterArt &art, juce::Rectangle<int> bounds,
                           ReadoutCallback readout)
    : art_(art), readout_(std::move(readout)) {
    setBounds(bounds);
}

void PanelControl::refreshReadout() {
    if (pressed_ || isMouseOver())
        showReadout();
}

void PanelControl::hideReadoutUnlessInUse() {
    if (!pressed_ && !isMouseOver())
        readout_(*this, {});
}

DialKnob::DialKnob(const LimiterArt &art, juce::Point<int> centre, int hitDiameter,
                   ReadoutCallback readout, TypeInCallback typeIn,
                   juce::RangedAudioParameter &parameter, Look look)
    : PanelControl(art,
                   juce::Rectangle<int>(LimiterArt::partSize, LimiterArt::partSize)
                       .withCentre(centre),
                   std::move(readout)),
      typeIn_(std::move(typeIn)), look_(look), hitDiameter_(hitDiameter),
      motion_(*this, parameter.convertFrom0to1(parameter.getValue())),
      link_(parameter, [this] { valueChanged(); }) {}

// The editor can close in the middle of a drag; the host must still see the gesture end.
DialKnob::~DialKnob() {
    if (dragging_)
        link_.endGesture();
}

bool DialKnob::hitTest(int x, int y) {
    const float half = LimiterArt::partSize / 2.0f;
    return std::hypot(static_cast<float>(x) - half, static_cast<float>(y) - half) <=
           static_cast<float>(hitDiameter_) / 2.0f;
}

// Jumps that do not come from the hand (automation, a reset) are drawn as a short glide.
void DialKnob::valueChanged() {
    const bool byHand = (dragging_ && !gesture_->holdsDefault()) || wheeling_;
    motion_.followContinuous(link_.value(), range(), byHand);
    repaint();
    refreshReadout();
}

juce::String DialKnob::readoutText() const { return topbar::displayText(link_.parameter()); }

void DialKnob::paint(juce::Graphics &graphics) {
    const auto shown = static_cast<float>(motion_.drawn(link_.value()));
    const float half = LimiterArt::partSize / 2.0f;
    art_.drawPart(graphics, look_.part, {half, half},
                  look_.minimumDegrees + (shown - link_.minimum()) / range() *
                                             (look_.maximumDegrees - look_.minimumDegrees));
}

void DialKnob::mouseDown(const juce::MouseEvent &event) {
    if (event.mods.isPopupMenu()) {
        if (onPanelMenu)
            onPanelMenu();
        return;
    }
    if (event.getNumberOfClicks() > 1) {
        typeIn_(*this);
        return;
    }
    pressed_ = true;
    gesture_.emplace(topbar::KnobGesture::Config{link_.minimum(), link_.maximum(),
                                                 mirrored(link_.defaultValue()),
                                                 look_.shiftStep},
                     event.mods);
}

void DialKnob::mouseDrag(const juce::MouseEvent &event) {
    if (!gesture_)
        return;
    const auto modifiers = topbar::KnobGesture::liveModifiers();
    if (!dragging_) {
        if (event.getDistanceFromDragStart() < dragStartPixels)
            return;
        dragging_ = true;
        link_.beginGesture();
        gesture_->begin(mirrored(link_.value()), static_cast<float>(event.getMouseDownY()),
                        modifiers);
    }
    link_.setDuringGesture(
        mirrored(static_cast<float>(gesture_->drag(event.position.y, modifiers))));
}

void DialKnob::modifierKeysChanged(const juce::ModifierKeys &modifiers) {
    if (dragging_)
        link_.setDuringGesture(mirrored(static_cast<float>(gesture_->refresh(modifiers))));
}

void DialKnob::mouseUp(const juce::MouseEvent &event) {
    if (dragging_)
        link_.endGesture();
    else if (gesture_ && gesture_->isResetClick(event.mods))
        link_.setAsCompleteGesture(link_.defaultValue());
    dragging_ = false;
    pressed_ = false;
    gesture_.reset();
    hideReadoutUnlessInUse();
}

void DialKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel) {
    const int direction = wheelDirection(wheel) * (turnsAgainstValue() ? -1 : 1);
    if (direction == 0 || dragging_)
        return;
    const juce::ScopedValueSetter<bool> byWheel(wheeling_, true);
    link_.setAsCompleteGesture(
        std::clamp(link_.value() + static_cast<float>(direction) * range() * wheelStepFraction,
                   link_.minimum(), link_.maximum()));
}

ButtonColumn::ButtonColumn(const LimiterArt &art, float centreX, std::array<float, rows> centreYs,
                           ReadoutCallback readout, juce::RangedAudioParameter &parameter,
                           Kind kind, juce::RangedAudioParameter *bypass)
    : PanelControl(art, columnBounds(centreX, centreYs), std::move(readout)), centreX_(centreX),
      centreYs_(centreYs), kind_(kind), link_(parameter, [this] { repaint(); }) {
    if (bypass != nullptr)
        bypassLink_.emplace(*bypass, [this] { repaint(); });
}

juce::Point<float> ButtonColumn::centreOf(int row) const {
    return juce::Point<float>(centreX_, centreYs_[static_cast<std::size_t>(row)]) -
           getPosition().toFloat();
}

bool ButtonColumn::isPressed(int row) const {
    if (kind_ == Kind::Meter)
        return isBypassed() ? row == meterOffRow : row == value();
    return value() == ratioAll || value() == ratioTopRow - row;
}

std::optional<int> ButtonColumn::rowAt(juce::Point<int> position) const {
    for (int row = 0; row < rows; ++row) {
        const auto fromCentre = position.toFloat() - centreOf(row);
        if (std::abs(fromCentre.x) <= keyHitHalfWidth && std::abs(fromCentre.y) <= keyHitHalfHeight)
            return row;
    }
    return std::nullopt;
}

void ButtonColumn::paint(juce::Graphics &graphics) {
    for (int row = 0; row < rows; ++row)
        art_.drawPart(graphics,
                      isPressed(row) ? LimiterArt::Part::ButtonPressed
                                     : LimiterArt::Part::ButtonUnpressed,
                      centreOf(row), 0.0f);
}

void ButtonColumn::mouseDown(const juce::MouseEvent &event) {
    const auto row = rowAt(event.getPosition());
    if (event.mods.isPopupMenu() || !row)
        return;
    if (kind_ == Kind::Meter) {
        chooseMeterRow(*row);
        return;
    }
    int chosen = ratioTopRow - *row;
    if (event.mods.isShiftDown())
        chosen = ratioAll;
    else if (chosen == value())
        chosen = ratioNone;
    if (chosen != value())
        link_.setAsCompleteGesture(static_cast<float>(chosen));
}

void ButtonColumn::chooseMeterRow(int row) {
    if (row == meterOffRow) {
        if (!isBypassed())
            bypassLink_->setAsCompleteGesture(1.0f);
        return;
    }
    if (row != value())
        link_.setAsCompleteGesture(static_cast<float>(row));
    if (isBypassed())
        bypassLink_->setAsCompleteGesture(0.0f);
}

} // namespace analog::limiter
