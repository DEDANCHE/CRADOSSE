/*
 *  fx.h — CRADOSSE : chaîne pour Korg NTS-3 (genericfx, stéréo, 48 kHz)
 *
 *  Entrée -> XY morph (si touch)
 *         -> pré-emphasis
 *         -> SATURATION (tube / tape / transistor, crossfade)
 *         -> de-emphasis
 *         -> DISTORSION (ADAA hard-clip + tone + HP clarté + feedback interne léger)
 *         -> COMPRESSION PARALLÈLE (peak/RMS, side-chain HP)
 *         -> porte avec enveloppe
 *         -> CRUSHER mid/side (interpolation, dither, asymétrie)
 *         -> largeur stéréo légère
 *         -> AGC lente (boost limité)
 *         -> exciter
 *         -> DC block
 *         -> soft clip final
 *
 *  Chaque étage principal est bypassé / fondu quand son réglage est à zéro.
 *  Aucune mémoire dynamique.
 */
#pragma once

#include <cstdint>
#include <cmath>

namespace satfx {

enum Param : uint8_t {
  kScene = 0,      // 0 : scène
  kSatDrive,       // 1
  kSatType,        // 2
  kDistDrive,      // 3
  kDistTone,       // 4
  kCompAmt,        // 5
  kFxMix,          // 6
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

// tanh rationnel, borné
static inline float fast_tanh(float x) {
  x = clampf(x, -3.f, 3.f);
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}

// soft clip final (cubic, doux)
static inline float softClip(float x) {
  x = clampf(x, -1.5f, 1.5f);
  const float x2 = x * x;
  return x * (1.f - 0.333f * x2);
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
    fxMixStep_ = 1.f / (0.005f * fs);
    filterSmoothA_ = 1.f - expf(-1.f / (0.005f * fs));
    stageFadeA_ = 1.f - expf(-1.f / (0.008f * fs));       // ~8 ms stage crossfade
    dcR_ = 1.f - (2.f * kPi * 10.f / fs);
    atk_ = 1.f - expf(-1.f / (0.003f * fs));   // ~3 ms
    rel_ = 1.f - expf(-1.f / (0.080f * fs));   // ~80 ms
    // pré/de-emphasis ~3 kHz shelf léger
    preA_ = 1.f - expf(-2.f * kPi * 3000.f / fs);
    // HP de clarté post-dist ~80 Hz
    hpA_ = expf(-2.f * kPi * 80.f / fs);

    static const int32_t kDefaults[kNumParams] = {0, 30, 0, 0, 70, 0, 100, 0};
    for (int i = 0; i < kNumParams; ++i) p_[i] = kDefaults[i];
    sceneCompMix_ = 50;

    recalc();
    satG_ = satGT_;
    distG_ = distGT_;
    reset();
  }

  void reset() {
    for (int c = 0; c < 2; ++c) {
      dcX1_[0][c] = dcX1_[1][c] = dcY1_[0][c] = dcY1_[1][c] = 0.f;
      tapeZ_[c] = 0.f;
      distU1_[c] = distZ_[c] = 0.f;
      held_[c] = 0.f;
      prevHeld_[c] = 0.f;
      preZ_[c] = 0.f;
      deZ_[c] = 0.f;
      hpX1_[c] = hpY1_[c] = 0.f;
      scX1_[c] = scY1_[c] = 0.f;
      outDcX_[c] = outDcY_[c] = 0.f;
    }
    env_ = 0.f;
    rmsEnv_ = 0.f;
    gain_ = 1.f;
    ph_ = 0.f;
    agIn_ = agOut_ = 0.f;
    agGain_ = 1.f;
    xf_ = 1.f;
    pendingTypeValid_ = false;
    pendingType_ = type_;
    crusherPrimed_ = false;
    satFade_ = distFade_ = compFade_ = crushFade_ = 0.f;
    ditherState_ = 0U;
    tempo_ = 0.f;
    touchEnded_ = false;
    gateEnv_ = 0.f;
    wowPhase_ = 0.f;
    fxMix_ = p_[kFxMix] * 0.01f;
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
  }

  void setTouchEnded(bool ended) {
    touchEnded_ = ended;
  }

  void setSceneBits(int32_t bits) {
    sceneBits_ = bits < 2 ? 2 : (bits > 16 ? 16 : bits);
    recalc();
  }

  void setSceneCompMix(int32_t mix) {
    sceneCompMix_ = mix < 0 ? 0 : (mix > 100 ? 100 : mix);
    recalc();
  }

  void setTouchActive(bool active, float xNorm, float yNorm) {
    touchActive_ = active;
    touchX_ = xNorm;
    touchY_ = yNorm;
  }

  void process(const float *in, float *out, uint32_t frames) {
    if (frames == 0) return;
    blockUpdate();

    if (!compOn_) gain_ = 1.f;
    if (!agOn_) agGain_ = 1.f;

    for (uint32_t i = 0; i < frames; ++i) {
      const float dryL = in[2 * i];
      const float dryR = in[2 * i + 1];
      float s0 = dryL;
      float s1 = dryR;
      agIn_ += agA_ * (0.5f * (s0 * s0 + s1 * s1) - agIn_);

      // XY morph : pousse légèrement le caractère pendant le touch
      if (touchActive_) {
        s0 *= 1.f + 0.08f * touchY_;
        s1 *= 1.f + 0.08f * touchY_;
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

      // pré-emphasis légère
      s0 = preEmphasis(s0, 0);
      s1 = preEmphasis(s1, 1);

      // 1. saturation avec fondu
      if (satFade_ > 0.001f) {
        float sat0 = saturate(s0, 0);
        float sat1 = saturate(s1, 1);
        s0 = s0 + satFade_ * (sat0 - s0);
        s1 = s1 + satFade_ * (sat1 - s1);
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

      // de-emphasis
      s0 = deEmphasis(s0, 0);
      s1 = deEmphasis(s1, 1);

      // 2. distorsion + mix parallèle + HP clarté
      if (distFade_ > 0.001f) {
        float d0 = distort(s0, 0);
        float d1 = distort(s1, 1);
        // mix parallèle interne (plus de drive = plus de wet)
        const float wet = clampf(distG_ * 0.02f, 0.f, 1.f);
        s0 = s0 + distFade_ * wet * (d0 - s0);
        s1 = s1 + distFade_ * wet * (d1 - s1);
      }

      // 3. compression parallèle (peak / RMS blend + side-chain HP)
      if (compFade_ > 0.001f) {
        // side-chain high-pass ~100 Hz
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

        float targetGain = 1.f;
        if (env_ > th_) {
          targetGain = powf(env_ / th_, invRatio_ - 1.f);
        }
        const float gainCoeff = targetGain < gain_ ? atk_ : rel_;
        gain_ += gainCoeff * (targetGain - gain_);

        const float dry0 = s0;
        const float dry1 = s1;
        const float comp0 = dry0 * gain_ * makeup_;
        const float comp1 = dry1 * gain_ * makeup_;
        const float mixed0 = (dry0 + mix_ * comp0) * invNorm_;
        const float mixed1 = (dry1 + mix_ * comp1) * invNorm_;
        s0 = dry0 + compFade_ * (mixed0 - dry0);
        s1 = dry1 + compFade_ * (mixed1 - dry1);
      }

      // 4. porte avec enveloppe (attaque/release) avant crusher
      const float gateLvl = fabsf(s0) > fabsf(s1) ? fabsf(s0) : fabsf(s1);
      const float gateTarget = gateLvl > 0.012f ? 1.f : (gateLvl * 83.f);
      const float gateCoeff = gateTarget > gateEnv_ ? 0.15f : 0.02f;  // attaque plus rapide
      gateEnv_ += gateCoeff * (gateTarget - gateEnv_);
      s0 *= gateEnv_;
      s1 *= gateEnv_;

      // 5. crusher (mid/side : crush surtout le side + asymétrie)
      if (crushFade_ > 0.001f) {
        const float mid = 0.5f * (s0 + s1);
        float side = 0.5f * (s0 - s1);
        // freeze si touchEnded et crush fort
        if (touchEnded_ && p_[kCrushRate] > 80) {
          // hold current
        } else if (!crusherPrimed_) {
          ph_ = 0.f;
          held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
          held_[1] = bitsOn_ ? quantizeAsym(side * 1.4f) : side;
          prevHeld_[0] = held_[0];
          prevHeld_[1] = held_[1];
          crusherPrimed_ = true;
        } else {
          ph_ += invStep_;
          if (ph_ >= 1.f) {
            ph_ -= 1.f;
            prevHeld_[0] = held_[0];
            prevHeld_[1] = held_[1];
            held_[0] = bitsOn_ ? quantizeAsym(mid) : mid;
            held_[1] = bitsOn_ ? quantizeAsym(side * 1.4f) : side;
          }
        }
        const float t = ph_;
        float cMid = prevHeld_[0] + t * (held_[0] - prevHeld_[0]);
        float cSide = prevHeld_[1] + t * (held_[1] - prevHeld_[1]);
        // crush mix : plus le rate est haut, plus on mélange le side crushé
        const float crushMix = clampf(p_[kCrushRate] * 0.01f, 0.f, 1.f);
        const float mixedMid = mid + crushFade_ * (cMid - mid) * 0.3f;
        const float mixedSide = side + crushFade_ * crushMix * (cSide - side);
        s0 = mixedMid + mixedSide;
        s1 = mixedMid - mixedSide;
      } else {
        crusherPrimed_ = false;
        ph_ = 0.f;
      }

      // 6. largeur stéréo uniquement
      {
        const float mid = 0.5f * (s0 + s1);
        const float side = 0.5f * (s0 - s1) * 1.1f;
        s0 = mid + side;
        s1 = mid - side;
      }

      // 7. AGC lente, boost limité à ~+6 dB (side-chain sur l'entrée)
      const float outPower = 0.5f * (s0 * s0 + s1 * s1);
      agOut_ += agA_ * (outPower - agOut_);
      if (agOn_) {
        float targetAg = 1.f;
        if (agIn_ > 1e-7f && agOut_ > 1e-9f) {
          targetAg = clampf(sqrtf(agIn_ / agOut_), 0.25f, 2.f);
        }
        agGain_ += agGainA_ * (targetAg - agGain_);
        s0 *= agGain_;
        s1 *= agGain_;
      }

      // exciter harmonique léger (plus fort en mode tube)
      {
        const float exc = (type_ == kTube) ? 0.12f : 0.06f;
        s0 += exc * fast_tanh(s0 * 2.f);
        s1 += exc * fast_tanh(s1 * 2.f);
      }

      // output DC block
      {
        const float y0 = s0 - outDcX_[0] + 0.995f * outDcY_[0];
        outDcX_[0] = s0;
        outDcY_[0] = y0;
        s0 = y0;
        const float y1 = s1 - outDcX_[1] + 0.995f * outDcY_[1];
        outDcX_[1] = s1;
        outDcY_[1] = y1;
        s1 = y1;
      }

      // 8. soft clip final + garde NaN
      float o0 = softClip(s0);
      float o1 = softClip(s1);
      const float targetMix = p_[kFxMix] * 0.01f;
      fxMix_ += clampf(targetMix - fxMix_, -fxMixStep_, fxMixStep_);
      o0 = (1.f - fxMix_) * dryL + fxMix_ * o0;
      o1 = (1.f - fxMix_) * dryR + fxMix_ * o1;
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

  inline float satCore(int32_t type, float x, int c) {
    float y;
    switch (type) {
      case kTube: {
        // bias varie légèrement avec le drive pour plus de contrôle harmonique
        const float bias = kTubeBias * (0.6f + 0.8f * (satG_ / 15.f));
        y = (fast_tanh(satG_ * x + bias) - fast_tanh(bias)) * tubeNorm_;
        y = dcBlock(y, 0, c);
        break;
      }
      case kTape: {
        // wow/flutter très lent
        wowPhase_ += 0.15f / fs_;
        if (wowPhase_ > 1.f) wowPhase_ -= 1.f;
        const float wow = 1.f + 0.004f * sinf(2.f * kPi * wowPhase_);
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

  inline float saturate(float x, int c) {
    if (xf_ >= 1.f) return satCore(type_, x, c);
    const float a = satCore(typePrev_, x, c);
    const float b = satCore(type_, x, c);
    return a + (b - a) * xf_;
  }

  inline float distort(float x, int c) {
    const float u = x * distG_;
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
    // HP de clarté + feedback léger haute-fréquence
    const float hp = y - hpX1_[c] + hpA_ * hpY1_[c];
    hpX1_[c] = y;
    hpY1_[c] = hp;
    const float fb = 0.08f * hp;  // feedback fixe
    return clampf(hp + fb, -1.2f, 1.2f);
  }

  inline float nextDither() {
    ditherState_ = ditherState_ * 1664525U + 1013904223U;
    return (static_cast<float>(ditherState_ >> 8) * (1.f / 16777216.f) - 0.5f) * invLevels_;
  }

  inline float quantizeAsym(float x) {
    // dither + légère asymétrie
    const float d = nextDither();
    const float biased = x + (x >= 0.f ? 0.02f : -0.01f);
    return floorf((biased + d) * levels_ + 0.5f) * invLevels_;
  }

  inline float quantizeDither(float x) {
    const float d = nextDither();
    return floorf((x + d) * levels_ + 0.5f) * invLevels_;
  }

  void blockUpdate() {
    // normalisation recalculée avec le gain lissé
    satNorm_ = 1.f / fast_tanh(satG_ > 0.01f ? satG_ : 0.01f);
    tubeOff_ = fast_tanh(kTubeBias);
    const float pos = fast_tanh(satG_ + kTubeBias) - tubeOff_;
    const float neg = tubeOff_ + fast_tanh(satG_ - kTubeBias);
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
    mix_ = sceneCompMix_ * 0.02f;
    compOn_ = (amt > 0.001f) && (mix_ > 0.001f);
    // Comp Amount curve : ratio 4:1 → 20:1, seuil plus bas
    const float ratio = 4.f + 16.f * amt;
    invRatio_ = 1.f / ratio;
    const float thDb = -8.f - 32.f * amt;
    th_ = powf(10.f, thDb * 0.05f);
    const float mkDb = clampf(-thDb * (1.f - invRatio_) * 0.6f, 0.f, 24.f);
    makeup_ = powf(10.f, mkDb * 0.05f);
    invNorm_ = 1.f / (1.f + mix_);

    // crusher : free rate ou tempo-synced avec divisions propres
    float r = p_[kCrushRate] * 0.01f;
    if (tempo_ > 0.f && r > 0.01f) {
      // snap vers divisions musicales : 1/2, 1/4, 1/8, 1/16, 1/32, triplets
      const float snaps[] = {2.f, 4.f, 6.f, 8.f, 12.f, 16.f, 24.f, 32.f};
      const int idx = static_cast<int>(r * 7.99f);
      const float div = snaps[idx < 8 ? idx : 7];
      const float holdSamples = (fs_ * 60.f) / (tempo_ * div);
      invStep_ = holdSamples > 1.f ? 1.f / holdSamples : 1.f;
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
  float fxMix_ = 1.f, fxMixStep_ = 1.f / 240.f;
  int32_t type_ = kTube, typePrev_ = kTube;
  float xf_ = 1.f, xfStep_ = 0.01f;
  int32_t pendingType_ = kTube;
  bool pendingTypeValid_ = false;
  float filterSmoothA_ = 0.01f;
  float stageFadeA_ = 0.01f;
  float tempo_ = 0.f;

  bool agOn_ = false;
  float agA_ = 0.0001f, agGainA_ = 0.001f;
  float agIn_ = 0.f, agOut_ = 0.f, agGain_ = 1.f;

  bool satOn_ = false;
  float satGT_ = 0.1f, satG_ = 0.1f, satNorm_ = 1.f, tubeOff_ = 0.f, tubeNorm_ = 1.f;
  float tapeA_ = 0.5f, tapeAT_ = 0.5f, dcR_ = 0.999f;
  float dcX1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}}, dcY1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
  float tapeZ_[2] = {0.f, 0.f};
  float satFade_ = 0.f;

  bool distOn_ = false;
  float distGT_ = 1.f, distG_ = 1.f, distA_ = 0.5f, distAT_ = 0.5f;
  float distU1_[2] = {0.f, 0.f}, distZ_[2] = {0.f, 0.f};
  float distFade_ = 0.f;
  float hpA_ = 0.01f;
  float hpX1_[2] = {0.f, 0.f}, hpY1_[2] = {0.f, 0.f};

  bool compOn_ = false;
  int32_t sceneCompMix_ = 50;
  float mix_ = 0.f, th_ = 0.5f, makeup_ = 1.f, invNorm_ = 1.f;
  float invRatio_ = 1.f / 12.f;
  float atk_ = 0.01f, rel_ = 0.001f, env_ = 0.f, gain_ = 1.f;
  float compFade_ = 0.f;

  bool crushOn_ = false, bitsOn_ = false;
  int32_t sceneBits_ = 16;
  float invStep_ = 1.f, ph_ = 0.f, levels_ = 32768.f, invLevels_ = 1.f / 32768.f;
  bool crusherPrimed_ = false;
  float held_[2] = {0.f, 0.f}, prevHeld_[2] = {0.f, 0.f};
  float crushFade_ = 0.f;
  uint32_t ditherState_ = 0U;

  float preA_ = 0.3f;
  float preZ_[2] = {0.f, 0.f}, deZ_[2] = {0.f, 0.f};

  float gateEnv_ = 0.f;
  bool touchEnded_ = false;
  bool touchActive_ = false;
  float touchX_ = 0.f, touchY_ = 0.f;

  float scX1_[2] = {0.f, 0.f}, scY1_[2] = {0.f, 0.f};
  float rmsEnv_ = 0.f;
  float wowPhase_ = 0.f;
  float outDcX_[2] = {0.f, 0.f}, outDcY_[2] = {0.f, 0.f};
};

}  // namespace satfx
