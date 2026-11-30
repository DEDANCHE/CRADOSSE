# CRADOSSE v1.25.0 — NTS-3 genericfx

[English](#english) · [Français](#français)

---

## English

**CRADOSSE** is a custom stereo 48 kHz `genericfx` unit for the **Korg Nu:Tekt NTS-3 kaoss pad kit** (logue SDK v2), designed as a permanent **Insert / Master Bus colorizer**. It chains 2× oversampled Tube/Tape/Transistor saturation, anti-aliased ADAA distortion, parallel VCA/opto-style bus compression, a mid/side vintage sampler crusher (4–16 bit with classic clock flavors like MPC60, S950, SP-1200, and Mirage), adaptive noise gating, AGC, and a unity-gain soft clipper. It ships with **20 curated presets** across 5 banks, leaves Touchpad X/Y unassigned and immune to raw touch events so other NTS-3 FX slots can be played freely, and maps **DRIVE** to the **FX DEPTH** slider.

The installable file is `cradosse.nts3unit` (user effect unit, not device firmware or a firmware update).

### Version

**v1.25.0** (`0x00011900U`)

Developer ID: `DD72` (`0x44443732U`, four ASCII characters).

### Parameters

**PRESETS** is the first parameter. It shows the current preset name and loads that preset when changed. If you modify any parameter away from the preset default, an asterisk `*` appears after the preset name (e.g. `CLEAN*`, `SP1200*`).

| # | Name | Type | Range | Role |
|---|------|------|-------|------|
| 0 | **PRESETS** | strings | 0–19 | Preset name (with `*` when modified) |
| 1 | DRIVE | % | 0–100 | Saturation drive (mapped to FX DEPTH slider, linear) |
| 2 | TYPE | strings | 0–2 | TUBE / TAPE / TRANS |
| 3 | DIST | % | 0–100 | Distortion drive |
| 4 | TONE | % | 0–100 | Distortion tone 500 Hz–16 kHz |
| 5 | COMP | % | 0–100 | Parallel compression amount (also raises ratio) |
| 6 | MIX | % | 0–100 | Parallel compression mix |
| 7 | RATE | % | 0–100 | Sample-rate reduction |

Bit depth is set by the preset and is not a separate parameter.

### Insert / Bus Routing on NTS-3

`CRADOSSE` is configured by default as an **Insert / Master Bus colorizer**:
- **Touchpad X and Y are unassigned by default** (`none`), and raw touchpad events (`unit_touch_event`) are ignored (no hidden XY morph, no accidental double-tap scene switch) so you can freely play other FX slots on the pad while `CRADOSSE` stays locked on your bus.
- **FX DEPTH slider** controls **DRIVE** (`0–100`, linear) to dial overall analog saturation warmth on the fly.
- **Recommended slot placement:** `FX4` (master bus / resampler glue) or `FX1` (source preamp / tone shaper), always in **series** (avoid pure parallel routing with un-delayed dry due to the ~2-sample 2× oversampling FIR latency).

### How to use presets

- Turn the **PRESETS** parameter knob to choose a preset (0 to 19).
- You can still tweak any parameter after loading a preset (or manually assign X/Y on the NTS-3 if desired). The preset name will indicate `NAME*`. The next preset change overwrites them.

### Presets (20)

Values are: **DRIVE / TYPE / DIST / TONE / COMP / MIX / RATE / Bits**.

#### Bank 1: Studio & Warmth
| # | Name | Values | Description |
|---|------|--------|-------------|
| 0 | CLEAN | 22 / Tube / 0 / 68 / 15 / 41 / 0 / 16 | Studio tube preamp & subtle parallel opto-compression. Transparent boot default. |
| 1 | VOCAL | 28 / Tube / 6 / 82 / 45 / 33 / 0 / 16 | Air presence boost (Tone 82) + leveling compression to make vocals and leads pop forward. |
| 2 | TAPE | 42 / Tape / 10 / 58 / 30 / 47 / 6 / 14 | Master reel-to-reel tape saturation with subtle analog flutter and high-frequency head damping. |
| 3 | DRUM | 48 / Tape / 22 / 52 / 78 / 39 / 4 / 16 | Heavy parallel compression bus glue (COMP 78) + tape drive for punchy, sustained drums. |

#### Bank 2: Vintage Analog Color & Crunch
| # | Name | Values | Description |
|---|------|--------|-------------|
| 4 | CASSET | 58 / Tape / 16 / 46 / 38 / 51 / 12 / 12 | 4-track lo-fi cassette tape: hot tape saturation, darker analog damping, nostalgic wobble. |
| 5 | SUB808 | 44 / Tube / 12 / 64 / 62 / 43 / 0 / 16 | Tuned for 808s and bass: 2nd harmonic tube overtones cut through small speakers while keeping 5 Hz sub clean. |
| 6 | ACID | 68 / Trans / 48 / 76 / 36 / 47 / 16 / 12 | Piercing diode overdrive with high sparkle (Tone 76) for 303 acid lines and resonant synth leads. |
| 7 | RODENT | 74 / Trans / 62 / 44 / 42 / 50 / 18 / 12 | Classic vintage op-amp hard-clipping distortion (RAT style pedal crunch) with sustained body. |

#### Bank 3: Legendary Samplers
| # | Name | Values | Description |
|---|------|--------|-------------|
| 8 | MPC60 | 36 / Trans / 12 / 60 / 26 / 42 / 32 / 12 | Akai MPC60 (1988): 12-bit ZOH downsampling (40 kHz nominal at default RATE), crisp transistor DAC punch, classic boom-bap boom. |
| 9 | S950 | 46 / Tape / 18 / 50 / 32 / 46 / 44 / 12 | Akai S950 (1988): 12-bit tape-warmth analog input stage (48 kHz nominal at default RATE), round analog filtering. |
| 10 | SP1200 | 54 / Trans / 24 / 38 / 34 / 48 / 58 / 12 | E-mu SP-1200 (1985): 12-bit gritty transistor DAC, dark filtering (38%), crunchy vintage ring (26.04 kHz nominal at default RATE). |
| 11 | MIRAGE | 48 / Trans / 20 / 42 / 28 / 46 / 52 / 8 | Ensoniq Mirage (1984): 8-bit vintage sampler grain with Curtis-style analog filter character. |

#### Bank 4: Lo-Fi Digital & Chiptune
| # | Name | Values | Description |
|---|------|--------|-------------|
| 12 | RADIO | 62 / Trans / 38 / 28 / 55 / 55 / 38 / 10 | Telephone / AM radio: bandpass-style boxy midrange with crunchy drive; great for intro drops and breaks. |
| 13 | GAME8 | 42 / Trans / 18 / 72 / 22 / 49 / 65 / 8 | Chiptune 8-bit: bright Game Boy / NES style square-wave downsampling with sparkling presence. |
| 14 | LOFI8 | 48 / Tape / 24 / 40 / 34 / 49 / 62 / 8 | Retro 8-bit sampler: darker, warmer 8-bit sample reduction with symmetric dither and tape compression. |
| 15 | CRUSH4 | 68 / Trans / 44 / 28 / 32 / 52 / 76 / 4 | Raw 4-bit sampler crusher: heavy staircase quantization for aggressive, percussive step texture. |

#### Bank 5: Heavy Distortion & Destruction
| # | Name | Values | Description |
|---|------|--------|-------------|
| 16 | FUZZ | 65 / Trans / 55 / 40 / 40 / 51 / 22 / 12 | Dense transistor fuzz with thick sustain and stage-aware dynamic stereo widening (+12%). |
| 17 | PUNCH | 38 / Tube / 18 / 62 / 75 / 40 / 0 / 16 | Aggressive VCA compressor slam with tube drive for extreme dynamic impact and punch. |
| 18 | HEAVY | 84 / Tube / 70 / 52 / 65 / 44 / 46 / 10 | Saturated tube into ADAA distortion with 10-bit grit for aggressive industrial synths and drums. |
| 19 | DEST | 92 / Trans / 86 / 34 / 60 / 50 / 78 / 6 | Total sound destruction: high drive, 6-bit clipping, and heavy sample reduction with stabilized feedback. |

### DSP chain

Input → 2× oversampled saturation with 4-tap cubic half-band interpolation, pre/de-emphasis & 9-tap half-band FIR decimator (Tube / Tape+wow+80 Hz head bump+dynamic HF / Transistor) → ADAA1 distortion (contractive stable feedback + tone + 80 Hz clarity HP + smooth wet curve up to 100%) → 6 dB soft-knee parallel compression (ratio 4:1→20:1, 150 Hz SC HPF, fast IEEE-754 gain law every 8 samples, smoothed makeup) → mid/side vintage sampler crusher (Zero-Order Hold, 100% DAC bit-depth active even at RATE=0, dual-quantizer crossfade, TPDF dither, mono-exact) → adaptive noise gate (reverb-tail friendly -62 dBFS floor, post-crusher for silent pauses, bypassed when idle) → progressive dynamic stereo width → smooth bus AGC (-9..+4.3 dB, gate-locked, click-free bypass) → 2× cubic-oversampled harmonic exciter (3.2 kHz high-pass sidechain, TYPE-crossfaded) → transparent 5 Hz DC block → NaN/Inf guard → unity-gain C1 soft clip.

### Comp Amount curve

COMP controls both threshold and ratio:

| COMP | Approx. ratio | Character |
|------|---------------|-----------|
| 0–25 | ~4:1 – 8:1 | Mild |
| 25–60 | ~8:1 – 14:1 | Classic parallel |
| 60–100 | ~14:1 – 20:1 | Aggressive |

Makeup gain affects the wet path only. MIX is a linear 0–100% wet control.

### Build the genericfx unit

1. Copy `header.c`, `unit.cc`, `fx.h`, and `config.mk` into a copy of the official SDK's `platform/nts-3_kaoss/dummy-genericfx` project, keeping its SDK Makefile.
2. Keep the configured developer ID `DD72` in `header.c` for CRADOSSE builds; use your own developer ID for a separately distributed fork.
3. Run `make` to compile the unit, then `make install` to place `cradosse.nts3unit` in the SDK project's installation directory.

The repository's own Makefile runs local DSP tests; it does not build the installable unit. The SDK's `make install` prepares the unit file locally; it does not transfer it to the device.

Load `cradosse.nts3unit` onto the NTS-3 using the **NTS-3 Sound Librarian**.
Do not use a firmware updater or flash intermediate `.bin` or `.hex` files.

Building requires logue SDK v2 and an ARM cross-compilation toolchain. Running the unit requires NTS-3 device firmware ≥ 1.0.0.

### Local DSP tests

Run `make test` (or `make sanitize` for UBSan + float-cast-overflow) with a C++11 compiler. The 69 native tests cover ABI layout, Insert-mode touchpad immunity, lock-free seqlock contention, DSP transitions, stereo preservation, crusher crossfades, reset and NaN recovery, distortion high-pass response, sustained dither, soft-clip monotonicity, tempo sync, 30 Hz sub-bass preservation, dynamic noise gating, and 20-preset FFT/sweep regressions.

### Files

- `header.c` — NTS-3 `genericfx` unit header and default Insert mappings (`DEV ID: DD72`)
- `unit.cc` — SDK v2 callbacks, 20 presets, lock-free seqlock, touchpad-immune Insert bridge
- `fx.h` — Stereo 48 kHz DSP engine
- `config.mk` — `logue-sdk` v2 unit build configuration
- `cradosse.nts3unit` — Prebuilt reproducible ARM Cortex-M7 unit for NTS-3 Sound Librarian
- `Makefile` & `tests/` — Native strict/UBSan test suite and host benchmark
- `VALIDATION_HARDWARE.md` — Recorded official SDK build hashes and NTS-3 hardware checklist
- `LICENSE` — GNU Affero General Public License v3.0

### License

This project is licensed under the **GNU Affero General Public License v3.0** (AGPL-3.0) — see the [LICENSE](LICENSE) file for details.

---

## Français

**CRADOSSE** est une unité `genericfx` stéréo 48 kHz sur mesure pour le **Korg Nu:Tekt NTS-3 kaoss pad kit** (logue SDK v2), conçue comme un **colorateur d'Insert / Bus Master permanent**. Elle enchaîne une saturation Tube / Bande / Transistor suréchantillonnée 2×, une distorsion ADAA anti-aliasing, une compression parallèle de bus (style VCA/opto), un bit/rate crusher de samplers vintage en mid/side (4–16 bits avec horloges classiques type MPC60, S950, SP-1200 et Mirage), un noise gate adaptatif, un AGC et un soft clipper à gain unitaire. Elle embarque **20 presets** répartis en 5 banques, laisse le Touchpad X/Y non assigné et immunisé aux événements tactiles bruts pour jouer librement les autres slots FX du NTS-3, et assigne **DRIVE** au slider **FX DEPTH**.

Le fichier installable est `cradosse.nts3unit` (unité d'effet utilisateur, pas un firmware ni une mise à jour firmware).

### Version

**v1.25.0** (`0x00011900U`)

Developer ID : `DD72` (`0x44443732U`, quatre caractères ASCII).

### Paramètres

**PRESETS** est le premier paramètre. Il affiche le nom du preset courant et charge ce preset dès qu'il est modifié. Si vous modifiez n'importe quel paramètre par rapport aux valeurs du preset, un astérisque `*` apparaît après le nom (ex. `CLEAN*`, `SP1200*`).

| # | Nom | Type | Plage | Rôle |
|---|-----|------|-------|------|
| 0 | **PRESETS** | strings | 0–19 | Nom du preset (avec `*` si modifié) |
| 1 | DRIVE | % | 0–100 | Drive de saturation (assigné au slider FX DEPTH, linéaire) |
| 2 | TYPE | strings | 0–2 | TUBE / TAPE / TRANS |
| 3 | DIST | % | 0–100 | Drive de distorsion |
| 4 | TONE | % | 0–100 | Tonalité de distorsion 500 Hz–16 kHz |
| 5 | COMP | % | 0–100 | Quantité de compression parallèle (augmente aussi le ratio) |
| 6 | MIX | % | 0–100 | Mix de compression parallèle |
| 7 | RATE | % | 0–100 | Réduction de fréquence d'échantillonnage |

La profondeur en bits est définie par le preset et ne constitue pas un paramètre séparé.

### Routage Insert / Bus sur NTS-3

`CRADOSSE` est configurée par défaut en mode **Insert / Bus Master** :
- **Les axes X et Y du Touchpad ne sont pas assignés par défaut** (`none`), et les événements tactiles bruts (`unit_touch_event`) sont ignorés (pas de morph XY caché, pas de changement de scène accidentel par double-tap) afin de jouer librement les autres slots FX au pad tout en gardant `CRADOSSE` stable sur le bus.
- **Le slider FX DEPTH** pilote **DRIVE** (`0–100`, linéaire) pour doser la chaleur analogique du bus à la volée.
- **Emplacement recommandé :** `FX4` (bus master / glue / resampler) ou `FX1` (préamp / coloration source), toujours en **série** (éviter un routage 100 % parallèle avec un signal dry non retardé à cause de la latence de ~2 échantillons du filtre FIR 2×).

### Utilisation des presets

- Tournez le paramètre **PRESETS** pour choisir un preset (de 0 à 19).
- Vous pouvez ajuster librement chaque paramètre après chargement (ou réassigner X/Y manuellement sur le NTS-3 si souhaité). Le nom affiche alors `NAME*`. Le changement de preset suivant réinitialise les valeurs.

### Presets (20)

Valeurs : **DRIVE / TYPE / DIST / TONE / COMP / MIX / RATE / Bits**.

#### Banque 1 : Studio & Chaleur
| # | Nom | Valeurs | Description |
|---|-----|---------|-------------|
| 0 | CLEAN | 22 / Tube / 0 / 68 / 15 / 41 / 0 / 16 | Préamp lampe studio & compression opto parallèle subtile. Défaut transparent au démarrage. |
| 1 | VOCAL | 28 / Tube / 6 / 82 / 45 / 33 / 0 / 16 | Présence/air (`TONE 82`) + compression de nivellement pour faire ressortir voix et leads. |
| 2 | TAPE | 42 / Tape / 10 / 58 / 30 / 47 / 6 / 14 | Saturation bande magnétique master avec léger flutter analogique et douceur dans les aigus. |
| 3 | DRUM | 48 / Tape / 22 / 52 / 78 / 39 / 4 / 16 | Forte compression parallèle de bus (`COMP 78`) + drive bande pour des batteries percutantes. |

#### Banque 2 : Couleur Analogique & Crunch
| # | Nom | Valeurs | Description |
|---|-----|---------|-------------|
| 4 | CASSET | 58 / Tape / 16 / 46 / 38 / 51 / 12 / 12 | Cassette 4 pistes lo-fi : saturation chaude, amortissement sombre, léger wobble nostalgique. |
| 5 | SUB808 | 44 / Tube / 12 / 64 / 62 / 43 / 0 / 16 | Calibré pour 808 et basses : harmoniques paires lampe pour percer sur petits HP tout en gardant le sub 5 Hz propre. |
| 6 | ACID | 68 / Trans / 48 / 76 / 36 / 47 / 16 / 12 | Overdrive diode incisif et brillant (`TONE 76`) pour lignes 303 acid et leads résonants. |
| 7 | RODENT | 74 / Trans / 62 / 44 / 42 / 50 / 18 / 12 | Distorsion op-amp hard-clipping vintage (crunch pédale type RAT) avec gros sustain. |

#### Banque 3 : Samplers de Légende
| # | Nom | Valeurs | Description |
|---|-----|---------|-------------|
| 8 | MPC60 | 36 / Trans / 12 / 60 / 26 / 42 / 32 / 12 | Akai MPC60 (1988) : sous-échantillonnage ZOH 12-bit (40 kHz nominal au RATE par défaut), punch DAC transistor boom-bap. |
| 9 | S950 | 46 / Tape / 18 / 50 / 32 / 46 / 44 / 12 | Akai S950 (1988) : étage d'entrée chaud 12-bit (48 kHz nominal au RATE par défaut), filtrage analogique rond. |
| 10 | SP1200 | 54 / Trans / 24 / 38 / 34 / 48 / 58 / 12 | E-mu SP-1200 (1985) : DAC transistor 12-bit rugueux, filtrage sombre (38 %), grain vintage (26,04 kHz nominal). |
| 11 | MIRAGE | 48 / Trans / 20 / 42 / 28 / 46 / 52 / 8 | Ensoniq Mirage (1984) : grain sampler vintage 8-bit au caractère de filtre analogique type Curtis. |

#### Banque 4 : Lo-Fi Digital & Chiptune
| # | Nom | Valeurs | Description |
|---|-----|---------|-------------|
| 12 | RADIO | 62 / Trans / 38 / 28 / 55 / 55 / 38 / 10 | Téléphone / radio AM : médiums serrés passe-bande et drive crunchy ; idéal pour intros et breaks. |
| 13 | GAME8 | 42 / Trans / 18 / 72 / 22 / 49 / 65 / 8 | Chiptune 8-bit : réduction brillante style Game Boy / NES avec présence étincelante. |
| 14 | LOFI8 | 48 / Tape / 24 / 40 / 34 / 49 / 62 / 8 | Sampler 8-bit rétro : grain plus sombre et chaud avec dither symétrique et compression bande. |
| 15 | CRUSH4 | 68 / Trans / 44 / 28 / 32 / 52 / 76 / 4 | Bitcrusher 4-bit brut : quantification en escalier très marquée pour textures agressives et percussives. |

#### Banque 5 : Distorsion Lourde & Destruction
| # | Nom | Valeurs | Description |
|---|-----|---------|-------------|
| 16 | FUZZ | 65 / Trans / 55 / 40 / 40 / 51 / 22 / 12 | Fuzz transistor dense au sustain épais avec élargissement stéréo dynamique (+12 %). |
| 17 | PUNCH | 38 / Tube / 18 / 62 / 75 / 40 / 0 / 16 | Compression VCA agressive + drive lampe pour un impact dynamique maximal. |
| 18 | HEAVY | 84 / Tube / 70 / 52 / 65 / 44 / 46 / 10 | Lampe saturée dans distorsion ADAA + grain 10-bit pour synthés et batteries industriels. |
| 19 | DEST | 92 / Trans / 86 / 34 / 60 / 50 / 78 / 6 | Destruction totale : drive extrême, clipping 6-bit et forte réduction d'horloge avec feedback stabilisé. |

### Chaîne DSP

Entrée → saturation suréchantillonnée 2× avec interpolation cubique demi-bande 4-taps, pré/désaccentuation et décimateur FIR demi-bande 9-taps (Tube / Tape+wow+head bump 80 Hz+HF dynamique / Transistor) → distorsion ADAA1 (feedback contractif stable + tone + passe-haut de clarté 80 Hz + courbe wet lissée jusqu'à 100 %) → compression parallèle soft-knee 6 dB (ratio 4:1→20:1, passe-haut sidechain 150 Hz, loi de gain IEEE-754 rapide tous les 8 échantillons, makeup lissé) → crusher de sampler vintage mid/side (Zero-Order Hold, profondeur DAC 100 % active même à RATE=0, fondu double-quantificateur, dither TPDF, mono bit-exact) → noise gate adaptatif (seuil bas -62 dBFS respectueux des queues de reverb, post-crusher pour pauses silencieuses, bypassé au repos) → largeur stéréo dynamique progressive → AGC bus lissé (-9..+4,3 dB, verrouillé au gate, bypass sans clic) → exciter harmonique suréchantillonné 2× cubique (sidechain passe-haut 3,2 kHz, fondu sur TYPE) → filtre DC 5 Hz transparent → garde NaN/Inf → soft clip C1 à gain unitaire.

### Courbe Comp Amount

COMP pilote à la fois le seuil et le ratio :

| COMP | Ratio approx. | Caractère |
|------|---------------|-----------|
| 0–25 | ~4:1 – 8:1 | Doux |
| 25–60 | ~8:1 – 14:1 | Parallèle classique |
| 60–100 | ~14:1 – 20:1 | Agressif |

Le gain de compensation (makeup) n'affecte que la branche wet. MIX est un contrôle wet linéaire de 0 à 100 %.

### Compiler l'unité genericfx

1. Copiez `header.c`, `unit.cc`, `fx.h` et `config.mk` dans une copie du projet officiel `platform/nts-3_kaoss/dummy-genericfx` du SDK, en conservant son `Makefile` SDK.
2. Conservez l'identifiant développeur `DD72` dans `header.c` pour les builds CRADOSSE ; utilisez votre propre identifiant pour un fork distribué séparément.
3. Lancez `make` pour compiler l'unité, puis `make install` pour générer `cradosse.nts3unit` dans le répertoire d'installation du projet SDK.

Le `Makefile` de ce dépôt exécute les tests DSP natifs ; il ne compile pas le binaire NTS-3. La commande `make install` du SDK prépare le fichier localement sans le transférer sur l'appareil.

Chargez `cradosse.nts3unit` sur le NTS-3 via le **NTS-3 Sound Librarian**.
N'utilisez pas d'utilitaire de mise à jour firmware et ne flashez jamais les fichiers intermédiaires `.bin` ou `.hex`.

La compilation requiert `logue-sdk` v2 et une chaîne ARM cross-compilation. L'exécution requiert un firmware NTS-3 ≥ 1.0.0.

### Tests DSP locaux

Lancez `make test` (ou `make sanitize` pour UBSan + float-cast-overflow) avec un compilateur C++11. Les 69 tests natifs vérifient l'ABI, l'immunité tactile en mode Insert, la contention seqlock sans verrou, les transitions DSP, la préservation stéréo, les fondus du crusher, la récupération après reset/NaN, le passe-haut de distorsion, le dither continu, la monotonicité du soft clip, la synchronisation tempo, la préservation du sub 30 Hz, le noise gate dynamique et les régressions FFT/sweep sur les 20 presets.

### Fichiers

- `header.c` — En-tête `genericfx` NTS-3 et mappings Insert par défaut (`DEV ID: DD72`)
- `unit.cc` — Callbacks SDK v2, 20 presets, seqlock sans verrou, pont Insert immunisé au touchpad
- `fx.h` — Moteur DSP stéréo 48 kHz
- `config.mk` — Configuration de compilation `logue-sdk` v2
- `cradosse.nts3unit` — Unité ARM Cortex-M7 précompilée reproductible pour NTS-3 Sound Librarian
- `Makefile` & `tests/` — Suite de tests natifs stricts/UBSan et benchmark hôte
- `VALIDATION_HARDWARE.md` — Empreintes SHA-256 du build officiel SDK et checklist matérielle NTS-3
- `LICENSE` — Licence GNU Affero General Public License v3.0

### Licence

Ce projet est distribué sous licence **GNU Affero General Public License v3.0** (AGPL-3.0) — voir le fichier [LICENSE](LICENSE) pour plus de détails.
