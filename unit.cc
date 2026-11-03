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
  // 19 presets, grouped. Columns: DRIVE TYPE DIST TONE COMP MIX RATE
  static const int32_t kScenes[19][7] = {
    // Clean / soft
    {22, 0,  0, 68, 15, 35,  0},  // 0 CLEAN
    {32, 0,  4, 78, 12, 28,  0},  // 1 SOFT
    {28, 0,  8, 82, 50, 22,  0},  // 2 VOCAL
    {18, 1,  0, 62,  8, 18, 12},  // 3 AMBI
    // Tape / body
    {42, 1, 12, 58, 32, 48,  8},  // 4 TAPE
    {48, 1, 22, 52, 78, 28,  4},  // 5 DRUM
    // Crunch / fuzz
    {58, 2, 42, 72, 48, 42, 18},  // 6 CRNCH
    {68, 2, 58, 42, 42, 52, 22},  // 7 FUZZ
    // Compression / heavy
    {38, 0, 18, 62, 72, 32,  0},  // 8 PUNCH
    {82, 0, 72, 52, 68, 38, 48},  // 9 HEAVY
    // Classic 12-bit samplers
    {38, 2, 12, 58, 28, 38, 32},  // 10 MPC60
    {48, 1, 18, 50, 32, 42, 42},  // 11 S950
    {52, 2, 22, 38, 34, 44, 58},  // 12 SP1200
    // Lo-fi 8-bit
    {48, 2, 28, 38, 38, 48, 62},  // 13 LOFI8
    {38, 1, 18, 46, 22, 42, 52},  // 14 BIT8
    // Lo-fi 4-bit
    {52, 2, 32, 32, 28, 58, 68},  // 15 LOFI4
    {62, 0, 38, 28, 32, 48, 72},  // 16 BIT4
    {72, 2, 48, 22, 38, 52, 82},  // 17 CRUSH4
    // Destroy
    {92, 2, 88, 32, 62, 48, 78},  // 18 DEST
  };
  static const int32_t kBits[19] = {16, 16, 16, 14, 14, 16, 12, 12, 16, 10, 12, 12, 12, 8, 8, 4, 4, 4, 6};
  if (scene < 0 || scene > 18) scene = 0;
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
    if (value > 18) value = 18;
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
    "CLEAN", "SOFT", "VOCAL", "AMBI", "TAPE", "DRUM",
    "CRNCH", "FUZZ", "PUNCH", "HEAVY", "MPC60", "S950",
    "SP1200", "LOFI8", "BIT8", "LOFI4", "BIT4", "CRUSH4", "DEST"
  };
  static char s_sceneBuf[16];
  if (id == satfx::kSatType && value >= 0 && value <= 2) return kTypes[value];
  if (id == satfx::kScene && value >= 0 && value <= 18) {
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
      s_scene = (s_scene + 1) % 19;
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
