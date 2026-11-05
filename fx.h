/*
 *  fx.h — CRADOSSE : chaîne pour Korg NTS-3 (genericfx, stéréo, 48 kHz)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Entrée -> XY morph 2D lissé (anti-pop pad release, touch X: éclat / touch Y: drive)
 *         -> SATURATION (tube / tape / transistor, crossfade)
 *            avec pré/de-emphasis dynamique
 *         -> DISTORSION (ADAA hard-clip + tone + HP clarté + feedback interne contractif stable)
 *         -> COMPRESSION PARALLÈLE (peak/RMS, side-chain HP, auto-makeup)
 *         -> PORTE ADAPTATIVE (détecteur side-chain sur entrée propre, seuil adaptatif au drive)
 *         -> CRUSHER vintage sampler (maintien ZOH authentique, punch mid, dither symétrique)
 *         -> LARGEUR STÉRÉO DYNAMIQUE (100% mono-compatible)
 *         -> AGC LENTE (boost limité à +6 dB, calcul ratio sous-échantillonné)
 *         -> EXCITER HARMONIQUE (side-chain passe-haut ~3.2 kHz pour brillance/air sans boue)
 *         -> DC BLOCK transparent (5 Hz)
 *         -> SOFT CLIP final sans repliement (normalisé C1, garde NaN)
 *
 *  Chaque étage principal est bypassé / fondu quand son réglage est à zéro.
 *  Aucune mémoire dynamique.
 */
#pragma once

#include <cstdint>
#include <cmath>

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
static constexpr int32_t kParamMax[kNumParams] = {18, 100, 2, 100, 100, 100, 100, 100};

static constexpr float kPi = 3.14159265f;
static constexpr float kTubeBias = 0.4f;

static inline float clampf(float x, float lo, float hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

// tanh rationnel, borné (Padé [3/2], C1 continu à +-3)
static inline float fast_tanh(float x) {
  x = clampf(x, -3.f, 3.f);
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}

// soft clip final (cubic doux normalisé, strictement croissant et borné sans repliement)
static inline float softClip(float x) {
  x = clampf(x, -1.f, 1.f);
  return 1.5f * x * (1.f - 0.3333333f * x * x);
}

// Antidérivée du hard clip (ADAA)
static inline float clipF1(float x) {
  if (x <= -1.f) return -x - 0.5f;
  if (x >= 1.f) return x - 0.5f;
  return 0.5f * x * x;
}

class Fx {
 public:
  constexpr Fx() {}

  void init(float fs) {
    fs_ = fs;
    agA_ = 1.f - expf(-1.f / (0.35f * fs));               // AGC power ~350 ms
    agGainA_ = 1.f - expf(-1.f / (0.180f * fs));          // AGC gain ~180 ms
    xfStep_ = 1.f / (0.015f * fs);
    filterSmoothA_ = 1.f - expf(-1.f / (0.005f * fs));
    stageFadeA_ = 1.f - expf(-1.f / (0.008f * fs));       // ~8 ms stage crossfade
    dcR_ = 1.f - (2.f * kPi * 10.f / fs);
    dcOutR_ = 1.f - (2.f * kPi * 5.f / fs);               // DC block de sortie ~5 Hz (préserve sub-bass)
    atk_ = 1.f - expf(-1.f / (0.003f * fs));              // ~3 ms
    rel_ = 1.f - expf(-1.f / (0.080f * fs));              // ~80 ms
    // pré/de-emphasis ~3 kHz shelf léger
    preA_ = 1.f - expf(-2.f * kPi * 3000.f / fs);
    // HP de clarté post-dist ~80 Hz
    hpA_ = expf(-2.f * kPi * 80.f / fs);

    // Détecteur et lissage de porte (side-chain sur entrée propre)
    gateDetAtk_ = 1.f - expf(-1.f / (0.002f * fs));       // ~2 ms
    gateDetRel_ = 1.f - expf(-1.f / (0.060f * fs));       // ~60 ms
    gateAtk_ = 1.f - expf(-1.f / (0.003f * fs));          // ~3 ms
    gateRel_ = 1.f - expf(-1.f / (0.040f * fs));          // ~40 ms

    // Exciter HP ~3.2 kHz
    excA_ = 1.f - expf(-2.f * kPi * 3200.f / fs);
    // Touch smoothing ~5 ms (évite tout pop au relâchement)
    touchSmoothA_ = 1.f - expf(-1.f / (0.005f * fs));

    // Défauts synchronisés avec Preset 0 CLEAN
    static const int32_t kDefaults[kNumParams] = {0, 22, 0, 0, 68, 15, 35, 0};
    for (int i = 0; i < kNumParams; ++i) p_[i] = kDefaults[i];
    sceneBits_ = 16;

    recalc();
    satG_ = satGT_;
    distG_ = distGT_;
    reset();
  }

  void reset() {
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
    gain_ = 1.f;
    cachedTargetGain_ = 1.f;
    ph_ = 0.f;
    agIn_ = agOut_ = 0.f;
    agGain_ = 1.f;
    cachedTargetAg_ = 1.f;
    xf_ = 1.f;
    pendingTypeValid_ = false;
    pendingType_ = type_;
    crusherPrimed_ = false;
    satFade_ = distFade_ = compFade_ = crushFade_ = 0.f;
    ditherState_ = 0U;
    tempo_ = 0.f;
    gateDet_ = 0.f;
    gateEnv_ = 0.f;
    wowPhase_ = 0.f;
    touchEnv_ = 0.f;
    touchSmoothX_ = 0.f;
    touchSmoothY_ = 0.f;
  }

  void setParam(uint8_t id, int32_t v) {
    if (id >= kNumParams) return;
    v = v < kParamMin[id] ? kParamMin[id] : (v > kParamMax[id] ? kParamMax[id] : v);
    if (p_[id] == v) return;   // cache : pas de recalc inutile
    p_[id] = v;
    recalc();
  }

  int32_t getParam(uint8_t id) const { return id < kNumParams ? p_[id] : 0; }

  void setTempo(float bpm) {
    tempo_ = bpm > 20.f && bpm < 300.f ? bpm : 0.f;
    recalc();
  }

  void setSceneBits(int32_t bits) {
    sceneBits_ = bits < 2 ? 2 : (bits > 16 ? 16 : bits);
    recalc();
  }

  void setTouchActive(bool active, float xNorm, float yNorm) {
    touchActive_ = active;
    touchX_ = xNorm;
    touchY_ = yNorm;
  }

  float getGateEnv() const { return gateEnv_; }

  void process(const float *in, float *out, uint32_t frames) {
    if (frames == 0) return;
    blockUpdate();

    // Avancement wow/flutter unifié par frame (phase identique L/R)
    wowPhase_ += 0.15f / fs_;
    if (wowPhase_ > 1.f) wowPhase_ -= 1.f;
    const float wow = 1.f + 0.004f * sinf(2.f * kPi * wowPhase_);

    for (uint32_t i = 0; i < frames; ++i) {
      const float sClean0 = in[2 * i];
      const float sClean1 = in[2 * i + 1];
      float s0 = sClean0;
      float s1 = sClean1;
      agIn_ += agA_ * (0.5f * (sClean0 * sClean0 + sClean1 * sClean1) - agIn_);

      // XY morph 2D lissé (~5 ms) : anti-pop sur relâchement du pad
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

      // lissage coefficients
      tapeA_ += filterSmoothA_ * (tapeAT_ - tapeA_);
      distA_ += filterSmoothA_ * (distAT_ - distA_);
      satG_ += filterSmoothA_ * (satGT_ - satG_);
      distG_ += filterSmoothA_ * (distGT_ - distG_);

      // stage fades
      satFade_ += stageFadeA_ * ((satOn_ ? 1.f : 0.f) - satFade_);
      distFade_ += stageFadeA_ * ((distOn_ ? 1.f : 0.f) - distFade_);
      compFade_ += stageFadeA_ * ((compOn_ ? 1.f : 0.f) - compFade_);
      crushFade_ += stageFadeA_ * ((crushOn_ ? 1.f : 0.f) - crushFade_);

      // 1. saturation avec pré/de-emphasis intégrée et fondu propre
      if (satFade_ > 0.001f) {
        float sat0 = preEmphasis(s0, 0);
        float sat1 = preEmphasis(s1, 1);
        sat0 = saturate(sat0, 0, wow);
        sat1 = saturate(sat1, 1, wow);
        sat0 = deEmphasis(sat0, 0);
        sat1 = deEmphasis(sat1, 1);
        s0 += satFade_ * (sat0 - s0);
        s1 += satFade_ * (sat1 - s1);
        if (xf_ < 1.f) {
          xf_ += xfStep_;
          if (xf_ >= 1.f) {
            xf_ = 1.f;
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
      }

      // 2. distorsion + mix parallèle + feedback interne stable
      if (distFade_ > 0.001f) {
        float d0 = distort(s0, 0);
        float d1 = distort(s1, 1);
        const float wet = clampf(distG_ * 0.02f, 0.f, 1.f);
        s0 += distFade_ * wet * (d0 - s0);
        s1 += distFade_ * wet * (d1 - s1);
      }

      // 3. compression parallèle (peak / RMS blend + side-chain HP)
      if (compFade_ > 0.001f) {
        const float sc0 = s0 - scX1_[0] + 0.98f * scY1_[0];
        const float sc1 = s1 - scX1_[1] + 0.98f * scY1_[1];
        scX1_[0] = s0; scY1_[0] = sc0;
        scX1_[1] = s1; scY1_[1] = sc1;
        const float a0 = fabsf(sc0);
        const float a1 = fabsf(sc1);
        const float peak = a0 > a1 ? a0 : a1;
        // RMS blend when Comp Amount is high
        rmsEnv_ += 0.002f * (peak * peak - rmsEnv_);
        const float rms = sqrtf(rmsEnv_ + 1e-12f);
        const float amtN = p_[kCompAmt] * 0.01f;
        const float det = peak * (1.f - amtN * 0.5f) + rms * (amtN * 0.5f);
        env_ += (det > env_ ? atk_ : rel_) * (det - env_);

        // Sous-échantillonnage du powf tous les 4 échantillons pour économiser le CPU
        if ((i & 3) == 0) {
          if (env_ > th_) {
            cachedTargetGain_ = powf(env_ / th_, invRatio_ - 1.f);
          } else {
            cachedTargetGain_ = 1.f;
          }
        }
        const float gainCoeff = cachedTargetGain_ < gain_ ? atk_ : rel_;
        gain_ += gainCoeff * (cachedTargetGain_ - gain_);

        const float dry0 = s0;
        const float dry1 = s1;
        const float comp0 = dry0 * gain_ * makeup_;
        const float comp1 = dry1 * gain_ * makeup_;
        const float mixed0 = (dry0 + mix_ * comp0) * invNorm_;
        const float mixed1 = (dry1 + mix_ * comp1) * invNorm_;
        s0 += compFade_ * (mixed0 - dry0);
        s1 += compFade_ * (mixed1 - dry1);
      }

      // 4. porte avec détecteur side-chain sur l'entrée propre et seuil adaptatif au drive
      const float cleanLvl = fabsf(sClean0) > fabsf(sClean1) ? fabsf(sClean0) : fabsf(sClean1);
      gateDet_ += (cleanLvl > gateDet_ ? gateDetAtk_ : gateDetRel_) * (cleanLvl - gateDet_);
      const float driveNorm = (satG_ - 0.1f) * (1.f / 15.f) + (distG_ - 1.f) * (1.f / 39.f);
      const float gateTh = 0.002f + 0.010f * clampf(driveNorm, 0.f, 1.f);
      const float invGateTh = 1.f / gateTh;
      const float gateTarget = gateDet_ > gateTh ? 1.f : (gateDet_ * invGateTh);
      gateEnv_ += (gateTarget > gateEnv_ ? gateAtk_ : gateRel_) * (gateTarget - gateEnv_);
      s0 *= gateEnv_;
      s1 *= gateEnv_;

      // 5. crusher (mid/side : punch ZOH vintage sampler sur le Mid, dither symétrique sur le Side)
      if (crushFade_ > 0.001f) {
        const float mid = 0.5f * (s0 + s1);
        const float side = 0.5f * (s0 - s1);
        if (!crusherPrimed_) {
          ph_ = 0.f;
          held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
          held_[1] = bitsOn_ ? quantizeDither(side * 1.4f) : side;
          crusherPrimed_ = true;
        } else {
          ph_ += invStep_;
          if (ph_ >= 1.f) {
            ph_ -= 1.f;
            held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
            held_[1] = bitsOn_ ? quantizeDither(side * 1.4f) : side;
          }
        }
        // Zero-Order Hold authentique (maintien d'échantillon SP-1200 / S950 sans lissage de phase)
        const float cMid = held_[0];
        const float cSide = held_[1];
        const float crushMix = clampf(p_[kCrushRate] * 0.01f, 0.f, 1.f);
        const float midMix = crushMix * 0.85f;
        const float mixedMid = mid + crushFade_ * midMix * (cMid - mid);
        const float mixedSide = side + crushFade_ * crushMix * (cSide - side);
        s0 = mixedMid + mixedSide;
        s1 = mixedMid - mixedSide;
      } else {
        crusherPrimed_ = false;
        ph_ = 0.f;
      }

      // 6. largeur stéréo dynamique liée à l'activité des étages (100% mono-compatible)
      {
        const float mid = 0.5f * (s0 + s1);
        const float widthBoost = 1.f + 0.12f * clampf(satFade_ + distFade_ * 0.5f + crushFade_ * 0.5f, 0.f, 1.f);
        const float side = 0.5f * (s0 - s1) * widthBoost;
        s0 = mid + side;
        s1 = mid - side;
      }

      // 7. AGC lente, boost limité à ~+6 dB (side-chain sur l'entrée, ratio sous-échantillonné)
      const float outPower = 0.5f * (s0 * s0 + s1 * s1);
      agOut_ += agA_ * (outPower - agOut_);
      if (agOn_) {
        if ((i & 15) == 0) {
          if (agIn_ > 1e-7f && agOut_ > 1e-9f) {
            cachedTargetAg_ = clampf(sqrtf(agIn_ / agOut_), 0.25f, 2.f);
          } else {
            cachedTargetAg_ = 1.f;
          }
        }
        agGain_ += agGainA_ * (cachedTargetAg_ - agGain_);
        s0 *= agGain_;
        s1 *= agGain_;
      }

      // 8. exciter harmonique avec side-chain passe-haut ~3.2 kHz (air / brillance sans boue basse fréquence)
      if (satFade_ > 0.001f) {
        const float exc = satFade_ * ((type_ == kTube) ? 0.14f : 0.08f);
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

      // 10. soft clip final sans repliement + garde NaN
      float o0 = softClip(s0);
      float o1 = softClip(s1);
      if (!std::isfinite(o0) || !std::isfinite(o1)) {
        o0 = o1 = 0.f;
        reset();
      }
      out[2 * i] = o0;
      out[2 * i + 1] = o1;
    }
  }

 private:
  inline float preEmphasis(float x, int c) {
    preZ_[c] += preA_ * (x - preZ_[c]);
    return x + 0.35f * (x - preZ_[c]);
  }

  inline float deEmphasis(float x, int c) {
    deZ_[c] += preA_ * (x - deZ_[c]);
    return x - 0.25f * (x - deZ_[c]);
  }

  inline float dcBlock(float x, int slot, int c) {
    const float y = x - dcX1_[slot][c] + dcR_ * dcY1_[slot][c];
    dcX1_[slot][c] = x;
    dcY1_[slot][c] = y;
    return y;
  }

  inline float satCore(int32_t type, float x, int c, float wow) {
    float y;
    switch (type) {
      case kTube: {
        const float bias = kTubeBias * (0.6f + 0.8f * (satG_ / 15.f));
        const float off = fast_tanh(bias);
        y = (fast_tanh(satG_ * x + bias) - off) * tubeNorm_;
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
        y = dcBlock(y, 1, c) * satNorm_;
        break;
    }
    return y;
  }

  inline float saturate(float x, int c, float wow) {
    if (xf_ >= 1.f) return satCore(type_, x, c, wow);
    const float a = satCore(typePrev_, x, c, wow);
    const float b = satCore(type_, x, c, wow);
    return a + (b - a) * xf_;
  }

  inline float distort(float x, int c) {
    // Feedback interne stable dans la boucle de distorsion (|G_loop| < 1)
    const float u = x * distG_ + 0.28f * distFb_[c];
    const float u1 = distU1_[c];
    const float du = u - u1;
    float y;
    if ((du < 0.f ? -du : du) > 1e-4f) {
      y = (clipF1(u) - clipF1(u1)) / du;
    } else {
      y = clampf(0.5f * (u + u1), -1.f, 1.f);
    }
    distU1_[c] = u;
    distZ_[c] += distA_ * (y - distZ_[c]);
    y = distZ_[c];
    // HP de clarté
    const float hp = y - hpX1_[c] + hpA_ * hpY1_[c];
    hpX1_[c] = y;
    hpY1_[c] = hp;
    distFb_[c] = clampf(hp, -1.f, 1.f);
    return clampf(hp, -1.2f, 1.2f);
  }

  inline float nextDither() {
    ditherState_ = ditherState_ * 1664525U + 1013904223U;
    return (static_cast<float>(ditherState_ >> 8) * (1.f / 16777216.f) - 0.5f) * invLevels_;
  }

  inline float quantizeAsym(float x) {
    // dither + légère asymétrie d'échelle LSB (DAC R-2R vintage glitch sans offset DC)
    const float d = nextDither();
    const float biased = x + (x >= 0.f ? 0.25f * invLevels_ : -0.25f * invLevels_);
    return floorf((biased + d) * levels_ + 0.5f) * invLevels_;
  }

  inline float quantizeDither(float x) {
    const float d = nextDither();
    return floorf((x + d) * levels_ + 0.5f) * invLevels_;
  }

  void blockUpdate() {
    satNorm_ = 1.f / fast_tanh(satG_ > 0.01f ? satG_ : 0.01f);
    // Alignement de la normalisation tube sur le bias dynamique
    const float bias = kTubeBias * (0.6f + 0.8f * (satG_ / 15.f));
    tubeOff_ = fast_tanh(bias);
    const float pos = fast_tanh(satG_ + bias) - tubeOff_;
    const float neg = tubeOff_ + fast_tanh(satG_ - bias);
    tubeNorm_ = 1.f / (pos > neg ? pos : (neg > 0.01f ? neg : 0.01f));
  }

  void recalc() {
    const float sd = p_[kSatDrive] * 0.01f;
    satOn_ = sd > 0.001f;
    satGT_ = 0.1f + 15.f * sd * sd;

    const int32_t requestedType = p_[kSatType];
    if (!satOn_) {
      type_ = typePrev_ = requestedType;
      xf_ = 1.f;
      pendingType_ = requestedType;
      pendingTypeValid_ = false;
    } else if (xf_ < 1.f) {
      if (requestedType == type_) pendingTypeValid_ = false;
      else { pendingType_ = requestedType; pendingTypeValid_ = true; }
    } else if (requestedType != type_) {
      typePrev_ = type_;
      type_ = requestedType;
      xf_ = 0.f;
      pendingTypeValid_ = false;
    }

    const float fcTape = 20000.f - 12000.f * sd;
    tapeAT_ = clampf(1.f - expf(-2.f * kPi * fcTape / fs_), 0.f, 1.f);

    const float dd = p_[kDistDrive] * 0.01f;
    distOn_ = dd > 0.001f;
    distGT_ = 1.f + 39.f * dd * dd;
    const float fcDist = 500.f * powf(32.f, p_[kDistTone] * 0.01f);
    distAT_ = clampf(1.f - expf(-2.f * kPi * fcDist / fs_), 0.f, 1.f);

    const float amt = p_[kCompAmt] * 0.01f;
    mix_ = p_[kCompMix] * 0.02f;
    compOn_ = (amt > 0.001f) && (mix_ > 0.001f);
    // Comp Amount curve : ratio 4:1 → 20:1, seuil plus bas
    const float ratio = 4.f + 16.f * amt;
    invRatio_ = 1.f / ratio;
    const float thDb = -8.f - 32.f * amt;
    th_ = powf(10.f, thDb * 0.05f);
    const float mkDb = clampf(-thDb * (1.f - invRatio_) * 0.6f, 0.f, 24.f);
    makeup_ = powf(10.f, mkDb * 0.05f);
    invNorm_ = 1.f / (1.f + mix_);

    // crusher : free rate ou tempo-synced sur harmoniques musicales audibles
    float r = p_[kCrushRate] * 0.01f;
    if (tempo_ > 0.f && r > 0.01f) {
      static const float kMults[8] = {12288.f, 8192.f, 6144.f, 4096.f, 2048.f, 1024.f, 512.f, 256.f};
      const int idx = clampf(static_cast<int>(r * 7.99f), 0, 7);
      const float mult = kMults[idx];
      const float holdSamples = (fs_ * 60.f) / (tempo_ * mult);
      invStep_ = holdSamples >= 1.f ? 1.f / holdSamples : 1.f;
    } else {
      invStep_ = 1.f / (1.f + 47.f * r * r);
    }
    int32_t bits = sceneBits_;
    bits = bits < 2 ? 2 : (bits > 16 ? 16 : bits);
    bitsOn_ = bits < 16;
    levels_ = ldexpf(1.f, bits - 1);
    invLevels_ = 1.f / levels_;
    crushOn_ = (invStep_ < 0.999f) || bitsOn_;

    agOn_ = satOn_ || distOn_ || compOn_ || crushOn_;
  }

  float fs_ = 48000.f;
  int32_t p_[kNumParams] = {0};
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
  float satGT_ = 0.1f, satG_ = 0.1f, satNorm_ = 1.f, tubeOff_ = 0.f, tubeNorm_ = 1.f;
  float tapeA_ = 0.5f, tapeAT_ = 0.5f, dcR_ = 0.999f, dcOutR_ = 0.99935f;
  float dcX1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}}, dcY1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
  float tapeZ_[2] = {0.f, 0.f};
  float satFade_ = 0.f;

  bool distOn_ = false;
  float distGT_ = 1.f, distG_ = 1.f, distA_ = 0.5f, distAT_ = 0.5f;
  float distU1_[2] = {0.f, 0.f}, distZ_[2] = {0.f, 0.f}, distFb_[2] = {0.f, 0.f};
  float distFade_ = 0.f;
  float hpA_ = 0.01f;
  float hpX1_[2] = {0.f, 0.f}, hpY1_[2] = {0.f, 0.f};

  bool compOn_ = false;
  float mix_ = 0.f, th_ = 0.5f, makeup_ = 1.f, invNorm_ = 1.f;
  float invRatio_ = 1.f / 12.f;
  float atk_ = 0.01f, rel_ = 0.001f, env_ = 0.f, gain_ = 1.f;
  float cachedTargetGain_ = 1.f;
  float compFade_ = 0.f;

  bool crushOn_ = false, bitsOn_ = false;
  int32_t sceneBits_ = 16;
  float invStep_ = 1.f, ph_ = 0.f, levels_ = 32768.f, invLevels_ = 1.f / 32768.f;
  bool crusherPrimed_ = false;
  float held_[2] = {0.f, 0.f};
  float crushFade_ = 0.f;
  uint32_t ditherState_ = 0U;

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
  float rmsEnv_ = 0.f;
  float wowPhase_ = 0.f;
  float outDcX_[2] = {0.f, 0.f}, outDcY_[2] = {0.f, 0.f};
};

}  // namespace satfx
