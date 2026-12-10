# Harmodin VST3 (Mac)

The FM-1 Harmodin as a VST3 instrument for Ableton Live (or any VST3 host). Same firmware as on the FM-1;
the window shows the FM-1 front panel.

## Install

1. Copy `Harmodin.vst3` to `~/Library/Audio/Plug-Ins/VST3`.
2. The plugin is not notarized by Apple. Once, in Terminal: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/Harmodin.vst3`
3. In Live: Settings > Plug-Ins, enable "Use VST3 Plug-In System Folders", then "Rescan".

## Use

- **MIDI keyboard**: notes play the FM-1 keys (folded onto its two octaves, F to G).
- **Mouse**: click = press; **right-click** (or Ctrl-click) = hold (right-click again to release);
  **Shift-click** = with SEL held; **wheel** or drag on a knob = turn it.
- **Live tempo**: set the Harmodin clock to **external**; it then follows Live's tempo and transport.
- The Harmodin memories and settings are saved in the Live set.
- One Harmodin per set: a second instance stays silent and says so.

## Building

`cmake -S plugin -B build/vst3 -DVST3_SDK_ROOT=/path/to/vst3sdk && cmake --build build/vst3 --config Release`
(VST 3 SDK, MIT licence: github.com/steinbergmedia/vst3sdk). The Mac build runs on GitHub Actions
(`.github/workflows/vst3-mac.yml`).
