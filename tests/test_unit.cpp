#include "unit_genericfx.h"
#include "../unit.cc"
#include <cstdio>
#include <cstring>
#include <vector>

static unit_runtime_genericfx_context_t s_ctx = {1024U, 1024U, nullptr};

static unit_runtime_desc_t makeDesc() {
  unit_runtime_desc_t d{};
  d.target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx;
  d.api = UNIT_API_VERSION;
  d.samplerate = 48000;
  d.frames_per_buffer = 64;
  d.input_channels = 2;
  d.output_channels = 2;
  d.hooks.runtime_context = &s_ctx;
  return d;
}

static bool headerAbiAndValuesTest() {
  if (sizeof(genericfx_unit_header_t) != 376U) return false;
  if (unit_header.common.header_size != sizeof(genericfx_unit_header_t)) return false;
  if (unit_header.common.dev_id != 0x44443732U) return false;
  if (unit_header.common.num_params != 8U) return false;
  if (std::strcmp(unit_header.common.name, "CRADOSSE") != 0) return false;
  if (unit_header.common.params[0].max != 19) return false;
  return unit_header.default_mappings[1].value == 22 &&
         unit_header.default_mappings[4].value == 68;
}

static bool initAndPresetsTest() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  if (unit_get_param_value(satfx::kScene) != 0) return false;
  const char* name0 = unit_get_param_str_value(satfx::kScene, 0);
  if (!name0 || std::strcmp(name0, "CLEAN") != 0) return false;

  std::vector<float> in(128 * 2, 0.f), out(128 * 2, 0.f);
  for (int i = 0; i < 128; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.4f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  for (int p = 0; p < 20; ++p) {
    unit_set_param_value(satfx::kScene, p);
    if (unit_get_param_value(satfx::kScene) != p) return false;
    const char* s = unit_get_param_str_value(satfx::kScene, p);
    if (!s || s[0] == '\0' || std::strchr(s, '*') != nullptr) return false;
    unit_render(in.data(), out.data(), 128);
    for (float v : out) {
      if (!satfx::isFinitef(v) || v < -1.00001f || v > 1.00001f) return false;
    }
  }
  return true;
}

static bool editedIndicatorTest() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  unit_set_param_value(satfx::kScene, 10);  // SP1200
  if (std::strcmp(unit_get_param_str_value(satfx::kScene, 10), "SP1200") != 0) return false;

  unit_set_param_value(satfx::kSatDrive, 54);  // unchanged
  if (std::strcmp(unit_get_param_str_value(satfx::kScene, 10), "SP1200") != 0) return false;

  unit_set_param_value(satfx::kSatDrive, 80);  // modified
  if (std::strcmp(unit_get_param_str_value(satfx::kScene, 10), "SP1200*") != 0) return false;

  unit_set_param_value(satfx::kScene, 10);
  return std::strcmp(unit_get_param_str_value(satfx::kScene, 10), "SP1200") == 0;
}

static bool doubleTapQualifiedTest() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  std::vector<float> buf(1024 * 2, 0.f);

  // 1. Orphan ended right after init must NOT prime a phantom tap
  unit_touch_event(0, k_unit_touch_phase_ended, 500, 500);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_began, 500, 500);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 500, 500);
  if (unit_get_param_value(satfx::kScene) != 0) return false;

  // Reset tap state via pause > 300 ms
  for (int b = 0; b < 20; ++b) unit_render(buf.data(), buf.data(), 1024);

  // 2. Two fast swipes ending at the exact same corner must NOT switch preset
  unit_touch_event(0, k_unit_touch_phase_began, 100, 100);
  unit_touch_event(0, k_unit_touch_phase_moved, 500, 500);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 900, 900);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_began, 120, 120);
  unit_touch_event(0, k_unit_touch_phase_moved, 550, 550);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 900, 900);
  if (unit_get_param_value(satfx::kScene) != 0) return false;

  // 3. Far-apart stationary taps must NOT switch preset
  unit_touch_event(0, k_unit_touch_phase_began, 100, 100);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 100, 100);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_began, 900, 900);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 900, 900);
  if (unit_get_param_value(satfx::kScene) != 0) return false;

  // 4. Nearby quick stationary double-tap MUST advance preset 0 -> 1
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_began, 910, 895);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 915, 900);
  if (unit_get_param_value(satfx::kScene) != 1) return false;

  // 5. Immediate 3rd tap must NOT cascade 1 -> 2
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_began, 910, 895);
  unit_render(buf.data(), buf.data(), 1024);
  unit_touch_event(0, k_unit_touch_phase_ended, 910, 895);
  return unit_get_param_value(satfx::kScene) == 1;
}

static bool tempoQ1616Test() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  unit_set_tempo((125U << 16) | 32768U);
  if (std::fabs(s_fx.getTempo() - 125.5f) > 1e-3f) return false;
  unit_reset();
  return std::fabs(s_fx.getTempo() - 125.5f) < 1e-3f;
}

int main() {
  const struct {
    const char* name;
    bool (*run)();
  } tests[] = {
    {"Unit header packed ABI (376 B) and defaults", headerAbiAndValuesTest},
    {"Unit init and all 20 presets", initAndPresetsTest},
    {"Edited asterisk const table", editedIndicatorTest},
    {"Qualified double-tap (anti-swipe, anti-orphan, no 3rd cascade)", doubleTapQualifiedTest},
    {"Q16.16 tempo decoding and reset retention", tempoQ1616Test},
  };
  bool passed = true;
  for (const auto& t : tests) {
    const bool ok = t.run();
    std::printf("%s: %s\n", t.name, ok ? "PASS" : "FAIL");
    passed = passed && ok;
  }
  return passed ? 0 : 1;
}
