# Guide de l'Harmodin (v0.38.1, bêta)

*[English guide](guide-en.md)*

1. [Avant de commencer](#1-avant-de-commencer)
2. [Installer l'Harmodin](#2-installer-lharmodin)
3. [Revenir au firmware officiel](#3-revenir-au-firmware-officiel)
4. [Premier morceau en 5 minutes](#4-premier-morceau-en-5-minutes)
5. [La logique des commandes](#5-la-logique-des-commandes)
6. [Les pages](#6-les-pages)
7. [PUNCH IN](#7-punch-in)
8. [Mémoires et sauvegardes](#8-mémoires-et-sauvegardes)
9. [MIDI, Bluetooth, audio USB, Big Screen](#9-midi-bluetooth-audio-usb-big-screen)
10. [Problèmes connus](#10-problèmes-connus)

Depuis la v0.38, l'écran est **en anglais par défaut** : REGLAGES / SETTINGS → **Language / Langue** pour passer en
français. Ce guide donne les noms français.

---

## 1. Avant de commencer

Il vous faut :

- un **M-VAVE FM-1** et un câble USB **de données** (certains câbles ne font que charger) ;
- un ordinateur avec **Chrome** ou **Edge** (Firefox et Safari ne savent pas parler au FM-1 en MIDI SysEx) ;
- le fichier **`harmodin-0.38.1.fwsc`**, dans les [Releases](../../../releases) du dépôt.

Fermez les autres logiciels qui utilisent le FM-1 en MIDI (DAW, Big Screen, éditeurs) pendant l'installation :
sous Windows, un seul logiciel à la fois peut ouvrir le FM-1.

> Installer l'Harmodin remplace le firmware du FM-1. Les mémoires de l'Harmodin et celles du firmware officiel ne
> sont pas les mêmes : sauvegardez vos sons officiels avant, avec l'outil de M-VAVE.

## 2. Installer l'Harmodin

1. Ouvrez la **page de l'Harmodin** (émulateur, installation, secours) :
   https://rod001-cmd.github.io/Harmodin/
2. Branchez le FM-1 en USB, allumé.
3. Onglet **Install** : choisissez le fichier `harmodin-0.38.1.fwsc` (ou la version de la page), puis suivez les
   indications. Le navigateur demande l'autorisation d'accéder aux appareils MIDI : acceptez.
4. Le FM-1 redémarre sur l'écran de démarrage de l'Harmodin.

Si l'installation s'arrête (« loader did not appear ») : débranchez / rebranchez le FM-1, rechargez la page (F5) et
relancez *Install* : il reprend là où il s'était arrêté.

Vous pouvez aussi **essayer l'Harmodin sans rien installer** : l'onglet *Emulator* de la même page le fait tourner
dans le navigateur (écran, touches, son ; ni Bluetooth ni audio USB).

## 3. Revenir au firmware officiel

Onglet **Rescue** de la même page, carte *Back to the official firmware* :

1. téléchargez le firmware officiel V15 de M-VAVE (lien sur la page, ou sur m-vave.com/download) ;
2. choisissez ce fichier sur la page (il est vérifié avant toute écriture) ;
3. branchez le FM-1 et cliquez sur *Install the official firmware*. C'est fait en moins d'une minute.

Si le FM-1 ne démarre plus : éteignez-le, **tenez OCT-** et rallumez-le. L'écran affiche *USB RESCUE* : c'est le
mode de secours, depuis lequel l'onglet Rescue (ou Install) fonctionne.

## 4. Premier morceau en 5 minutes

1. Au démarrage, vous êtes sur **HARMONIE** : la grille d'accords, l'accord sous le curseur en grand.
2. **Écrire un accord** : jouez un accord au clavier, gardez les touches enfoncées et appuyez sur **REC**. Il
   s'écrit dans la case du curseur. **SELECT** déplace le curseur.
3. **Laisser ChordGPT proposer** : **SEL + REC** (court) propose un accord dans la case choisie ;
   **SEL + REC** (long) remplit toutes les cases vides. Réessayez autant de fois que vous voulez.
4. **PLAY** : lecture / arrêt. Les accords jouent sur le rythme de **SEQ**, avec l'arpège et la basse d'**ARP**.
5. Tournez **KNOB1-4** (filtre, résonance, modulation, départs d'effets) pendant la lecture.
6. **SEL + FX** : le mode PUNCH IN ; jouez les touches pour les effets. Un bouton de menu en sort.
7. **SAVE** : sauve le morceau (si aucune mémoire n'est choisie, la page SAUVEGARDE s'ouvre).

## 5. La logique des commandes

Partout, la même règle :

| Commande | Rôle |
| --- | --- |
| **SELECT** (encodeur) | choisir : le paramètre, la case, la mémoire |
| **ALGORITHM** (encodeur) | modifier la valeur choisie (sur une ligne « action » : tourner à droite = exécuter) |
| **Bouton du menu, de nouveau** | page ou partie suivante du même menu |
| **PRESETS** | réservé au **son** (pour ne pas perdre un son en cours par erreur) |
| **KNOB1-4** | le son, en direct : cutoff, résonance, KNOB3 au choix (défaut : enveloppe de filtre), départs d'effets |
| **OCT- / OCT+** | octave du clavier |
| **SEL + OCT- / OCT+** | court : couper / coller ; long : annuler / rétablir |
| **SEL tenu + SELECT** | étendre la sélection ; **SEL seul** : une seule case |
| **SEL tenu + PLAY** | lire seulement la sélection, en boucle |
| **REC** | à l'arrêt : écrit l'accord tenu dans la sélection (sans touche : écouter la case) ; en lecture : arme l'enregistrement à la volée |
| **SEL + REC** | ChordGPT : court = proposer, long = remplir les vides |
| **SAVE** | sauver dans la mémoire en cours ; **SEL tenu + SAVE** : tout remettre à zéro (SAVE pour valider, SEL pour annuler) |

Les réglages numériques **accélèrent** : les premiers crans vont un par un, puis plus vite.

## 6. Les pages

| Bouton | Pages (appuis successifs) | Contenu |
| --- | --- | --- |
| **HOME** | HARMONIE → RÉGLAGES → SAUVEGARDE → MIDI | la grille ; tempo, mesure, longueur, métronome, gamme, clavier ; les mémoires ; le MIDI |
| **GLO** | CHORDGPT (2 parties) | style (pop, blues, bossa, jazz, soul, neo-soul, gospel, funk, film), Caractère, gamme, densité, variation, transformer |
| **SEQ** | SEQ (2 parties : les pas, les réglages) | coups, pas, rotation, accents, fantômes, résolution, durée, redémarrage, humain |
| **ARP** | ARP | arpège, motif, sens, résolution, octaves, basse, swing… (l'arpège et la basse dessinés) |
| **ENV** | enveloppe accords, arpège, basse, puis enveloppe de filtre de chacun | la forme est dessinée ; « Revenir au son » |
| **EDIT** | accords, arpège, basse | son DX7, volume, octave, polyphonie, glide, filtre… ; « Annuler retouches » |
| **LFO** | LFO, ENV MOD, DESTINATIONS | forme, vitesse, synchro tempo ; enveloppe de modulation ; ce que module quoi |
| **FX** | MIX, ÉCHO, RÉVERBE, CHORUS, SATURATION | table de mixage (volume, octave, départs), puis réglages et départs de chaque effet |

**HARMONIE** en détail : SEL tenu + PRESETS = déplacer la sélection ; SEL tenu + ALGORITHM = sa durée ;
**ALGORITHM seul = le mode du clavier** :

- **normal** : une touche, une note ;
- **ChoralRoot** : F3-B3 choisissent le type d'accord (6, DIM, m7, MIN, M7, MAJ, 9 ; MIN + MAJ = SUS), C4-G5 la
  fondamentale (seules : une note) ;
- **fondamentale à gauche** : F3-E4 choisissent la fondamentale, F4-G5 jouent un accord par touche.

Avec **Lock** (dans RÉGLAGES), le type d'accord reste choisi.

## 7. PUNCH IN

**SEL + FX** ouvre le mode PUNCH IN : le clavier ne joue plus de notes, chaque touche lance un effet **tant qu'on
la tient**. **SEL tenu + touche** verrouille l'effet (ou le libère). N'importe quel bouton de menu quitte le mode.

- **F#3, G#3, A#3** : couper les accords, l'arpège, la basse.
- Les 24 autres touches sont **réglables** : jouez une touche pour la choisir, **SELECT** change son effet,
  **ALGORITHM** sa valeur. Les réglages sont gardés avec le morceau.
- **KNOB1** filtre, **KNOB2** crush, **KNOB3** throw (envoi vers l'écho / la réverbe), **KNOB4** profondeur.

| Famille (couleur) | Effets |
| --- | --- |
| cyan (rejoue ce qui vient de passer) | REPEAT, REVERSE, ROLL, FLEX (27 motifs), GRAINS |
| orange (hauteur, bande) | TAPE − (arrêt de bande), TAPE +, PITCH ±12, quinte + / −, octave + / − (glissandos) |
| jaune | GATE, PUMP |
| vert | LPF, HPF, SWEEP, RISER, WAH |
| rose | PHASER, FLANGER, RING, WOW, VINYL |

Par défaut : F3-C4 REPEAT 1/4 à 1/64, C#4 REVERSE, D4 ROLL, D#4 FLEX, E4 LPF, F4 HPF, F#4 GATE, G4 FLEX, G#4 / A4
TAPE −, A#4 TAPE +, B4 / C5 quinte + / −, C#5 / D5 octave + / −, D#5 PITCH +12, E5 PHASER, F5 FLANGER, F#5 PUMP,
G5 GRAINS. Les modulations s'additionnent ; parmi les effets cyan, c'est le dernier appuyé qui joue.

## 8. Mémoires et sauvegardes

**Dans le FM-1** : page **SAUVEGARDE** (HOME, 3e appui). **SELECT** = la mémoire (M1-M8), **ALGORITHM** = l'option
(sauver, charger, effacer, nouveau morceau), **SEL** pour choisir, **SEL** pour valider. **SAVE** sauve directement
dans la mémoire en cours. Sauvez à l'arrêt : l'écriture coupe le son un court instant. Au démarrage, le dernier
morceau sauvé est rechargé.

**Sur l'ordinateur** : la page **sauvegardes**, https://rod001-cmd.github.io/Harmodin/sauvegardes.html
(Chrome ou Edge, FM-1 branché en USB, Big Screen et logiciels MIDI fermés) :

- **Enregistrer tout** : les 8 mémoires et les sons U1-U16 dans un fichier `.json` ;
- **Remettre** un fichier complet ;
- **Exporter / importer** une seule mémoire (pour échanger un morceau).

## 9. MIDI, Bluetooth, audio USB, Big Screen

Page **MIDI** (HOME, 4e appui) :

- **Horloge** : interne, suit l'USB, suit le jack, suit tout ; **Envoi horloge** (USB).
- **Sortie accords / arpège / basse / clavier** : un canal 1-16 chacun, ou coupée (un seul canal pour tout, ou trois
  pour trois pistes de votre DAW / séquenceur).
- **Entrée notes** : tous canaux, un canal, ou coupée. **Son interne** : oui / non.
- **Bluetooth MIDI** : oui / non. Le FM-1 apparaît sous le nom **HARMODIN** suivi de 4 caractères. Sur Mac :
  Configuration audio et MIDI → Studio MIDI → bouton Bluetooth → Connecter. **Oublier appairages** au besoin.
- **Audio USB** : **off / entrée / sortie / entrée + sortie** (défaut : **sortie**).
  - *sortie* : l'ordinateur (ou un iPhone, un iPad) **enregistre** le FM-1 : stéréo, 16 bits, 44,1 kHz, avant le
    potard MASTER, avec les PUNCH IN ;
  - *entrée* : l'ordinateur, ou un appareil hôte USB (OP-1 Field, iPad), **joue dans** le FM-1 ;
  - *entrée + sortie* demande une validation par **SEL** (le son peut boucler).
  - Le changement s'applique au bout d'une seconde : le FM-1 se débranche et se rebranche tout seul.

**Big Screen** : l'appli [FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror) (Mac, Windows, Linux, Android)
affiche l'écran du FM-1 en grand par le câble USB. Rien à régler : ouvrez l'appli, l'écran apparaît. Quand personne
ne regarde, rien n'est envoyé. Sous Windows, fermez Big Screen pour utiliser un autre logiciel MIDI.

## 10. Problèmes connus

- **Bluetooth, du FM-1 vers l'OP-1 Field** : l'OP-1 pilote bien le FM-1, mais le FM-1 n'arrive pas à lui envoyer
  notes et horloge. La page MIDI indique si l'appareil connecté « reçoit et envoie » ou « reçoit seulement ».
  Vos retours avec d'autres appareils Bluetooth MIDI sont les bienvenus.
- Charge du son : avec beaucoup de voix et d'effets à la fois, baissez la polyphonie (la charge est affichée).

Un problème, une idée ? Ouvrez une *issue* sur le dépôt : https://github.com/rod001-cmd/Harmodin/issues
