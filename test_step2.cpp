#include "fx.h"
#include <cmath>
#include <cstdio>
#include <vector>

int main() {
  satfx::Fx fx;
  fx.init(48000.f);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    float x = 0.7f * std::sin(2.f * 3.14159265f * 220.f * i / 48000.f);
    in[2 * i] = x;
    in[2 * i + 1] = 0.8f * x;
  }
  fx.setParam(satfx::kSatDrive, 90);
  fx.setParam(satfx::kSatType, satfx::kTape);
  fx.process(in.data(), out.data(), 512);
  fx.setParam(satfx::kSatType, satfx::kTransistor);
  fx.process(in.data(), out.data(), 256);
  fx.setParam(satfx::kSatType, satfx::kTube);
  fx.setParam(satfx::kDistDrive, 95);
  fx.setParam(satfx::kDistTone, 0);
  fx.process(in.data(), out.data(), n);
  fx.setParam(satfx::kDistTone, 100);
  fx.setParam(satfx::kCrushRate, 100);
  fx.setSceneBits(4);
  fx.process(in.data(), out.data(), n);
  for (float x : out) {
    if (!std::isfinite(x) || x < -1.00001f || x > 1.00001f) return 2;
  }
  fx.reset();
  fx.setParam(satfx::kCrushRate, 100);
  fx.process(in.data(), out.data(), n);
  for (float x : out) {
    if (!std::isfinite(x)) return 3;
  }
  std::puts("DSP transition/filter/crusher smoke test: PASS");
  return 0;
}
