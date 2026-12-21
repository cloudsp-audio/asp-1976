#pragma once

#include "EarlyLoadingCover.h"
#include "LimiterAbAdapter.h"
#include "LimiterFaceplate.h"
#include "LoadingPlaceholder.h"
#include "ui/hostmenu/HostParameterMenu.h"
#include "ui/topbar/OversamplingDiagnostics.h"
#include "ui/topbar/TopBar.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>
#include <memory>

namespace analog::limiter {

// A holder passed in by the plugin keeps these until the instance is destroyed, so a reopened
// editor reuses the parsed artwork and fonts. Never a static: images must die before JUCE shuts down.
struct LimiterEditorResources {
    juce::SharedResourcePointer<LimiterArt> art;
    juce::SharedResourcePointer<topbar::TopBarFonts> fonts;
};

// The plugin window: the shared top bar above the hardware front, scaled as one. The size comes
// from the UI scale setting; the window itself cannot be dragged.
class LimiterEditor final : public juce::AudioProcessorEditor, private juce::Timer {
  public:
    // diagnostics may be empty; the menu then shows defaults. presets may be null; the preset bar
    // is then left out. abCompare may be null; the bar then shows A selected and B does nothing.
    LimiterEditor(juce::AudioProcessor &processor, juce::AudioProcessorValueTreeState &state,
                  MeterSource meterSource, OversamplingDiagnosticsProvider diagnostics = {},
                  presets::PresetManager *presets = nullptr,
                  abcompare::AbCompare *abCompare = nullptr,
                  std::unique_ptr<LimiterEditorResources> *resourceHolder = nullptr);
    ~LimiterEditor() override;

    void setUiScalePercent(int percent);
    int getUiScalePercent() const { return uiScalePercent_; }

    // On = the platform's default renderer, off = the software renderer.
    void setGpuAcceleration(bool enabled);
    bool getGpuAcceleration() const { return gpuAcceleration_; }

    void setAnimations(bool on);

    // Assigned by the plugin; the hamburger item does nothing while empty.
    std::function<void()> onSaveStartupDefaults;

    // Builds the UI at once and drops the loading cover; for offline snapshots.
    void finishLoading();

    void paint(juce::Graphics &graphics) override;

  private:
    void buildContent();
    void resized() override;
    void paintOverChildren(juce::Graphics &graphics) override;
    topbar::TopBarConfig makeBarConfig();
    void visibilityChanged() override { updateTimer(); }
    void parentHierarchyChanged() override;
    bool wantsLayerBackedView() const override;
    void askHostToFitEditor();
    void updateTimer();
    void timerCallback() override;
    void applyUiScale();
    void applyRenderingEngine();
    bool renderingEngineChoiceAvailable() const;
    bool storedAnimations() const;
    void applyAnimations(bool on);

    juce::AudioProcessorValueTreeState &state_;
    OversamplingDiagnosticsProvider diagnostics_;
    presets::PresetManager *presets_;
    int uiScalePercent_;
    bool gpuAcceleration_;
    bool animations_ = true;
    int barTicks_ = 0;
    juce::ComponentPeer *enginePeer_ = nullptr;
    int defaultEngineIndex_ = -1;
    std::unique_ptr<LimiterEditorResources> ownedResources_;
    std::unique_ptr<LimiterEditorResources> *resources_;
    MeterSource meterSource_;
    juce::Component content_;
    std::unique_ptr<LimiterFaceplate> faceplate_;
    std::unique_ptr<LimiterAbAdapter> abAdapter_;
    std::unique_ptr<topbar::TopBar> topBar_;
    hostmenu::HostParameterMenu hostMenu_;
    std::unique_ptr<EarlyLoadingCover> earlyCover_;
    std::unique_ptr<LoadingPlaceholder> placeholder_;
};

} // namespace analog::limiter
