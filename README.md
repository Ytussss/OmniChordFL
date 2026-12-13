# OmniChord FL

Instrument VST3 inspiré de l'Omnichord, pour FL Studio (Windows).

## Fonctionnement
- **Grille d'accords 3 x 12** : Majeur / Mineur / 7e, en cycle des quintes. Maintenir un bouton joue l'accord (pad), glisser change d'accord.
- **Strumplate** : 12 touches. Glisser la souris dessus joue l'arpège (son pincé) sur les notes de l'accord courant.
- **AUTO ARP** : joue l'arpège tout seul tant qu'un accord est tenu (rate 1/4 à 1/32, patterns Up / Down / Up-Down / Random, synchronisé au tempo de FL).
- **HOLD** : l'accord continue après avoir relâché le bouton.

## Jouer depuis le piano roll (canal MIDI 1)
| Notes | Rôle |
|---|---|
| C2-B2 (36-47) | accords majeurs, racine = nom de la note |
| C3-B3 (48-59) | accords mineurs |
| C4-B4 (60-71) | accords de septième |
| C5-B5 (72-83) | 12 touches de la strumplate |

## Sorties séparées (accords / arpège)
Le plugin a 3 sorties stéréo : **Mix**, **Chords**, **Arp**.
Dans FL Studio : roue dentée du plugin (en haut à gauche de la fenêtre) > onglet *Wrapper* > *Processing* > **Set** (ou "Sorties") : assigner Chords et Arp à des pistes de mixer différentes, puis les traiter ou les rendre séparément.

## Extraire les audios
- Bouton **REC STEMS** : enregistre en direct 3 fichiers WAV 24 bits : `_mix`, `_chords`, `_arp` dans `Documents/OmniChordFL`.
- La zone **Drag last take** permet de glisser les 3 fichiers directement dans le playlist/Channel sampler de FL.
- Bouton **Open folder** : ouvre le dossier.

## Compiler
Prérequis : CMake 3.22+, Visual Studio 2022 (charge de travail C++), Git.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target OmniChordFL_VST3

Le plugin est généré dans `build/OmniChordFL_artefacts/Release/VST3/OmniChord FL.vst3`.
Copiez ce dossier dans `C:\Program Files\Common Files\VST3`, puis dans FL Studio : *Options > Manage plugins > Find installed plugins*.

Sans Visual Studio : poussez le dossier sur un dépôt GitHub, le workflow `.github/workflows/build.yml` compile le VST3 Windows et le propose en téléchargement (onglet Actions > Artifacts).

Une cible *Standalone* est aussi générée pour tester hors de FL.
