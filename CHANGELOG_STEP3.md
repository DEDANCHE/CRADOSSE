# CRADOSSE — Changelog

## v1.20.1
- Correction du freeze permanent du bitcrusher lors du relâchement du touch pad (`touchEnded_`).
- Correction du décodage de tempo logue SDK v2 (point fixe 16.16) dans `unit_set_tempo`.
- Révision des divisions de tempo du crusher sur des harmoniques audibles musicales en phase avec le BPM.
- Correction du soft-clipper cubique : suppression du repliement d'onde au-delà de 1.0.
- Intégration d'un détecteur d'enveloppe sur la porte anti-bruit pour éliminer la distorsion de croisement dans les graves.
- Boucle de feedback interne effective dans l'étage de distorsion.
- Synchronisation de phase L/R sur le wow/flutter de la bande.
- Normalisation dynamique du mode Tube sur le bias réel.
- Préservation de la pureté mono dans le crusher mid/side.
- Synchronisation des paramètres par défaut au boot avec le Preset 0 CLEAN.
- Prévention du déclenchement en cascade lors des tapotements rapides (double-tap).

## v1.20.0
- Ajout du preset **S950** (inspiration Akai S950, 12-bit, caractère tape).
- Affinage des valeurs de tous les presets pour mieux les distinguer.
- Total 19 presets.
- Version passée à 1.20.0.
- README mis à jour.

## v1.19.0
- Paramètre SCENE renommé en PRESETS.
