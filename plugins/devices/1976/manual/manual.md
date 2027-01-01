# ASP 1976 User Manual

![The ASP 1976 window](images/plugin.png)

ASP 1976 is a free compressor plugin by ClouDSP. It is a model of a classic solid-state FET
limiting amplifier: very fast, punchy, and able to go from light peak control to complete
destruction.

**Inspired by the UREI 1176.**

This manual explains every control, gives you some starting points, and answers common questions.
You do not need to know the original hardware to use it.

> **Three things to know first**
>
> 1. There is no threshold knob. **INPUT** sets how much it compresses.
> 2. **ATTACK** and **RELEASE** run backwards: **7 is the fastest**, 1 is the slowest.
> 3. **Shift + click** any ratio button to press all four at once.

## Contents

1. [What it is](#1-what-it-is)
2. [Installing](#2-installing)
3. [Quick start](#3-quick-start)
4. [The front panel](#4-the-front-panel)
5. [The special trick: all buttons in](#5-the-special-trick-all-buttons-in)
6. [The top bar](#6-the-top-bar)
7. [Presets](#7-presets)
8. [Mouse and keyboard](#8-mouse-and-keyboard)
9. [Starting points](#9-starting-points)
10. [How it measures](#10-how-it-measures)
11. [Troubleshooting and questions](#11-troubleshooting-and-questions)
12. [Licence and independence](#12-licence-and-independence)

---

## 1. What it is

A *compressor* turns loud parts down, so the level of a track becomes more even. A *limiter* does
the same more firmly, to hold back peaks. ASP 1976 can do both.

The original uses a transistor called a *FET* to turn the level down. A FET reacts almost at once,
so this kind of compressor can catch the very start of a drum hit or a sung word. That speed is
the reason for its punchy, forward sound.

### The original unit and how it is used

The unit that inspired this plugin is a studio compressor from the late 1960s. It is a
*limiting amplifier*: a small box with a few knobs and four push-buttons, built with transistors
instead of tubes. It is famous on drums, vocals, bass and guitars. Engineers use it in three ways:

- **To catch peaks.** A fast attack and a high ratio stop the loudest hits from jumping out.
- **To make things sit forward.** A vocal or guitar that is compressed a little (3 to 6 dB) feels
  closer and steadier in the mix.
- **To crush on purpose.** Pressing all four ratio buttons at once gives a dense, loud, aggressive
  sound. It is often blended under the clean sound (see Mix below).

ASP 1976 is our own software model of this kind of unit. It is not made by, or approved by, any
hardware maker.

What you get:

- **INPUT and OUTPUT**: INPUT sets how hard you push into the compressor, OUTPUT sets the final
  level.
- **ATTACK and RELEASE** knobs, from fast to very fast attack, and from short to long release.
- **Four ratio buttons**: 4, 8, 12 and 20. You can also press all of them, or none.
- A VU meter that shows gain reduction or output level.
- Stereo Link, which you can switch off.
- Input and output trims, a dry/wet Mix, A/B compare and presets.
- Optional oversampling (up to 4x), with separate settings for playback and for rendering.

### Our extra features (the top bar)

The strip above the panel holds tools the original did not have. Each is explained in
[The top bar](#6-the-top-bar).

| Feature | In one line |
|---|---|
| **Presets** | 41 factory settings, sorted by instrument, plus your own. Load, save and browse them. |
| **A / B** | Two slots, to compare two settings at once. |
| **In and Out trims** | Set the level into and out of the plugin, -24 to +24 dB each. |
| **Link** | Moves In and Out in opposite directions, so the loudness stays about the same. |
| **Mix** | Blends the clean and processed sound, 0 to 100 %, for parallel compression. |
| **Power (bypass)** | Switches the plugin off and on without clicks. |
| **Oversampling** | Runs the plugin at 2x or 4x for cleaner highs, at the cost of CPU. |
| **Menu** | Window size, graphics options, preset folder, help and About. |

Formats: VST3 and CLAP, for Windows, macOS and Linux. The plugin works on mono and stereo tracks.

---

## 2. Installing

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/asp-1976). It is free: enter 0,
or pay what you like. Then copy the plugin file into your plugin folder:

| System | VST3 folder | CLAP folder |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

The files are called `ASP 1976.vst3` and `ASP 1976.clap`. Start your DAW and let it scan for new
plugins. The plugin is listed under **ClouDSP**, usually in the effects or dynamics group.

On Windows, the folders are inside `Program Files`, so copying into them needs administrator
rights.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP 1976.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP 1976.clap"
```

A plugin you build yourself on your own Mac does not need this.

### Files the plugin makes

| What | Where |
|---|---|
| Your presets | `Documents/ClouDSP/ASP 1976/Presets` |
| Settings shared by all ClouDSP plugins | Windows: `%APPDATA%\ClouDSP\settings.json`<br>macOS: `~/Library/Application Support/ClouDSP/settings.json`<br>Linux: `~/.config/ClouDSP/settings.json` |

### Uninstalling

1. Close your DAW.
2. Delete the plugin files from the folders above.
3. If you also want to remove your presets and settings, delete the `ClouDSP` folders in
   Documents and in the settings location above. Copy your presets somewhere safe first.

---

## 3. Quick start

1. Put **ASP 1976** on a track or bus.
2. Pick a preset from the preset bar at the top (see [Presets](#7-presets)), or start from
   **Default**: ratio 4, ATTACK 3, RELEASE 4.
3. Check that the meter button **GR** is pressed. The needle now shows gain reduction.
4. Play the loudest part of the track. Turn **INPUT** clockwise for more compression, or
   anticlockwise for less. For a first try, aim for about 3 to 6 dB on the loud parts.
5. INPUT also changes the loudness. Turn **OUTPUT** until the track is as loud as it was before.
6. Set **ATTACK** and **RELEASE** by ear. Remember: 7 is the fastest.
7. Click the power icon in the top bar to hear the track without the plugin, and again to bring it
   back. Compare at equal loudness: louder almost always sounds "better".
8. Save your sound with **Save…** in the preset menu.

**Default barely compresses.** On pink noise it takes off only about 0.05 dB at the peaks. Turn
INPUT up and it compresses.

---

## 4. The front panel

![The front panel, numbered](images/overview-numbered.png)

| # | Control | What it does | Range |
|---|---|---|---|
| 1 | **INPUT** | Sets the level going into the compressor, and so how much it compresses. Clockwise is more. | -inf to 0 dB |
| 2 | **OUTPUT** | Sets the final level. It does not change the compression. Clockwise is louder. | -inf to 0 dB |
| 3 | **ATTACK** | How fast the level is turned down. Right-click it for two extra settings. | 1 (slowest) to 7 (fastest) |
| 4 | **RELEASE** | How fast the level comes back. | 1 (slowest) to 7 (fastest) |
| 5 | **Ratio buttons** | How firmly loud parts are held. | 20, 12, 8, 4, all, or none |
| 6 | **VU meter** | Shows gain reduction or output level. The lamp is lit while the plugin is on. | |
| 7 | **Meter buttons** | Choose what the meter shows. OFF bypasses the plugin. | GR, +8, +4, OFF |
| 8 | **Attack Off** (right-click ATTACK) | Stops the compression. The sound still goes through the amplifiers. | ticked or not |
| 9 | **Stereo Link** (right-click ATTACK) | Both sides are turned down together, so the stereo image stays still. | ticked or not |

**Starting values:** INPUT at position 46.4 (the value shows -56.8 dB), OUTPUT at position 8.3,
ATTACK 3, RELEASE 4, ratio 4, Mix 100%, meter on GR, Attack Off
not ticked, Stereo Link ticked.

**Seeing a value.** Hover the mouse over a knob to see its exact value.

### Input and Output: there is no threshold

![INPUT and OUTPUT](images/section-input-and-output.png)

Many compressors have a *threshold* knob: the level where compression starts. Here that level is
fixed inside the unit. You bring the sound up to it with **INPUT**.

- Turn INPUT **clockwise**: the sound goes in louder, more of it passes the fixed point, and you get
  more compression.
- Turn INPUT **anticlockwise**: less of it passes, and you get less compression.

Then use **OUTPUT** to set the loudness. Think of it as two steps: INPUT for the amount, OUTPUT for
the level.

**Reading the numbers.** The numbers are the marks printed around the knobs, not exact decibels of
gain. 0 is fully clockwise and loudest. Fully anticlockwise (-inf) is silence, on both knobs. The
printed marks go in steps of 6 knob positions up to -36, then the steps double, so a knob position
and the number shown are not the same thing: the start position 46.4 shows -56.8 dB. There is a lot
of gain inside, so 0 is not "no change".

How much INPUT compresses depends on how loud your track is. Music moves all the time, so trust
the meter, not a table.

### Attack and Release: 7 is the fastest

![ATTACK and RELEASE](images/section-attack-and-release.png)

On most compressors a higher number means a longer time. Here it is the other way round:

| Knob | 1 (fully anticlockwise) | 7 (fully clockwise) |
|---|---|---|
| **ATTACK** | slowest | fastest |
| **RELEASE** | slowest | fastest |

**Attack** is very fast over the whole range. Even at 1 it takes only a few thousandths of a
second or less.

- Slower (1 to 3): the very start of each sound slips through. Drums and words keep their punch.
- Faster (5 to 7): the start is caught too. The sound is smoother, flatter and more controlled.

**Release** has a much wider range, from about a tenth of a second to nearly a second.

- Slower (1 to 3): the level stays down between sounds. Calm and steady.
- Faster (5 to 7): the level jumps back at once. Quiet details come up, and the sound feels louder,
  more exciting, and at some point restless. This is called *pumping*.

Release also follows the music: after a long loud part it takes longer to let go than after a short
peak.

Very fast attack and release together can make low notes rough, because the compressor starts to
follow each wave of the sound. If a bass sounds dirty and you do not want that, turn both knobs
anticlockwise a little, RELEASE first.

### Two extra settings: Attack Off and Stereo Link

![The menu of the ATTACK knob](images/attack-menu.png)

**Right-click the ATTACK knob** to open a small menu. A tick means on.

- **Attack Off** stops the compression completely. The sound still goes through INPUT, the
  amplifiers and OUTPUT. It is the same idea as having no ratio button pressed (see below).
- **Stereo Link** is on at the start. Both sides are then turned down by the same amount, so the
  stereo image stays still. Switch it off to let left and right compress on their own. That can
  sound wider, but a loud sound on one side can then make the image move. It does nothing on mono
  tracks.

### The ratio buttons

![The ratio buttons](images/section-ratio.png)

The ratio says how firmly the loud parts are held. With a ratio of 4, a sound that gets 4 dB louder
comes out only about 1 dB louder. The numbers are names more than exact values: in our measurements
each button is somewhat firmer than its number.

| Button | Use it for |
|---|---|
| **4** | Everyday compression: vocals, bass, guitars |
| **8** | Firmer control |
| **12** | Strong control, close to limiting |
| **20** | Limiting: stopping peaks |

Higher ratios also start a little later. When you change from 4 to 20, quiet peaks may get less
reduction and loud peaks more. Check the meter after a change.

How to press them:

- **Click** a button to choose that ratio.
- **Shift + click** any of them to press all four. See
  [all buttons in](#5-the-special-trick-all-buttons-in).
- **Click the pressed button again** to release it, so that no button is pressed.

### No ratio button: a tone box

With no ratio button pressed there is no compression at all. The sound still passes through the
input and output stages, so you can use the plugin for colour only:

1. Click the pressed ratio button, so that all four are up. The GR needle rests at 0.
2. Turn **INPUT** clockwise to drive the sound into the amplifiers. A loud signal gets warmer, then
   clearly distorted.
3. Turn **OUTPUT** anticlockwise to bring the level back.

**Careful:** without compression the level can jump up a lot. Turn OUTPUT down before you release
the button.

### The meter

![The meter and its buttons](images/section-meter.png)

| Button | What the meter shows |
|---|---|
| **GR** | Gain reduction: how much the level is being turned down. The needle rests at 0 and moves left as reduction grows. |
| **+8** | The output level. 0 on the meter means about +8 dBu, for louder signals. |
| **+4** | The output level. 0 on the meter means about +4 dBu. |
| **OFF** | Nothing. **The plugin is bypassed**: you hear the track without it, and the lamp goes dark. |

- **OFF is a bypass, not just a meter switch.** It is the same control as the power icon in the top
  bar and the bypass button of your DAW. Click GR, +8 or +4 to turn the plugin on again.
- In GR, treat the needle as a guide, not an exact readout. At about 13 dB of reduction it reaches
  the left end and stays there, even if the plugin reduces more.
- For the output views, the plugin treats 0 dBFS as +22 dBu. With a steady tone, the needle sits at
  0 at about -17.5 dBFS on +4, and at about -13.5 dBFS on +8.
- The output views show the level after the Out trim and the Mix.
- GR, +8 and +4 only change the view, never the sound. The view is saved with your project and in
  presets. OFF is not saved in presets.

---

## 5. The special trick: all buttons in

On the original, you can push all four ratio buttons in at the same time. This is not simply a
higher ratio: the compressor starts to behave differently, and the result is a well-known sound of
its own.

![All four ratio buttons pressed](images/all-buttons.png)

**How to do it:** hold **Shift** and click any ratio button. All four go down. To leave, click any
ratio button without Shift: only that one stays down. In your DAW's automation list the setting is
called **All**.

**What changes:**

- Loud sounds are held at almost the same level, however loud they come in.
- The release is much faster. After a loud sound the level springs back, so room sound, breaths and
  the ends of notes come up.
- Attack and release times are different from those of the single buttons at the same knob position.
- The result is aggressive, dense and explosive. It is meant to be heard.

**Try it on drums:**

1. Put the plugin on the room microphones, or on a copy of the drum bus.
2. Shift + click a ratio button.
3. Set **ATTACK** to about 3 and **RELEASE** to 6 or 7.
4. Turn **INPUT** clockwise until the room seems to breathe with the kick and snare.
5. Match the level with **OUTPUT**.
6. Turn **Mix** in the top bar down to about 30 to 50%. Now the clean drums give the punch, and the
   crushed ones give the size.

**Tips:**

- A slower ATTACK lets more of each hit through. A faster one flattens it.
- RELEASE sets the movement. Turn it slowly until it fits the tempo of the song.
- It also works on bass, electric guitar and shouted vocals. Blend it in with Mix if it is too much
  on its own.
- Switching between all buttons and a single button while the music plays can cause a short jump in
  level. If you automate it, do it in a pause.

---

## 6. The top bar

The strip above the panel holds the tools the original hardware did not have.

![The top bar, numbered](images/top-bar-numbered.png)

| # | Control | What it does |
|---|---|---|
| 1 | **Previous / Next** | Loads the previous or next preset in the same folder. |
| 2 | **Preset name** | Shows the loaded preset. Click it to open the preset browser. |
| 3 | **A / B** | Two slots for comparing two settings. |
| 4 | **In** | Input trim, -24 to +24 dB. |
| 5 | **Link** | Links the In and Out trims. |
| 6 | **Out** | Output trim, -24 to +24 dB. |
| 7 | **Mix** | Blends the original (dry) and processed (wet) sound, 0 to 100%. |
| 8 | **Power** | Turns the plugin on and off (bypass). Lit means on. |
| 9 | **Oversampling** | Shows and sets the oversampling, for example "2x LP". |
| 10 | **Menu** | Settings, preset folder, help and information. |

### In, Out and Link

- **In** changes the level going into the plugin, before the INPUT knob. Turning it up gives more
  gain reduction. Use it to bring a very quiet or very loud track to a normal level, so that the
  INPUT knob and the presets work in their usual range.
- **Out** changes the level of the processed sound. Use it, or OUTPUT, to match loudness when you
  compare with the plugin off.
- **Link** (the chain icon): when it is lit, In and Out move in opposite directions. Turn In up by
  3 dB and Out goes down by 3 dB, so you can change how hard you drive the compressor without
  changing the level much. When you switch Link on, Out jumps to the opposite of In.

Both trims start at 0 dB, and Link starts off. Changes are smoothed, so they do not click.

### Mix

**Mix** blends the original sound with the processed sound. 100% (the start value) is fully
processed; 0% is the original sound only. Values in between give *parallel compression*: heavy
compression mixed under the original keeps the attacks of the original and adds the density of the
compressed sound. The In and Out trims work on the processed sound only, before the Mix.

### Power

The power icon turns the whole plugin on (lit) or off. It is the same control as the OFF button
of the meter and the bypass button of your DAW. Your DAW shows it as **Active** or **Bypassed**.
Switching fades quickly (10 ms), so it does not click.

### A/B compare

A/B lets you try a change and compare it with what you had.

1. Start on **A** with a sound you like.
2. Click **B** and change something. A keeps the settings you had.
3. Click **A** and **B** to switch between the two.

**Copy A to B** in the menu makes B the same as A again. The A/B slots are saved with your project.
They are not part of presets.

### Oversampling

Oversampling runs the plugin internally at a higher sample rate. This reduces aliasing (harsh,
false high tones that distortion can create), at the cost of more CPU.

Oversampling is a setting for your computer, not for a song: it is **global**. It is not stored in
your DAW project, and it is not part of presets. The most you can choose is 4x.

Click the oversampling button (9) to open its menu:

| Row | Choices | Starts at |
|---|---|---|
| **Real-time** (playback and recording) | 1x, 2x, 4x | 2x |
| Phase for real-time | Zero latency, Linear phase | Linear phase |
| **Offline** (render and export) | 1x, 2x, 4x | 4x |
| Phase for offline | Zero latency, Linear phase | Zero latency |

If you have saved your own defaults in any ClouDSP plugin, the plugin starts with those instead.

- **Real-time** is used while you play and record. Keep it low to save CPU.
- **Offline** is used when your DAW renders or exports. It can be higher, because nothing has to
  run live.
- **Zero latency** (shown as ZL) has the lowest delay, but changes the phase of the highest tones.
  At 2x and 4x a delay of a few samples remains. At 1x there is none.
- **Linear phase** (shown as LP) keeps the phase untouched, but adds a small delay: 85 samples at 2x, which
  is about 1.8 ms at 48 kHz. Your DAW compensates for it.

The button shows the real-time setting, for example "1x ZL" or "2x LP". The bottom of the menu
always shows the real-time latency in samples and milliseconds, whatever mode your DAW is in. After
an export, it also shows how long the last offline render took and at which oversampling.

### The menu

Click the three-line icon (10) to open the menu.

| Item | What it does |
|---|---|
| **Settings > UI Scale** | Sets the window size: 75%, 85%, 100%, 150% or 200%. |
| **Settings > GPU Acceleration** | Draws the window with your graphics card (ticked) or in software (not ticked). Only shown when your system offers both. |
| **Settings > Animations** | When ticked, knobs and switches glide smoothly to new values, for example when a preset loads. Untick it to make them jump at once. |
| **Settings > Save Settings as Default…** | Saves the current oversampling, UI scale, GPU acceleration and animation settings for new instances of every ClouDSP plugin. It asks first. |
| **Copy A to B** | See [A/B compare](#ab-compare). |
| **Open Preset Folder** | Shows your preset folder in your file manager. |
| **Change Preset Folder…** | Chooses another folder for your presets. Your old presets stay where they are. |
| **Manual** | Opens this manual. |
| **Report a Problem…** | Opens a new issue page on GitHub with details about your system filled in, and copies the same details to the clipboard. You need a free GitHub account to send it. |
| **About** | Shows the version, build date, plugin format, system and DAW. **Check for Updates** (or a click on the version) asks GitHub whether a newer version exists and offers to open its release page, which links to the download on Gumroad. **GitHub** opens the plugin's page on GitHub, **Copy Info** copies the details, and **Licences & Credits** lists the open-source software inside the plugin. |
| **Support Development…** | Opens a page about supporting the project. |

**Privacy.** The plugin only goes online when you click **Check for Updates**, **Report a
Problem**, **GitHub**, **Support Development**, or a link in the About box. Nothing is sent when
the plugin loads, and nothing is checked in the background.

**Where the window settings are kept.** Oversampling, UI Scale, GPU Acceleration and Animations
are settings for your computer, not for a song. They are not saved in projects or presets. Each new
instance of the plugin starts with the settings saved by **Save Settings as Default** (or the
built-in ones), and a project you open later uses them too. To keep a change for the future, use
**Save Settings as Default**.

---

## 7. Presets

![The preset browser](images/preset-browser.png)

Click the preset name to open the preset browser. Folders open to the side when you point at them.
A tick marks the preset that is loaded. Point at a preset to read its notes, if it has any.

- When no preset is loaded, the bar shows **-init-**.
- A `*` and an underline after the name mean you have changed something since loading it.
- The arrows left of the name load the previous or next preset in the same folder.

At the bottom of the browser:

- **Initialize Preset** sets every control to its built-in starting value and clears the
  preset name.
- **Save…** opens a form with a **Name**, optional **Notes** and a **Folder**. New presets go to
  the `User` folder unless you pick another. If the name already exists, you are asked before it
  is replaced.
- **Delete** deletes the loaded preset, after asking. The file goes to the Recycle Bin (Windows)
  or the Trash (macOS).

### Presets in your DAW's own menu

Some DAWs also list the factory presets in their own preset menu, above the plugin window. In FL
Studio this works with the VST3 version only, because FL Studio does not read presets from CLAP
plugins. If the menu is empty, load the VST3 version instead. The preset browser inside the plugin
works the same in both.

### What a preset holds

A preset holds INPUT, OUTPUT, ATTACK, RELEASE, the ratio buttons, the meter view (GR, +8 or +4),
Attack Off, Stereo Link, the In and Out trims, Link and Mix. It does not hold Power (OFF), A/B,
oversampling, or the window settings.

### The Default preset

A new instance of the plugin loads the preset called **Default** from the top of your preset
folder. The factory Default has every control at its built-in starting value, the same as
**Initialize Preset**. The Default is gentle: about 0 dB level change and near-transparent (pink noise changes by +0.02 dB, and the response is flat within 0.065 dB from 30 Hz to 20 kHz). Turn INPUT to set how much it compresses.

To start every new instance your own way, save a preset named "Default" in the top folder (not in
a subfolder) and replace the old one. If there is no Default preset, the plugin starts with the
built-in values.

A project you saved earlier always restores its own settings. It never loads Default.

### Your preset folder

Presets are ordinary files ending in `.aspreset`, in `Documents/ClouDSP/ASP 1976/Presets`. You can
copy them to another computer, share them, and sort them into your own folders. The browser lists
up to 1000 presets, in folders up to 10 levels deep.

The factory presets are copied into this folder when the plugin first starts.

### Factory presets after an update

A new version of the plugin can bring new and improved factory presets. They arrive by themselves
the first time you open the new version:

- **New factory presets** are added to your folder.
- **Old factory presets you have not edited** are replaced by their new version.
- **Presets you edited or made yourself are never changed**, even if they have a factory name.
- A factory preset you **deleted, renamed or moved** comes back once after an update that changes
  the factory presets. You can delete it again.

To get deleted factory presets back without an update, move or rename `Default.aspreset` and open
the plugin again. Files that are already there are not overwritten.

### Factory presets

The presets are grouped in folders by what they are for. Treat them as starting points. There is no
threshold knob, and a preset cannot know how loud your track is. So after loading one:

1. Play the loudest part and look at the GR meter.
2. Turn **INPUT**, or the **In** trim, until the reduction fits.
3. Match the loudness with **OUTPUT** or the **Out** trim.

**Default** is the starting point (ratio 4, ATTACK 3, RELEASE 4). The other 40 presets are in eight folders. The table shows the ratio button, the ATTACK and RELEASE knobs, and Mix where it is below 100%. INPUT and OUTPUT are left out because they depend on your track.

**Vocals**: lead, backing, rap and quiet voices.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Album Ready Vocal | 4 | 1 | 7 | 100% |
| Lead Vocal Steady | 4 | 3 | 5 | 100% |
| Rap Vocal Grip | 8 | 4 | 7 | 100% |
| Smooth Vocal | 4 | 5 | 2 | 100% |
| Soft Voice Slam | 20 | 3 | 7 | 100% |
| Vocal Attitude | All | 7 | 7 | 100% |
| Vocal Backgrounds | 8 | 5.8 | 1.8 | 100% |
| Vocal Bite | 12 | 6 | 7 | 100% |
| Vocal Excite Parallel | 4 | 2.5 | 5.5 | 30% |
| Vocal Up Front | 12 | 3 | 7 | 100% |

**Bass**: from tidy and warm to dirty.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Bass Dirt Parallel | All | 7 | 7 | 35% |
| Bass Fat and Warm | 4 | 5.8 | 5.8 | 100% |
| Bass Growl | 8 | 7 | 7 | 100% |
| Bass Hold | 8 | 4 | 4.5 | 100% |
| Bass In Your Face | 4 | 4 | 6.7 | 100% |
| Bass Limiter | 20 | 5.3 | 5 | 100% |

**Drums**: snare, kick, overheads, rooms and the whole kit.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| All Buttons Crush | All | 6.6 | 7 | 100% |
| Drum Smash Parallel | All | 3.4 | 3.4 | 35% |
| Kick Punch | 8 | 3 | 6.2 | 100% |
| Overheads Hold | 8 | 5 | 5.5 | 100% |
| Room All Buttons | All | 3 | 6 | 100% |
| Room Mics | 20 | 4 | 5.5 | 100% |
| Snare Crack | 4 | 1.5 | 7 | 100% |
| Snare Smack | 20 | 5 | 7 | 100% |
| Thicker Drums | 20 | 2.6 | 5.8 | 100% |

**Guitar**: acoustic and electric, strummed and lead.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Acoustic Strum | 4 | 1 | 6 | 50% |
| Direct Guitar Drive | None | 4 | 4 | 100% |
| Electric Guitars | 4 | 2.7 | 7 | 100% |
| Heavy Rhythm Guitar | 8 | 3.5 | 6.5 | 100% |
| Lead Guitar | 4 | 2.2 | 5.8 | 100% |
| Strum All Buttons | All | 4 | 6 | 60% |

**Keys**: piano, electric piano and synths.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Electric Piano | 4 | 2 | 5.4 | 100% |
| Endless Piano | 4 | 3 | 1 | 100% |
| Piano Beauty | 8 | 3 | 5.5 | 100% |
| Synth and Keys | 4 | 5.8 | 6.5 | 100% |

**Bus**: drum bus and peak stopping.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Drum Bus | 4 | 2.8 | 5.7 | 100% |
| Peak Stop | 20 | 7 | 6 | 100% |

**Chains**: for use before a slower compressor.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Peaks Before Opto | 8 | 7 | 7 | 100% |

**Creative**: colour and heavy distortion.

| Preset | Ratio | ATTACK | RELEASE | Mix |
|---|---|---|---|---|
| Colour Only | None | 4 | 4 | 100% |
| Distorted Crush | All | 7 | 7 | 70% |

The factory presets also appear in your DAW's own preset (program) list, in the order above. Your own presets do not.

---

## 8. Mouse and keyboard

| Action | What happens |
|---|---|
| **Drag up or down** | Turns a knob. Up turns it clockwise. |
| **Mouse wheel** | Turns a knob. On the panel, one step is one hundredth of the knob's travel. |
| **Hover** | Shows the exact value of a knob. |
| **Double-click** | Opens a box where you type a value. Press Enter to apply. Press Esc, or click elsewhere, to cancel. |
| **Alt + click** | Resets a knob to its built-in starting value. Holding Alt during a drag holds the starting value. |
| **Ctrl + drag** (Cmd on a Mac) | Fine adjustment, at one tenth of the speed. On the panel knobs and the top bar knobs. |
| **Shift + drag** | Snaps to round values: each printed mark and the point halfway to the next one on INPUT and OUTPUT, whole numbers on ATTACK and RELEASE, 1 dB steps on In and Out, 10% steps on Mix. |
| **Click a ratio button** | Chooses that ratio. Clicking the pressed button releases it (no compression). |
| **Shift + click a ratio button** | Presses all four buttons. |
| **Click a meter button** | Changes the meter view. OFF bypasses the plugin. |
| **Right-click ATTACK** | Opens the menu with **Attack Off** and **Stereo Link**. |
| **Right-click** any other control | Opens your DAW's own menu for that control (for automation and similar), where the DAW offers one. Some DAWs have none; then nothing happens. |

You can press or release Shift, Ctrl and Alt in the middle of a drag; the knob does not jump. If
you hold more than one, the one you pressed last counts.

### Typing values

On ATTACK, RELEASE and the top bar knobs, the type-in box understands units and simple maths:

- A plain number: `4.5`.
- A unit: `3 dB`, `50%`. Units are optional.
- Sums: `3+2`, `9/2`, with `+ - * /` and brackets.
- Pressing Enter with the number left as it was changes nothing: the value stays exactly as it
  was, even if the box showed it rounded.
- A change to the current value: start with a doubled sign. `++1` adds 1, `--1` takes 1 away,
  `**2` doubles, `//2` halves.

On INPUT and OUTPUT, type the number on the panel scale: `24` and `-24 dB` mean the same. Type
`inf` for silence. Sums do not work on these two knobs.

Values outside a control's range are set to the nearest allowed value.

---

## 9. Starting points

These are places to start, not rules. They are common ways to use this kind of compressor. INPUT is
not given, because it depends on how loud your track is: turn it until the GR meter shows the
amount in the table. Then match the loudness with OUTPUT. Remember that 7 is the fastest.

| # | Sound | Ratio | ATTACK | RELEASE | Gain reduction |
|---|---|---|---|---|---|
| 1 | **Anything: the safe start** | 4 | 3 | 5 | 3 to 6 dB |
| 2 | **Lead vocal: full and open** | 4 | 1 | 7 | about 3 dB |
| 3 | **Lead vocal: held firmly in front** | 12 | 3 | 7 | 4 to 7 dB |
| 4 | **Vocal peaks, before a slower compressor** | 4 | 4 | 7 | 3 to 5 dB, peaks only |
| 5 | **Vocal: hidden thickness (parallel)** | 4 | 3 | 5 | 7 to 10 dB, Mix about 30% |
| 6 | **Bass: even and warm** | 4 | 4 | 5 | 4 to 8 dB |
| 7 | **Snare: more crack** | 4 | 2 | 6 | about 6 dB |
| 8 | **Drum rooms: huge** | all | 3 | 7 | heavy, then Mix to taste |
| 9 | **Electric guitar: steady rhythm** | 4 | 3 | 6 | 2 to 3 dB |
| 10 | **Piano: long ringing notes** | 4 | 4 | 1 | 6 to 10 dB |

Some notes:

1. If you do not know where to begin, begin here. Change one knob at a time.
2. The slow attack lets the start of each word through, and the fast release fills the gaps.
3. A higher ratio keeps a lively singer in one place. If it sounds flat, turn INPUT down a little.
4. The needle should go back to 0 between the peaks. Let the second compressor do the slow, gentle
   work.
5. The original voice stays natural, and the squashed copy below it adds body.
6. If the low notes get rough, turn RELEASE down first, then ATTACK. If you want the dirt, do the
   opposite and turn both towards 7.
7. The release should finish before the next hit. If the needle never returns, turn RELEASE up.
8. Shift + click a ratio button. See [all buttons in](#5-the-special-trick-all-buttons-in).
9. Enough to keep the part steady without taking away the pick.
10. The level comes back slowly while the note fades, so the note seems to last longer.

For **colour without compression**, see [a tone box](#no-ratio-button-a-tone-box).

---

## 10. How it measures

UADx 1176 FET Compressor, Relic RF-76 COMP and Analog Obsession FETish are trademarks of their respective owners. They are named only to say what was measured; their owners have not endorsed or reviewed this plugin.

These graphs come from our own test tones, run through the finished plugin at 48 kHz. They show
what the plugin does, so you know what to expect. Each graph answers one question, and the line
under it says how to read it.

Two things to know first:

- **Graph settings.** Unless a graph says otherwise, the graphs were measured with the knobs at
  INPUT -42 dB, OUTPUT -11 dB, ATTACK 4, RELEASE 5, ratio 4 (the earlier start values). These are
  not the current start values.
- **At these values the output never clips.** The loudest output in our tests is about -2.6 dBFS,
  even with a very loud input. So the distortion graph does not show clipping. It marks where
  compression starts, and where the distortion passes 1 %. The distortion you see comes from the
  compression itself.

### How hard does each ratio button turn down loud sounds?

![Output level against input level for each ratio button](images/1-compression-by-ratio.png)

Each line shows how loud a sound comes out (up, in dBFS) for how loud it goes in (right, in dBFS).
Where a line bends flat, the compressor starts to hold the level down. The flatter it gets, the
harder that button limits.

- Quiet sounds, below about -12 dBFS in, come out almost the same for every button (all buttons in
  is about 1 dB louder). No compression yet.
- With a 0 dBFS tone in, the output is about -6.4 dBFS on ratio 4, -5.3 dBFS on ratio 8 and
  -3.0 dBFS on ratio 20. At this setting a higher ratio starts a little later and ends up louder.
- All buttons in holds the level at about -5 dBFS, from -10 dBFS in up to +12 dBFS in.

### Ratio 4 next to other plugins

![Ratio 4 compared with UADx 1176 FET Compressor 1.0.8, Relic RF-76 COMP 0.5.5 and Analog Obsession FETish 6.0.0](images/2-compression-compared.png)

The same kind of curve as the first graph, for four plugins: ASP 1976, UADx 1176 FET Compressor
1.0.8, Relic RF-76 COMP 0.5.5 and Analog Obsession FETish 6.0.0. ASP 1976, UADx and Relic were set
to the same engraved dial numbers (INPUT -42, OUTPUT -11, ATTACK 4, RELEASE 5, ratio 4). FETish has
none of the others' dial marks, so it was matched by sound: its input and output were set to give the same
gain reduction (10.3 dB on a 0 dBFS 1 kHz tone) and the same gain on quiet sounds (+3.7 dB at
-60 dBFS) as UADx. That is why FETish meets the others at 0 dBFS. Where the lines lie on top of
each other, the plugins turn loud sounds down by the same amount. Above about +4 dBFS in, FETish
turns loud sounds down less and less: at +12 dBFS in it takes off 11 dB, where the other three take
off 18 to 20 dB. ASP 1976 was tuned toward UADx 1176 FET Compressor, so those two lying close is by design. The graph says nothing about real hardware, which we did not measure.

### How fast does it grab a loud hit and let go?

![Gain reduction over time after one loud hit](images/3-gain-reduction-over-time.png)

The line drops when the compressor turns the hit down, and climbs back to 0 dB when it lets go.
With ATTACK and RELEASE at 7 (the fastest), it has recovered to under 0.5 dB after a quarter of a
second. At 4 it still takes off about 1.9 dB after 1 second. At 1 (the slowest), it still takes off
about 1.5 dB after 2 seconds. The hit takes off about 8 to 9 dB at its peak in all three cases.

### How fast do they let go after one loud hit?

![Gain reduction over time after one loud hit, four plugins](images/6-gain-reduction-over-time-compared.png)

The same hit as the graph above, through ASP 1976, UADx 1176 FET Compressor, Relic RF-76 COMP and
Analog Obsession FETish, with ATTACK and RELEASE at 4. The dip shows how hard each plugin turns the
hit down. The climb back to 0 dB shows how it lets go. ASP 1976, UADx and Relic let go fast at
first and then more and more slowly. FETish lets go at a steady pace.

| Plugin | Time until 37 % of the reduction is left | Time until 10 % is left |
|---|---|---|
| ASP 1976 | 621 ms | 1696 ms |
| UADx 1176 FET Compressor | 447 ms | 1227 ms |
| Relic RF-76 COMP | 716 ms | 1713 ms |
| Analog Obsession FETish | 273 ms | 372 ms |

FETish has none of the others' dial marks, so it was matched by sound instead of by dial number: INPUT and
OUTPUT give the same gain reduction and gain as UADx, and ATTACK 33 and RELEASE 1100 are the values
that match UADx at mark 4 in an earlier comparison. 1100 is FETish's slowest release, and it still
lets go faster than the others.

### How much distortion does it add as you hit it harder?

![Distortion against input level](images/4-distortion-by-level.png)

Higher means more distortion (THD, in percent). It stays tiny until compression starts, at about
-12 dBFS in (dotted line). Then it jumps. A bass tone (100 Hz) gets more than a mid tone (1 kHz),
and all buttons in gets more than ratio 4.

- The dots mark where a line passes **1 %**, the point where most people hear distortion as grit.
  On a 100 Hz tone, all buttons in passes 1 % at -10 dBFS in, and ratio 4 passes it at +8 dBFS in.
  The 1 kHz lines stay under 1 %.
- At these graph settings the output never clips, so none of this is clipping. It is the compression
  working on the shape of the wave.
- For clipping and colour, see [a tone box](#no-ratio-button-a-tone-box): with no ratio button
  pressed, raise INPUT.

### Which harmonics does it add?

![Added harmonics for a bass tone and a mid tone](images/5-harmonics-compared.png)

Each bar is one added overtone (a harmonic). A taller bar, closer to 0 dB, is a louder overtone.
For a 0 dBFS tone at ratio 4 (about 10 dB of compression), the 2nd harmonic of a 100 Hz bass note is
about -44 dB below the note. On a 1 kHz note it is about -62 dB. So bass notes get much more added
colour than mid notes. UADx 1176 FET Compressor, Relic RF-76 COMP and Analog Obsession FETish are
shown for comparison only. The legend gives each plugin's compression on that tone, because the
amount of compression changes the overtones. FETish compresses the bass note harder than the mid
note at the same level (16 dB against 10 dB), so on the bass panel it is not at the same setting as
the others.

### Times and other numbers

For these numbers INPUT and OUTPUT were set so that a -22 dBFS tone gets about 9.4 dB of gain
reduction at ratio 4, and then left alone while the ratio changed. ATTACK and RELEASE were at 4.

| Ratio button | Reduction with -20 dBFS in | Reduction with -10 dBFS in | Reduction with 0 dBFS in | Input where reduction reaches 1 dB |
|---|---|---|---|---|
| 4 | 11.2 dB | 19.4 dB | 27.6 dB | -32.7 dBFS |
| 8 | 10.1 dB | 19.2 dB | 28.2 dB | -30.2 dBFS |
| 12 | 9.2 dB | 18.6 dB | 28.0 dB | -29.0 dBFS |
| 20 | 7.9 dB | 17.6 dB | 27.3 dB | -27.6 dBFS |
| all | 10.7 dB | 20.9 dB | 30.6 dB | -30.0 dBFS |

Times, with a 10 kHz tone loud for one second, ratio 4:

| What | Knob at 1 | Knob at 4 | Knob at 7 |
|---|---|---|---|
| Attack (time to reach 63% of the reduction) | about 1.6 ms | about 0.85 ms | about 0.12 ms |
| Release (time until 37% of the reduction is left) | about 870 ms | about 710 ms | about 140 ms |

- **The model is built from the original hardware:** its circuit and published measurements of real
  units, with UADx 1176 FET Compressor 1.0.8 as a main reference beside them. These numbers and graphs describe the
  plugin and the three other plugins named above next to it. They do not show how close it is to any particular unit.
- The times depend on the sound: how loud it is, how long it lasts, and its pitch. After longer
  loud parts the release of the single buttons gets longer.
- Frequency response is flat: from 20 Hz to 20 kHz the plugin stays within 0.1 dB of its level at
  1 kHz.
- Method: levels in dBFS at the plugin input, Mix at 100%, trims at 0 dB, 48 kHz.

More graphs are on the project's [GitHub page](https://github.com/cloudsp-audio/asp-1976).

---

## 11. Troubleshooting and questions

**The plugin does not show up in my DAW.**
Check that the file is in the right folder (see [Installing](#2-installing)), then rescan plugins
in your DAW or restart it. Make sure your DAW supports the format you installed (VST3 or CLAP).

**macOS will not open the plugin, or warns about an unidentified developer.**
Run the Terminal commands in [macOS: first start](#macos-first-start).

**Where is the threshold?**
There is none. The level where compression starts is fixed, and **INPUT** brings the sound up to
it. See [there is no threshold](#input-and-output-there-is-no-threshold).

**I turned ATTACK down to make it faster, but it got slower.**
The numbers run backwards: 7 is the fastest and 1 is the slowest. The same goes for RELEASE.

**Nothing is compressed, and the needle stays at 0.**
Check these in order: a ratio button is pressed, **Attack Off** is not ticked (right-click ATTACK),
the meter is on **GR**, and the track is playing. Then turn **INPUT** clockwise. If the track is
very quiet, turn the **In** trim up too.

**It compresses far too much.**
Turn **INPUT** anticlockwise, or turn the **In** trim down. Then bring the level back with
**OUTPUT**.

**I hear no sound at all.**
INPUT or OUTPUT may be fully anticlockwise (-inf), which is silence. Alt + click the knob to reset
it.

**I clicked OFF under the meter and the effect is gone.**
OFF bypasses the whole plugin. Click GR, +8 or +4 to turn it on again.

**It suddenly got much louder.**
Probably no ratio button is pressed, or Attack Off is ticked. Without compression nothing holds the
level back. Press a ratio button, or turn OUTPUT down.

**My bass sounds distorted.**
Very fast settings make low notes rough. Turn RELEASE down, then ATTACK.

**Does the stereo image shift?**
Not with **Stereo Link** on, which is the start setting. With it off, each side is compressed on
its own and the image can move.

**The window is too small or too big.**
Open the menu and choose another **UI Scale**. To keep it for new instances, use **Save Settings
as Default**.

**The window looks wrong, flickers or feels slow.**
Open the menu and switch **GPU Acceleration** off (or on). If the window still feels slow, untick
**Animations**.

**The plugin uses too much CPU.**
Set the **Real-time** oversampling to 1x. You can keep **Offline** higher for a clean export.

**The sound is delayed.**
Linear phase oversampling, the start setting, adds a small delay. The menu shows the exact latency, and your DAW
should compensate. For the shortest delay, for example while recording, choose **Zero latency**. For no
delay at all, set **Real-time** to 1x.

**My level jumps when I turn the plugin on.**
The plugin changes the level by design. Match it with **OUTPUT** or the **Out** trim.

**My saved project opens with different oversampling or window size.**
These are computer settings, not project settings (see [The menu](#the-menu)). Set them as you like
and use **Save Settings as Default**.

**Right-click does nothing.**
Right-click opens your DAW's own menu for a control, and some DAWs have none. Only ATTACK has a menu
of its own. Use double-click to
type a value and Alt + click to reset.

**My factory presets are gone, or one came back.**
See [Factory presets after an update](#factory-presets-after-an-update).

**Does the plugin go online?**
Only when you click an item that needs the internet, such as **Check for Updates**. See
[The menu](#the-menu).

**How do I report a problem or ask for a feature?**
Use **Report a Problem…** in the menu, or open an issue on the
[GitHub page](https://github.com/cloudsp-audio/asp-1976/issues). Please describe what you
did, what happened and what you expected.

---

## 12. Licence and independence

ASP 1976 is made by ClouDSP and is free software under the GNU Affero General Public License
version 3 (AGPL-3.0). The source code is on [GitHub](https://github.com/cloudsp-audio/asp-1976).
The open-source software it uses, with each licence, is listed in the plugin under
**About > Licences & Credits**.

ASP 1976 is an independent software model. ClouDSP has no connection to any maker of the hardware
that inspired it, and the plugin is not made, licensed or endorsed by them. The name, graphics and
code are our own.

UREI and 1176 are trademarks of their owners, named here only to say which hardware inspired this plugin.

VST is a registered trademark of Steinberg Media Technologies GmbH.

© 2026 ClouDSP.
