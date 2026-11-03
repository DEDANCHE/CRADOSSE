# CRADOSSE — Changelog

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
