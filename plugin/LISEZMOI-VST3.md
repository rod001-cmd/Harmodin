# Harmodin VST3 (Mac)

L'Harmodin du FM-1 en instrument VST3, pour Ableton Live (ou tout logiciel qui accepte les VST3).
C'est le même firmware que sur le FM-1 : mêmes pages, mêmes menus, mêmes sons. La fenêtre montre la façade du FM-1.

## Installation

1. Copier `Harmodin.vst3` dans le dossier `~/Library/Audio/Plug-Ins/VST3`
   (dans le Finder : menu Aller > Aller au dossier…, coller le chemin).
2. Le plugin n'est pas signé par Apple. Une seule fois, dans le Terminal :
   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/Harmodin.vst3
   ```
3. Dans Live : Réglages > Plug-ins, activer « Utiliser les dossiers système VST3 », puis « Rescanner ».
   L'Harmodin apparaît dans Plug-ins > Harmodin.

## Utilisation

- **Clavier MIDI** : les notes jouent les touches du FM-1 (repliées sur ses 2 octaves, de fa à sol).
- **Souris** : clic sur un bouton ou une touche = appui ; **clic droit** (ou Ctrl-clic) = rester enfoncé
  (un second clic droit relâche) ; **Maj-clic** = avec SEL tenu ; **molette** ou glisser sur un bouton rond = le tourner.
- **Tempo de Live** : dans l'Harmodin, régler l'horloge sur **externe** : il suit alors le tempo et la lecture de Live
  (lecture / arrêt compris).
- **Sauvegarde** : les mémoires et les réglages de l'Harmodin sont gardés dans le projet Live.
- Une seule Harmodin par projet : une deuxième instance reste muette et l'indique.

Pas encore : sortie MIDI vers Live, paramètres automatisables.
