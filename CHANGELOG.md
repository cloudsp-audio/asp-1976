# Changelog

All notable changes to this project are listed here. Versions follow
[Semantic Versioning](https://semver.org/).

## [1.0.1] - 2027-01-01

- Same sound and controls as 1.0.0.
- The manual and the install text now explain how to see the factory presets in FL Studio's own
  preset menu: load the VST3 version, because FL Studio does not read presets from CLAP plugins.

## [1.0.0] - 2026-12-21

First public version.

- FET limiting amplifier model: INPUT, OUTPUT, ATTACK and RELEASE knobs and ratio buttons 4, 8,
  12 and 20, which can also be pressed all together or not at all.
- VU meter that shows gain reduction or output level; OFF is the bypass.
- Attack Off and Stereo Link in the menu of the ATTACK knob. Stereo link is on by default.
- Input and output trims with Link, dry/wet mix, A/B compare.
- The Default preset and the start values are gentle: about 0 dB level change and 1 to 2 dB of
  gain reduction on peaks.
- 40 factory presets in 8 folders, plus Default.
- Oversampling 1x, 2x or 4x, linear-phase by default or zero-latency, with separate settings for
  playback and rendering.
- PDF manual with graphs and a preset table.
- VST3 and CLAP on Windows, macOS and Linux.
- The oversampling menu shows the plugin's real latency, and the same number goes to the host.
- VST3 and CLAP only. No standalone app is shipped.
