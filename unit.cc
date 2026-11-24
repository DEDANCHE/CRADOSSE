/*
 *  unit.cc — CRADOSSE (Korg NTS-3 kaoss pad kit, genericfx, logue SDK v2)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Squelette : colle SDK <-> fx.h. Toute la DSP est dans fx.h.
 *  Publication sans attente active (seqlock + reset atomique dédié, copie
 *  bornée dans unit_render avant application DSP) + double-tap qualifié.
 */

#include "unit_genericfx.h"
#include "fx.h"
#include <atomic>

namespace {

constexpr uint32_t kQuickTapMaxSamples = 6000U;   // < 125 ms à 48 kHz
constexpr uint32_t kDoubleTapWindow = 14400U;     // < 300 ms à 48 kHz
constexpr uint32_t kTapMaxDrift = 100U;           // excursion max pendant un tap (~10% du pad)
constexpr uint32_t kDoubleTapMaxDist = 180U;      // distance max entre les 2 taps (~17.5% du pad)

struct ControlSnapshot {
  int32_t params[satfx::kNumParams];
  float tempo;
  float x;
  float y;
  bool active;
};

satfx::Fx s_fx;

// Contrat logue SDK v2 : les callbacks de contrôle sont sérialisés par l'hôte,
// tandis que unit_render préempte sur l'IRQ audio DMA. Aucun spinlock : un
// compteur de séquence pair/impair publie un snapshot cohérent sans attente
// active, et s_pendingReset garantit qu'aucun reset n'est jamais perdu.
std::atomic<uint32_t> s_seq{0U};
uint32_t s_appliedSeq = 0U;
ControlSnapshot s_ctrl = {{0, 22, 0, 0, 68, 15, 41, 0}, 0.f, 0.f, 0.f, false};
std::atomic<int32_t> s_uiParams[satfx::kNumParams];
std::atomic<int> s_uiScene{0};
std::atomic<bool> s_uiEdited{false};
std::atomic<bool> s_pendingReset{false};

struct SeqWriteGuard {
  SeqWriteGuard() { s_seq.fetch_add(1U, std::memory_order_acq_rel); }
  ~SeqWriteGuard() { s_seq.fetch_add(1U, std::memory_order_release); }
};

float s_invMaxX = 1.f / 1023.f;
float s_invMaxY = 1.f / 1023.f;
uint32_t s_touchBeganTick = 0;
uint32_t s_touchBeganX = 0;
uint32_t s_touchBeganY = 0;
bool s_touchDown = false;
bool s_touchMovedTooFar = false;
uint32_t s_lastTouchEndTick = 0;
uint32_t s_lastTapX = 0;
uint32_t s_lastTapY = 0;
bool s_hasPrevTap = false;
std::atomic<uint32_t> s_tick{0U};

uint32_t absDiffU32(uint32_t a, uint32_t b) {
  return a >= b ? (a - b) : (b - a);
}

// 20 presets, 5 banques de 4. Colonnes : DRIVE TYPE DIST TONE COMP MIX RATE
struct Scene { const char* name; const char* edited; int32_t values[7]; int32_t bits; };
#define SCENE(name, bits, ...) {#name, #name "*", {__VA_ARGS__}, bits}
static const Scene kScenes[] = {
  SCENE(CLEAN, 16, 22, 0, 0, 68, 15, 41, 0),
  SCENE(VOCAL, 16, 28, 0, 6, 82, 45, 33, 0),
  SCENE(TAPE, 14, 42, 1, 10, 58, 30, 47, 6),
  SCENE(DRUM, 16, 48, 1, 22, 52, 78, 39, 4),
  SCENE(CASSET, 12, 58, 1, 16, 46, 38, 51, 12),
  SCENE(SUB808, 16, 44, 0, 12, 64, 62, 43, 0),
  SCENE(ACID, 12, 68, 2, 48, 76, 36, 47, 16),
  SCENE(RODENT, 12, 74, 2, 62, 44, 42, 50, 18),
  SCENE(MPC60, 12, 36, 2, 12, 60, 26, 42, 32),
  SCENE(S950, 12, 46, 1, 18, 50, 32, 46, 44),
  SCENE(SP1200, 12, 54, 2, 24, 38, 34, 48, 58),
  SCENE(MIRAGE, 8, 48, 2, 20, 42, 28, 46, 52),
  SCENE(RADIO, 10, 62, 2, 38, 28, 55, 55, 38),
  SCENE(GAME8, 8, 42, 2, 18, 72, 22, 49, 65),
  SCENE(LOFI8, 8, 48, 1, 24, 40, 34, 49, 62),
  SCENE(CRUSH4, 4, 68, 2, 44, 28, 32, 52, 76),
  SCENE(FUZZ, 12, 65, 2, 55, 40, 40, 51, 22),
  SCENE(PUNCH, 16, 38, 0, 18, 62, 75, 40, 0),
  SCENE(HEAVY, 10, 84, 0, 70, 52, 65, 44, 46),
  SCENE(DEST, 6, 92, 2, 86, 34, 60, 50, 78),
};
#undef SCENE
static_assert(sizeof(kScenes) / sizeof(kScenes[0]) == 20, "Scene count");

void applySceneLocked(int scene) {
  if (scene < 0 || scene > 19) scene = 0;
  s_uiScene.store(scene, std::memory_order_relaxed);
  s_ctrl.params[0] = scene;
  s_uiParams[0].store(scene, std::memory_order_relaxed);
  for (int i = 0; i < 7; ++i) {
    const int32_t v = kScenes[scene].values[i];
    s_ctrl.params[i + 1] = v;
    s_uiParams[i + 1].store(v, std::memory_order_relaxed);
  }
  s_uiEdited.store(false, std::memory_order_release);
}

void publishTouchLocked(bool active, float x, float y) {
  s_ctrl.active = active;
  s_ctrl.x = x;
  s_ctrl.y = y;
}

void requestResetInternal() {
  {
    SeqWriteGuard guard;
    publishTouchLocked(false, 0.f, 0.f);
  }
  s_touchBeganTick = 0;
  s_touchDown = false;
  s_touchMovedTooFar = false;
  s_lastTouchEndTick = 0;
  s_hasPrevTap = false;
  s_pendingReset.store(true, std::memory_order_release);
}

}  // namespace

__unit_callback int8_t unit_init(const unit_runtime_desc_t *desc) {
  if (!desc) return k_unit_err_undef;
  if (!UNIT_TARGET_PLATFORM_IS_COMPAT(desc->target)) return k_unit_err_target;
  if (!UNIT_API_IS_COMPAT(desc->api)) return k_unit_err_api_version;
  if (desc->samplerate != 48000) return k_unit_err_samplerate;
  if (desc->input_channels != 2 || desc->output_channels != 2) return k_unit_err_geometry;

  uint32_t touchW = 1024U;
  uint32_t touchH = 1024U;
  if (desc->hooks.runtime_context) {
    const auto *ctx = reinterpret_cast<const unit_runtime_genericfx_context_t *>(desc->hooks.runtime_context);
    if (ctx->touch_area_width > 1U) touchW = ctx->touch_area_width;
    if (ctx->touch_area_height > 1U) touchH = ctx->touch_area_height;
  }
  s_invMaxX = 1.f / static_cast<float>(touchW - 1U);
  s_invMaxY = 1.f / static_cast<float>(touchH - 1U);

  s_fx.init(48000.f);
  s_seq.store(0U, std::memory_order_relaxed);
  s_appliedSeq = 0U;
  s_ctrl.tempo = 0.f;
  s_ctrl.x = 0.f;
  s_ctrl.y = 0.f;
  s_ctrl.active = false;
  {
    SeqWriteGuard guard;
    applySceneLocked(0);
  }
  s_pendingReset.store(false, std::memory_order_relaxed);
  s_tick.store(0U, std::memory_order_relaxed);
  s_touchBeganTick = 0;
  s_touchBeganX = 0;
  s_touchBeganY = 0;
  s_touchDown = false;
  s_touchMovedTooFar = false;
  s_lastTouchEndTick = 0;
  s_lastTapX = 0;
  s_lastTapY = 0;
  s_hasPrevTap = false;
  return k_unit_err_none;
}

__unit_callback void unit_teardown() {
  requestResetInternal();
}

__unit_callback void unit_reset() {
  requestResetInternal();
}

__unit_callback void unit_resume() {
  requestResetInternal();
}

__unit_callback void unit_suspend() {
  requestResetInternal();
}

__unit_callback void unit_render(const float *in, float *out, uint32_t frames) {
  s_tick.fetch_add(frames, std::memory_order_relaxed);   // base de temps 48 kHz

  // Section critique O(1) bornée : copie du POD sans appel DSP sous verrou
  ControlSnapshot snap{};
  bool hasSnap = false;
  const uint32_t seq1 = s_seq.load(std::memory_order_acquire);
  if ((seq1 & 1U) == 0U && seq1 != s_appliedSeq) {
    snap = s_ctrl;
    std::atomic_thread_fence(std::memory_order_acquire);
    const uint32_t seq2 = s_seq.load(std::memory_order_relaxed);
    if (seq1 == seq2) {
      s_appliedSeq = seq1;
      hasSnap = true;
    }
  }
  const bool doReset = s_pendingReset.exchange(false, std::memory_order_acq_rel);

  if (hasSnap) {
    const int scene = satfx::clampi(snap.params[0], 0, 19);
    s_fx.applyPreset(scene, snap.params + 1, kScenes[scene].bits);
    s_fx.setTempo(snap.tempo);
    s_fx.setTouchActive(snap.active, snap.x, snap.y);
  }
  if (doReset) {
    s_fx.clearTouch();
    s_fx.reset();
  }
  s_fx.process(in, out, frames);
}

__unit_callback void unit_set_param_value(uint8_t id, int32_t value) {
  if (id >= satfx::kNumParams) return;
  SeqWriteGuard guard;
  if (id == satfx::kScene) {
    applySceneLocked(satfx::clampi(value, 0, 19));
    return;
  }
  const int32_t clamped = satfx::clampi(value, satfx::kParamMin[id], satfx::kParamMax[id]);
  const int32_t before = s_ctrl.params[id];
  if (clamped != before) {
    s_ctrl.params[id] = clamped;
    s_uiParams[id].store(clamped, std::memory_order_relaxed);
    const int scene = s_uiScene.load(std::memory_order_relaxed);
    bool edited = false;
    for (uint8_t j = 1; j < satfx::kNumParams; ++j) {
      edited = edited || (s_ctrl.params[j] != kScenes[scene].values[j - 1]);
    }
    s_uiEdited.store(edited, std::memory_order_release);
  }
}

__unit_callback int32_t unit_get_param_value(uint8_t id) {
  return id < satfx::kNumParams ? s_uiParams[id].load(std::memory_order_acquire) : 0;
}

__unit_callback const char *unit_get_param_str_value(uint8_t id, int32_t value) {
  static const char *const kTypes[] = {"TUBE", "TAPE", "TRANS"};
  if (id == satfx::kSatType && value >= 0 && value <= 2) return kTypes[value];
  if (id == satfx::kScene && value >= 0 && value <= 19) {
    const bool edited = s_uiEdited.load(std::memory_order_acquire);
    const int scene = s_uiScene.load(std::memory_order_relaxed);
    return (edited && value == scene) ? kScenes[value].edited : kScenes[value].name;
  }
  return nullptr;
}

__unit_callback void unit_set_tempo(uint32_t tempo) {
  float bpm;
  if ((tempo >> 16) > 0) {
    bpm = static_cast<float>(tempo >> 16) + static_cast<float>(tempo & 0xFFFFU) * (1.f / 65536.f);
  } else {
    bpm = static_cast<float>(tempo);
  }
  SeqWriteGuard guard;
  s_ctrl.tempo = bpm;
}

__unit_callback void unit_tempo_4ppqn_tick(uint32_t counter) { (void)counter; }

__unit_callback void unit_touch_event(uint8_t id, uint8_t phase, uint32_t x, uint32_t y) {
  if (id != 0) return;
  const float xn = satfx::clampf(static_cast<float>(x) * s_invMaxX, 0.f, 1.f);
  const float yn = satfx::clampf(static_cast<float>(y) * s_invMaxY, 0.f, 1.f);
  x = static_cast<uint32_t>(xn * 1023.f + 0.5f);
  y = static_cast<uint32_t>(yn * 1023.f + 0.5f);
  const uint32_t now = s_tick.load(std::memory_order_relaxed);
  SeqWriteGuard guard;
  if (phase == k_unit_touch_phase_began) {
    s_touchBeganTick = now;
    s_touchBeganX = x;
    s_touchBeganY = y;
    s_touchDown = true;
    s_touchMovedTooFar = false;
    publishTouchLocked(true, xn, yn);
  } else if (phase == k_unit_touch_phase_ended) {
    const bool validTap = s_touchDown &&
                          !s_touchMovedTooFar &&
                          ((now - s_touchBeganTick) < kQuickTapMaxSamples) &&
                          (absDiffU32(x, s_touchBeganX) <= kTapMaxDrift) &&
                          (absDiffU32(y, s_touchBeganY) <= kTapMaxDrift);
    s_touchDown = false;
    const bool isNearPrev = s_hasPrevTap &&
                            absDiffU32(x, s_lastTapX) <= kDoubleTapMaxDist &&
                            absDiffU32(y, s_lastTapY) <= kDoubleTapMaxDist;
    if (validTap && isNearPrev && (now - s_lastTouchEndTick) < kDoubleTapWindow) {
      const int nextScene = (s_uiScene.load(std::memory_order_relaxed) + 1) % 20;
      applySceneLocked(nextScene);
      s_hasPrevTap = false;  // Empêche le déclenchement en cascade sur 3e tap
    } else if (validTap) {
      s_lastTouchEndTick = now;
      s_lastTapX = x;
      s_lastTapY = y;
      s_hasPrevTap = true;
    } else {
      s_hasPrevTap = false;
    }
    publishTouchLocked(false, xn, yn);
  } else if (phase == k_unit_touch_phase_cancelled) {
    s_touchDown = false;
    s_touchMovedTooFar = false;
    s_hasPrevTap = false;
    publishTouchLocked(false, xn, yn);
  } else {  // moved / stationary
    if (!s_touchDown) return;
    if (absDiffU32(x, s_touchBeganX) > kTapMaxDrift ||
        absDiffU32(y, s_touchBeganY) > kTapMaxDrift) {
      s_touchMovedTooFar = true;
    }
    publishTouchLocked(true, xn, yn);
  }
}
