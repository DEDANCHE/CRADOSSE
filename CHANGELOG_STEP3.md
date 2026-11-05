# CRADOSSE — Changelog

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
