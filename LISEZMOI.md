# Harmodin

**Séquenceur d'accords et synthé pour le M-VAVE FM-1** · *[English version: README.md](README.md)*

> **Bêta publique (v0.38.1).** Ça marche et ça a beaucoup tourné, mais il peut rester des défauts. Avant d'essayer,
> sauvegardez vos sons du FM-1 et lisez comment revenir au firmware officiel (moins d'une minute, voir le guide).

L'Harmodin fait du FM-1 une machine à harmonies : on écrit une grille d'accords, **ChordGPT** propose les accords
suivants selon un style, et un **séquenceur euclidien**, un **arpégiateur** et une **basse qui suit les accords**
la jouent sur trois voix DX7, avec des effets et des **PUNCH IN** joués au clavier.

## Ce qu'il y a dedans

- **HARMONIE** : une grille d'accords qu'on édite au clavier (jouer un accord, appuyer sur REC ; couper, coller,
  déplacer, changer la durée). Trois modes de clavier : normal, saisie d'accords à la ChoralRoot, fondamentale à gauche.
- **CHORDGPT** : des propositions d'accords apprises sur un corpus de vrais morceaux (9 styles, « Caractère » de
  normal à bizarre, densité, variation, transformer). Il propose un accord ou remplit les vides.
- **SEQ / ARP** : rythme euclidien des accords, arpège et basse qui suivent l'harmonie.
- **Son** : trois instruments DX7 (accords, arpège, basse) tirés de la banque d'usine du FM-1 (128 sons),
  avec enveloppe, filtre, LFO, enveloppe de modulation, écho, réverbe, chorus, saturation et table de mixage.
- **PUNCH IN** (SEL + FX) : 24 touches, chacune un effet réglable (repeat, reverse, roll, flex, grains, tape stop /
  start, pitch, glissandos, gate, pump, filtres, phaser, flanger, ring, wow, vinyle), plus les coupures par instrument.
- **8 mémoires de morceau** gardées dans le FM-1, et une **page de sauvegarde** pour les enregistrer / les remettre
  depuis un ordinateur.
- **Connectique** : MIDI USB (horloge en entrée / sortie, notes sur 1 ou 3 canaux), entrée MIDI jack, MIDI Bluetooth,
  **audio USB** (l'ordinateur enregistre le FM-1, ou joue dedans) et **Big Screen** (l'écran du FM-1 en grand sur
  l'ordinateur).

## Pour commencer

Tout est dans le guide : **[Guide en français](docs/guide-fr.md)** · [English guide](docs/guide-en.md)

En bref : téléchargez `harmodin-0.38.1.fwsc` dans les [Releases](../../releases), ouvrez la page de l'Harmodin dans
Chrome ou Edge, branchez le FM-1 en USB, *Install*.

## En plugin VST3 (Mac, en test)

L'Harmodin existe aussi en instrument VST3 pour Ableton Live sur Mac : le même firmware, avec la façade du FM-1 à
l'écran. Installation et utilisation : [plugin/LISEZMOI-VST3.md](plugin/LISEZMOI-VST3.md). Le plugin est construit
par GitHub (onglet Actions, « Harmodin VST3 (Mac) »).

## Le compiler soi-même

L'Harmodin est construit sur [foma](https://github.com/konsumer/foma) : Docker démarré, `./fm1 dev` (Windows :
`fm1.cmd dev`) le compile, le fait tourner dans un émulateur sur http://localhost:8000 et l'installe depuis cette
page. La plateforme, ses options et les règles de la puce : [docs/foma.md](docs/foma.md) (en anglais).

## Remerciements

Fait par Rodney (rod001-cmd), écrit avec Claude (Anthropic), en « vibecoding ».

Il repose sur le travail de nombreux développeurs du FM-1 : [foma](https://github.com/konsumer/foma) (konsumer),
[Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments), [SLOOP](https://github.com/isod89/sloop-fm1),
[Dinghy](https://github.com/zvenson/dinghy), [X0X](https://github.com/charlesvestal/fm1-x0x), la couche graphique de
ChoralRoot FM-1, CoralFlower, [Dark-1](https://github.com/sparky480v/Dark-1) (motifs FLEX), [fm1_open](https://github.com/m-vave/fm1_open)
de M-VAVE (moteur DX7, issu de MSFA / Dexed), [Optimist](https://github.com/w0ts/optimist) (Bluetooth) et
[FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror). Merci à tous.

## Licence

GPL-3.0-only ([LICENSE](LICENSE)). Qui a écrit quoi, et les parties de tiers : [LICENSING.md](LICENSING.md).

« M-VAVE » et « FM-1 » appartiennent à leurs propriétaires. Ce projet n'est ni fait ni approuvé par eux. Sans garantie.
