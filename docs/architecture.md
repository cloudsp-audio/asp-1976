# Architecture

This repository holds one plugin. Everything the ASP plugins share comes from
[asp-framework](https://github.com/cloudsp-audio/asp-framework), a git submodule in `framework/`.

```
core/devices/1976/               the sound model (plain C++20, no JUCE)
plugins/devices/1976/            the plugin a DAW loads
  PluginProcessor.*                wrapper: parameters, state, oversampling, A/B, presets
  ParameterLayout.*                parameter list
  parameters/                      factory preset order
  presets/                         factory presets (embedded in the plugin)
  ui/                              front panel and VU meter
  artwork/                         front panel graphics (SVG)
  manual/                          user manual
tests/                           device tests (optional, ASP_BUILD_TESTS=ON)
framework/                       asp-framework (submodule)
```

## The sound model

`core/devices/1976/` follows the order of the stages in the circuit:

1. `InputStage` - the INPUT control and the input transformer, with a slightly uneven curve.
2. `GainCell` - turns the level down. A fitted law from control voltage to gain, read from a table.
3. `Preamp` (with `ClipCurve`) - fixed gain and the only clipping stage.
4. `LineAmp` - the OUTPUT control, the line amplifier gain and the output transformer.
5. `SideChain` - listens to the preamp output and makes the control voltage for `GainCell`: the
   detector, attack and release, and a slow part that follows longer loud passages. Each ratio has
   its own values; all buttons pressed also has its own times.

`FetLimiter` joins the stages, solves the feedback loop for each sample, links the two channels of
a stereo track and implements the framework's `DeviceProcessor` interface. `LimiterParameters.h`
lists the parameters, `LimiterValues.h` the constants with their origin (from the circuit, assumed
or fitted) and `Tapers.h` the scales of the knobs.

## The plugin

`PluginProcessor` turns the model into a JUCE plugin. The framework adds trims, dry/wet mix,
oversampling (1x, 2x, 4x), A/B compare, presets and the top bar. Parameter IDs and the plugin
identity (codes, bundle and CLAP IDs) never change between versions, so saved sessions keep
working.

## Build

The top-level `CMakeLists.txt` points `ANALOG_FRAMEWORK_DIR` at `framework/`, gets JUCE and
clap-juce-extensions through `framework/cmake/AspDependencies.cmake`, adds the framework's core
library plus this repository's model sources, and then adds `plugins/devices/1976/`.
