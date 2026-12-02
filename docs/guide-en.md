# Harmodin guide (v0.38.1, beta)

*[Guide en français](guide-fr.md)*

1. [Before you start](#1-before-you-start)
2. [Installing Harmodin](#2-installing-harmodin)
3. [Going back to the official firmware](#3-going-back-to-the-official-firmware)
4. [A first song in 5 minutes](#4-a-first-song-in-5-minutes)
5. [How the controls work](#5-how-the-controls-work)
6. [The pages](#6-the-pages)
7. [PUNCH IN](#7-punch-in)
8. [Memories and backups](#8-memories-and-backups)
9. [MIDI, Bluetooth, USB audio, Big Screen](#9-midi-bluetooth-usb-audio-big-screen)
10. [Known issues](#10-known-issues)

Since v0.38 the FM-1 speaks English by default (SETTINGS → **Language / Langue** switches to French). This guide
still gives some page names in French (HARMONIE = HARMONY, REGLAGES = SETTINGS, SAUVEGARDE = SAVE, etc.); it will be
brought in line with the English screens.

---

## 1. Before you start

You need:

- an **M-VAVE FM-1** and a USB **data** cable (some cables only charge);
- a computer with **Chrome** or **Edge** (Firefox and Safari can't talk MIDI SysEx to the FM-1);
- the file **`harmodin-0.38.1.fwsc`**, from the repository's [Releases](../../../releases).

Close other apps that use the FM-1's MIDI port (DAW, Big Screen, editors) while installing: on Windows, only one
app at a time can open the FM-1.

> Installing Harmodin replaces the FM-1's firmware. Harmodin's memories are not the official firmware's: back up
> your official sounds first, with M-VAVE's tool.

## 2. Installing Harmodin

1. Open the **Harmodin page** (emulator, installer, rescue): https://rod001-cmd.github.io/Harmodin/
2. Plug in the FM-1 over USB, switched on.
3. **Install** tab: pick `harmodin-0.38.1.fwsc` (or the page's own build) and follow the steps. The browser asks for
   access to MIDI devices: allow it.
4. The FM-1 restarts on Harmodin's start screen.

If the install stops ("loader did not appear"): unplug / replug the FM-1, reload the page (F5) and press *Install*
again: it picks up where it stopped.

You can also **try Harmodin without installing anything**: the page's *Emulator* tab runs it in the browser
(screen, keys, sound; no Bluetooth, no USB audio).

## 3. Going back to the official firmware

On the same page, **Rescue** tab, *Back to the official firmware* card:

1. download M-VAVE's official V15 firmware (link on the page, or m-vave.com/download);
2. pick that file on the page (it's checked before anything is written);
3. plug in the FM-1 and press *Install the official firmware*. It takes less than a minute.

If the FM-1 doesn't start any more: switch it off, **hold OCT-** and switch it on. The screen says *USB RESCUE*: the
rescue mode, from which the Rescue (or Install) tab works.

## 4. A first song in 5 minutes

1. At power-on you're on **HARMONIE**: the chord grid, the chord under the cursor shown big.
2. **Write a chord**: play a chord, keep the keys down and press **REC**. It goes into the cursor's cell.
   **SELECT** moves the cursor.
3. **Let ChordGPT suggest**: **SEL + REC** (short) suggests a chord in the selected cell; **SEL + REC** (long)
   fills every empty cell. Try again as often as you like.
4. **PLAY**: start / stop. Chords play on the **SEQ** rhythm, with the **ARP** arpeggio and bass.
5. Turn **KNOB1-4** (filter, resonance, modulation, effect sends) while it plays.
6. **SEL + FX**: PUNCH IN mode; play the keys for effects. Any menu button leaves it.
7. **SAVE**: saves the song (if no memory is chosen yet, the SAUVEGARDE page opens).

## 5. How the controls work

Everywhere, the same rule:

| Control | What it does |
| --- | --- |
| **SELECT** (encoder) | choose: the parameter, the cell, the memory |
| **ALGORITHM** (encoder) | change the chosen value (on an "action" line: turn right to run it) |
| **The menu's button, again** | next page or part of the same menu |
| **PRESETS** | kept for the **sound** (so you don't lose an unsaved sound by mistake) |
| **KNOB1-4** | the sound, live: cutoff, resonance, KNOB3 assignable (default: filter envelope), effect sends |
| **OCT- / OCT+** | keyboard octave |
| **SEL + OCT- / OCT+** | short: cut / paste; long: undo / redo |
| **SEL held + SELECT** | extend the selection; **SEL alone**: a single cell |
| **SEL held + PLAY** | play only the selection, looped |
| **REC** | stopped: writes the held chord into the selection (no key: listen to the cell); playing: arms live recording |
| **SEL + REC** | ChordGPT: short = suggest, long = fill the gaps |
| **SAVE** | save into the current memory; **SEL held + SAVE**: reset everything (SAVE to confirm, SEL to cancel) |

Number settings **accelerate**: the first clicks go one by one, then faster.

## 6. The pages

| Button | Pages (press again for the next) | What's there |
| --- | --- | --- |
| **HOME** | HARMONIE → REGLAGES → SAUVEGARDE → MIDI | the grid; tempo, meter, length, metronome, scale, keyboard; memories; MIDI |
| **GLO** | CHORDGPT (2 parts) | style (pop, blues, bossa, jazz, soul, neo-soul, gospel, funk, film), Character, scale, density, variation, transform |
| **SEQ** | SEQ (2 parts: steps, settings) | hits, steps, rotation, accents, ghosts, resolution, length, restart, human |
| **ARP** | ARP | arpeggio, pattern, direction, resolution, octaves, bass, swing… (arpeggio and bass drawn) |
| **ENV** | envelope of chords, arpeggio, bass, then the filter envelope of each | the shape is drawn; "Revenir au son" goes back to the sound's own |
| **EDIT** | chords, arpeggio, bass | DX7 sound, volume, octave, polyphony, glide, filter…; "Annuler retouches" undoes the tweaks |
| **LFO** | LFO, ENV MOD, DESTINATIONS | shape, speed, tempo sync; mod envelope; what modulates what |
| **FX** | MIX, ECHO, REVERB, CHORUS, SATURATION | mixer (volume, octave, sends), then each effect's settings and sends |

**HARMONIE** in detail: SEL held + PRESETS = move the selection; SEL held + ALGORITHM = its duration;
**ALGORITHM alone = the keyboard mode**:

- **normal**: one key, one note;
- **ChoralRoot**: F3-B3 choose the chord type (6, DIM, m7, MIN, M7, MAJ, 9; MIN + MAJ = SUS), C4-G5 the root
  (on their own: one note);
- **root on the left** ("fond. a gauche"): F3-E4 choose the root, F4-G5 play one chord per key.

With **Lock** (in REGLAGES), the chord type stays chosen.

## 7. PUNCH IN

**SEL + FX** opens PUNCH IN mode: the keys no longer play notes, each one starts an effect **while you hold it**.
**SEL held + key** latches the effect (or releases it). Any menu button leaves the mode.

- **F#3, G#3, A#3**: mute the chords, the arpeggio, the bass.
- The other 24 keys **can be set**: play a key to choose it, **SELECT** changes its effect, **ALGORITHM** its value.
  The settings are saved with the song.
- **KNOB1** filter, **KNOB2** crush, **KNOB3** throw (send to echo / reverb), **KNOB4** depth.

| Family (colour) | Effects |
| --- | --- |
| cyan (replays what just played) | REPEAT, REVERSE, ROLL, FLEX (27 patterns), GRAINS |
| orange (pitch, tape) | TAPE − (tape stop), TAPE +, PITCH ±12, fifth + / −, octave + / − (glides) |
| yellow | GATE, PUMP |
| green | LPF, HPF, SWEEP, RISER, WAH |
| pink | PHASER, FLANGER, RING, WOW, VINYL |

Defaults: F3-C4 REPEAT 1/4 to 1/64, C#4 REVERSE, D4 ROLL, D#4 FLEX, E4 LPF, F4 HPF, F#4 GATE, G4 FLEX, G#4 / A4
TAPE −, A#4 TAPE +, B4 / C5 fifth + / −, C#5 / D5 octave + / −, D#5 PITCH +12, E5 PHASER, F5 FLANGER, F#5 PUMP,
G5 GRAINS. Modulations add up; among the cyan effects, the last one pressed plays.

## 8. Memories and backups

**In the FM-1**: **SAUVEGARDE** page (HOME, 3rd press). **SELECT** = the memory (M1-M8), **ALGORITHM** = the option
(save, load, erase, new song), **SEL** to choose, **SEL** to confirm. **SAVE** saves straight into the current
memory. Save while stopped: writing cuts the sound for an instant. At power-on, the last saved song comes back.

**On a computer**: the **backup page**, https://rod001-cmd.github.io/Harmodin/sauvegardes.html (Chrome or Edge,
FM-1 on USB, Big Screen and MIDI apps closed):

- **Save everything**: the 8 memories and the U1-U16 sounds in one `.json` file;
- **Restore** a full file;
- **Export / import** a single memory (to share a song).

## 9. MIDI, Bluetooth, USB audio, Big Screen

**MIDI** page (HOME, 4th press):

- **Horloge** (clock): internal, follows USB, follows the jack, follows all; **Envoi horloge** (send clock, USB).
- **Sortie accords / arpège / basse / clavier** (outputs): a 1-16 channel each, or off (one channel for all, or three
  for three tracks in your DAW / sequencer).
- **Entrée notes** (note input): all channels, one channel, or off. **Son interne** (local sound): yes / no.
- **Bluetooth MIDI**: on / off. The FM-1 shows up as **HARMODIN** and 4 characters. On a Mac: Audio MIDI Setup →
  MIDI Studio → Bluetooth button → Connect. **Oublier appairages** forgets the pairings.
- **Audio USB**: **off / entrée (in) / sortie (out) / entrée + sortie** (default: **out**).
  - *out*: the computer (or an iPhone, an iPad) **records** the FM-1: stereo, 16-bit, 44.1 kHz, before the MASTER
    knob, with the PUNCH IN effects;
  - *in*: the computer, or a USB host device (OP-1 Field, iPad), **plays into** the FM-1;
  - *in + out* asks you to confirm with **SEL** (the sound can loop).
  - The change takes effect after a second: the FM-1 disconnects and reconnects by itself.

**Big Screen**: the [FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror) app (Mac, Windows, Linux, Android)
shows the FM-1's screen big over the USB cable. Nothing to set: open the app, the screen appears. When nobody is
watching, nothing is sent. On Windows, close Big Screen to use another MIDI app.

## 10. Known issues

- **Bluetooth, from the FM-1 to the OP-1 Field**: the OP-1 plays the FM-1 fine, but the FM-1 can't send it notes or
  clock. The MIDI page says whether the connected device "receives and sends" or "receives only". Reports with
  other Bluetooth MIDI devices are welcome.
- Sound load: with many voices and effects at once, lower the polyphony (the load is shown).

A problem, an idea? Open an issue: https://github.com/rod001-cmd/Harmodin/issues
