# Licensing

GPL-3.0-only (`LICENSE`), as Felucca, SLOOP and Dinghy. Whoever gets a firmware built from this gets its source too.

| What                                                                                                                                                                                                        | Who                                                                                                                                                                                                                                                                                                                                         |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `platform/hal/`, `platform/loader/`, `platform/src/`, `platform/crt0.S`, `platform/app.ld`, `tools/fm1pkg_make.py`, `tools/lz4blk.py`, `web/fm1ota.js`, `web/fm1pkg.js`, the FM-1 parts of `tools/build.py` | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89), as [Dinghy](https://github.com/zvenson/dinghy) (zvenson) and [X0X](https://github.com/charlesvestal/fm1-x0x) (Charles Vestal) carry them |
| `platform/fm1.c`                                                                                                                                                                                            | Dinghy's `platform.c` (zvenson), rewired to `fm1.h`                                                                                                                                                                                                                                                                                         |
| `platform/fm1.h`, `platform/common.c`, `platform/clock.c`, `platform/web.c`, `web/` (the page, the emulator), `fm1`, `Dockerfile`, `src/main.c`                                                             | foma                                                                                                                                                                                                                                                                                                                                        |

`bigscreen/` (Big Screen: `bigscreen.h`, its test and README) is MIT, so any firmware or viewer can take it in, whatever
its own license: the notice is in `bigscreen.h`.

The USB audio from a computer in `platform/src/usb.c` (`FOMA_USB_AUDIO`) is ported from
[felucca-bsp](https://github.com/hugelton/felucca-bsp) (commit 5758857, MPL-2.0, by Leo Kuroshita), whose license lets
it be used under GPL-3.0; foma's version uses integer math. The TRS MIDI input (`platform/src/midi_uart.c`,
`platform/hal/fm1_uart.h`) is Felucca's.

Bluetooth MIDI on Felucca's platform (the `bluetooth` option):

- `platform/ble/`: Henri David's (hdavid) BLE stack from [Optimist](https://github.com/w0ts/optimist), as
  [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) carries it in `bt/ble` (commit 4039a8b, with
  its one fix in `ble_att.c`). Its files are `GPL-3.0-only OR MPL-2.0`
  ([w0ts/optimist#55](https://github.com/w0ts/optimist/issues/55)), used here under GPL-3.0-only.
- `platform/hal/fm1_ble.h`, `fm1_ble_rf.h`: the radio drivers, Optimist's, from
  [felucca-bsp](https://github.com/hugelton/felucca-bsp) (commit b0b2428), `GPL-3.0-only OR MPL-2.0`. The flash's
  unique-ID read (`fl_uid_ram` in `platform/hal/fm1_flash.h`) is felucca-bsp's too (MPL-2.0).
- `platform/hal/ble_rf_tables_v15.h` (the radio's start-up writes, recorded from M-VAVE's stock V15 firmware: JieLi's
  and M-VAVE's) and `platform/hal/fm1_rf_cal.h` (JieLi's radio calibration, rewritten in C by Charles Vestal), from
  felucca-bsp (b0b2428): Apache-2.0 (`LICENSES/Apache-2.0.txt`, which a firmware built with them ships). Their
  headers say where they come from and what changed.
- `platform/bt.c` (the glue) is foma's; the radio's constant trims in it are fm1-base's.

`platform/mvave` (the `"mvave"` platform) is from M-VAVE's [fm1_open](https://github.com/m-vave/fm1_open)
(commit in `platform/mvave/sdk/VERSION`): `board/`, `sdk/include`, `sdk/config` and the boot resources are GPLv3 with
M-VAVE's FM1 SDK linking exception or Apache-2.0, `sdk/lib/libfm1_engine.a` is M-VAVE's binary SDK under its own
terms (FM-1 devices only), as `platform/mvave/LICENSE.md` and `platform/mvave/THIRD_PARTY.md` say. `port.c`, `sdk.c`
and `bridge.h` are foma's; `tools/mvpack.py` is a Python port of fm1_open's `sdk/Package.cs` (MIT, kagaimiq and
M-VAVE).

## Harmodin

Harmodin (`src/`, `firmware.json`, `web/sauvegardes.html`, `tools_cp/`, `tests/`, the docs, and its changes to the
platform: Big Screen wiring, USB audio switch, backups over SysEx) is by Rodney (rod001-cmd), written with Claude
(Anthropic), on [foma](https://github.com/konsumer/foma). GPL-3.0-only.

What it takes from others:

| What | From | Licence |
| --- | --- | --- |
| `src/hm/gfx_core.h` (canvas, anti-aliased text) | Felucca's `gfx.c`, Leo Kuroshita (@kurogedelic), Hügelton Instruments, via ChoralRoot FM-1 | GPL-3.0-only |
| `src/hm/cr_gfx_core.h`, `src/hm/cr_res.h`, keyboard chord entry ("ChoralRoot" mode) | ChoralRoot FM-1 contributors (a fork of Felucca) | GPL-3.0-only |
| `src/hm/cr_fonts.h`, `src/hm/ui_fonts.h` (Inter Tight glyphs) | The Inter Project Authors | SIL OFL 1.1 (`LICENSES/OFL-InterTight.txt`) |
| `src/hm/hm_perf.h` (PUNCH IN effects) | Felucca's `perform.c` (Leo Kuroshita), via CoralFlower 0.7.1 | GPL-3.0-only |
| FLEX patterns in `src/hm/hm_perf.h` | [Dark-1](https://github.com/sparky480v/Dark-1) v1.0.7 | GPL-3.0 |
| DX7 engine `src/dx7core*`, `dx7env*`, `dx7lfo*`, `dx7note*`, `dx7pitchenv*` | MSFA (Google Inc., 2012-2013), Dexed (Pascal Gauthier, 2016-2025), ported to C / fixed point by M-VAVE ([fm1_open](https://github.com/m-vave/fm1_open) V14), adapted to foma (no C library) | Apache-2.0 (`LICENSES/Apache-2.0.txt`) |
| `src/dx7synth*`, `dx7math*`, `dx7adsr*`, `dx7fixed.c`, `dx7types.h`, `synth_dx7.h`, `dx7block.h` | M-VAVE, fm1_open | GPL-3.0-only with M-VAVE's linking exception |
| `src/dx7engine.h`, `src/dx7fixed.h` | M-VAVE, fm1_open | MIT |
| Sounds in `src/cp_dx7bank.c` (made by `tools_cp/gen_dx7bank.py` from `tools_cp/syx/`) | the FM-1 factory bank, M-VAVE | M-VAVE's |
| ChordGPT matrices `src/cp_matrices.c` | statistics computed from the [Chordonomicon](https://huggingface.co/datasets/ailsntua/Chordonomicon) corpus (no song data is included); Kantarelis, Thomas, Lyberatos, Dervakos, Stamou, *CHORDONOMICON: A Dataset of 666,000 Songs and their Chord Progressions*, [arXiv:2410.22046](https://arxiv.org/abs/2410.22046) | corpus: MIT (Hugging Face dataset card) / Apache-2.0 ([GitHub repository](https://github.com/spyroskantarelis/chordonomicon)); confirmation requested from the authors |
| `plugin/` (the VST3 plugin: wrapper, front panel) | Harmodin | GPL-3.0-only |
| The Linux run-loop adapter in `plugin/source/hm_plugin.cpp` | VSTGUI (`vst3editor.cpp`), Steinberg Media Technologies | BSD-3-Clause |

## Third-party material

| What                                                                                      | Licence     | Where                                           |
| ----------------------------------------------------------------------------------------- | ----------- | ----------------------------------------------- |
| Terminus font (ter-u16n), rendered into `platform/gen/felucca_font.h`                     | SIL OFL 1.1 | `platform/gen/Terminus-LICENSE.txt`             |
| `platform/sdk/uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` from JieLi's AC79NN_SDK_V1.2.1 | Apache-2.0  | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |
| JieLi's toolchain, downloaded into the Docker image                                       | JieLi's     | <https://pkgman.jieliapp.com/s/linux-toolchain> |
| VST 3 SDK and VSTGUI, downloaded at build time (not in this repository) | MIT (VST 3 SDK 3.8) / BSD-3-Clause (VSTGUI) | <https://github.com/steinbergmedia/vst3sdk> |

"M-VAVE" and "FM-1" belong to their owners; "Felucca" and "Hügelton Instruments" to Hügelton Instruments. This project is not made or endorsed by them.
