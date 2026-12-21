#pragma once

#include "LimiterArt.h"
#include "ParameterLink.h"
#include "ui/topbar/ControlMotion.h"
#include "ui/topbar/KnobGesture.h"

#include <array>
#include <functional>
#include <optional>

namespace analog::limiter {

// Base of every moving part of the panel. It asks for the value tag while the pointer is over it
// or drags it.
class PanelControl : public juce::Component {
  public:
    // Empty text hides the tag.
    using ReadoutCallback = std::function<void(const PanelControl &, const juce::String &text)>;

    PanelControl(const LimiterArt &art, juce::Rectangle<int> bounds, ReadoutCallback readout);

    // For the host's own right-click menu; null for a control that shows none.
    virtual juce::RangedAudioParameter *hostParameter() const { return nullptr; }
    // How far below the control's centre the value tag sits.
    virtual int readoutDrop() const = 0;

    // Shows the current value if the pointer is over the control or drags it.
    void refreshReadout();

    void mouseEnter(const juce::MouseEvent &) override { showReadout(); }
    void mouseExit(const juce::MouseEvent &) override { hideReadoutUnlessInUse(); }

  protected:
    virtual juce::String readoutText() const = 0;
    void showReadout() { readout_(*this, readoutText()); }
    void hideReadoutUnlessInUse();

    const LimiterArt &art_;
    bool pressed_ = false;

  private:
    ReadoutCallback readout_;
};

// Continuous control. Dragging up turns clockwise, whichever way the value then goes; Ctrl/Cmd is
// fine, Shift snaps to multiples of the knob's step, an Alt-click returns to the default, a
// double-click asks for typing.
class DialKnob final : public PanelControl {
  public:
    using TypeInCallback = std::function<void(DialKnob &)>;

    struct Look {
        LimiterArt::Part part;
        float minimumDegrees; // pointer angle at the parameter's minimum, 0 is straight up
        float maximumDegrees;
        double shiftStep; // in the parameter's units
    };

    DialKnob(const LimiterArt &art, juce::Point<int> centre, int hitDiameter,
             ReadoutCallback readout, TypeInCallback typeIn, juce::RangedAudioParameter &parameter,
             Look look);
    ~DialKnob() override;

    // Set to show a panel menu on right-click; the host's own menu is then left out.
    std::function<void()> onPanelMenu;

    juce::RangedAudioParameter &parameter() const { return link_.parameter(); }
    juce::RangedAudioParameter *hostParameter() const override {
        return onPanelMenu ? nullptr : &link_.parameter();
    }
    int readoutDrop() const override { return hitDiameter_ / 2 + 6; }

    bool hitTest(int x, int y) override;
    void paint(juce::Graphics &graphics) override;
    void mouseDown(const juce::MouseEvent &event) override;
    void mouseDrag(const juce::MouseEvent &event) override;
    void mouseUp(const juce::MouseEvent &event) override;
    void modifierKeysChanged(const juce::ModifierKeys &modifiers) override;
    void mouseWheelMove(const juce::MouseEvent &event,
                        const juce::MouseWheelDetails &wheel) override;

  private:
    juce::String readoutText() const override;
    float range() const { return link_.maximum() - link_.minimum(); }
    bool turnsAgainstValue() const { return look_.maximumDegrees < look_.minimumDegrees; }
    // The gesture counts clockwise as up; on a knob that turns against its value the two differ.
    float mirrored(float value) const {
        return turnsAgainstValue() ? link_.minimum() + link_.maximum() - value : value;
    }
    void valueChanged();

    TypeInCallback typeIn_;
    Look look_;
    int hitDiameter_;
    topbar::ControlMotion motion_;
    ParameterLink link_;
    // Both empty unless the knob is held; dragging_ once the host gesture has begun.
    std::optional<topbar::KnobGesture> gesture_;
    bool dragging_ = false;
    bool wheeling_ = false;
};

// A column of four push buttons on one parameter.
class ButtonColumn final : public PanelControl {
  public:
    static constexpr int rows = 4;

    // Ratio: the parameter counts 4, 8, 12, 20, all, none and the panel reads 20 at the top. A
    // click presses one button, a click on the pressed one releases it, Shift-click presses all.
    // Meter: the parameter counts the top three rows and the bottom row is OFF, the power
    // switch: it sets `bypass`, and a click on any other row clears it. One button is always
    // pressed.
    enum class Kind { Ratio, Meter };

    ButtonColumn(const LimiterArt &art, float centreX, std::array<float, rows> centreYs,
                 ReadoutCallback readout, juce::RangedAudioParameter &parameter, Kind kind,
                 juce::RangedAudioParameter *bypass = nullptr);

    juce::RangedAudioParameter *hostParameter() const override { return &link_.parameter(); }
    int readoutDrop() const override { return getHeight() / 2 - 8; }

    bool hitTest(int x, int y) override { return rowAt({x, y}).has_value(); }
    void paint(juce::Graphics &graphics) override;
    void mouseDown(const juce::MouseEvent &event) override;

  private:
    juce::String readoutText() const override { return {}; }
    int value() const { return juce::roundToInt(link_.value()); }
    bool isBypassed() const { return bypassLink_ && bypassLink_->value() >= 0.5f; }
    bool isPressed(int row) const;
    void chooseMeterRow(int row);
    std::optional<int> rowAt(juce::Point<int> position) const;
    juce::Point<float> centreOf(int row) const;

    float centreX_;
    std::array<float, rows> centreYs_;
    Kind kind_;
    ParameterLink link_;
    std::optional<ParameterLink> bypassLink_;
};

} // namespace analog::limiter
