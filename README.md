# BassForge — synthé VST3 pour la bass music (jump up → riddim)

Synthé de basse polyphonique / mono / legato, pensé pour les wobbles, les « yoi », les growls, les reese et les stutters riddim.
Tous les paramètres (≈ 110) sont automatisables dans Ableton.

![interface](BassForge-interface.png)

---

## 1. Obtenir le plugin (.vst3)

### Option A — sans rien installer (recommandé) : GitHub compile pour toi
1. Crée un dépôt sur GitHub (privé, c'est bien) et envoie-y tout le contenu de ce dossier
   (glisser-déposer dans « Add file → Upload files » marche, **y compris le dossier `.github`**).
2. Onglet **Actions** → le workflow « Build BassForge » se lance tout seul (≈ 10–15 min).
3. Quand il est vert, en bas de la page du run : télécharge **BassForge-Windows** ou **BassForge-macOS**.
4. Dézippe, tu obtiens `BassForge.vst3`.

### Option B — compiler sur ton PC
- **Windows** : Visual Studio 2022 (charge de travail « Développement Desktop C++ ») + CMake.
- **Mac** : Xcode + CMake (`brew install cmake`).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target BassForge_VST3
```
Le plugin sort dans `build/BassForge_artefacts/Release/VST3/`.
Ajoute `-DBF_COPY_AFTER_BUILD=ON` pour qu'il soit copié directement dans le dossier VST3 système.

## 1 bis. Version autonome (sans Ableton)
Dans le même téléchargement, le dossier **Standalone** contient `BassForge.exe` (Windows) ou `BassForge.app` (Mac).
- Double-clic pour lancer. Windows peut afficher « Windows a protégé votre ordinateur » (application non signée) → *Informations complémentaires* → *Exécuter quand même*.
- Bouton **Options** (en haut à gauche) → choisis ta sortie audio (prends ASIO/WASAPI et un buffer de 256 ou moins pour peu de latence) et coche ton clavier MIDI s'il y en a un.
- Sans clavier MIDI : joue avec le **clavier de l'ordi (AZERTY)** — touches blanches `Q S D F G H J K L M`, noires `Z E  T Y U  O P` — ou à la souris sur le clavier à l'écran. **OCT − / OCT +** pour changer d'octave.

## 2. L'installer dans Ableton
| Système | Copier `BassForge.vst3` dans |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` |
| Mac | `~/Library/Audio/Plug-Ins/VST3/` (AU : `~/Library/Audio/Plug-Ins/Components/`) |

Puis Ableton → **Préférences → Plug-ins** → active « Utiliser le dossier système VST3 » → **Rescan**.
BassForge apparaît dans *Plug-ins → Lilian Bennet*.

**Mac uniquement** : le plugin n'est pas signé. Si macOS le bloque, dans le Terminal :
```bash
xattr -cr ~/Library/Audio/Plug-Ins/VST3/BassForge.vst3
```

---

## 3. Architecture du son

```
OSC A ─┐  (FM B→A)
OSC B ─┼─► DIST (pré) ─► FILTRE ─► DIST (post) ─► AMP ENV ─► OTT ─► REVERB ─► MASTER/CLIP
SUB  ──┤
NOISE ─┘          ▲ tout est modulable via la MOD MATRIX (8 slots)
```

### Oscillateurs A & B (wavetables anti-aliasées)
- **Wave** : morphing continu sur 8 formes → Sine, Triangle, Saw, Square, Pulse, **Yoi** (formants vocaux), **Metal**, **Growl**.
- **Warp** (8 modes, c'est là que la variété arrive) : Sync, Bend +/−, Squeeze (PWM), Mirror, Quantize (bit-step), Self PM.
- **Unison** 1–8 voix + Detune (étalé en stéréo), Oct / Semi / Fine, Level.
- **FM B>A** : l'osc B module la phase de A (growls, sons « métal »). B peut être à 0 en niveau et servir juste de modulateur.
- **Sub** : sine / square / triangle à −1 ou −2 octaves, toujours mono et centré.

### Filtre (8 types)
LP 12, LP 24, BP, HP, Notch, **Formant** (voyelles A-E-I-O-U via « Vowel », le cutoff décale les formants), **Comb +/−** (accordé par le cutoff).
Drive pré-filtre, Key Track.

### Distorsion (7 types)
Soft, Hard, Fold (wavefolder), Tube (asymétrique), Bitcrush, Downsample, Rectify. Placement avant ou après le filtre (« Post Filter »).

### Modulation
- **2 LFO** : 8 formes (dont S&H, Smooth Random, Exp Down), synchro tempo de 4/1 à 1/32T (pointés et triolets), ou en Hz libre.
  - *Retrig ON* : le LFO repart à chaque note (wobble « attaché » à la note).
  - *Retrig OFF + Sync* : le LFO est calé sur la **grille d'Ableton** (wobble verrouillé sur le temps).
- **Mod Env** (ADSR) et **Amp Env** (ADSR + sensibilité vélocité).
- **Mod Matrix 8 slots** : Source → Destination × Amount (−1 à +1).
  - Sources : LFO 1/2, Mod Env, Amp Env, Velocity, Mod Wheel, Key, Macro 1-4, Note Rnd (aléatoire par note).
  - Destinations : A/B Wave, A/B Warp, A/B Pitch (±24 demi-tons), A/B Level, FM, Sub, Noise, Cutoff (±8 octaves), Resonance, Vowel, Drive, Dist Mix, Detune, Volume (gate/stutter), Pan.
  - Plusieurs slots peuvent viser la même destination : les modulations s'additionnent.

### Macros (faites pour l'automation)
Les slots 5 à 8 sont pré-câblés : **M1 → Cutoff, M2 → Drive, M3 → Wave A, M4 → FM**.
Tu peux les recâbler où tu veux. Dans Ableton, automatise les macros plutôt que 10 paramètres séparés.

### Voix
Poly (1–16 voix), Mono, Legato (enveloppes non redéclenchées quand les notes se chevauchent) + Glide + Pitch Bend range (mets 12 ou 24 pour les dives).

### FX
- **OTT** : compression multibande haut/bas (3 bandes) façon OTT — le son « en avant » typique dubstep.
- Reverb, Master, **Soft Clip** (sécurité anti-clip).

### Variation
- **RANDOM** : génère un son complet dans des plages musicales (divisions 1/8, 1/16, triolets…).
- **MUTATE** : petite variation autour du son actuel. Clique plusieurs fois pour faire « dériver » un patch.

---

## 4. Presets d'usine
Init · JU Wobble 1-8 · JU Talking Hoover · Riddim Square Yoi · Riddim Stutter · Neuro Reese · FM Growl · Tearout Screech · Pure Sub · Classic Wub · Pitch Dive Drop · Metal Bite · Bitcrush Wob 1-8T · Self PM Riddim Lead

Ils sont aussi listés comme « programmes » dans le menu du plugin d'Ableton. Pour sauvegarder tes propres sons : enregistre le device dans un **rack** ou un **preset Ableton** (.adv) — l'état complet est sauvegardé avec le projet.

## 5. Automation dans Ableton
1. BassForge a moins de 128 paramètres : ils sont **tous visibles directement** dans les sélecteurs d'automation d'Ableton (noms clairs : « Osc A Wave », « LFO 1 Division », « Macro 1 »…).
2. Le plus rapide : bouge un potard dans le plugin, puis dans l'arrangement choisis « BassForge → *dernier paramètre touché* ».
3. Dessine l'automation dans l'arrangement ou en enveloppes de clip (idéal pour des wobbles qui changent à chaque mesure).
4. Astuce riddim : automatise **LFO 1 Division** (1/8 → 1/16 → 1/8T) et **Macro 3** (wave) pour changer de « mot » à chaque temps.
5. Les macros + Configure permettent de les mapper sur un contrôleur MIDI ou un rack Ableton.

## 6. Recettes rapides
- **Wobble jump up** : Saw + Square −1 oct, LP 24, LFO 1 en 1/8 Sine → Cutoff +0.55, Dist Soft, Legato + Glide 50 ms.
- **Yoi riddim** : Square + Warp Squeeze, filtre Formant, LFO → Vowel, Dist Hard post-filtre, OTT 60 %.
- **Stutter** : LFO en Square 1/16 → Volume −1.
- **Growl** : wave Growl, FM B>A 0.3, LFO Saw Down → FM, Fold post-filtre.
- **Reese** : 2 × Saw unison 6, detune 0.45–0.5, LP 24 ~900 Hz, LFO lent → Detune.
- **Pitch dive** : Mod Env (decay 500 ms) → A Pitch +0.5.

---

## 7. Fichiers
```
Source/Params.h          tous les paramètres + listes (formes, filtres, sources…)
Source/Wavetable.h       génération des 8 wavetables anti-aliasées
Source/Voice.h           une voix : osc, warp, FM, dist, filtres, LFO, matrice
Source/FX.h              OTT 3 bandes, DC blocker, soft clip
Source/Presets.h         presets d'usine (facile d'en ajouter)
Source/PluginProcessor.* moteur, gestion des voix/MIDI, random/mutate
Source/PluginEditor.*    interface
Tools/Render.cpp         outil de test : rend tous les presets en WAV (-DBF_BUILD_RENDER=ON)
```
Construit avec JUCE 8 (téléchargé automatiquement par CMake). JUCE est gratuit pour un usage perso ; pour vendre le plugin, vérifie la licence JUCE.
