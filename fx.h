/*
 *  fx.h — CRADOSSE : chaîne pour Korg NTS-3 (genericfx, stéréo, 48 kHz)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Entrée -> XY morph 2D lissé (anti-pop pad release, touch X: mordant / touch Y: drive)
 *         -> SATURATION (tube / tape / transistor normalisé, crossfade)
 *            avec pré/de-emphasis dynamique
 *         -> DISTORSION (ADAA hard-clip + tone + HP clarté + feedback interne contractif stable)
 *         -> COMPRESSION PARALLÈLE (peak/RMS, side-chain HP, auto-makeup lissé)
 *         -> CRUSHER vintage sampler (maintien ZOH authentique, bits actifs même à RATE=0, dither TPDF)
 *         -> PORTE ADAPTATIVE (détecteur side-chain sur entrée propre, post-crusher pour silence total)
 *         -> LARGEUR STÉRÉO DYNAMIQUE progressive (100% mono-compatible)
 *         -> AGC LENTE (boost limité à +6 dB, lissée au bypass, retour unitaire sur silence)
 *         -> EXCITER HARMONIQUE (side-chain passe-haut ~3.2 kHz, crossfade TYPE lissé)
 *         -> DC BLOCK transparent (5 Hz)
 *         -> GARDE NaN/Inf + SOFT CLIP final C1 gain unitaire sans repliement
 *
 *  Chaque étage principal est bypassé / fondu quand son réglage est à zéro.
 *  Invariance stricte à la taille de bloc. Aucune mémoire dynamique.
 */
#pragma once

#include <cstdint>
#include <cstring>
#include <cmath>

#if defined(__GNUC__) || defined(__clang__)
#define CRADOSSE_ALWAYS_INLINE inline __attribute__((always_inline))
#define CRADOSSE_HIDDEN __attribute__((visibility("hidden")))
#else
#define CRADOSSE_ALWAYS_INLINE inline
#define CRADOSSE_HIDDEN
#endif

namespace satfx {

enum Param : uint8_t {
  kScene = 0,      // 0 : scène / preset
  kSatDrive,       // 1
  kSatType,        // 2
  kDistDrive,      // 3
  kDistTone,       // 4
  kCompAmt,        // 5
  kCompMix,        // 6
  kCrushRate,      // 7
  kNumParams
};

enum SatType : int32_t { kTube = 0, kTape = 1, kTransistor = 2 };

static constexpr int32_t kParamMin[kNumParams] = {0, 0, 0, 0, 0, 0, 0, 0};
static constexpr int32_t kParamMax[kNumParams] = {19, 100, 2, 100, 100, 100, 100, 100};

static constexpr float kPi = 3.14159265f;
static constexpr float kTubeBias = 0.4f;

static CRADOSSE_ALWAYS_INLINE float clampf(float x, float lo, float hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

static CRADOSSE_ALWAYS_INLINE int32_t clampi(int32_t x, int32_t lo, int32_t hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

// Test IEEE-754 sans appel PLT vers finitef (2 instructions sur Cortex-M7)
static CRADOSSE_ALWAYS_INLINE bool isFinitef(float x) {
  uint32_t bits = 0;
  std::memcpy(&bits, &x, sizeof(bits));
  return (bits & 0x7F800000U) != 0x7F800000U;
}

// Floor rapide exact pour signaux bornés (évite l'appel PLT logiciel floorf sur FPv4-SP)
static CRADOSSE_ALWAYS_INLINE float fastFloorf(float x) {
  const int32_t i = static_cast<int32_t>(x);
  return static_cast<float>(i - (x < static_cast<float>(i) ? 1 : 0));
}

// Approximation polynomiale C1 de sin(2*pi*phase01) sur [0, 1), erreur max < 0.001 (sans libm sinf)
static CRADOSSE_ALWAYS_INLINE float fastSin2Pi(float phase01) {
  const float u = phase01 * 2.f - 1.f;
  const float au = u < 0.f ? -u : u;
  const float y = -4.f * u * (1.f - au);
  const float ay = y < 0.f ? -y : y;
  return y * (0.775f + 0.225f * ay);
}

static CRADOSSE_ALWAYS_INLINE float zapDenormal(float x) {
  return (x > -1e-20f && x < 1e-20f) ? 0.f : x;
}

// tanh rationnel, borné (Padé [3/2], C1 continu à +-3)
static CRADOSSE_ALWAYS_INLINE float fast_tanh(float x) {
  x = clampf(x, -3.f, 3.f);
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}

// soft clip final (cubique C1, gain unitaire f'(0)=1, strictement croissant et borné à [-1, 1])
static CRADOSSE_ALWAYS_INLINE float softClip(float x) {
  x = clampf(x, -1.5f, 1.5f);
  return x * (1.f - (4.f / 27.f) * x * x);
}

// Antidérivée du hard clip (ADAA1)
static CRADOSSE_ALWAYS_INLINE float clipF1(float x) {
  if (x <= -1.f) return -x - 0.5f;
  if (x >= 1.f) return x - 0.5f;
  return 0.5f * x * x;
}

class CRADOSSE_HIDDEN Fx {
 public:
  constexpr Fx() {}

  void init(float fs) {
    fs_ = fs > 1000.f ? fs : 48000.f;
    agA_ = 1.f - std::exp(-1.f / (0.35f * fs_));              // AGC power ~350 ms
    agGainA_ = 1.f - std::exp(-1.f / (0.180f * fs_));         // AGC gain ~180 ms
    xfStep_ = 1.f / (0.015f * fs_);
    filterSmoothA_ = 1.f - std::exp(-1.f / (0.005f * fs_));
    stageFadeA_ = 1.f - std::exp(-1.f / (0.008f * fs_));      // ~8 ms stage crossfade
    dcR_ = 1.f - (2.f * kPi * 10.f / fs_);
    dcOutR_ = 1.f - (2.f * kPi * 5.f / fs_);                   // DC block de sortie ~5 Hz
    atk_ = 1.f - std::exp(-1.f / (0.003f * fs_));             // ~3 ms
    rel_ = 1.f - std::exp(-1.f / (0.080f * fs_));             // ~80 ms
    compGainSmoothA_ = 1.f - std::exp(-1.f / (0.001f * fs_)); // ~1 ms anti-zipper gain
    scHpR_ = std::exp(-2.f * kPi * 150.f / fs_);              // ~150 Hz sidechain HPF
    rmsA_ = 1.f - std::exp(-1.f / (0.010f * fs_));            // ~10 ms RMS detector

    // pré/de-emphasis ~3 kHz shelf léger
    preA_ = 1.f - std::exp(-2.f * kPi * 3000.f / fs_);
    // HP de clarté post-dist ~80 Hz
    hpA_ = std::exp(-2.f * kPi * 80.f / fs_);

    // Détecteur et lissage de porte (side-chain sur entrée propre)
    gateDetAtk_ = 1.f - std::exp(-1.f / (0.002f * fs_));      // ~2 ms
    gateDetRel_ = 1.f - std::exp(-1.f / (0.060f * fs_));      // ~60 ms
    gateAtk_ = 1.f - std::exp(-1.f / (0.003f * fs_));         // ~3 ms
    gateRel_ = 1.f - std::exp(-1.f / (0.040f * fs_));         // ~40 ms

    // Exciter HP ~3.2 kHz
    excA_ = 1.f - std::exp(-2.f * kPi * 3200.f / fs_);
    // Touch smoothing ~5 ms (évite tout pop au relâchement)
    touchSmoothA_ = 1.f - std::exp(-1.f / (0.005f * fs_));
    wowInc16_ = (0.15f * 16.f) / fs_;

    // Défauts synchronisés avec Preset 0 CLEAN
    static const int32_t kDefaults[kNumParams] = {0, 22, 0, 0, 68, 15, 35, 0};
    for (int i = 0; i < kNumParams; ++i) p_[i] = kDefaults[i];
    sceneBits_ = 16;
    tempo_ = 0.f;
    type_ = typePrev_ = pendingType_ = kTube;
    pendingTypeValid_ = false;
    xf_ = 1.f;
    clearTouch();

    dirty_ = true;
    recalc();
    reset();
  }

  // Efface l'état tactile externe (appelé par unit_init / unit_reset, mais pas lors d'une récup NaN)
  void clearTouch() {
    touchActive_ = false;
    touchX_ = 0.f;
    touchY_ = 0.f;
    touchEnv_ = 0.f;
    touchSmoothX_ = 0.f;
    touchSmoothY_ = 0.f;
  }

  void reset() {
    if (dirty_) recalc();
    for (int c = 0; c < 2; ++c) {
      dcX1_[0][c] = dcX1_[1][c] = dcY1_[0][c] = dcY1_[1][c] = 0.f;
      tapeZ_[c] = 0.f;
      distU1_[c] = distZ_[c] = distFb_[c] = 0.f;
      held_[c] = 0.f;
      preZ_[c] = 0.f;
      deZ_[c] = 0.f;
      hpX1_[c] = hpY1_[c] = 0.f;
      scX1_[c] = scY1_[c] = 0.f;
      outDcX_[c] = outDcY_[c] = 0.f;
      excZ_[c] = 0.f;
    }
    env_ = 0.f;
    rmsEnv_ = 0.f;
    cachedRms_ = 0.f;
    gain_ = 1.f;
    cachedTargetGain_ = 1.f;
    ph_ = 0.f;
    agIn_ = agOut_ = 0.f;
    agGain_ = 1.f;
    cachedTargetAg_ = 1.f;
    xf_ = 1.f;
    typePrev_ = type_;
    pendingTypeValid_ = false;
    pendingType_ = type_;
    crusherPrimed_ = false;
    satFade_ = distFade_ = compFade_ = crushFade_ = 0.f;
    ditherState_ = 0U;
    sampleTick_ = 0U;
    gateDet_ = 0.f;
    gateEnv_ = agOn_ ? 0.f : 1.f;
    wowPhase_ = 0.f;
    wow_ = 1.f;
    // Préserve touchActive_ / touchX_ / touchY_ si le doigt est maintenu sur le pad
    touchEnv_ = 0.f;
    touchSmoothX_ = touchX_;
    touchSmoothY_ = touchY_;

    // Aligne les lisseurs de paramètres sur leurs cibles courantes (reset déterministe)
    satG_ = satGT_;
    satDriveN_ = satDriveNT_;
    tapeA_ = tapeAT_;
    distG_ = distGT_;
    distWet_ = distWetT_;
    distA_ = distAT_;
    compMix_ = compMixT_;
    compMakeup_ = compMakeupT_;
    crushMix_ = crushMixT_;
    updateSatNorms();
  }

  void setParam(uint8_t id, int32_t v) {
    if (id >= kNumParams) return;
    v = clampi(v, kParamMin[id], kParamMax[id]);
    if (p_[id] == v) return;
    p_[id] = v;
    dirty_ = true;
  }

  // Mise à jour groupée d'un preset : évite 9 recalc() et les états déchirés
  void applyPreset(int32_t scene, const int32_t vals[7], int32_t bits) {
    p_[kScene] = clampi(scene, kParamMin[kScene], kParamMax[kScene]);
    for (int i = 0; i < 7; ++i) {
      const uint8_t id = static_cast<uint8_t>(i + 1);
      p_[id] = clampi(vals[i], kParamMin[id], kParamMax[id]);
    }
    sceneBits_ = clampi(bits, 2, 16);
    dirty_ = true;
  }

  int32_t getParam(uint8_t id) const { return id < kNumParams ? p_[id] : 0; }

  void setTempo(float bpm) {
    const float next = (bpm > 20.f && bpm < 300.f) ? bpm : 0.f;
    if (next == tempo_) return;
    tempo_ = next;
    dirty_ = true;
  }

  float getTempo() const { return tempo_; }

  void setSceneBits(int32_t bits) {
    bits = clampi(bits, 2, 16);
    if (sceneBits_ == bits) return;
    sceneBits_ = bits;
    dirty_ = true;
  }

  void setTouchActive(bool active, float xNorm, float yNorm) {
    touchX_ = clampf(xNorm, 0.f, 1.f);
    touchY_ = clampf(yNorm, 0.f, 1.f);
    if (active && !touchActive_ && touchEnv_ <= 0.0005f) {
      touchSmoothX_ = touchX_;
      touchSmoothY_ = touchY_;
    }
    touchActive_ = active;
  }

  bool isTouchActive() const { return touchActive_; }

  float getGateEnv() const { return gateEnv_; }

  void process(const float *in, float *out, uint32_t frames) {
    if (frames == 0) return;
    if (dirty_) recalc();

    for (uint32_t i = 0; i < frames; ++i) {
      const float sClean0 = in[2 * i];
      const float sClean1 = in[2 * i + 1];
      if (!isFinitef(sClean0) || !isFinitef(sClean1)) {
        out[2 * i] = 0.f;
        out[2 * i + 1] = 0.f;
        reset();
        continue;
      }

      const uint32_t tick = sampleTick_++;

      float s0 = sClean0;
      float s1 = sClean1;
      agIn_ += agA_ * (0.5f * (sClean0 * sClean0 + sClean1 * sClean1) - agIn_);

      // XY morph 2D lissé (~5 ms) : anti-pop sur activation et relâchement du pad
      touchEnv_ += touchSmoothA_ * ((touchActive_ ? 1.f : 0.f) - touchEnv_);
      touchSmoothX_ += touchSmoothA_ * (touchX_ - touchSmoothX_);
      touchSmoothY_ += touchSmoothA_ * (touchY_ - touchSmoothY_);
      if (touchEnv_ > 0.0005f) {
        const float yBoost = 1.f + 0.08f * touchSmoothY_ * touchEnv_;
        s0 *= yBoost;
        s1 *= yBoost;
        const float touchEdge = 0.04f * touchSmoothX_ * touchEnv_;
        s0 += touchEdge * fast_tanh(s0 * 3.f);
        s1 += touchEdge * fast_tanh(s1 * 3.f);
      }

      // lissage coefficients et gains
      tapeA_ += filterSmoothA_ * (tapeAT_ - tapeA_);
      distA_ += filterSmoothA_ * (distAT_ - distA_);
      satG_ += filterSmoothA_ * (satGT_ - satG_);
      satDriveN_ += filterSmoothA_ * (satDriveNT_ - satDriveN_);
      distG_ += filterSmoothA_ * (distGT_ - distG_);
      distWet_ += filterSmoothA_ * (distWetT_ - distWet_);
      compMix_ += filterSmoothA_ * (compMixT_ - compMix_);
      compMakeup_ += filterSmoothA_ * (compMakeupT_ - compMakeup_);
      crushMix_ += filterSmoothA_ * (crushMixT_ - crushMix_);

      if ((tick & 7U) == 0U && std::fabs(satG_ - satGT_) > 1e-4f) {
        updateSatNorms();
      }
      if ((tick & 15U) == 0U) {
        wow_ = 1.f + 0.008f * fastSin2Pi(wowPhase_);
        wowPhase_ += wowInc16_;
        if (wowPhase_ >= 1.f) wowPhase_ -= 1.f;
      }

      // stage fades
      satFade_ += stageFadeA_ * ((satOn_ ? 1.f : 0.f) - satFade_);
      distFade_ += stageFadeA_ * ((distOn_ ? 1.f : 0.f) - distFade_);
      compFade_ += stageFadeA_ * ((compOn_ ? 1.f : 0.f) - compFade_);
      crushFade_ += stageFadeA_ * ((crushOn_ ? 1.f : 0.f) - crushFade_);

      // 1. saturation avec pré/de-emphasis intégrée et fondu propre
      if (satFade_ > 0.001f) {
        float sat0 = preEmphasis(s0, 0);
        float sat1 = preEmphasis(s1, 1);
        sat0 = saturate(sat0, 0, wow_);
        sat1 = saturate(sat1, 1, wow_);
        sat0 = deEmphasis(sat0, 0);
        sat1 = deEmphasis(sat1, 1);
        s0 += satFade_ * (sat0 - s0);
        s1 += satFade_ * (sat1 - s1);
        if (xf_ < 1.f) {
          xf_ += xfStep_;
          if (xf_ >= 1.f) {
            xf_ = 1.f;
            typePrev_ = type_;
            if (pendingTypeValid_) {
              const int32_t nextType = pendingType_;
              pendingTypeValid_ = false;
              if (nextType != type_) {
                typePrev_ = type_;
                type_ = nextType;
                xf_ = 0.f;
              }
            }
          }
        }
      } else if (!satOn_) {
        // Étage totalement fondu : aligne type_ et nettoie les états filtres
        type_ = typePrev_ = pendingType_;
        xf_ = 1.f;
        pendingTypeValid_ = false;
        for (int c = 0; c < 2; ++c) {
          preZ_[c] = deZ_[c] = tapeZ_[c] = excZ_[c] = 0.f;
          dcX1_[0][c] = dcX1_[1][c] = dcY1_[0][c] = dcY1_[1][c] = 0.f;
        }
      }

      // 2. distorsion ADAA + mix parallèle lissé + feedback interne stable
      if (distFade_ > 0.001f) {
        const float d0 = distort(s0, 0);
        const float d1 = distort(s1, 1);
        const float dw = distFade_ * distWet_;
        s0 += dw * (d0 - s0);
        s1 += dw * (d1 - s1);
      } else if (!distOn_) {
        for (int c = 0; c < 2; ++c) {
          distU1_[c] = distZ_[c] = distFb_[c] = hpX1_[c] = hpY1_[c] = 0.f;
        }
      }

      // 3. compression parallèle (peak / RMS blend + side-chain HP ~150 Hz)
      if (compFade_ > 0.001f) {
        const float sc0 = s0 - scX1_[0] + scHpR_ * scY1_[0];
        const float sc1 = s1 - scX1_[1] + scHpR_ * scY1_[1];
        scX1_[0] = s0; scY1_[0] = sc0;
        scX1_[1] = s1; scY1_[1] = sc1;
        const float a0 = std::fabs(sc0);
        const float a1 = std::fabs(sc1);
        const float peak = a0 > a1 ? a0 : a1;
        const float scPwr = 0.5f * (sc0 * sc0 + sc1 * sc1);
        rmsEnv_ += rmsA_ * (scPwr - rmsEnv_);

        // Sous-échantillonnage sqrt + pow tous les 4 échantillons (~83 us, invariant taille bloc)
        if ((tick & 3U) == 0U) {
          cachedRms_ = std::sqrt(rmsEnv_ + 1e-12f);
        }
        const float det = peak * (1.f - compAmtN_ * 0.5f) + cachedRms_ * (compAmtN_ * 0.5f);
        env_ += (det > env_ ? atk_ : rel_) * (det - env_);

        if ((tick & 3U) == 0U) {
          if (env_ > th_) {
            cachedTargetGain_ = std::pow(env_ / th_, invRatio_ - 1.f);
          } else {
            cachedTargetGain_ = 1.f;
          }
        }
        // Lissage anti-zipper rapide (l'attaque/relâchement est déjà portée par env_)
        gain_ += compGainSmoothA_ * (cachedTargetGain_ - gain_);

        const float dry0 = s0;
        const float dry1 = s1;
        const float comp0 = dry0 * gain_ * compMakeup_;
        const float comp1 = dry1 * gain_ * compMakeup_;
        const float invNorm = 1.f / (1.f + compMix_);
        const float mixed0 = (dry0 + compMix_ * comp0) * invNorm;
        const float mixed1 = (dry1 + compMix_ * comp1) * invNorm;
        s0 += compFade_ * (mixed0 - dry0);
        s1 += compFade_ * (mixed1 - dry1);
      } else if (!compOn_) {
        env_ = rmsEnv_ = cachedRms_ = 0.f;
        gain_ = cachedTargetGain_ = 1.f;
        scX1_[0] = scX1_[1] = scY1_[0] = scY1_[1] = 0.f;
      }

      // 4. crusher (mid/side : ZOH vintage sampler, bits actifs même à RATE=0, dither TPDF)
      if (crushFade_ > 0.001f) {
        const float mid = 0.5f * (s0 + s1);
        const float side = 0.5f * (s0 - s1);
        if (!crusherPrimed_) {
          ph_ = 0.f;
          held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
          held_[1] = (bitsOn_ && std::fabs(side) > 1e-7f) ? quantizeDither(side) : side;
          crusherPrimed_ = true;
        } else {
          ph_ += invStep_;
          if (ph_ >= 1.f) {
            ph_ -= 1.f;
            held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
            held_[1] = (bitsOn_ && std::fabs(side) > 1e-7f) ? quantizeDither(side) : side;
          }
        }
        const float cMid = held_[0];
        const float cSide = held_[1];
        const float midMix = bitsOn_ ? crushMix_ : (crushMix_ * 0.85f);
        const float mixedMid = mid + crushFade_ * midMix * (cMid - mid);
        const float mixedSide = side + crushFade_ * crushMix_ * (cSide - side);
        s0 = mixedMid + mixedSide;
        s1 = mixedMid - mixedSide;
      } else {
        crusherPrimed_ = false;
        ph_ = 0.f;
      }

      // 5. porte adaptative post-crusher (side-chain sur entrée propre -> silence total sur pauses)
      const float cleanLvl = std::fabs(sClean0) > std::fabs(sClean1)
                                 ? std::fabs(sClean0)
                                 : std::fabs(sClean1);
      gateDet_ += (cleanLvl > gateDet_ ? gateDetAtk_ : gateDetRel_) * (cleanLvl - gateDet_);
      float gateTarget = 1.f;
      if (agOn_) {
        const float driveNorm = (satG_ - 0.1f) * (1.f / 15.f) + (distG_ - 1.f) * (1.f / 39.f);
        const float gateTh = 0.002f + 0.010f * clampf(driveNorm, 0.f, 1.f);
        if (gateDet_ <= gateTh) {
          const float r = gateDet_ / gateTh;
          gateTarget = r * r;
        }
      }
      gateEnv_ += (gateTarget > gateEnv_ ? gateAtk_ : gateRel_) * (gateTarget - gateEnv_);
      s0 *= gateEnv_;
      s1 *= gateEnv_;

      // 6. largeur stéréo dynamique progressive liée à l'activité réelle (100% mono-compatible)
      {
        const float mid = 0.5f * (s0 + s1);
        const float activity = clampf(satFade_ * satDriveN_ +
                                      distFade_ * distWet_ * 0.5f +
                                      crushFade_ * crushMix_ * 0.5f, 0.f, 1.f);
        const float widthBoost = 1.f + 0.12f * activity;
        const float side = 0.5f * (s0 - s1) * widthBoost;
        s0 = mid + side;
        s1 = mid - side;
      }

      // 7. AGC lente : lissée au bypass, figée pendant le decay de porte, retour à 1.0 sur vrai silence
      const float outPower = 0.5f * (s0 * s0 + s1 * s1);
      agOut_ += agA_ * (outPower - agOut_);
      if ((tick & 15U) == 0U) {
        if (!agOn_ || gateEnv_ < 0.02f) {
          cachedTargetAg_ = 1.f;
        } else if (gateEnv_ > 0.5f) {
          if (agIn_ > 1e-7f && agOut_ > 1e-9f) {
            cachedTargetAg_ = clampf(std::sqrt(agIn_ / agOut_), 0.25f, 2.f);
          } else {
            cachedTargetAg_ = 1.f;
          }
        }
      }
      agGain_ += agGainA_ * (cachedTargetAg_ - agGain_);
      s0 *= agGain_;
      s1 *= agGain_;

      // 8. exciter harmonique passe-haut ~3.2 kHz (progressif + crossfade TYPE lissé)
      if (satFade_ > 0.001f) {
        const float excPrev = (typePrev_ == kTube) ? 0.14f : 0.08f;
        const float excCurr = (type_ == kTube) ? 0.14f : 0.08f;
        const float excType = (xf_ >= 1.f) ? excCurr : (excPrev + (excCurr - excPrev) * xf_);
        const float exc = satFade_ * satDriveN_ * excType;
        excZ_[0] += excA_ * (s0 - excZ_[0]);
        excZ_[1] += excA_ * (s1 - excZ_[1]);
        const float hp0 = s0 - excZ_[0];
        const float hp1 = s1 - excZ_[1];
        s0 += exc * fast_tanh(hp0 * 2.5f);
        s1 += exc * fast_tanh(hp1 * 2.5f);
      }

      // 9. output DC block transparent (~5 Hz)
      {
        const float y0 = s0 - outDcX_[0] + dcOutR_ * outDcY_[0];
        outDcX_[0] = s0;
        outDcY_[0] = y0;
        s0 = y0;
        const float y1 = s1 - outDcX_[1] + dcOutR_ * outDcY_[1];
        outDcX_[1] = s1;
        outDcY_[1] = y1;
        s1 = y1;
      }

      // 10. garde NaN/Inf AVANT softClip + soft clip C1 gain unitaire
      if (!isFinitef(s0) || !isFinitef(s1)) {
        out[2 * i] = 0.f;
        out[2 * i + 1] = 0.f;
        reset();
        continue;
      }
      out[2 * i] = softClip(s0);
      out[2 * i + 1] = softClip(s1);

      // Purge périodique des dénormaux (tous les 64 échantillons, invariant taille bloc)
      if ((tick & 63U) == 63U) {
        zapAllDenormals();
      }
    }
  }

 private:
  CRADOSSE_ALWAYS_INLINE void zapAllDenormals() {
    agIn_ = zapDenormal(agIn_);
    agOut_ = zapDenormal(agOut_);
    env_ = zapDenormal(env_);
    rmsEnv_ = zapDenormal(rmsEnv_);
    gateDet_ = zapDenormal(gateDet_);
    gateEnv_ = zapDenormal(gateEnv_);
    touchEnv_ = zapDenormal(touchEnv_);
    for (int c = 0; c < 2; ++c) {
      dcY1_[0][c] = zapDenormal(dcY1_[0][c]);
      dcY1_[1][c] = zapDenormal(dcY1_[1][c]);
      tapeZ_[c] = zapDenormal(tapeZ_[c]);
      distZ_[c] = zapDenormal(distZ_[c]);
      distFb_[c] = zapDenormal(distFb_[c]);
      hpY1_[c] = zapDenormal(hpY1_[c]);
      preZ_[c] = zapDenormal(preZ_[c]);
      deZ_[c] = zapDenormal(deZ_[c]);
      scY1_[c] = zapDenormal(scY1_[c]);
      excZ_[c] = zapDenormal(excZ_[c]);
      outDcY_[c] = zapDenormal(outDcY_[c]);
    }
  }

  CRADOSSE_ALWAYS_INLINE float preEmphasis(float x, int c) {
    preZ_[c] += preA_ * (x - preZ_[c]);
    return x + 0.35f * (x - preZ_[c]);
  }

  CRADOSSE_ALWAYS_INLINE float deEmphasis(float x, int c) {
    deZ_[c] += preA_ * (x - deZ_[c]);
    return x - 0.25f * (x - deZ_[c]);
  }

  CRADOSSE_ALWAYS_INLINE float dcBlock(float x, int slot, int c) {
    const float y = x - dcX1_[slot][c] + dcR_ * dcY1_[slot][c];
    dcX1_[slot][c] = x;
    dcY1_[slot][c] = y;
    return y;
  }

  CRADOSSE_ALWAYS_INLINE float satCore(int32_t type, float x, int c, float wow) {
    float y;
    switch (type) {
      case kTube: {
        y = (fast_tanh(satG_ * x + tubeBias_) - tubeOff_) * tubeNorm_;
        y = dcBlock(y, 0, c);
        break;
      }
      case kTape: {
        y = fast_tanh(satG_ * x * wow) * satNorm_;
        tapeZ_[c] += tapeA_ * (y - tapeZ_[c]);
        y = tapeZ_[c];
        break;
      }
      default:
        y = (x >= 0.f) ? fast_tanh(satG_ * x) : 0.85f * fast_tanh(satG_ * 2.f * x);
        y = dcBlock(y, 1, c) * transNorm_;
        break;
    }
    return y;
  }

  CRADOSSE_ALWAYS_INLINE float saturate(float x, int c, float wow) {
    if (xf_ >= 1.f) return satCore(type_, x, c, wow);
    const float a = satCore(typePrev_, x, c, wow);
    const float b = satCore(type_, x, c, wow);
    return a + (b - a) * xf_;
  }

  CRADOSSE_ALWAYS_INLINE float distort(float x, int c) {
    // Feedback interne stable dans la boucle de distorsion (|G_loop| < 1)
    const float u = x * distG_ + 0.28f * distFb_[c];
    const float u1 = distU1_[c];
    const float du = u - u1;
    float y;
    if (u >= 1.f && u1 >= 1.f) {
      y = 1.f;
    } else if (u <= -1.f && u1 <= -1.f) {
      y = -1.f;
    } else if (std::fabs(du) > 1e-4f) {
      y = (clipF1(u) - clipF1(u1)) / du;
    } else {
      y = clampf(0.5f * (u + u1), -1.f, 1.f);
    }
    distU1_[c] = u;
    distZ_[c] += distA_ * (y - distZ_[c]);
    y = distZ_[c];
    // HP de clarté ~80 Hz
    const float hp = y - hpX1_[c] + hpA_ * hpY1_[c];
    hpX1_[c] = y;
    hpY1_[c] = hp;
    distFb_[c] = clampf(hp, -1.f, 1.f);
    return clampf(hp, -1.2f, 1.2f);
  }

  // Dither TPDF (triangulaire, moyenne nulle, sans modulation de bruit)
  CRADOSSE_ALWAYS_INLINE float nextDither() {
    ditherState_ = ditherState_ * 1664525U + 1013904223U;
    const float r1 = static_cast<float>(ditherState_ >> 8) * (1.f / 16777216.f);
    ditherState_ = ditherState_ * 1664525U + 1013904223U;
    const float r2 = static_cast<float>(ditherState_ >> 8) * (1.f / 16777216.f);
    return (r1 - r2) * invLevels_;
  }

  CRADOSSE_ALWAYS_INLINE float quantizeAsym(float x) {
    // dither TPDF + asymétrie R-2R vintage strictement nulle à 0 (aucun offset DC sur silence)
    x = clampf(x, -2.f, 2.f);
    const float d = nextDither();
    const float ladder = (x > 0.f) ? (0.25f * invLevels_)
                       : ((x < 0.f) ? (-0.25f * invLevels_) : 0.f);
    return fastFloorf((x + ladder + d) * levels_ + 0.5f) * invLevels_;
  }

  CRADOSSE_ALWAYS_INLINE float quantizeDither(float x) {
    x = clampf(x, -2.f, 2.f);
    const float d = nextDither();
    return fastFloorf((x + d) * levels_ + 0.5f) * invLevels_;
  }

  CRADOSSE_ALWAYS_INLINE void updateSatNorms() {
    const float g = satG_ > 0.01f ? satG_ : 0.01f;
    const float posT = fast_tanh(g);
    satNorm_ = 1.f / posT;
    const float negTrans = 0.85f * fast_tanh(2.f * g);
    const float maxTrans = posT > negTrans ? posT : negTrans;
    transNorm_ = 1.f / (maxTrans > 0.01f ? maxTrans : 0.01f);
    tubeBias_ = kTubeBias * (0.6f + 0.8f * (satG_ * (1.f / 15.f)));
    tubeOff_ = fast_tanh(tubeBias_);
    const float pos = fast_tanh(satG_ + tubeBias_) - tubeOff_;
    const float neg = tubeOff_ + fast_tanh(satG_ - tubeBias_);
    const float denom = pos > neg ? pos : neg;
    tubeNorm_ = 1.f / (denom > 0.01f ? denom : 0.01f);
  }

  void recalc() {
    dirty_ = false;
    const float sd = p_[kSatDrive] * 0.01f;
    satOn_ = sd > 0.001f;
    satDriveNT_ = sd;
    satGT_ = 0.1f + 15.f * sd * sd;

    const int32_t requestedType = p_[kSatType];
    if (!satOn_ && satFade_ <= 0.001f) {
      type_ = typePrev_ = requestedType;
      xf_ = 1.f;
      pendingType_ = requestedType;
      pendingTypeValid_ = false;
    } else if (xf_ < 1.f) {
      if (requestedType == type_) {
        pendingType_ = requestedType;
        pendingTypeValid_ = false;
      } else {
        pendingType_ = requestedType;
        pendingTypeValid_ = true;
      }
    } else if (requestedType != type_) {
      typePrev_ = type_;
      type_ = requestedType;
      xf_ = 0.f;
      pendingType_ = requestedType;
      pendingTypeValid_ = false;
    } else {
      pendingType_ = requestedType;
    }

    const float fcTape = 20000.f - 12000.f * sd;
    tapeAT_ = clampf(1.f - std::exp(-2.f * kPi * fcTape / fs_), 0.f, 1.f);

    const float dd = p_[kDistDrive] * 0.01f;
    distOn_ = dd > 0.001f;
    distGT_ = 1.f + 39.f * dd * dd;
    distWetT_ = clampf(dd * (2.f - dd), 0.f, 1.f);  // courbe progressive jusqu'à 100% wet
    const float fcDist = 500.f * std::pow(32.f, p_[kDistTone] * 0.01f);
    distAT_ = clampf(1.f - std::exp(-2.f * kPi * fcDist / fs_), 0.f, 1.f);

    const float amt = p_[kCompAmt] * 0.01f;
    compAmtN_ = amt;
    compMixT_ = p_[kCompMix] * 0.02f;
    compOn_ = (amt > 0.001f) && (compMixT_ > 0.001f);
    // Comp Amount curve : ratio 4:1 -> 20:1, seuil -8 -> -40 dB
    const float ratio = 4.f + 16.f * amt;
    invRatio_ = 1.f / ratio;
    const float thDb = -8.f - 32.f * amt;
    th_ = std::pow(10.f, thDb * 0.05f);
    const float mkDb = clampf(-thDb * (1.f - invRatio_) * 0.45f, 0.f, 15.f);
    compMakeupT_ = std::pow(10.f, mkDb * 0.05f);

    // crusher : free rate ou tempo-synced sur harmoniques musicales audibles
    const float r = p_[kCrushRate] * 0.01f;
    if (tempo_ > 0.f && r >= 0.01f) {
      static const float kMults[8] = {12288.f, 8192.f, 6144.f, 4096.f, 2048.f, 1024.f, 512.f, 256.f};
      const int32_t idx = clampi(static_cast<int32_t>(r * 7.99f), 0, 7);
      const float mult = kMults[idx];
      const float holdSamples = (fs_ * 60.f) / (tempo_ * mult);
      invStep_ = holdSamples >= 1.002f ? (1.f / holdSamples) : (1.f / 1.002f);
    } else {
      invStep_ = 1.f / (1.f + 47.f * r * r);
    }
    const int32_t bits = clampi(sceneBits_, 2, 16);
    bitsOn_ = bits < 16;
    levels_ = std::ldexp(1.f, bits - 1);
    invLevels_ = 1.f / levels_;
    crushOn_ = (invStep_ < 0.999f) || bitsOn_;
    // Quand bits < 16, quantifier à 100% (DAC authentique même à RATE=0) ; sinon proportionnel à RATE
    crushMixT_ = bitsOn_ ? 1.f : clampf(r, 0.f, 1.f);

    agOn_ = satOn_ || distOn_ || compOn_ || crushOn_;
    updateSatNorms();
  }

  float fs_ = 48000.f;
  int32_t p_[kNumParams] = {0};
  volatile bool dirty_ = false;
  int32_t type_ = kTube, typePrev_ = kTube;
  float xf_ = 1.f, xfStep_ = 0.01f;
  int32_t pendingType_ = kTube;
  bool pendingTypeValid_ = false;
  float filterSmoothA_ = 0.01f;
  float stageFadeA_ = 0.01f;
  float tempo_ = 0.f;

  bool agOn_ = false;
  float agA_ = 0.0001f, agGainA_ = 0.001f;
  float agIn_ = 0.f, agOut_ = 0.f, agGain_ = 1.f, cachedTargetAg_ = 1.f;

  bool satOn_ = false;
  float satGT_ = 0.1f, satG_ = 0.1f, satNorm_ = 1.f, transNorm_ = 1.f;
  float satDriveNT_ = 0.f, satDriveN_ = 0.f;
  float tubeBias_ = kTubeBias, tubeOff_ = 0.f, tubeNorm_ = 1.f;
  float tapeA_ = 0.5f, tapeAT_ = 0.5f, dcR_ = 0.999f, dcOutR_ = 0.99935f;
  float dcX1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}}, dcY1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
  float tapeZ_[2] = {0.f, 0.f};
  float satFade_ = 0.f;

  bool distOn_ = false;
  float distGT_ = 1.f, distG_ = 1.f, distWetT_ = 0.f, distWet_ = 0.f;
  float distA_ = 0.5f, distAT_ = 0.5f;
  float distU1_[2] = {0.f, 0.f}, distZ_[2] = {0.f, 0.f}, distFb_[2] = {0.f, 0.f};
  float distFade_ = 0.f;
  float hpA_ = 0.01f;
  float hpX1_[2] = {0.f, 0.f}, hpY1_[2] = {0.f, 0.f};

  bool compOn_ = false;
  float compAmtN_ = 0.f;
  float compMixT_ = 0.f, compMix_ = 0.f;
  float compMakeupT_ = 1.f, compMakeup_ = 1.f;
  float th_ = 0.5f, invRatio_ = 1.f / 12.f;
  float atk_ = 0.01f, rel_ = 0.001f, compGainSmoothA_ = 0.02f;
  float scHpR_ = 0.98f, rmsA_ = 0.002f;
  float env_ = 0.f, rmsEnv_ = 0.f, cachedRms_ = 0.f;
  float gain_ = 1.f, cachedTargetGain_ = 1.f;
  float compFade_ = 0.f;

  bool crushOn_ = false, bitsOn_ = false;
  int32_t sceneBits_ = 16;
  float invStep_ = 1.f, ph_ = 0.f, levels_ = 32768.f, invLevels_ = 1.f / 32768.f;
  float crushMixT_ = 0.f, crushMix_ = 0.f;
  bool crusherPrimed_ = false;
  float held_[2] = {0.f, 0.f};
  float crushFade_ = 0.f;
  uint32_t ditherState_ = 0U;
  uint32_t sampleTick_ = 0U;

  float preA_ = 0.3f;
  float preZ_[2] = {0.f, 0.f}, deZ_[2] = {0.f, 0.f};

  float gateDetAtk_ = 0.01f, gateDetRel_ = 0.001f;
  float gateAtk_ = 0.01f, gateRel_ = 0.001f;
  float gateDet_ = 0.f, gateEnv_ = 0.f;

  bool touchActive_ = false;
  float touchX_ = 0.f, touchY_ = 0.f;
  float touchEnv_ = 0.f, touchSmoothX_ = 0.f, touchSmoothY_ = 0.f, touchSmoothA_ = 0.01f;

  float excA_ = 0.3f;
  float excZ_[2] = {0.f, 0.f};

  float scX1_[2] = {0.f, 0.f}, scY1_[2] = {0.f, 0.f};
  float wowPhase_ = 0.f, wowInc16_ = 0.00005f, wow_ = 1.f;
  float outDcX_[2] = {0.f, 0.f}, outDcY_[2] = {0.f, 0.f};
};

}  // namespace satfx
