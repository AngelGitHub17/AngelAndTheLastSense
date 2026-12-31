# Angel and the Last Sense

Jeu d'horreur **Nintendo 3DS** (homebrew). Histoire et personnages imaginés par **DidiKaria** (NounoursCorp).
C'est la suite d'[Angel and the Stolen Voices](https://github.com/AngelGitHub17/AngelAndTheStolenVoices), dans une continuité à part.

Une chose sans visage vole les sens de la famille, un par un. Ce qu'ils perdent, elle le gagne.

> Projet en cours de développement — **démo** : le prologue, toute la zone 1 (la forêt aux cloches), la zone 2 (le sanatorium) et la première moitié de la zone 3 (le grand hôtel fermé).

![Captures de la démo](conception/apercu.png)

## Jouer

Il faut une 3DS ou 2DS avec un custom firmware (Luma3DS) : le `.cia` avec FBI, ou le `.3dsx` dans `/3ds/` sur la carte SD.

| Touche | Action |
|---|---|
| Pad circulaire | Bouger |
| L / R (ou stick C) | Tourner la caméra |
| A (ou écran tactile) | Agir, parler |
| B (maintenir) | Courir |
| Y (ou écran tactile) | L'œil d'Angel, lancer une pierre avec Niko, toucher un mur avec Blue, sauter avec Elior (maintenir, puis lâcher) |
| X | Allumer ou éteindre la lampe (dans l'hôtel) |
| Y au menu | Choisir une zone déjà atteinte |
| START | Pause |
| SELECT | Images par seconde |

Le micro mesure le bruit de la pièce au lancement, puis écoute pendant le dîner, à la chapelle, pendant la fuite dans la forêt dans le dortoir, dans les sous-sols et à l'hôtel. Le son n'est jamais enregistré ni envoyé.
La caméra intérieure sert une seule fois, dans la salle d'examen. L'image reste dans la console : une photo est gardée sur la carte SD (`sdmc:/3ds/AngelLastSense/photo.bin`), elle n'est jamais envoyée.
La partie se sauvegarde aux veilleuses (`sdmc:/3ds/AngelLastSense/partie.sav`).

À la fin de la zone 1, le jeu devient complètement muet : c'est voulu.

Pas de son dès le menu ? Menu Rosalina (L + Bas + SELECT), *Miscellaneous options*, *Dump DSP firmware*, puis relancer le jeu.

## Compiler

Prérequis : [devkitARM](https://devkitpro.org/) avec `3ds-dev`. Python 3 avec `numpy` et `pillow` pour refaire les données.

```sh
make                    # build/jeu.3dsx
make donnees            # refait modèles 3D, décors, sons et icône (à lancer après une modification dans outils/)
cia/faire_cia.sh base   # jeu complet, crée aussi base-X.Y.json (makerom nécessaire)
cia/faire_cia.sh maj    # mise à jour : seulement ce qui a changé depuis le dernier jeu complet
```

### Publier une version : automatique

1. Écrire la partie `## X.Y` dans `nouveautes.md`.
2. Changer `version.txt` et envoyer sur `main`.

GitHub compile, puis crée la release `vX.Y`. NounoursStore la trouve tout seul.
C'est toujours un jeu complet : les petites mises à jour ne sont pas prises en compte sur une vraie 3DS (`maj_natives` dans `paquet.json`).
La toute première release se lance à la main : onglet *Actions*, *Publier la version*, *Run workflow*.

Ne jamais changer `UniqueId` dans `cia/jeu.rsf`. Dans le code, ouvrir les données avec `majOuvrir` ou `majChemin` (`source/maj.h`), jamais avec `romfs:/`.
Garder `romfs/` et les `base-X.Y.json` dans le dépôt.

- `romfs/textes.txt` : dialogues et mise en scène
- `outils/` : générateurs (modèles, sons, interface)
- `source/` : le jeu et son éclairage

Test automatique : `make SUF=_test DEF=-DAUTOTEST=1`, un robot joue la démo du début à la fin (journal dans `sdmc:/lastsense_test.txt`).

Moteur repris d'Angel and the Stolen Voices.
Polices : Jersey 15 et Cinzel, licence SIL OFL (`gfx/licences/`).
