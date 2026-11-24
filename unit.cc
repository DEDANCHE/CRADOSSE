/*
 *  unit.cc — CRADOSSE (Korg NTS-3 kaoss pad kit, genericfx, logue SDK v2)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Squelette : colle SDK <-> fx.h. Toute la DSP est dans fx.h.
 *  Mise à jour groupée des presets + tempo + scènes par double-tap qualifié
 *  (anti-swipe, anti-tap orphelin, géométrie tactile runtime).
 */

#include "unit_genericfx.h"
#include "fx.h"

namespace {

constexpr uint32_t kQuickTapMaxSamples = 6000U;   // < 125 ms à 48 kHz
constexpr uint32_t kDoubleTapWindow = 14400U;     // < 300 ms à 48 kHz
constexpr uint32_t kTapMaxDrift = 100U;           // excursion max pendant un tap (~10% du pad)
constexpr uint32_t kDoubleTapMaxDist = 180U;      // distance max entre les 2 taps (~17.5% du pad)

satfx::Fx s_fx;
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
uint32_t s_tick = 0;
int s_scene = 0;
bool s_edited = false;

uint32_t absDiffU32(uint32_t a, uint32_t b) {
  return a >= b ? (a - b) : (b - a);
}

void applyScene(int scene) {
  // 20 presets, 5 banques de 4. Colonnes : DRIVE TYPE DIST TONE COMP MIX RATE
  static const int32_t kScenes[20][7] = {
    // Banque 1 : Studio & Warmth
    {22, 0,  0, 68, 15, 35,  0},  // 0 CLEAN
    {28, 0,  6, 82, 45, 25,  0},  // 1 VOCAL
    {42, 1, 10, 58, 30, 45,  6},  // 2 TAPE
    {48, 1, 22, 52, 78, 32,  4},  // 3 DRUM
    // Banque 2 : Analog Color & Crunch
    {58, 1, 16, 46, 38, 52, 12},  // 4 CASSET
    {44, 0, 12, 64, 62, 38,  0},  // 5 SUB808
    {68, 2, 48, 76, 36, 44, 16},  // 6 ACID
    {74, 2, 62, 44, 42, 50, 18},  // 7 RODENT
    // Banque 3 : Samplers de Légende
    {36, 2, 12, 60, 26, 36, 32},  // 8 MPC60
    {46, 1, 18, 50, 32, 42, 44},  // 9 S950
    {54, 2, 24, 38, 34, 46, 58},  // 10 SP1200
    {48, 2, 20, 42, 28, 42, 52},  // 11 MIRAGE
    // Banque 4 : Lo-Fi Digital & Chiptune
    {62, 2, 38, 28, 55, 60, 38},  // 12 RADIO
    {42, 2, 18, 72, 22, 48, 65},  // 13 GAME8
    {48, 1, 24, 40, 34, 48, 62},  // 14 LOFI8
    {68, 2, 44, 28, 32, 54, 76},  // 15 CRUSH4
    // Banque 5 : Heavy & Extreme
    {65, 2, 55, 40, 40, 52, 22},  // 16 FUZZ
    {38, 0, 18, 62, 75, 34,  0},  // 17 PUNCH
    {84, 0, 70, 52, 65, 40, 46},  // 18 HEAVY
    {92, 2, 86, 34, 60, 50, 78},  // 19 DEST
  };
  static const int32_t kBits[20] = {16, 16, 14, 16, 12, 16, 12, 12, 12, 12, 12, 8, 10, 8, 8, 4, 12, 16, 10, 6};
  if (scene < 0 || scene > 19) scene = 0;
  s_scene = scene;
  s_fx.applyPreset(scene, kScenes[scene], kBits[scene]);
  s_edited = false;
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
  applyScene(0);
  s_tick = 0;
  s_touchBeganTick = 0;
  s_touchBeganX = 0;
  s_touchBeganY = 0;
  s_touchDown = false;
  s_touchMovedTooFar = false;
  s_lastTouchEndTick = 0;
  s_lastTapX = 0;
  s_lastTapY = 0;
  s_hasPrevTap = false;
  s_edited = false;
  return k_unit_err_none;
}

__unit_callback void unit_teardown() {}

__unit_callback void unit_reset() {
  s_fx.clearTouch();
  s_fx.reset();
  s_touchBeganTick = 0;
  s_touchDown = false;
  s_touchMovedTooFar = false;
  s_lastTouchEndTick = 0;
  s_hasPrevTap = false;
}

__unit_callback void unit_resume() {}

__unit_callback void unit_suspend() {}

__unit_callback void unit_render(const float *in, float *out, uint32_t frames) {
  s_tick += frames;   // base de temps 48 kHz
  s_fx.process(in, out, frames);
}

__unit_callback void unit_set_param_value(uint8_t id, int32_t value) {
  if (id >= satfx::kNumParams) return;
  if (id == satfx::kScene) {
    applyScene(satfx::clampi(value, 0, 19));
    return;
  }
  const int32_t before = s_fx.getParam(id);
  s_fx.setParam(id, value);
  if (s_fx.getParam(id) != before) {
    s_edited = true;
  }
}

__unit_callback int32_t unit_get_param_value(uint8_t id) {
  return s_fx.getParam(id);
}

__unit_callback const char *unit_get_param_str_value(uint8_t id, int32_t value) {
  static const char *const kTypes[] = {"TUBE", "TAPE", "TRANS"};
  static const char *const kScenes[20] = {
    "CLEAN", "VOCAL", "TAPE", "DRUM", "CASSET", "SUB808",
    "ACID", "RODENT", "MPC60", "S950", "SP1200", "MIRAGE",
    "RADIO", "GAME8", "LOFI8", "CRUSH4", "FUZZ", "PUNCH", "HEAVY", "DEST"
  };
  static const char *const kScenesEdited[20] = {
    "CLEAN*", "VOCAL*", "TAPE*", "DRUM*", "CASSET*", "SUB808*",
    "ACID*", "RODENT*", "MPC60*", "S950*", "SP1200*", "MIRAGE*",
    "RADIO*", "GAME8*", "LOFI8*", "CRUSH4*", "FUZZ*", "PUNCH*", "HEAVY*", "DEST*"
  };
  if (id == satfx::kSatType && value >= 0 && value <= 2) return kTypes[value];
  if (id == satfx::kScene && value >= 0 && value <= 19) {
    return (s_edited && value == s_scene) ? kScenesEdited[value] : kScenes[value];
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
  s_fx.setTempo(bpm);
}

__unit_callback void unit_tempo_4ppqn_tick(uint32_t counter) { (void)counter; }

__unit_callback void unit_touch_event(uint8_t id, uint8_t phase, uint32_t x, uint32_t y) {
  if (id != 0) return;
  const float xn = satfx::clampf(static_cast<float>(x) * s_invMaxX, 0.f, 1.f);
  const float yn = satfx::clampf(static_cast<float>(y) * s_invMaxY, 0.f, 1.f);
  if (phase == k_unit_touch_phase_began) {
    s_touchBeganTick = s_tick;
    s_touchBeganX = x;
    s_touchBeganY = y;
    s_touchDown = true;
    s_touchMovedTooFar = false;
    s_fx.setTouchActive(true, xn, yn);
  } else if (phase == k_unit_touch_phase_ended) {
    const bool validTap = s_touchDown &&
                          !s_touchMovedTooFar &&
                          ((s_tick - s_touchBeganTick) < kQuickTapMaxSamples) &&
                          (absDiffU32(x, s_touchBeganX) <= kTapMaxDrift) &&
                          (absDiffU32(y, s_touchBeganY) <= kTapMaxDrift);
    s_touchDown = false;
    const bool isNearPrev = s_hasPrevTap &&
                            absDiffU32(x, s_lastTapX) <= kDoubleTapMaxDist &&
                            absDiffU32(y, s_lastTapY) <= kDoubleTapMaxDist;
    if (validTap && isNearPrev && (s_tick - s_lastTouchEndTick) < kDoubleTapWindow) {
      applyScene((s_scene + 1) % 20);
      s_hasPrevTap = false;  // Empêche le déclenchement en cascade sur 3e tap
    } else if (validTap) {
      s_lastTouchEndTick = s_tick;
      s_lastTapX = x;
      s_lastTapY = y;
      s_hasPrevTap = true;
    } else {
      s_hasPrevTap = false;
    }
    s_fx.setTouchActive(false, xn, yn);
  } else if (phase == k_unit_touch_phase_cancelled) {
    s_touchDown = false;
    s_touchMovedTooFar = false;
    s_hasPrevTap = false;
    s_fx.setTouchActive(false, xn, yn);
  } else {  // moved / stationary
    if (s_touchDown &&
        (absDiffU32(x, s_touchBeganX) > kTapMaxDrift ||
         absDiffU32(y, s_touchBeganY) > kTapMaxDrift)) {
      s_touchMovedTooFar = true;
    }
    s_fx.setTouchActive(true, xn, yn);
  }
}
