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
#define CRADOSSE_NOINLINE __attribute__((noinline))
#define CRADOSSE_HIDDEN __attribute__((visibility("hidden")))
#else
#define CRADOSSE_ALWAYS_INLINE inline
#define CRADOSSE_NOINLINE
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

// Fast IEEE-754 log2/exp2/exp/pow (zero libm powf/expf/scalbnf in binary)
static CRADOSSE_ALWAYS_INLINE float fastLog2f(float x) {
  uint32_t bits = 0;
  std::memcpy(&bits, &x, sizeof(bits));
  const float e = static_cast<float>(static_cast<int32_t>((bits >> 23) & 0xFFU) - 127);
  uint32_t mBits = (bits & 0x007FFFFFU) | 0x3F800000U;
  float m = 1.f;
  std::memcpy(&m, &mBits, sizeof(m));
  // Centered artanh series: s=(m-1)/(m+1) in [0, 1/3], max error < 5e-5
  const float s = (m - 1.f) / (m + 1.f);
  const float s2 = s * s;
  const float p = 2.88539008f * s * (1.f + s2 * (0.33333333f + s2 * 0.214f));
  return e + p;
}

static CRADOSSE_ALWAYS_INLINE float fastExp2f(float y) {
  y = clampf(y, -126.f, 127.f);
  const int32_t k = static_cast<int32_t>(fastFloorf(y));
  const float f = y - static_cast<float>(k);
  const float p = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + 0.0111222f * f)));
  const uint32_t scaleBits = static_cast<uint32_t>(k + 127) << 23;
  float scale = 1.f;
  std::memcpy(&scale, &scaleBits, sizeof(scale));
  return p * scale;
}

static CRADOSSE_NOINLINE float fastExpCold(float x) {
  return fastExp2f(x * 1.44269504f);
}

static CRADOSSE_NOINLINE float fastExp2Cold(float y) {
  return fastExp2f(y);
}

static CRADOSSE_ALWAYS_INLINE float fastPowf(float base, float exp) {
  return fastExp2f(exp * fastLog2f(base));
}

// Nominal vintage rates; creative filter targets, not measured hardware models.
struct VintageProfile { float hz; float anchor; float bandwidth; };
static CRADOSSE_ALWAYS_INLINE VintageProfile vintageProfile(int32_t scene) {
  switch (scene) {
    case 8: return {40000.f, .32f, .42f};
    case 9: return {48000.f, .44f, .38f};
    case 10: return {26040.f, .58f, .40f};
    case 11: return {30000.f, .52f, .32f};
    default: return {0.f, 0.f, 0.f};
  }
}
static CRADOSSE_ALWAYS_INLINE float vintageRate(VintageProfile p, float r, float fs) {
  const float hz = p.hz * fastExp2Cold((p.anchor - r) * 4.f);
  return hz < fs ? hz : fs;
}

static CRADOSSE_NOINLINE float zapDenormal(float x) {
  return (x > -1e-20f && x < 1e-20f) ? 0.f : x;
}

// tanh rationnel, borné (Padé [3/2], C1 continu à +-3)
static CRADOSSE_ALWAYS_INLINE float fast_tanh(float x) {
  if (x >= 3.f) return 1.f;
  if (x <= -3.f) return -1.f;
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}

// 2x cubic 4-tap half-band interpolation (-1, 9, 9, -1)/16 followed by a symmetric
// 9-tap half-band FIR decimator: 1 sample (interp) + 2 samples (decimator) = 3 samples delay.
struct CRADOSSE_HIDDEN Delay2 {
  float z1=0.f, z2=0.f;
  CRADOSSE_ALWAYS_INLINE float process(float x) { const float y=z2; z2=z1; z1=x; return y; }
  CRADOSSE_ALWAYS_INLINE void reset() { z1=z2=0.f; }
  CRADOSSE_ALWAYS_INLINE void zap() { z1=zapDenormal(z1); z2=zapDenormal(z2); }
};

struct CRADOSSE_HIDDEN Delay3 {
  float z1=0.f, z2=0.f, z3=0.f;
  CRADOSSE_ALWAYS_INLINE float process(float x) { const float y=z3; z3=z2; z2=z1; z1=x; return y; }
  CRADOSSE_ALWAYS_INLINE void reset() { z1=z2=z3=0.f; }
  CRADOSSE_ALWAYS_INLINE void zap() { z1=zapDenormal(z1); z2=zapDenormal(z2); z3=zapDenormal(z3); }
};

struct CRADOSSE_HIDDEN Interp2x {
  float x1=0.f, x2=0.f, x3=0.f;
  CRADOSSE_ALWAYS_INLINE void reset() { x1=x2=x3=0.f; }
  CRADOSSE_ALWAYS_INLINE void zap() { x1=zapDenormal(x1); x2=zapDenormal(x2); x3=zapDenormal(x3); }
  CRADOSSE_ALWAYS_INLINE float mid(float x0) const {
    return 0.0625f * (9.f * (x1 + x2) - (x0 + x3));
  }
  CRADOSSE_ALWAYS_INLINE float end() const { return x1; }
  CRADOSSE_ALWAYS_INLINE void push(float x0) { x3=x2; x2=x1; x1=x0; }
};

static CRADOSSE_ALWAYS_INLINE float quantize(float x, int32_t bits, float noise, bool asym) {
  if (bits >= 16) return x;
  const float levels = static_cast<float>(1U << (bits - 1));
  const float inv = static_cast<float>(1U << (16 - bits)) * (1.f / 32768.f);
  x = clampf(x, -1.f, 1.f);
  const float ladder = asym ? (x > 0.f ? 0.25f * inv : (x < 0.f ? -0.25f * inv : 0.f)) : 0.f;
  return clampf(fastFloorf((x + ladder + noise * inv) * levels + 0.5f), -levels, levels - 1.f) * inv;
}

struct CRADOSSE_HIDDEN Decimator2x {
  float mid1=0.f, mid2=0.f, mid3=0.f, end1=0.f, end2=0.f;
  CRADOSSE_ALWAYS_INLINE void reset() { mid1=mid2=mid3=end1=end2=0.f; }
  CRADOSSE_ALWAYS_INLINE void zap() { mid1=zapDenormal(mid1); mid2=zapDenormal(mid2); mid3=zapDenormal(mid3); end1=zapDenormal(end1); end2=zapDenormal(end2); }
  CRADOSSE_ALWAYS_INLINE float process(float mid, float end) {
    const float y = -0.0625f*(mid+mid3) + 0.3125f*(mid1+mid2) + 0.5f*end2;
    mid3=mid2; mid2=mid1; mid1=mid; end2=end1; end1=end;
    return y;
  }
};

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
    fs_ = isFinitef(fs) && fs > 1000.f && fs <= 384000.f ? fs : 48000.f;
    agA_ = 1.f - fastExpCold(-1.f / (0.35f * fs_));              // AGC power ~350 ms
    agGainA_ = 1.f - fastExpCold(-1.f / (0.180f * fs_));         // AGC gain ~180 ms
    xfStep_ = 1.f / (0.015f * fs_);
    filterSmoothA_ = 1.f - fastExpCold(-1.f / (0.005f * fs_));
    stageFadeA_ = 1.f - fastExpCold(-1.f / (0.008f * fs_));      // ~8 ms stage crossfade
    dcR_ = 1.f - (2.f * kPi * 10.f / fs_);
    dcOutR_ = 1.f - (2.f * kPi * 5.f / fs_);                   // DC block de sortie ~5 Hz
    atk_ = 1.f - fastExpCold(-1.f / (0.003f * fs_));             // ~3 ms
    rel_ = 1.f - fastExpCold(-1.f / (0.080f * fs_));             // ~80 ms
    compGainSmoothA_ = 1.f - fastExpCold(-1.f / (0.001f * fs_)); // ~1 ms anti-zipper gain
    scHpR_ = fastExpCold(-2.f * kPi * 150.f / fs_);              // ~150 Hz sidechain HPF
    rmsA_ = 1.f - fastExpCold(-1.f / (0.010f * fs_));            // ~10 ms RMS detector

    // pré/de-emphasis ~3 kHz shelf léger
    preA_ = 1.f - fastExpCold(-2.f * kPi * 3000.f / fs_);
    // HP de clarté post-dist ~80 Hz
    hpA_ = fastExpCold(-2.f * kPi * 80.f / fs_);

    // Détecteur et lissage de porte (side-chain sur entrée propre)
    gateDetAtk_ = 1.f - fastExpCold(-1.f / (0.002f * fs_));      // ~2 ms
    gateDetRel_ = 1.f - fastExpCold(-1.f / (0.060f * fs_));      // ~60 ms
    gateAtk_ = 1.f - fastExpCold(-1.f / (0.003f * fs_));         // ~3 ms
    gateRel_ = 1.f - fastExpCold(-1.f / (0.040f * fs_));         // ~40 ms

    // Exciter HP ~3.2 kHz
    excA_ = 1.f - fastExpCold(-2.f * kPi * 3200.f / fs_);
    // Tape head bump LPF ~80 Hz + side width-boost LPF ~120 Hz (keeps sub-bass tight)
    tapeBumpA_ = 1.f - fastExpCold(-2.f * kPi * 80.f / fs_);
    sideLpA_ = 1.f - fastExpCold(-2.f * kPi * 120.f / fs_);
    // Touch smoothing ~5 ms (évite tout pop au relâchement)
    touchSmoothA_ = 1.f - fastExpCold(-1.f / (0.005f * fs_));
    wowInc16_ = (0.15f * 16.f) / fs_;
    flutterInc16_ = (1.13f * 16.f) / fs_;

    // Défauts synchronisés avec Preset 0 CLEAN
    static const int32_t kDefaults[kNumParams] = {0, 22, 0, 0, 68, 15, 41, 0};
    for (int i = 0; i < kNumParams; ++i) p_[i] = kDefaults[i];
    sceneBits_ = 16;
    tempo_ = 0.f;
    type_ = typePrev_ = pendingType_ = kTube;
    pendingTypeValid_ = false;
    xf_ = 1.f;
    cachedSatDrive_ = -1;
    cachedDistTone_ = -1;
    cachedCompAmt_ = -1;
    cachedCrushScene_ = -1;
    cachedCrushRate_ = -1;
    cachedCrushTempo_ = -1.f;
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
      tapeBumpZ_[c] = 0.f;
      distU1_[c] = distZ_[c] = distFb_[c] = 0.f;
      held_[c] = oldHeld_[c] = 0.f;
      vintagePre_[c] = vintagePost_[c] = vintagePost2_[c] = 0.f;
      satInterp_[c].reset();
      excInterp_[c].reset();
      for (int t=0;t<3;++t) satDec_[t][c].reset();
      excDec_[c].reset();
      excDry_[c].reset();
      satDry_[c].reset();
      finalDryA_[c].reset(); finalDryB_[c].reset();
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
    type_ = typePrev_ = pendingType_ = p_[kSatType];
    pendingTypeValid_ = false;
    crusherPrimed_ = false;
    satStateLive_ = excStateLive_ = distStateLive_ = compStateLive_ = false;
    cleanSinceReset_ = false;
    satFade_ = distFade_ = compFade_ = crushFade_ = 0.f;
    ditherState_ = 0U;
    sampleTick_ = 0U;
    gateDet_ = 0.f;
    gateEnv_ = agOn_ ? 0.f : 1.f;
    sideLpZ_ = 0.f;
    wowPhase_ = 0.f;
    flutterPhase_ = 0.f;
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
    compAmtN_ = compAmtT_; th_ = thT_; invRatio_ = invRatioT_; invStepSmooth_ = invStep_;
    compMakeup_ = compMakeupT_;
    crushMix_ = crushMixT_;
    bitsBlend_ = bitsOn_ ? 1.f : 0.f;
    quantPending_ = false; quantBlend_ = 1.f; sourceBits_ = activeBits_;
    vintageMix_ = vintageMixT_; vintageA_ = vintageAT_;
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
    setParam(kScene, scene);
    for (int i = 0; i < 7; ++i) {
      const uint8_t id = static_cast<uint8_t>(i + 1);
      setParam(id, vals[i]);
    }
    setSceneBits(bits);
  }

  int32_t getParam(uint8_t id) const { return id < kNumParams ? p_[id] : 0; }

  void setTempo(float bpm) {
    const float next = (bpm > 20.f && bpm < 300.f) ? bpm : 0.f;
    if (next == tempo_) return;
    tempo_ = next;
    dirty_ = true;
  }

  float getTempo() const { return tempo_; }
  float crusherTargetHz() const { return invStep_ * fs_; }

  void setSceneBits(int32_t bits) {
    bits = clampi(bits, 2, 16);
    if (sceneBits_ == bits) return;
    sceneBits_ = bits;
    dirty_ = true;
  }

  void setTouchActive(bool active, float xNorm, float yNorm) {
    touchX_ = isFinitef(xNorm) ? clampf(xNorm, 0.f, 1.f) : touchX_;
    touchY_ = isFinitef(yNorm) ? clampf(yNorm, 0.f, 1.f) : touchY_;
    if (active && !touchActive_ && touchEnv_ <= 0.0005f) {
      touchSmoothX_ = touchX_;
      touchSmoothY_ = touchY_;
    }
    touchActive_ = active;
  }

  bool isTouchActive() const { return touchActive_; }

  float getGateEnv() const { return gateEnv_; }
  float getCompressorGain() const { return gain_; }
  float getAgcGain() const { return agGain_; }

  void process(const float *in, float *out, uint32_t frames) {
    if (frames == 0) return;
    if (dirty_) recalc();

    for (uint32_t i = 0; i < frames; ++i) {
      const float sClean0 = in[2 * i];
      const float sClean1 = in[2 * i + 1];
      if (!isFinitef(sClean0) || !isFinitef(sClean1) || std::fabs(sClean0) > 16.f || std::fabs(sClean1) > 16.f) {
        out[2 * i] = 0.f;
        out[2 * i + 1] = 0.f;
        if (cleanSinceReset_ || dirty_) reset();
        continue;
      }
      cleanSinceReset_ = true;

      const uint32_t tick = sampleTick_++;

      float s0 = sClean0;
      float s1 = sClean1;
      agIn_ += agA_ * (0.5f * (sClean0 * sClean0 + sClean1 * sClean1) - agIn_);

      // XY morph 2D lissé (~5 ms) : 0 coût CPU en mode Insert (touch inactif)
      if (touchActive_ || touchEnv_ > 0.0005f) {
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
        } else {
          touchEnv_ = 0.f;
        }
      }

      // lissage coefficients et gains (uniquement sur étages actifs ou en fondu : OPT-04)
      if (satOn_ || satFade_ > 0.001f) {
        tapeA_ += filterSmoothA_ * (tapeAT_ - tapeA_);
        satG_ += filterSmoothA_ * (satGT_ - satG_);
        satDriveN_ += filterSmoothA_ * (satDriveNT_ - satDriveN_);
      } else {
        tapeA_ = tapeAT_;
        satG_ = satGT_;
        satDriveN_ = satDriveNT_;
      }
      if (distOn_ || distFade_ > 0.001f) {
        distA_ += filterSmoothA_ * (distAT_ - distA_);
        distG_ += filterSmoothA_ * (distGT_ - distG_);
        distWet_ += filterSmoothA_ * (distWetT_ - distWet_);
      } else {
        distA_ = distAT_;
        distG_ = distGT_;
        distWet_ = distWetT_;
      }
      if (compOn_ || compFade_ > 0.001f) {
        compMix_ += filterSmoothA_ * (compMixT_ - compMix_);
        compMakeup_ += filterSmoothA_ * (compMakeupT_ - compMakeup_);
        compAmtN_ += filterSmoothA_ * (compAmtT_ - compAmtN_);
        th_ += filterSmoothA_ * (thT_ - th_);
        invRatio_ += filterSmoothA_ * (invRatioT_ - invRatio_);
      } else {
        compMix_ = compMixT_;
        compMakeup_ = compMakeupT_;
        compAmtN_ = compAmtT_;
        th_ = thT_;
        invRatio_ = invRatioT_;
      }
      if (crushOn_ || crushFade_ > 0.001f) {
        invStepSmooth_ += filterSmoothA_ * (invStep_ - invStepSmooth_);
        vintageMix_ += filterSmoothA_ * (vintageMixT_ - vintageMix_);
        vintageA_ += filterSmoothA_ * (vintageAT_ - vintageA_);
        crushMix_ += filterSmoothA_ * (crushMixT_ - crushMix_);
        bitsBlend_ += stageFadeA_ * ((bitsOn_ ? 1.f : 0.f) - bitsBlend_);
      } else {
        invStepSmooth_ = invStep_;
        vintageMix_ = vintageMixT_;
        vintageA_ = vintageAT_;
        crushMix_ = crushMixT_;
        bitsBlend_ = bitsOn_ ? 1.f : 0.f;
      }

      if (satFade_ > 0.001f && (tick & 7U) == 0U && satG_ != normDrive_) {
        updateSatNorms();
      }
      // OPT-06 : phase wow+flutter continue, calcul trig uniquement quand TAPE est actif
      if ((tick & 15U) == 0U) {
        if (satFade_ > 0.001f && (type_ == kTape || typePrev_ == kTape)) {
          wow_ = 1.f + 0.008f * fastSin2Pi(wowPhase_) + 0.0025f * fastSin2Pi(flutterPhase_);
        }
        wowPhase_ += wowInc16_;
        if (wowPhase_ >= 1.f) wowPhase_ -= 1.f;
        flutterPhase_ += flutterInc16_;
        if (flutterPhase_ >= 1.f) flutterPhase_ -= 1.f;
      }

      // stage fades
      satFade_ += stageFadeA_ * ((satOn_ ? 1.f : 0.f) - satFade_);
      distFade_ += stageFadeA_ * ((distOn_ ? 1.f : 0.f) - distFade_);
      compFade_ += stageFadeA_ * ((compOn_ ? 1.f : 0.f) - compFade_);
      crushFade_ += stageFadeA_ * ((crushOn_ ? 1.f : 0.f) - crushFade_);

      const float satDry0 = satDry_[0].process(s0);
      const float satDry1 = satDry_[1].process(s1);
      // 1. saturation avec pré/de-emphasis intégrée et fondu propre
      if (satFade_ > 0.001f) {
        satStateLive_ = true;
        float sat0 = preEmphasis(s0, 0);
        float sat1 = preEmphasis(s1, 1);
        sat0 = saturate(sat0, 0, wow_);
        sat1 = saturate(sat1, 1, wow_);
        sat0 = deEmphasis(sat0, 0);
        sat1 = deEmphasis(sat1, 1);
        const float dry0 = s0 + satFade_ * (satDry0 - s0);
        const float dry1 = s1 + satFade_ * (satDry1 - s1);
        s0 = dry0 + satFade_ * (sat0 - dry0);
        s1 = dry1 + satFade_ * (sat1 - dry1);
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
                clearTypeState(type_);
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
        if (satStateLive_) for (int c = 0; c < 2; ++c) {
          preZ_[c] = deZ_[c] = tapeZ_[c] = tapeBumpZ_[c] = 0.f;
          satInterp_[c].reset();
          for (int t=0;t<3;++t) satDec_[t][c].reset();
          dcX1_[0][c] = dcX1_[1][c] = dcY1_[0][c] = dcY1_[1][c] = 0.f;
        }
        satStateLive_ = false;
      }

      // 2. distorsion ADAA + mix parallèle lissé + feedback interne stable
      if (distFade_ > 0.001f) {
        distStateLive_ = true;
        const float d0 = distort(s0, 0);
        const float d1 = distort(s1, 1);
        const float dw = distFade_ * distWet_;
        s0 += dw * (d0 - s0);
        s1 += dw * (d1 - s1);
      } else if (!distOn_ && distStateLive_) {
        distStateLive_ = false;
        for (int c = 0; c < 2; ++c) {
          distU1_[c] = distZ_[c] = distFb_[c] = hpX1_[c] = hpY1_[c] = 0.f;
        }
      }

      // 3. compression parallèle (peak / RMS blend + side-chain HP ~150 Hz)
      if (compFade_ > 0.001f) {
        compStateLive_ = true;
        const float sc0 = s0 - scX1_[0] + scHpR_ * scY1_[0];
        const float sc1 = s1 - scX1_[1] + scHpR_ * scY1_[1];
        scX1_[0] = s0; scY1_[0] = sc0;
        scX1_[1] = s1; scY1_[1] = sc1;
        const float a0 = std::fabs(sc0);
        const float a1 = std::fabs(sc1);
        const float peak = a0 > a1 ? a0 : a1;
        const float scPwr = 0.5f * (sc0 * sc0 + sc1 * sc1);
        rmsEnv_ += rmsA_ * (scPwr - rmsEnv_);

        // Sous-échantillonnage sqrt + pow tous les 8 échantillons (~167 us, invariant taille bloc)
        const bool updateDetector = (tick & 7U) == 0U;
        if (updateDetector) {
          cachedRms_ = std::sqrt(rmsEnv_ + 1e-12f);
        }
        const float det = peak * (1.f - compAmtN_ * 0.5f) + cachedRms_ * (compAmtN_ * 0.5f);
        // Auto-attack (souple à bas COMP, vif à fort COMP) + auto-release dépendant du programme
        const float dynAtk = atk_ * (0.45f + 0.85f * compAmtN_);
        const float crest = clampf(1.f - cachedRms_ / (env_ + 1e-4f), 0.f, 1.f);
        const float dynRel = rel_ * (0.55f + 0.75f * crest);
        env_ += (det > env_ ? dynAtk : dynRel) * (det - env_);

        if (updateDetector) {
          // Soft-knee 6 dB (1 octave log2) C1 continu autour du seuil
          if (invRatio_ != 1.f && env_ > th_ * 0.70710678f) {
            const float xOct = fastLog2f(env_ / th_);
            const float slope = invRatio_ - 1.f;
            const float redOct = (xOct >= 0.5f)
                                     ? (xOct * slope)
                                     : (0.5f * (xOct + 0.5f) * (xOct + 0.5f) * slope);
            cachedTargetGain_ = clampf(fastExp2f(redOct), 0.f, 1.f);
          } else {
            cachedTargetGain_ = 1.f;
          }
        }
        // Lissage anti-zipper rapide (l'attaque/relâchement est déjà portée par env_)
        gain_ += compGainSmoothA_ * (cachedTargetGain_ - gain_);

        // Collapse the two linear dry/wet interpolations into one stereo gain.
        const float effectiveGain = 1.f + (compFade_ * compMix_) * (gain_ * compMakeup_ - 1.f);
        s0 *= effectiveGain;
        s1 *= effectiveGain;
      } else if (!compOn_ && compStateLive_) {
        compStateLive_ = false;
        env_ = rmsEnv_ = cachedRms_ = 0.f;
        gain_ = cachedTargetGain_ = 1.f;
        scX1_[0] = scX1_[1] = scY1_[0] = scY1_[1] = 0.f;
      }

      // 4. crusher (mid/side : ZOH vintage sampler, bits actifs même à RATE=0, dither TPDF)
      if (crushFade_ > 0.001f) {
        const float mid = 0.5f * (s0 + s1);
        const float side = 0.5f * (s0 - s1);
        vintagePre_[0] += vintageA_ * (mid - vintagePre_[0]);
        vintagePre_[1] += vintageA_ * (side - vintagePre_[1]);
        const float sampleMid = mid + vintageMix_ * (vintagePre_[0] - mid);
        const float sampleSide = side + vintageMix_ * (vintagePre_[1] - side);
        bool capture = !crusherPrimed_;
        if (capture) {
          ph_ = 0.f;
          quantPending_ = false;
          quantBlend_ = 1.f;
          sourceBits_ = activeBits_;
          crusherPrimed_ = true;
        } else {
          ph_ += invStepSmooth_;
          if (ph_ >= 1.f) { ph_ -= 1.f; capture = true; }
        }
        if (capture) {
          if (quantPending_) {
            if (quantBlend_ < 1.f) {
              // DSP-09 : redirection continue depuis le mélange courant sans repartir en arrière
              sourceBits_ = (quantBlend_ >= 0.5f) ? prevActiveBits_ : sourceBits_;
            }
            quantBlend_ = 0.f;
            quantPending_ = false;
          }
          const float samples[2] = {sampleMid, sampleSide};
          for (int c = 0; c < 2; ++c) {
            const float absS = std::fabs(samples[c]);
            const bool audible = (c == 0) || (absS > 1e-7f);
            // DSP-11 : mono strict bit-exact (<=1e-7), transition douce du dither Side vers -60 dBFS
            const float ditherScale = (c == 0) ? 1.f : clampf((absS - 1e-7f) * 1000.f, 0.f, 1.f);
            const float noise = (audible && (bitsOn_ || (quantBlend_ < 1.f && sourceBits_ < 16)))
                                    ? (nextDither() * ditherScale)
                                    : 0.f;
            held_[c] = audible ? quantize(samples[c], activeBits_, noise, c == 0) : samples[c];
            if (quantBlend_ < 1.f) {
              oldHeld_[c] = audible ? quantize(samples[c], sourceBits_, noise, c == 0) : samples[c];
            }
          }
        }
        float cMid = held_[0], cSide = held_[1];
        if (quantBlend_ < 1.f) {
          cMid = oldHeld_[0] + quantBlend_ * (cMid - oldHeld_[0]);
          cSide = oldHeld_[1] + quantBlend_ * (cSide - oldHeld_[1]);
          quantBlend_ += stageFadeA_ * (1.f - quantBlend_);
          if (quantBlend_ >= 0.999f) { quantBlend_ = 1.f; sourceBits_ = activeBits_; }
        }
        vintagePost_[0] += vintageA_ * (cMid - vintagePost_[0]);
        vintagePost_[1] += vintageA_ * (cSide - vintagePost_[1]);
        // 2e pôle doux de reconstruction analogique (12 dB/oct sur scènes vintage 8-11)
        vintagePost2_[0] += vintageA_ * (vintagePost_[0] - vintagePost2_[0]);
        vintagePost2_[1] += vintageA_ * (vintagePost_[1] - vintagePost2_[1]);
        cMid += vintageMix_ * (vintagePost2_[0] - cMid);
        cSide += vintageMix_ * (vintagePost2_[1] - cSide);
        const float midMix = crushMix_ * (0.85f + 0.15f * bitsBlend_);
        const float mixedMid = mid + crushFade_ * midMix * (cMid - mid);
        const float mixedSide = side + crushFade_ * crushMix_ * (cSide - side);
        s0 = mixedMid + mixedSide;
        s1 = mixedMid - mixedSide;
      } else if (crusherPrimed_) {
        crusherPrimed_ = false;
        vintagePre_[0] = vintagePre_[1] = vintagePost_[0] = vintagePost_[1] = vintagePost2_[0] = vintagePost2_[1] = 0.f;
        ph_ = 0.f;
      }

      // 5. porte adaptative post-crusher (side-chain sur entrée propre -> silence total sur pauses)
      const float absClean0 = std::fabs(sClean0);
      const float absClean1 = std::fabs(sClean1);
      const float cleanLvl = absClean0 > absClean1 ? absClean0 : absClean1;
      gateDet_ += (cleanLvl > gateDet_ ? gateDetAtk_ : gateDetRel_) * (cleanLvl - gateDet_);
      float gateTarget = 1.f;
      if (agOn_) {
        const float distNorm = (distG_ - 1.f) * (1.f / 39.f);
        const float crushNoise = crushFade_ * crushMix_;
        // Seuil bas (-62 dBFS) pour préserver les queues de reverb/delay en FX4,
        // relevé seulement quand DIST ou le crusher génère un plancher de bruit.
        const float gateTh = 0.0008f + 0.0030f * clampf(distNorm, 0.f, 1.f) + 0.0060f * crushNoise;
        if (gateDet_ <= gateTh) {
          const float r = gateDet_ / gateTh;
          gateTarget = r * r;
        }
      }
      gateEnv_ += (gateTarget > gateEnv_ ? gateAtk_ : gateRel_) * (gateTarget - gateEnv_);
      s0 *= gateEnv_;
      s1 *= gateEnv_;

      // 6. largeur stéréo dynamique progressive au-dessus de ~120 Hz (basse centrée, 100% mono-compatible)
      if (s0 != s1 || sideLpZ_ != 0.f) {
        const float mid = 0.5f * (s0 + s1);
        const float side = 0.5f * (s0 - s1);
        sideLpZ_ += sideLpA_ * (side - sideLpZ_);
        const float sideHp = side - sideLpZ_;
        const float activity = clampf(satFade_ * satDriveN_ +
                                      distFade_ * distWet_ * 0.5f +
                                      crushFade_ * crushMix_ * 0.5f, 0.f, 1.f);
        const float sideOut = side + (0.12f * activity) * sideHp;
        s0 = mid + sideOut;
        s1 = mid - sideOut;
      }

      // 7. AGC lente : lissée au bypass, figée pendant le decay de porte, retour à 1.0 sur vrai silence
      const float outPower = 0.5f * (s0 * s0 + s1 * s1);
      agOut_ += agA_ * (outPower - agOut_);
      if ((tick & 15U) == 0U) {
        if (!agOn_ || gateEnv_ < 0.02f) {
          cachedTargetAg_ = 1.f;
        } else if (gateEnv_ > 0.5f) {
          if (agIn_ > 1e-7f && agOut_ > 1e-9f) {
            // Clamp in the power domain before division and square root (bus range -9..+4.3 dB).
            if (agIn_ <= agOut_ * 0.1225f) cachedTargetAg_ = 0.35f;
            else if (agIn_ >= agOut_ * 2.7225f) cachedTargetAg_ = 1.65f;
            else cachedTargetAg_ = clampf(std::sqrt(agIn_ / agOut_), 0.35f, 1.65f);
          } else {
            cachedTargetAg_ = 1.f;
          }
        }
      }
      agGain_ += agGainA_ * (cachedTargetAg_ - agGain_);
      s0 *= agGain_;
      s1 *= agGain_;

      const float excDry0 = excDry_[0].process(s0);
      const float excDry1 = excDry_[1].process(s1);
      // 8. exciter harmonique passe-haut ~3.2 kHz (progressif + crossfade TYPE lissé)
      if (satFade_ > 0.001f) {
        excStateLive_ = true;
        const float excPrev = (typePrev_ == kTube) ? 0.14f : 0.08f;
        const float excCurr = (type_ == kTube) ? 0.14f : 0.08f;
        const float excType = (xf_ >= 1.f) ? excCurr : (excPrev + (excCurr - excPrev) * xf_);
        // Légère asymétrie d'harmoniques paires en mode TUBE ("air lampe"), impaire en TAPE/TRANS
        const float tubeBlend = (xf_ >= 1.f)
                                    ? (type_ == kTube ? 1.f : 0.f)
                                    : ((typePrev_ == kTube ? 1.f : 0.f) * (1.f - xf_) + (type_ == kTube ? 1.f : 0.f) * xf_);
        const float excBias = 0.18f * tubeBlend;
        const float excBiasOff = fast_tanh(excBias);
        const float exc = satFade_ * satDriveN_ * excType;
        excZ_[0] += excA_ * (s0 - excZ_[0]);
        excZ_[1] += excA_ * (s1 - excZ_[1]);
        const float hp0 = s0 - excZ_[0];
        const float hp1 = s1 - excZ_[1];
        const float em0 = excInterp_[0].mid(hp0), ee0 = excInterp_[0].end();
        const float em1 = excInterp_[1].mid(hp1), ee1 = excInterp_[1].end();
        s0 += exc * excDec_[0].process(fast_tanh(em0 * 2.5f + excBias) - excBiasOff,
                                       fast_tanh(ee0 * 2.5f + excBias) - excBiasOff);
        s1 += exc * excDec_[1].process(fast_tanh(em1 * 2.5f + excBias) - excBiasOff,
                                       fast_tanh(ee1 * 2.5f + excBias) - excBiasOff);
        s0 += satFade_ * (excDry0 - (hp0 + excZ_[0]));
        s1 += satFade_ * (excDry1 - (hp1 + excZ_[1]));
        excInterp_[0].push(hp0);
        excInterp_[1].push(hp1);
      } else if (!satOn_ && excStateLive_) {
        excStateLive_ = false;
        for (int c = 0; c < 2; ++c) {
          excZ_[c] = 0.f;
          excInterp_[c].reset();
          excDec_[c].reset();
        }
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
      const float delay0 = finalDryA_[0].process(sClean0);
      const float delay1 = finalDryA_[1].process(sClean1);
      const float delay4L = finalDryB_[0].process(delay0);
      const float delay4R = finalDryB_[1].process(delay1);
      // DSP-07 : alignement linéaire de la référence dry sans double pondération wet*(1-wet)
      const float wet = clampf(satFade_ + distFade_ + compFade_ + crushFade_ + touchEnv_, 0.f, 1.f);
      if (wet <= 0.f) {
        out[2 * i] = sClean0;
        out[2 * i + 1] = sClean1;
      } else {
        const float align = satFade_ > 0.001f ? satFade_ : 0.f;
        const float dryRef0 = sClean0 + align * (delay4L - sClean0);
        const float dryRef1 = sClean1 + align * (delay4R - sClean1);
        out[2 * i] = clampf(dryRef0 + wet * (softClip(s0) - dryRef0), -1.f, 1.f);
        out[2 * i + 1] = clampf(dryRef1 + wet * (softClip(s1) - dryRef1), -1.f, 1.f);
      }

      // Purge périodique des dénormaux (tous les 64 échantillons, invariant taille bloc)
      if ((tick & 63U) == 63U) {
        zapAllDenormals();
      }
    }
  }

 private:
  CRADOSSE_NOINLINE void zapAllDenormals() {
    agIn_ = zapDenormal(agIn_);
    agOut_ = zapDenormal(agOut_);
    env_ = zapDenormal(env_);
    rmsEnv_ = zapDenormal(rmsEnv_);
    gateDet_ = zapDenormal(gateDet_);
    gateEnv_ = zapDenormal(gateEnv_);
    sideLpZ_ = zapDenormal(sideLpZ_);
    touchEnv_ = zapDenormal(touchEnv_);
    touchSmoothX_ = zapDenormal(touchSmoothX_);
    touchSmoothY_ = zapDenormal(touchSmoothY_);
    satFade_ = zapDenormal(satFade_);
    distFade_ = zapDenormal(distFade_);
    compFade_ = zapDenormal(compFade_);
    crushFade_ = zapDenormal(crushFade_);
    satDriveN_ = zapDenormal(satDriveN_);
    distWet_ = zapDenormal(distWet_);
    compMix_ = zapDenormal(compMix_);
    compAmtN_ = zapDenormal(compAmtN_);
    vintageMix_ = zapDenormal(vintageMix_);
    crushMix_ = zapDenormal(crushMix_);
    bitsBlend_ = zapDenormal(bitsBlend_);
    cachedRms_ = zapDenormal(cachedRms_);

    for (int c = 0; c < 2; ++c) {
      dcY1_[0][c] = zapDenormal(dcY1_[0][c]);
      dcY1_[1][c] = zapDenormal(dcY1_[1][c]);
      tapeZ_[c] = zapDenormal(tapeZ_[c]);
      tapeBumpZ_[c] = zapDenormal(tapeBumpZ_[c]);
      distZ_[c] = zapDenormal(distZ_[c]);
      distFb_[c] = zapDenormal(distFb_[c]);
      hpY1_[c] = zapDenormal(hpY1_[c]);
      preZ_[c] = zapDenormal(preZ_[c]);
      deZ_[c] = zapDenormal(deZ_[c]);
      scY1_[c] = zapDenormal(scY1_[c]);
      excZ_[c] = zapDenormal(excZ_[c]);
      excInterp_[c].zap();
      for (int t=0;t<3;++t) satDec_[t][c].zap();
      excDec_[c].zap();
      excDry_[c].zap();
      satDry_[c].zap();
      finalDryA_[c].zap(); finalDryB_[c].zap();
      satInterp_[c].zap();
      vintagePre_[c] = zapDenormal(vintagePre_[c]);
      vintagePost_[c] = zapDenormal(vintagePost_[c]);
      vintagePost2_[c] = zapDenormal(vintagePost2_[c]);
      held_[c] = zapDenormal(held_[c]);
      oldHeld_[c] = zapDenormal(oldHeld_[c]);
      distU1_[c] = zapDenormal(distU1_[c]);
      hpX1_[c] = zapDenormal(hpX1_[c]);
      scX1_[c] = zapDenormal(scX1_[c]);
      outDcX_[c] = zapDenormal(outDcX_[c]);
      dcX1_[0][c] = zapDenormal(dcX1_[0][c]);
      dcX1_[1][c] = zapDenormal(dcX1_[1][c]);
      outDcY_[c] = zapDenormal(outDcY_[c]);
    }
  }

  static CRADOSSE_ALWAYS_INLINE float preGainForType(int32_t t) {
    return (t == kTube) ? 0.25f : ((t == kTape) ? 0.42f : 0.35f);
  }
  static CRADOSSE_ALWAYS_INLINE float deGainForType(int32_t t) {
    return (t == kTube) ? 0.22f : ((t == kTape) ? 0.34f : 0.16f);
  }

  CRADOSSE_ALWAYS_INLINE float preEmphasis(float x, int c) {
    preZ_[c] += preA_ * (x - preZ_[c]);
    const float g = (xf_ >= 1.f) ? preGainForType(type_)
                                 : (preGainForType(typePrev_) + (preGainForType(type_) - preGainForType(typePrev_)) * xf_);
    return x + g * (x - preZ_[c]);
  }

  CRADOSSE_ALWAYS_INLINE float deEmphasis(float x, int c) {
    deZ_[c] += preA_ * (x - deZ_[c]);
    const float g = (xf_ >= 1.f) ? deGainForType(type_)
                                 : (deGainForType(typePrev_) + (deGainForType(type_) - deGainForType(typePrev_)) * xf_);
    return x - g * (x - deZ_[c]);
  }

  CRADOSSE_ALWAYS_INLINE float dcBlock(float x, int slot, int c) {
    const float y = x - dcX1_[slot][c] + dcR_ * dcY1_[slot][c];
    dcX1_[slot][c] = x;
    dcY1_[slot][c] = y;
    return y;
  }

  inline float satCore(int32_t type, float x, int c, float wow) {
    float y;
    const float mid = satInterp_[c].mid(x);
    const float end = satInterp_[c].end();
    switch (type) {
      case kTube: {
        y = ((satDec_[0][c].process(fast_tanh(satG_ * mid + tubeBias_), fast_tanh(satG_ * end + tubeBias_))) - tubeOff_) * tubeNorm_;
        y = dcBlock(y, 0, c);
        break;
      }
      case kTape: {
        y = satDec_[1][c].process(fast_tanh(satG_ * mid * wow), fast_tanh(satG_ * end * wow)) * satNorm_;
        // Compression magnétique HF dynamique + head bump ~80 Hz (+1.5 dB max)
        const float dynTapeA = tapeA_ * (1.f - 0.25f * clampf(std::fabs(y), 0.f, 1.f));
        tapeZ_[c] += dynTapeA * (y - tapeZ_[c]);
        tapeBumpZ_[c] += tapeBumpA_ * (tapeZ_[c] - tapeBumpZ_[c]);
        y = tapeZ_[c] + (0.18f * satDriveN_) * tapeBumpZ_[c];
        break;
      }
      default: {
        const float e = (end >= 0.f) ? fast_tanh(satG_ * end) : 0.85f * fast_tanh(satG_ * 2.f * end);
        const float m = (mid >= 0.f) ? fast_tanh(satG_ * mid) : 0.85f * fast_tanh(satG_ * 2.f * mid);
        y = dcBlock(satDec_[2][c].process(m, e), 1, c) * transNorm_;
        break;
      }
    }
    return y;
  }

  CRADOSSE_ALWAYS_INLINE float saturate(float x, int c, float wow) {
    if (xf_ >= 1.f) { const float y = satCore(type_, x, c, wow); satInterp_[c].push(x); return y; }
    const float a = satCore(typePrev_, x, c, wow);
    const float b = satCore(type_, x, c, wow);
    satInterp_[c].push(x);
    return a + (b - a) * xf_;
  }

  inline float distort(float x, int c) {
    // Feedback interne progressif et contractif dans la boucle de distorsion (|G_loop| < 0.30)
    const float fbAmt = 0.12f + 0.18f * distWet_;
    const float u = x * distG_ + fbAmt * distFb_[c];
    const float u1 = distU1_[c];
    const float du = u - u1;
    float y;
    if (u >= 1.f && u1 >= 1.f) {
      y = 1.f;
    } else if (u <= -1.f && u1 <= -1.f) {
      y = -1.f;
    } else if (u >= -1.f && u <= 1.f && u1 >= -1.f && u1 <= 1.f) {
      // Exact integral of the linear region; avoids cancellation and division.
      y = 0.5f * (u + u1);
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
    return r1 - r2;
  }


  CRADOSSE_NOINLINE void updateSatNorms() {
    normDrive_ = satG_;
    const float g = satG_ > 0.01f ? satG_ : 0.01f;
    const float posT = fast_tanh(g);
    satNorm_ = 1.f / posT;
    const float negTrans = 0.85f * fast_tanh(2.f * g);
    const float maxTrans = posT > negTrans ? posT : negTrans;
    transNorm_ = 1.f / (maxTrans > 0.01f ? maxTrans : 0.01f);
    tubeBias_ = kTubeBias * (0.45f + 0.95f * (satG_ * (1.f / 15.f)));
    tubeOff_ = fast_tanh(tubeBias_);
    const float pos = fast_tanh(satG_ + tubeBias_) - tubeOff_;
    const float neg = tubeOff_ + fast_tanh(satG_ - tubeBias_);
    const float denom = pos > neg ? pos : neg;
    tubeNorm_ = 1.f / (denom > 0.01f ? denom : 0.01f);
  }

  void clearTypeState(int32_t type) {
    for (int c = 0; c < 2; ++c) {
      satDec_[type][c].reset();
      if (type == kTape) { tapeZ_[c] = 0.f; tapeBumpZ_[c] = 0.f; }
      else { const int slot = type == kTube ? 0 : 1; dcX1_[slot][c] = dcY1_[slot][c] = 0.f; }
    }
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
      clearTypeState(type_);
      xf_ = 0.f;
      pendingType_ = requestedType;
      pendingTypeValid_ = false;
    } else {
      pendingType_ = requestedType;
    }

    // OPT-03 : recalcul ciblé des transcendantes uniquement quand le paramètre source change
    if (p_[kSatDrive] != cachedSatDrive_) {
      cachedSatDrive_ = p_[kSatDrive];
      const float fcTape = 20000.f - 12000.f * sd;
      tapeAT_ = clampf(1.f - fastExpCold(-2.f * kPi * fcTape / fs_), 0.f, 1.f);
    }

    const float dd = p_[kDistDrive] * 0.01f;
    distOn_ = dd > 0.001f;
    distGT_ = 1.f + 39.f * dd * dd;
    distWetT_ = clampf(dd * (2.f - dd), 0.f, 1.f);  // courbe progressive jusqu'à 100% wet
    if (p_[kDistTone] != cachedDistTone_) {
      cachedDistTone_ = p_[kDistTone];
      const float fcDist = 500.f * fastExp2Cold(5.f * p_[kDistTone] * 0.01f);
      distAT_ = clampf(1.f - fastExpCold(-2.f * kPi * fcDist / fs_), 0.f, 1.f);
    }

    const float amt = p_[kCompAmt] * 0.01f;
    compAmtT_ = amt;
    compMixT_ = p_[kCompMix] * 0.01f;
    compOn_ = (amt > 0.001f) && (compMixT_ > 0.001f);
    if (p_[kCompAmt] != cachedCompAmt_) {
      cachedCompAmt_ = p_[kCompAmt];
      // Comp Amount curve : ratio 4:1 -> 20:1, seuil -8 -> -40 dB
      const float ratio = 4.f + 16.f * amt;
      invRatioT_ = 1.f / ratio;
      const float thDb = -8.f - 32.f * amt;
      thT_ = fastExp2Cold(thDb * 0.166096405f);
      const float mkDb = clampf(-thDb * (1.f - invRatioT_) * 0.45f, 0.f, 15.f);
      compMakeupT_ = fastExp2Cold(mkDb * 0.166096405f);
    }

    // crusher : free rate ou tempo-synced sur harmoniques musicales audibles
    const float r = p_[kCrushRate] * 0.01f;
    if (p_[kScene] != cachedCrushScene_ || p_[kCrushRate] != cachedCrushRate_ || tempo_ != cachedCrushTempo_) {
      cachedCrushScene_ = p_[kScene];
      cachedCrushRate_ = p_[kCrushRate];
      cachedCrushTempo_ = tempo_;
      const VintageProfile profile = vintageProfile(p_[kScene]);
      vintageMixT_ = profile.hz > 0.f ? 1.f : 0.f;
      if (profile.hz > 0.f) {
        invStep_ = vintageRate(profile, r, fs_) / fs_;
      } else if (tempo_ > 0.f && r >= 0.01f) {
        static const float kMults[8] = {12288.f, 8192.f, 6144.f, 4096.f, 2048.f, 1024.f, 512.f, 256.f};
        const int32_t idx = clampi(static_cast<int32_t>(r * 7.99f), 0, 7);
        const float mult = kMults[idx];
        const float holdSamples = (fs_ * 60.f) / (tempo_ * mult);
        invStep_ = holdSamples >= 1.002f ? (1.f / holdSamples) : (1.f / 1.002f);
      } else {
        invStep_ = 1.f / (1.f + 47.f * r * r);
      }
      vintageAT_ = profile.hz > 0.f ? 1.f - fastExpCold(-2.f * kPi * profile.bandwidth * invStep_) : 1.f;
    }
    const int32_t bits = clampi(sceneBits_, 2, 16);
    if (bits != activeBits_) {
      prevActiveBits_ = activeBits_;
      if (!quantPending_) sourceBits_ = activeBits_;
      quantPending_ = true;
      activeBits_ = bits;
    }
    bitsOn_ = bits < 16;
    crushOn_ = (invStep_ < 0.999f) || bitsOn_;
    // Quand bits < 16, quantifier à 100% (DAC authentique même à RATE=0) ; sinon proportionnel à RATE
    crushMixT_ = bitsOn_ ? 1.f : clampf(r, 0.f, 1.f);

    agOn_ = satOn_ || distOn_ || compOn_ || crushOn_;
    updateSatNorms();
  }

  float fs_ = 48000.f;
  int32_t p_[kNumParams] = {0};
  bool dirty_ = false;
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
  float normDrive_ = -1.f;
  float satGT_ = 0.1f, satG_ = 0.1f, satNorm_ = 1.f, transNorm_ = 1.f;
  float satDriveNT_ = 0.f, satDriveN_ = 0.f;
  float tubeBias_ = kTubeBias, tubeOff_ = 0.f, tubeNorm_ = 1.f;
  float tapeA_ = 0.5f, tapeAT_ = 0.5f, dcR_ = 0.999f, dcOutR_ = 0.99935f;
  float dcX1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}}, dcY1_[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
  float tapeZ_[2] = {0.f, 0.f};
  float tapeBumpA_ = 0.01f, tapeBumpZ_[2] = {0.f, 0.f};
  float satFade_ = 0.f;

  bool distOn_ = false;
  float distGT_ = 1.f, distG_ = 1.f, distWetT_ = 0.f, distWet_ = 0.f;
  float distA_ = 0.5f, distAT_ = 0.5f;
  float distU1_[2] = {0.f, 0.f}, distZ_[2] = {0.f, 0.f}, distFb_[2] = {0.f, 0.f};
  float distFade_ = 0.f;
  float hpA_ = 0.01f;
  float hpX1_[2] = {0.f, 0.f}, hpY1_[2] = {0.f, 0.f};

  bool compOn_ = false;
  float compAmtN_ = 0.f, compAmtT_ = 0.f, thT_ = 0.5f, invRatioT_ = 1.f / 12.f;
  float invStepSmooth_ = 1.f;
  float compMixT_ = 0.f, compMix_ = 0.f;
  float compMakeupT_ = 1.f, compMakeup_ = 1.f;
  float th_ = 0.5f, invRatio_ = 1.f / 12.f;
  float atk_ = 0.01f, rel_ = 0.001f, compGainSmoothA_ = 0.02f;
  float scHpR_ = 0.98f, rmsA_ = 0.002f;
  float env_ = 0.f, rmsEnv_ = 0.f, cachedRms_ = 0.f;
  float gain_ = 1.f, cachedTargetGain_ = 1.f;
  float compFade_ = 0.f;

  float vintageMix_ = 0.f, vintageMixT_ = 0.f, vintageA_ = 1.f, vintageAT_ = 1.f;
  float vintagePre_[2] = {}, vintagePost_[2] = {}, vintagePost2_[2] = {};
  bool crushOn_ = false, bitsOn_ = false;
  int32_t sceneBits_ = 16;
  float invStep_ = 1.f, ph_ = 0.f;
  float crushMixT_ = 0.f, crushMix_ = 0.f;
  bool crusherPrimed_ = false;
  float held_[2] = {0.f, 0.f};
  float bitsBlend_ = 0.f;
  bool quantPending_ = false;
  float oldHeld_[2] = {};
  float quantBlend_ = 1.f;
  int32_t sourceBits_ = 16;
  int32_t activeBits_ = 16;
  int32_t prevActiveBits_ = 16;
  int32_t cachedSatDrive_ = -1, cachedDistTone_ = -1, cachedCompAmt_ = -1;
  int32_t cachedCrushScene_ = -1, cachedCrushRate_ = -1;
  float cachedCrushTempo_ = -1.f;
  bool satStateLive_ = false, excStateLive_ = false, distStateLive_ = false, compStateLive_ = false;
  bool cleanSinceReset_ = false;
  Delay3 excDry_[2], satDry_[2];
  Delay3 finalDryA_[2], finalDryB_[2];
  Decimator2x satDec_[3][2], excDec_[2];
  Interp2x satInterp_[2], excInterp_[2];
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
  float sideLpA_ = 0.015f, sideLpZ_ = 0.f;
  float wowPhase_ = 0.f, wowInc16_ = 0.00005f, wow_ = 1.f;
  float flutterPhase_ = 0.f, flutterInc16_ = 0.00038f;
  float outDcX_[2] = {0.f, 0.f}, outDcY_[2] = {0.f, 0.f};
};

}  // namespace satfx
