# ASP 1976

![ASP 1976 plugin window](plugins/devices/1976/manual/images/plugin.png)

**[Download](https://cloudsp.gumroad.com/l/asp-1976)** · VST3 and CLAP · Windows, macOS, Linux

A FET limiting amplifier, as a free audio plugin (VST3 and CLAP).
**Inspired by the UREI 1176.**

- **ASP** stands for **Analog Simulation Project**: a series of plugins by ClouDSP that model
  classic analog studio equipment.
- **1976** is our model of a classic solid-state studio limiter. A transistor (a FET) turns the
  level down. It reacts almost at once, so the limiter can catch the very start of a drum hit or
  a sung word.
- The name is our own. The plugin is an independent model and is not made or endorsed by any
  hardware maker.

## What it does

- INPUT sets how hard the sound is pushed into the compressor, and so how much it compresses.
  OUTPUT sets the final level. There is no threshold knob.
- ATTACK and RELEASE run from 1 (slowest) to 7 (fastest).
- Four ratio buttons: 4, 8, 12 and 20. Press all of them for a much more aggressive sound, or none
  to use the plugin for colour only.
- A VU meter that shows gain reduction or output level.
- Attack Off and Stereo Link, in the menu of the ATTACK knob.
- Input and output trims, dry/wet mix, A/B compare and factory presets.
- Optional oversampling (1x, 2x or 4x), with separate settings for playback and rendering.

## How it was made

- The order of the stages follows the published circuit of this kind of limiter.
- **Published sources first.** We built the hardware spec from what we could find: official
  material from the original makers, plus articles, measurements, recordings and write-ups shared
  by audio engineers and enthusiasts.
- **Then our main software reference.** We fitted the model against UADx 1176 FET Compressor 1.0.8, so expect
  those two to lie close.
- **Then side by side.** We measured it next to UADx 1176 FET Compressor 1.0.8, Relic RF-76 COMP 0.5.5 and
  Analog Obsession FETish 6.0.0.
- We do not claim how close it is to any particular unit. Old units also differ from each other.

## How it measures

We measured ASP 1976 in our own lab at 48 kHz, at the plugin's start values unless a graph says otherwise.

**1. How hard does each ratio button turn down loud sounds?**

![Output level against input level for each ratio button](plugins/devices/1976/manual/images/1-compression-by-ratio.png)

**2. Ratio 4 next to other plugins**

![Ratio 4 compared with three other plugins](plugins/devices/1976/manual/images/2-compression-compared.png)

**3. How fast does it grab a loud hit and let go?**

![Gain reduction over time after one loud hit](plugins/devices/1976/manual/images/3-gain-reduction-over-time.png)

**3b. How fast do they let go after one loud hit?**

![Four plugins after one loud hit](plugins/devices/1976/manual/images/6-gain-reduction-over-time-compared.png)

**4. How much distortion does it add as you hit it harder?**

![Distortion against input level](plugins/devices/1976/manual/images/4-distortion-by-level.png)

**5. Which harmonics does it add?**

![Added harmonics for a bass tone and a mid tone](plugins/devices/1976/manual/images/5-harmonics-compared.png)

How to read these honestly:

- The other plugins in the graphs are UADx 1176 FET Compressor 1.0.8, Relic RF-76 COMP 0.5.5 and Analog Obsession FETish 6.0.0. The graphs show plugins only, so they show how the plugins differ, not which one is closest to any real unit.
- UADx 1176 FET Compressor, Relic RF-76 COMP and Analog Obsession FETish are trademarks of their respective owners. They are named only to say what was measured; their owners have not endorsed or reviewed this plugin.
- At the start values the output never clips, so the distortion graph marks where compression starts and where distortion passes 1 %.

Each graph is explained in the [user manual](plugins/devices/1976/manual/manual.md#10-how-it-measures).

Version: 1.0.1. User manual: [manual.md](plugins/devices/1976/manual/manual.md).

## Formats and platforms

| | Windows 10/11 (x64) | macOS 12+ | Linux (x64) |
|---|---|---|---|
| VST3 | yes | yes | yes |
| CLAP | yes | yes | yes |

## Download

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/asp-1976). It is free: enter 0,
or pay what you like.

The [Releases](https://github.com/cloudsp-audio/asp-1976/releases) page has the list of
changes and the PDF manual for each version.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP 1976.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP 1976.clap"
```

A plugin you build yourself on your own Mac does not need this.

<details>
<summary><b>Build from source</b> (for developers)</summary>

You need:

- CMake 3.25 or newer and Git.
- A C++20 compiler: Visual Studio 2022 or newer (Windows), Xcode 14 or newer (macOS), GCC 11+ or
  Clang 14+ (Linux).
- Python 3 (optional, for `scripts/build.py`).

JUCE is downloaded automatically (version 9.0.5). If you already have JUCE, set the `JUCE_DIR`
environment variable to its folder to skip the download.

The shared code lives in a second repository,
[asp-framework](https://github.com/cloudsp-audio/asp-framework), included here as a git submodule
in `framework/`. Clone with `--recursive` so it comes along. If you cloned without it, run
`git submodule update --init --recursive`.

### Windows

Open "Developer PowerShell for VS" (or any terminal where `cmake` and `git` work), then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-1976.git
cd asp-1976
cmake -B build
cmake --build build --config Release --parallel 4
```

### macOS

```
git clone --recursive https://github.com/cloudsp-audio/asp-1976.git
cd asp-1976
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Linux

Install the packages JUCE needs first (Ubuntu/Debian):

```
sudo apt-get update
sudo apt-get install -y build-essential cmake git libasound2-dev libjack-jackd2-dev \
  libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev \
  libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev \
  libglu1-mesa-dev mesa-common-dev
```

Then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-1976.git
cd asp-1976
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Where the plugins end up

```
build/plugins/devices/1976/1976_plugin_artefacts/Release/VST3/ASP 1976.vst3
build/plugins/devices/1976/1976_plugin_artefacts/Release/CLAP/ASP 1976.clap
```

Copy them into your plugin folder:

| | VST3 | CLAP |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

### Options

| Option | Default | Meaning |
|---|---|---|
| `ASP_BUILD_TESTS` | `OFF` | Also build the device tests (downloads Catch2). Run them with `ctest --test-dir build -C Release`. |
| `JUCE_DIR` | empty | Path to a JUCE checkout. Empty means "download JUCE 9.0.5". |

Or use the script, which runs the same commands: `python scripts/build.py` (add `--tests` for the
tests).

</details>

## Contributing

Issues and pull requests are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) first.
`main` holds the released versions; `develop` holds the next one.

## Licence

GNU Affero General Public License version 3 (AGPL-3.0), see [LICENSE](LICENSE). Third-party code
and its licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Independence and trademarks

ASP 1976 is an independent work by ClouDSP. "Inspired by" means only this: we studied publicly
available information about how the original hardware works, measured the output of existing
software, and wrote our own model.

- It is not made, licensed, sponsored or endorsed by the maker of the original hardware or by any
  other company, and ClouDSP has no connection to them.
- It contains no code, artwork or other material from any hardware or plugin maker. The code, the
  graphics and the name are our own.
- It does not claim to be the original hardware or an official version of it.

UREI and 1176 are trademarks of their owners, named here only to say which hardware inspired this plugin.
VST is a registered trademark of Steinberg Media Technologies GmbH.
