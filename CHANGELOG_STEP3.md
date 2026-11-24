# CRADOSSE — Changelog

## v1.24.0 (Passes 27–28)
- **Lot A — Temps réel & SDK (`RT-01`, `RT-02`, `RT-04`, `QA-02`) :** Seqlock sans attente active (`SeqWriteGuard`) + `s_pendingReset` atomique + copie bornée `ControlSnapshot` dans `unit_render()`, élimination des sauts PLT sur `Decimator2x`/`Delay2`/`vintageRate`/`unit_reset` (`.rel.plt` réduit à 10 entrées), et build ARM officiel `logue-sdk` v2 bit-à-bit reproductible (`SHA-256 : AC5F1B59DBF8703EFA2F3E672A8EBE4E4B54A05626E57DB05116227F0CF20C7B`).
- **Lot B — DSP (`DSP-07`–`DSP-12`) :** Suppression de la double pondération `wet*(1-wet)` en sortie tout en conservant le bypass bit-exact, réconciliation de `TYPE` sur `reset()`, redirection continue des changements rapides de `BITS`, rampe douce du dither Side entre -140 et -60 dBFS (mono strict préservé), isolation `excStateLive_`, et récupération O(1) sur rafales `NaN`/`Inf`.
- **Lot C — CPU & QA (`OPT-03`, `OPT-04`, `OPT-06`, `OPT-07`, `QA-04`–`QA-06`) :** Remplacement de `powf` dans la boucle audio compresseur par `fastPowf` IEEE-754 (erreur max `0.000069`, 0 appel `powf` à 48 kHz), recalcul ciblé des transcendantes dans `recalc()`, saut des lisseurs sur étages inactifs et du trig wow hors `TAPE` (-17 % à -34 % ns/frame sur hôte), `Makefile` séparant `build/native` et `build/sanitize` avec empreintes de flags, matrice CI GCC/Clang, et **69/69 tests stricts + UBSan**.

## v1.23.0
- **Soft-clip final C1 à gain unitaire et garde `NaN`/`±Inf` avant clip :** Suppression du gain parasite de +3.52 dB en bypass, test IEEE-754 bit-level sans appel PLT, élimination des pics `+1.0` sur entrée infinie et maintien du toucher actif sur récupération NaN.
- **Crusher 100 % actif sur bits < 16 même à `RATE = 0` + dither TPDF + porte post-crusher :** Les presets 4/6/8/10/12-bit quantifient réellement même avec `RATE = 0`, le canal Side ne subit plus de boost parasite (+40 %), le mono reste bit-exact, et la porte quadratique placée après le crusher garantit un silence total sur les pauses.
- **Invariance stricte à la taille de bloc et LFO tape wow rapide :** Horloge d'échantillon persistante (`sampleTick_`), LFO polynomial sans `libm sinf`, normalisation dédiée `transNorm_` pour le mode Transistor à bas drive et synchronisation dynamique de `tubeOff_`.
- **Distorsion ADAA1 et mix parallèle recalibrés :** Chemins rapides `u, u1 >= 1` / `<= -1` (précision float32 et gain CPU) et courbe wet lissée jusqu'à 100 % pour révéler pleinement `RADIO`, `RODENT` et `VOCAL`.
- **Compresseur, AGC, largeur et exciter sans clics + optimisation Cortex-M7 :** Suppression du double lissage attaque/relâchement, coefficients dérivés de `fs_`, `vsqrt.f32` matériel (`-fno-math-errno`), visibilité ELF cachée sur `Fx` + `always_inline` (suppression des sauts PLT dans la boucle 48 kHz), AGC retournant à l'unité sur silence, crossfade exciter sur changement de `TYPE`, et purge périodique des dénormaux.
- **Stabilité SDK et suite de 31 tests :** Chargement atomique des presets (`applyPreset`), conservation du tempo sur `reset()`, double-tap anti-swipe et anti-tap orphelin avec géométrie tactile runtime, table `NAME*` constante en `.rodata`, et validation ABI (376 octets) de `header.c`.

## v1.22.0
- **Refonte et organisation des Presets (20 presets en 5 banques) :**
  - **Banque 1 : Studio & Warmth** (`CLEAN`, `VOCAL`, `TAPE`, `DRUM`)
  - **Banque 2 : Vintage Analog Color & Crunch** (`CASSET`, `SUB808`, `ACID`, `RODENT`)
  - **Banque 3 : Samplers de Légende** (`MPC60`, `S950`, `SP1200`, `MIRAGE`)
  - **Banque 4 : Lo-Fi Digital & Chiptune** (`RADIO`, `GAME8`, `LOFI8`, `CRUSH4`)
  - **Banque 5 : Heavy Distortion & Destruction** (`FUZZ`, `PUNCH`, `HEAVY`, `DEST`)
- **Nouveaux archétypes sonores majeurs :**
  - `SUB808` : Saturation tube harmonique pour faire percer les kicks et 808s sans perte d'infra-basse.
  - `CASSET` : Texture cassette 4-pistes chaude avec amortissement doux et wow analogique.
  - `ACID` : Overdrive mordant pour lignes de basse 303 et synthés résonants.
  - `RODENT` : Distorsion op-amp hard-clip inspirée des pédales vintage ProCo RAT.
  - `RADIO` : Filtrage passe-bande et grain médium typé talkie-walkie / radio AM pour les breaks et montées.
  - `MIRAGE` : Grain brut 8-bit de l'Ensoniq Mirage (1984) avec rondeur de filtrage analogique.
  - `GAME8` : Chiptune 8-bit brillant style Game Boy / NES.
- **Suppression des doublons :** Retrait de `SOFT` (quasi-identique à `CLEAN`) et consolidation des trois presets 4-bit vers le percutant `CRUSH4`.

## v1.21.0
- **Stabilité de la boucle de distorsion :** Découplage du gain `distG_` sur le retour de feedback (`u = x * distG + 0.28 * distFb`), garantissant une boucle contractive ($|G_{\text{loop}}| < 1$) et éliminant tout sifflement ou auto-oscillation sur le silence.
- **Porte de bruit side-chain sur entrée propre :** Détection de l'enveloppe de porte connectée directement au signal d'entrée non saturé, assurant un silence total sur les pauses et préservant la fin naturelle des notes.
- **Crusher Zero-Order Hold (ZOH) authentique :** Remplacement de l'interpolation linéaire par un maintien d'échantillon brut (ZOH) pour retrouver l'attaque et le mordant métallique des convertisseurs SP-1200 et S950 sans filtrage de peigne en parallèle.
- **Exciter harmonique filtré en passe-haut (3.2 kHz) :** Injection d'harmoniques concentrée exclusivement sur le haut du spectre pour apporter de l'air et de la brillance sans empâter les fréquences basses et les kicks.
- **Morphing 2D Kaoss Pad anti-pop :** Lissage d'enveloppe (~5 ms) lors de l'activation et du relâchement du pad tactile pour éliminer toute saute de niveau ou micro-clic audible.
- **Optimisation CPU AGC :** Sous-échantillonnage du calcul `sqrtf` de ratio de puissance (tous les 16 échantillons) adapté à la constante de temps de 350 ms, allégeant la charge sur le microcontrôleur Cortex-M7.
- **Asymétrie de quantification relative aux LSB :** Décalage de marche calibré à 0.25 LSB, reproduisant les non-linéarités de zéro des DAC R-2R vintage sans injecter d'offset DC fixe.
- **Suite de tests DSP enrichie :** Validation complète de la stabilité en boucle fermée, de la coupure de porte sur silence et de la réponse passe-haut de l'exciter.

## v1.20.1
- **Licence GNU GPL v3 :** Adoption officielle de la licence libre GNU General Public License v3.0 (`LICENSE`).
- **Filtre DC 5 Hz transparent :** Abaissement de la coupure DC de sortie de 38 Hz à 5 Hz pour préserver les sub-bass (20–50 Hz sur kicks et 808s).
- **Crush Mid équilibré pour samplers :** Suppression de la limitation arbitraire à 30% sur le canal central ; le Mid s'échelonne désormais jusqu'à 85% de `crushMix` (SP-1200, MPC60, S950, LOFI8, LOFI4 authentiques et percutants).
- **Porte de bruit adaptative :** Seuil dynamique évoluant de -54 dBFS (décroissance naturelle des réverbes et passages calmes) à -38 dBFS sous forte saturation.
- **Morphing 2D Kaoss Pad :** Pad Y module le drive et la chaleur, Pad X apporte de la brillance et du mordant harmonique.
- **Largeur stéréo dynamique :** Préservation de l'image stéréo originale en son clair, élargissement progressif (jusqu'à +12%) avec l'activité des étages de saturation/crush.
- **Double-tap qualifié :** Détection basée sur un tapotement bref (< 125 ms) pour éliminer les changements accidentels de preset lors des performances au pad.
- **Indicateur de preset modifié :** Ajout automatique d'un astérisque `*` au nom du preset (ex: `CLEAN*`) dès qu'un réglage est modifié.
- **Corrections DSP majeures :** Suppression du freeze permanent sur `touchEnded_`, décodage 16.16 du tempo logue SDK v2, soft-clipper cubique sans repliement d'onde, boucle de feedback interne en distorsion.

## v1.20.0
- Ajout du preset **S950** (inspiration Akai S950, 12-bit, caractère tape).
- Affinage des valeurs de tous les presets pour mieux les distinguer.
- Total 19 presets.
- Version passée à 1.20.0.
- README mis à jour.

## v1.19.0
- Paramètre SCENE renommé en PRESETS.

## Pass 11
Remove unused crusher state; add impulse latency matrix, stereo in-place BITS stress and paired native benchmark. Update cumulative roadmap.

## Pass 12
Added isolated 64x coherent reference regression; 47 native tests. No production DSP changes. See ROADMAP.md.

## Pass 13
Added held-touch gate timing and stereo quantizer transition regression tests; no production DSP change. See ROADMAP.md.

## Pass 14
Dual quantizer crossfade with shared TPDF draw at capture; existing transition peak 0.371302 -> 0.291746. Native and UBSan/float-cast-overflow 49/49. Rapid retarget continuity and target CPU remain unverified. See ROADMAP.md.

## Pass 15
BITS requests are coalesced until the current crossfade completes. Native and UBSan 50/50. Peak delta 0.345763 versus 0.291746 previously: a tradeoff, not an overall improvement. See ROADMAP.md for remaining work. No ARM build.

## Pass 16
Independent 4 ms BITS fade time constant; other stage fades unchanged. Peak delta 0.344443 (pass 15: 0.345763; pass 14: 0.291746). Rapid convergence 2544 samples at 48 kHz. Native and UBSan 50/50. No ARM build or CPU comparison. See ROADMAP.md.


## Pass 17
Restored pass 14 DSP and tests after continuous offset candidate failed peak regression (0.370253). Production peak 0.291746; threshold 0.30. 49/49 native and UBSan tests. Queued-policy test no longer applicable. Earlier pass 15/16 notes are historical. No ARM binary.


### Pass 18
AGC clamps in power domain before division/sqrt; gain diagnostics and independent recovery test at three sample rates. 50/50 native and sanitizer tests. No measured comparative CPU gain claimed. See ROADMAP.md. No ARM binary.


## Pass 19
Shared stereo compressor makeup multiplication (floating-point rounding order changes). Added 18 coherent 64x reference conditions for isolated nonlinear shapes, 9–11 kHz, drive 3/10. Selected folded-bin attenuation 8.11–16.24 dB with existing FIR; not a full-chain alias measurement. 51 native and sanitizer tests passed. CPU benefit not established; ARM and hardware unverified. See ROADMAP.md.

## Pass 20
Shared effective stereo compressor gain; alternating-level gain continuity regression at three sample rates. See ROADMAP.md.

## Pass 21
Exact saturation plateau early return; 54 native and sanitizer tests pass. Three paired native benchmark runs show median mean preset timing 133.4145 to 119.7185 ns/frame. Dynamic threshold recovery measured at three rates. ARM and full-chain spectral reference remain pending. See ROADMAP.md.

## Pass 22

ADAA linear-region midpoint replaces subtract/divide, reducing cancellation. FIR analytic response and two-tone distortion/exciter stability tests added. 56 native and UBSan tests pass. FIR unchanged; full-chain spectral reference and target CPU remain unverified.


### Pass 23

Invalid sample rates fall back to 48 kHz; invalid XY coordinates retain their previous values. Shared stereo dry alignment calculation. Added full-chain block partition regression across 60 scene/rate combinations. 58 native and sanitizer tests pass; target build and spectral reference remain outstanding.

## Pass 24

Updated symmetric decimator coefficients to -0.0625, 0.3125, 0.5; unchanged group delay. Three candidates compared analytically; 60 native and sanitizer tests passed, including full-chain spectral fingerprints. See ROADMAP.md and fir-baseline-pass23.log for comparison. Target CPU and listening not validated.


## Pass 25
Exact power-of-two quantizer reciprocal; isolated double precision oracle; 61 native and sanitizer tests passed. ARM and hardware validation pending.

## Pass 26 — local consolidation

62 native tests on GCC and Clang, plus GCC sanitizers. Exact symmetric quantizer ties verified. Added `make sanitize`, corrected test indentation and aligned native CI. Production DSP unchanged. See ROADMAP.md and VALIDATION_HARDWARE.md. No ARM build or hardware certification.

## Pass 27 — official logue-sdk v2 ARM build & backlog remediation

Zero-spin seqlock + bounded `unit_render` snapshot (`RT-01`, `RT-04`), Cortex-M7 PLT elimination on `Decimator2x`/`Delay2`/`vintageRate`/`unit_reset`, `reset()` mid-`TYPE` reconciliation (`DSP-08`), isolated `excStateLive_` (`DSP-10`), O(1) invalid-frame burst handling (`DSP-12`), split `build/native` & `build/sanitize` with flag stamps + GCC/Clang CI matrix (`QA-04`–`QA-06`), 65/65 strict & UBSan tests, and reproducible `cradosse.nts3unit` official SDK build (`RT-02`, `QA-02`).
