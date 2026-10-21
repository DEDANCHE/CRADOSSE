#include "unit.h"
#include "../fx.h"
#include <cstdio>
#include <vector>

int main() {
  unit_runtime_desc_t desc = {};
  desc.target = k_unit_target_nts3_kaoss_genericfx;
  desc.api = UNIT_API_VERSION;
  desc.samplerate = 48000;
  desc.input_channels = desc.output_channels = 2;
  if (unit_init(&desc) != k_unit_err_none) return 1;
  if (unit_get_param_value(satfx::kFxMix) != 100) return 2;

  const unsigned n = 512;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = i % 2 ? -0.2f : 0.3f;
    in[2 * i + 1] = 0.001f;
  }
  for (int scene = 0; scene < 19; ++scene) {
    unit_set_param_value(satfx::kFxMix, 37);
    unit_set_param_value(satfx::kScene, scene);
    if (unit_get_param_value(satfx::kFxMix) != 37) return 3;
    if (unit_get_param_value(satfx::kScene) != scene) return 4;

    unit_set_param_value(satfx::kFxMix, 0);
    unit_render(in.data(), out.data(), n);
    for (unsigned i = 256 * 2; i < out.size(); ++i) {
      if (out[i] != in[i]) return 5;
    }
    unit_reset();
    unit_render(in.data(), out.data(), 1);
    if (out[0] != in[0] || out[1] != in[1]) return 6;
  }

  unit_set_param_value(satfx::kScene, 0);
  unit_touch_event(0, 0, 512, 512);
  unit_touch_event(0, 2, 512, 512);
  unit_render(in.data(), out.data(), n);
  unit_touch_event(0, 0, 512, 512);
  unit_touch_event(0, 2, 512, 512);
  if (unit_get_param_value(satfx::kScene) != 1) return 7;
  if (unit_get_param_value(satfx::kFxMix) != 0) return 8;

  unit_set_param_value(satfx::kFxMix, 37);
  unit_set_param_value(satfx::kDistDrive, 95);
  if (unit_get_param_value(satfx::kDistDrive) != 95) return 9;
  if (unit_get_param_value(satfx::kFxMix) != 37) return 10;
  unit_teardown();
  std::puts("SDK callbacks: preset changes, double-tap, dry output, and independent DIST: PASS");
  return 0;
}
