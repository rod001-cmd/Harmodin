# Harmodin

**A chord sequencer and synth for the M-VAVE FM-1** · *[Version française : LISEZMOI.md](LISEZMOI.md)*

> **Public beta (v0.38.1).** It works and has been played a lot, but expect rough edges. Back up your FM-1 sounds and
> know how to go back to the official firmware (it takes less than a minute, see the guide) before you try it.

Harmodin turns the FM-1 into a harmony machine: you write a chord progression on a grid, **ChordGPT** suggests the
next chords in a style, and a **euclidean sequencer**, an **arpeggiator** and a **bass in chord follow** play it on
three DX7 voices, with effects and live **PUNCH IN** effects on the keys.

## What's inside

- **HARMONIE**: a grid of chords, edited with the keys (play a chord, press REC; cut, paste, move, change duration).
  Three keyboard modes: normal, ChoralRoot-style chord entry, root on the left.
- **CHORDGPT**: chord suggestions learned from a corpus of real songs (9 styles, "Character" from normal to weird,
  density, variation, transform). It proposes one chord or fills the gaps.
- **SEQ / ARP**: euclidean rhythm for the chords, arpeggiator and bass that follow the harmony.
- **Sound**: three DX7 instruments (chords, arpeggio, bass) from the FM-1 factory bank (128 sounds), with
  envelope, filter, LFO, mod envelope, echo, reverb, chorus, saturation and a mixer.
- **PUNCH IN** (SEL + FX): 24 keys, each one a live effect you can set (repeat, reverse, roll, flex, grains, tape
  stop / start, pitch, glides, gate, pump, filters, phaser, flanger, ring, wow, vinyl), plus mutes per instrument.
- **8 song memories**, saved in the FM-1, and a **backup page** to save / restore them on a computer.
- **Connectivity**: USB MIDI (clock in / out, notes out on 1 or 3 channels), TRS MIDI in, Bluetooth MIDI,
  **USB audio** (the computer records the FM-1, or plays into it), and **Big Screen** (the FM-1 screen, big, on
  your computer).

## Getting started

Everything is in the guide: **[English guide](docs/guide-en.md)** · [Guide en français](docs/guide-fr.md)

Short version: download `harmodin-0.38.1.fwsc` from the [Releases](../../releases), open the Harmodin page in Chrome or
Edge, plug in the FM-1 over USB, *Install*.

## As a VST3 plugin (Mac, testing)

Harmodin also runs as a VST3 instrument for Ableton Live on Mac: the same firmware, with the FM-1 front panel on
screen. Install and use: [plugin/README-VST3.md](plugin/README-VST3.md). GitHub builds it (Actions tab,
"Harmodin VST3 (Mac)").

## Building it yourself

Harmodin is built on [foma](https://github.com/konsumer/foma): with Docker running, `./fm1 dev` (Windows:
`fm1.cmd dev`) builds it, runs it in a browser emulator at http://localhost:8000 and installs it from there.
See [docs/foma.md](docs/foma.md) for the platform, its options and the rules of the chip.

## Credits

Made by Rodney (rod001-cmd), written with Claude (Anthropic) as a "vibecoding" project.

It stands on the work of many FM-1 developers: [foma](https://github.com/konsumer/foma) (konsumer),
[Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments), [SLOOP](https://github.com/isod89/sloop-fm1),
[Dinghy](https://github.com/zvenson/dinghy), [X0X](https://github.com/charlesvestal/fm1-x0x), the ChoralRoot FM-1
graphics, CoralFlower, [Dark-1](https://github.com/sparky480v/Dark-1) (FLEX patterns), M-VAVE's
[fm1_open](https://github.com/m-vave/fm1_open) (DX7 engine, from MSFA / Dexed), [Optimist](https://github.com/w0ts/optimist)
(Bluetooth) and [FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror). Thank you all.

## License

GPL-3.0-only ([LICENSE](LICENSE)). Who wrote what and the third-party parts: [LICENSING.md](LICENSING.md).

"M-VAVE" and "FM-1" belong to their owners. This project is not made or endorsed by them. No warranty.
