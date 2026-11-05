/*
 *  unit.cc — CRADOSSE (Korg NTS-3 kaoss pad kit, genericfx, logue SDK v2)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Squelette : colle SDK <-> fx.h. Toute la DSP est dans fx.h.
 *  Caching des paramètres + tempo + scènes par double-tap qualifié.
 */

#include "unit_genericfx.h"
#include "fx.h"

static satfx::Fx s_fx;
static int32_t s_cached[satfx::kNumParams];
static uint32_t s_touchBeganTick = 0;
static uint32_t s_lastTouchEndTick = 0;
static uint32_t s_tick = 0;
static int s_scene = 0;
static bool s_edited = false;

static void applyScene(int scene) {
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
  for (int i = 0; i < 7; ++i)
    s_fx.setParam(static_cast<uint8_t>(i + 1), kScenes[scene][i]);
  s_fx.setParam(satfx::kScene, scene);
  s_fx.setSceneBits(kBits[scene]);
  for (int i = 0; i < satfx::kNumParams; ++i)
    s_cached[i] = s_fx.getParam(static_cast<uint8_t>(i));
  s_edited = false;
}

__unit_callback int8_t unit_init(const unit_runtime_desc_t *desc) {
  if (!desc) return k_unit_err_undef;
  if (!UNIT_TARGET_PLATFORM_IS_COMPAT(desc->target)) return k_unit_err_target;
  if (!UNIT_API_IS_COMPAT(desc->api)) return k_unit_err_api_version;
  if (desc->samplerate != 48000) return k_unit_err_samplerate;
  if (desc->input_channels != 2 || desc->output_channels != 2) return k_unit_err_geometry;

  s_fx.init(48000.f);
  applyScene(0);
  s_scene = 0;
  s_tick = 0;
  s_touchBeganTick = 0;
  s_lastTouchEndTick = 0;
  s_edited = false;
  return k_unit_err_none;
}

__unit_callback void unit_teardown() {}

__unit_callback void unit_reset() { s_fx.reset(); }

__unit_callback void unit_resume() {}

__unit_callback void unit_suspend() {}

__unit_callback void unit_render(const float *in, float *out, uint32_t frames) {
  s_tick += frames;   // rough time base (~48 kHz)
  s_fx.process(in, out, frames);
}

__unit_callback void unit_set_param_value(uint8_t id, int32_t value) {
  if (id >= satfx::kNumParams) return;
  if (id == satfx::kScene) {
    if (value < 0) value = 0;
    if (value > 19) value = 19;
    s_scene = value;
    applyScene(s_scene);
    return;
  }
  if (s_cached[id] == value) return;
  s_cached[id] = value;
  s_fx.setParam(id, value);
  s_edited = true;
}

__unit_callback int32_t unit_get_param_value(uint8_t id) {
  return s_fx.getParam(id);
}

__unit_callback const char *unit_get_param_str_value(uint8_t id, int32_t value) {
  static const char *const kTypes[] = {"TUBE", "TAPE", "TRANS"};
  static const char *const kScenes[] = {
    "CLEAN", "VOCAL", "TAPE", "DRUM", "CASSET", "SUB808",
    "ACID", "RODENT", "MPC60", "S950", "SP1200", "MIRAGE",
    "RADIO", "GAME8", "LOFI8", "CRUSH4", "FUZZ", "PUNCH", "HEAVY", "DEST"
  };
  static char s_sceneBuf[16];
  if (id == satfx::kSatType && value >= 0 && value <= 2) return kTypes[value];
  if (id == satfx::kScene && value >= 0 && value <= 19) {
    if (s_edited && value == s_scene) {
      char *p = s_sceneBuf;
      const char *src = kScenes[value];
      while (*src && (p - s_sceneBuf < 14)) *p++ = *src++;
      *p++ = '*';
      *p = '\0';
      return s_sceneBuf;
    }
    return kScenes[value];
  }
  return nullptr;
}

__unit_callback void unit_set_tempo(uint32_t tempo) {
  float bpm;
  if ((tempo >> 16) > 0) {
    bpm = static_cast<float>(tempo >> 16) + static_cast<float>(tempo & 0xFFFF) * (1.f / 65536.f);
  } else {
    bpm = static_cast<float>(tempo);
  }
  s_fx.setTempo(bpm);
}

__unit_callback void unit_tempo_4ppqn_tick(uint32_t counter) { (void)counter; }

__unit_callback void unit_touch_event(uint8_t id, uint8_t phase, uint32_t x, uint32_t y) {
  (void)id;
  const float xn = x * (1.f / 1024.f);
  const float yn = y * (1.f / 1024.f);
  if (phase == 2) {  // ended
    const uint32_t touchDuration = s_tick - s_touchBeganTick;
    const bool isQuickTap = touchDuration < 6000;  // < 125 ms (vrai tapotement bref)
    // double-tap window ~300 ms (300 ms * 48 kHz ≈ 14400 samples)
    const uint32_t window = 14400;
    if (isQuickTap && s_lastTouchEndTick != 0 && (s_tick - s_lastTouchEndTick) < window) {
      s_scene = (s_scene + 1) % 20;
      applyScene(s_scene);
      s_lastTouchEndTick = 0;  // Empêche le déclenchement en cascade sur 3e tap
    } else {
      s_lastTouchEndTick = isQuickTap ? s_tick : 0;
    }
    s_fx.setTouchActive(false, xn, yn);
  } else if (phase == 0) {  // began
    s_touchBeganTick = s_tick;
    s_fx.setTouchActive(true, xn, yn);
  } else if (phase == 4) {  // cancelled
    s_lastTouchEndTick = 0;
    s_fx.setTouchActive(false, xn, yn);
  } else {  // moved / stationary
    s_fx.setTouchActive(true, xn, yn);
  }
}
