# CRADOSSE — backlog de remédiation après audit de la passe 26 (mis à jour passe 28 / v1.24.0)

Base : **v1.24.0 (passe 28)**, **69 tests natifs + UBSan/float-cast-overflow réussis** et **binaire ARM officiel `logue-sdk` v2 reproductible** (`SHA-256 : AC5F1B59DBF8703EFA2F3E672A8EBE4E4B54A05626E57DB05116227F0CF20C7B`).

## Lot A — temps réel et cycle de vie (P0)

| ID | État | Fichier / action | Critère de clôture |
|---|---|---|---|
| RT-01 | **Fait (local), confirmation cible ouverte** | `unit.cc` : `ControlGuard` à attente active remplacé par seqlock sans spin (`SeqWriteGuard` + `s_pendingReset` atomique) | Aucun callback ne tourne en attente ; test de préemption impaire + conservation de reset réussi |
| RT-04 | **Fait** | `unit_render` : copie bornée de `ControlSnapshot` (48 octets) avant `applyPreset`/`setTempo`/`reset` hors verrou | Section critique O(1) bornée ; DSP exclusivement sur le fil audio ; test `seqlockContentionAndResetRetentionTest` vert |
| RT-05 | **Avancé, confirmation cible ouverte** | `unit_init`/`teardown`/`reset`/`suspend`/`resume` unifiés via `requestResetInternal()` sans saut PLT | Cycle de vie testé sur hôte ; validation matérielle sur NTS-3 requise avant certification |

## Lot B — DSP (P1)

| ID | État | Fichier / action | Critère de clôture |
|---|---|---|---|
| DSP-07 / DSP-03 | **Fait** | `fx.h` : alignement linéaire de la référence dry (`dryRef`) sans double pondération `wet*(1-wet)` | Impulsions, balayages et bypass exact (`exactBypassTest`) verts |
| DSP-08 | **Fait** | `fx.h` `reset()` : réconcilie `type_ = typePrev_ = pendingType_ = p_[kSatType]` | Test `resetMidTypeTransitionTest` vert |
| DSP-09 / DSP-04 | **Fait** | `fx.h` : redirection BITS continue depuis `prevActiveBits_` selon `quantBlend_` | `quantTransitionMetricTest` 0,291746 (<=0,30) + `rapidBitsRetargetContinuityTest` (0,3407 vs base ZOH 4-bit 0,3943) |
| DSP-10 | **Fait** | `fx.h` : `excStateLive_` isolé de `satStateLive_` | Nettoyage dédié des états exciter à l'extinction |
| DSP-11 | **Fait** | `fx.h` : rampe douce du dither Side entre `1e-7` et `1e-3` (-140 à -60 dBFS) | Mono strict bit-exact + `monoToStereoSideDitherSmoothTest` vert |
| DSP-12 / OPT-08 | **Fait** | `fx.h` : `cleanSinceReset_` évite les `reset()` répétés sur rafales `NaN`/`Inf`/`>16` | Test `nanBurstBoundedRecoveryTest` vert, coût O(1) par échantillon invalide consécutif |
| DSP-13 / DSP-02 | Ouvert | fx.h:114–139, comparer interpolation 2x et alternatives | Réjection images/alias, bande passante, latence et CPU comparés ; conserver FIR passe 24 si alternative inférieure |
| DSP-06 | Partiel | Référence indépendante chaîne complète, deux tons et spectre | Comparaison quantitative avec référence indépendante, pas seulement empreintes internes |
| DSP-05 | Partiel | AGC/compresseur : pompage, enveloppes et écoute | Mesures de récupération conservées et écoute à niveau égal |
| DSP-01 | Références requises | Profils MPC60/S950/SP1200/MIRAGE | Captures documentées, comparaison à niveau égal, calibration sans prétendre à une émulation exacte |

## Lot C — CPU, build et QA (P2)

| ID | État | Action | Critère de clôture |
|---|---|---|---|
| OPT-03 | **Fait** | Recalcul ciblé des transcendantes (`cachedSatDrive_`, `cachedDistTone_`, `cachedCompAmt_`, `cachedCrush*`) | Coefficients bit-identiques ; évite 4 transcendantes/5 sur balayage pad |
| OPT-04 | **Fait** | Lisseurs sautés/alignés sur étages inactifs | Réactivation sans saut ni état périmé ; `CLEAN` 181→119 ns/frame (-34%) |
| OPT-05 | Partiel | Détecteur AGC hors effets | Réactivation stable, retour à 1.0 sur silence ; optimisation supplémentaire faible |
| OPT-06 | **Fait** | `fastSin2Pi` sauté hors TAPE, phase `wowPhase_` maintenue continue | `tapeWowPhaseContinuityTest` vert |
| OPT-07 | **Fait** | `fastPowf` IEEE-754 (série `artanh` + `exp2`) dans la boucle compresseur | Erreur max `0.000069` (<0,0006 dB), **0 appel `powf` dans la boucle 48 kHz** |
| OPT-01 | **Avancé** | Benchmark 20 presets hôte (`119–255 ns/frame` vs `181–301 ns/frame` passe 27) | Mesure sur cible NTS-3 reste portée par `RT-03` |
| QA-04 | **Fait** | `Makefile` : sorties séparées `build/native` et `build/sanitize` | Alternance `make test` / `make sanitize` / `make benchmark` sans `clean` manuel |
| QA-05 | **Fait** | `Makefile` : empreinte `flags.stamp` sur compilateurs et flags | Changement de flags/compilateur déclenche reconstruction automatique |
| QA-06 | **Fait** | `.github/workflows/native.yml` : matrice GCC + Clang | Exécution distante configurée pour `test` + `sanitize` sous GCC et Clang |
| QA-07 / RT-02 | **Fait (local)** | Build officiel `logue-sdk` (`e84899398dc1a71468a79e293fe68e3ab22e19b6`) + `arm-none-eabi-gcc 10.3.1 20210824` ; zéro `powf` en boucle audio (`.rel.plt` = 10 entrées) | `cradosse.nts3unit` v1.24.0 généré proprement (30 328 octets, `text=27008, data=2064, bss=88`) |
| QA-01 | **Avancé** | 69 tests natifs + UBSan/float-cast-overflow | 62 tests historiques conservés + 7 nouveaux tests ciblés (Lots A/B/C) |
| QA-02 | **Fait** | Reproductibilité ARM vérifiée sur deux builds propres `make clean && make && make install` | Deux builds propres produisent exactement le même hash SHA-256 (`AC5F1B59DBF8703EFA2F3E672A8EBE4E4B54A05626E57DB05116227F0CF20C7B`) |
| DOC-02 | **Fait** | Version alignée sur **v1.24.0** (`0x00011800U`) dans `header.c`, `README.md`, `CHANGELOG_STEP3.md`, `VALIDATION_HARDWARE.md` | Cohérence complète sans modification d'ABI |
| DOC-01 | Partiel | Documentation et ROADMAP cumulatif | Statuts et limites mis à jour après chaque lot |

## Lot matériel — portes de publication

- RT-02 (P0) : compiler avec SDK officiel et toolchain ARM ; enregistrer versions et hash.
- RT-03 (P0) : mesurer pire durée callback sur NTS-3, transitions comprises, sous échéance frames/sample-rate.
- OPT-02 (P2) : mesurer coût dénormaux/silence sur cible.
- QA-03 (P2) : installation, 20 scènes, XY, bypass, reset, tempo, chargements répétés, stéréo, clics et dropouts ; suivre VALIDATION_HARDWARE.md.
- RT-01/RT-05 : confirmer scheduling et cycle de vie avant certification.
- DSP-01/02/05 : références vintage et écoute comparative.
- FUT-01 (P3) : mode BPM vintage facultatif, uniquement sur approbation.

## Ordre et estimations indicatives

A : 1–2 sessions locales + confirmation SDK ; B : 2–3 sessions consolidées ; C : 1–2 sessions ; matériel : 1–3 sessions après accès, hors collecte de références vintage (2–4 sessions). Estimations de travail, non garanties. Prioriser les corrections démontrables ; ne pas bloquer tout le travail local sur le matériel. Ne pas déclarer la publication validée avant les portes P0 et QA-03. Pour chaque lot : diff, tests GCC/Clang, sanitizers, benchmark si DSP modifié, ROADMAP et ZIP consolidés.
