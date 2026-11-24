# CRADOSSE — backlog de remédiation après audit de la passe 26 (mis à jour passe 27)

Base : passe 27 consolidée, **65 tests natifs + UBSan/float-cast-overflow réussis** et **binaire ARM officiel `logue-sdk` v2 reproductible** (`SHA-256 : 5FD6143428B77EA2D8357AF0089C5479B5A06B230743C6199C44905FB219F014`).

## Lot A — temps réel et cycle de vie (P0)

| ID | État | Fichier / action | Critère de clôture |
|---|---|---|---|
| RT-01 | **Fait (local), confirmation cible ouverte** | `unit.cc` : `ControlGuard` à attente active remplacé par seqlock sans spin (`SeqWriteGuard` + `s_pendingReset` atomique) | Aucun callback ne tourne en attente ; test de préemption impaire + conservation de reset réussi |
| RT-04 | **Fait** | `unit_render` : copie bornée de `ControlSnapshot` (48 octets) avant `applyPreset`/`setTempo`/`reset` hors verrou | Section critique O(1) bornée ; DSP exclusivement sur le fil audio ; test `seqlockContentionAndResetRetentionTest` vert |
| RT-05 | **Avancé, confirmation cible ouverte** | `unit_init`/`teardown`/`reset`/`suspend`/`resume` unifiés via `requestResetInternal()` sans saut PLT | Cycle de vie testé sur hôte ; validation matérielle sur NTS-3 requise avant certification |

## Lot B — DSP (P1)

| ID | État | Fichier / action | Critère de clôture |
|---|---|---|---|
| DSP-07 / DSP-03 | Ouvert | fx.h:654–658, compensation finale : vérifier le modèle dry/wet, éviter la double pondération wet | Impulsions, balayages, transitions et bypass transparent ; pas de régression de latence ni de filtrage en peigne |
| DSP-08 | **Fait** | `fx.h` `reset()` : réconcilie `type_ = typePrev_ = pendingType_ = p_[kSatType]` | Test `resetMidTypeTransitionTest` vert |
| DSP-09 / DSP-04 | Ouvert | fx.h:526–545, redirection BITS depuis le mélange réel | Tests rapides 2–16 bits, convergence et continuité ; métrique historique <=0,30 ; distinguer saut ZOH naturel et saut de contrôle |
| DSP-10 | **Fait** | `fx.h` : `excStateLive_` isolé de `satStateLive_` | Nettoyage dédié des états exciter à l'extinction |
| DSP-11 | Ouvert | fx.h:532–536, seuil SIDE et dithering | Mono strict préservé ; passage mono/stéréo continu ; bruit et spectre mesurés |
| DSP-12 / OPT-08 | **Fait** | `fx.h` : `cleanSinceReset_` évite les `reset()` répétés sur rafales `NaN`/`Inf`/`>16` | Test `nanBurstBoundedRecoveryTest` vert, coût O(1) par échantillon invalide consécutif |
| DSP-13 / DSP-02 | Ouvert | fx.h:114–139, comparer interpolation 2x et alternatives | Réjection images/alias, bande passante, latence et CPU comparés ; conserver FIR passe 24 si alternative inférieure |
| DSP-06 | Partiel | Référence indépendante chaîne complète, deux tons et spectre | Comparaison quantitative avec référence indépendante, pas seulement empreintes internes |
| DSP-05 | Partiel | AGC/compresseur : pompage, enveloppes et écoute | Mesures de récupération conservées et écoute à niveau égal |
| DSP-01 | Références requises | Profils MPC60/S950/SP1200/MIRAGE | Captures documentées, comparaison à niveau égal, calibration sans prétendre à une émulation exacte |

## Lot C — CPU, build et QA (P2)

| ID | État | Action | Critère de clôture |
|---|---|---|---|
| OPT-03 | Ouvert | Recalcul ciblé des coefficients | Équivalence et benchmark apparié |
| OPT-04 | Ouvert | Lissage des étages inactifs | Réactivation sans saut ni état périmé |
| OPT-05 | Ouvert | Détecteur AGC hors effets | Réactivation stable, pas de pompage ajouté |
| OPT-06 | Ouvert | Wow hors TAPE | Continuité de phase lors du retour TAPE |
| OPT-07 | Ouvert | pow/sqrt périodiques : profiler puis optimiser | Erreur numérique bornée, gain mesuré |
| OPT-01 | Partiel | Benchmark apparié des transitions et presets | Répétitions, dispersion, pire cas ; aucune extrapolation ARM |
| QA-04 | **Fait** | `Makefile` : sorties séparées `build/native` et `build/sanitize` | Alternance `make test` / `make sanitize` / `make benchmark` sans `clean` manuel |
| QA-05 | **Fait** | `Makefile` : empreinte `flags.stamp` sur compilateurs et flags | Changement de flags/compilateur déclenche reconstruction automatique |
| QA-06 | **Fait** | `.github/workflows/native.yml` : matrice GCC + Clang | Exécution distante configurée pour `test` + `sanitize` sous GCC et Clang |
| QA-07 / RT-02 | **Fait (local)** | Build officiel `logue-sdk` (`e84899398dc1a71468a79e293fe68e3ab22e19b6`) + `arm-none-eabi-gcc 10.3.1 20210824` ; `Delay2`/`Decimator2x` inline cachés (`.rel.plt` réduit à 10 entrées) | `cradosse.nts3unit` généré proprement (29 980 octets, `text=26688, data=2036, bss=88`) |
| QA-01 | **Avancé** | 65 tests natifs + UBSan/float-cast-overflow | 62 tests historiques conservés + 3 tests ciblés (`resetMidTypeTransition`, `nanBurstBoundedRecovery`, `seqlockContention`) |
| QA-02 | **Fait** | Reproductibilité ARM vérifiée sur deux builds propres `make clean && make && make install` | Deux builds propres produisent exactement le même hash SHA-256 (`5FD6143428B77EA2D8357AF0089C5479B5A06B230743C6199C44905FB219F014`) |
| DOC-02 | Ouvert | header.c version 1.23.0 : décider version de publication | Version cohérente README/header/changelog, sans changer ABI arbitrairement |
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
