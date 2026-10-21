#include "../fx.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

static bool finiteAndBounded(const std::vector<float>& samples) {
  for (float x : samples) {
    if (!std::isfinite(x) || x < -1.00001f || x > 1.00001f) return false;
  }
  return true;
}

static double energy(const std::vector<float>& samples, unsigned firstFrame = 0) {
  double sum = 0.;
  for (unsigned i = firstFrame * 2; i < samples.size(); ++i) {
    sum += static_cast<double>(samples[i]) * samples[i];
  }
  return sum;
}

static bool smokeTest() {
  satfx::Fx fx; fx.init(48000.f);
  const unsigned n=48000;
  std::vector<float> in(n*2), out(n*2);
  for(unsigned i=0;i<n;i++) { float x=0.7f*std::sin(2.f*3.14159265f*220.f*i/48000.f); in[2*i]=x; in[2*i+1]=0.8f*x; }
  fx.setParam(satfx::kSatDrive, 90);
  fx.setParam(satfx::kSatType, satfx::kTape);
  fx.process(in.data(),out.data(),512);
  fx.setParam(satfx::kSatType, satfx::kTransistor);
  fx.process(in.data(),out.data(),256);
  fx.setParam(satfx::kSatType, satfx::kTube);
  fx.setParam(satfx::kDistDrive, 95);
  fx.setParam(satfx::kDistTone, 0);
  fx.process(in.data(),out.data(),n);
  fx.setParam(satfx::kDistTone,100);
  fx.setParam(satfx::kCrushRate,100);
  fx.setSceneBits(4);
  fx.process(in.data(),out.data(),n);
  if (!finiteAndBounded(out)) return false;
  fx.reset();
  fx.setParam(satfx::kCrushRate,100);
  fx.process(in.data(),out.data(),n);
  return finiteAndBounded(out);
}

static bool stereoTest() {
  const unsigned n = 48000;
  std::vector<float> in(n * 2), dry(n * 2), crushed(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = 0.2f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
    in[2 * i + 1] = -in[2 * i];
  }
  satfx::Fx baseline;
  baseline.init(48000.f);
  baseline.setParam(satfx::kSatDrive, 0);
  baseline.process(in.data(), dry.data(), n);
  for (int rate : {0, 1, 100}) {
    satfx::Fx fx;
    fx.init(48000.f);
    fx.setParam(satfx::kSatDrive, 0);
    fx.setSceneBits(4);
    fx.setParam(satfx::kCrushRate, rate);
    fx.process(in.data(), crushed.data(), n);
    if (!finiteAndBounded(crushed) || energy(crushed, n / 2) < 0.5 * energy(dry, n / 2)) {
      return false;
    }
  }
  return true;
}

static bool crusherFadeTest() {
  satfx::Fx dry, crushed;
  dry.init(48000.f);
  crushed.init(48000.f);
  dry.setParam(satfx::kSatDrive, 0);
  crushed.setParam(satfx::kSatDrive, 0);
  const float in[] = {0.4f, 0.4f, -0.4f, -0.4f};
  float dryOut[4], crushedOut[4];
  crushed.setParam(satfx::kCrushRate, 100);
  dry.process(in, dryOut, 2);
  crushed.process(in, crushedOut, 2);
  for (unsigned i = 0; i < 4; ++i) {
    if (std::fabs(dryOut[i] - crushedOut[i]) > 0.002f) return false;
  }
  return true;
}

static bool resetTest() {
  satfx::Fx used, fresh;
  used.init(48000.f);
  fresh.init(48000.f);
  for (satfx::Fx* fx : {&used, &fresh}) {
    fx->setParam(satfx::kSatDrive, 0);
    fx->setParam(satfx::kCompAmt, 80);
  }
  const unsigned n = 4096;
  std::vector<float> in(n * 2, 0.2f), out(n * 2), expected(n * 2);
  used.process(in.data(), out.data(), n);
  used.reset();
  fresh.reset();
  used.process(in.data(), out.data(), n);
  fresh.process(in.data(), expected.data(), n);
  for (unsigned i = 0; i < out.size(); ++i) {
    if (!std::isfinite(out[i]) || std::fabs(out[i] - expected[i]) > 1e-6f) return false;
  }
  const float invalid[] = {std::numeric_limits<float>::quiet_NaN(), 0.2f};
  float invalidOut[2];
  used.process(invalid, invalidOut, 1);
  if (invalidOut[0] != 0.f || invalidOut[1] != 0.f) return false;
  used.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out) > 0.001;
}

static bool distortionBassTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 100);
  fx.setParam(satfx::kDistTone, 100);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] =
        0.01f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double rms = std::sqrt(energy(out, n / 2) / n);
  return finiteAndBounded(out) && rms > 0.04;
}

static bool longDitherTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setSceneBits(2);
  const unsigned n = 4096;
  std::vector<float> in(n * 2, 0.f), out(n * 2);
  // Two quantizer calls per frame: cross the old precision-loss and overflow limits.
  for (unsigned block = 0; block < 1024; ++block) {
    fx.process(in.data(), out.data(), n);
    if (!finiteAndBounded(out) || (block >= 128 && energy(out) < 0.001)) return false;
  }
  return true;
}

static void configureMixTest(satfx::Fx& fx) {
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 80);
  fx.setParam(satfx::kDistDrive, 70);
  fx.setParam(satfx::kCompAmt, 60);
  fx.setSceneCompMix(28);
  fx.setSceneBits(8);
  fx.setParam(satfx::kCrushRate, 40);
}

static bool wetDryMixTest() {
  const unsigned n = 1024;
  std::vector<float> in(n * 2), wet(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = 0.15f + 0.2f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
    in[2 * i + 1] = -0.1f + 0.3f * std::cos(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  for (int mix : {0, 25, 50, 75, 100}) {
    satfx::Fx reference, fx, inplace;
    configureMixTest(reference);
    if (reference.getParam(satfx::kFxMix) != 100) return false;
    reference.process(in.data(), wet.data(), n);
    configureMixTest(fx);
    configureMixTest(inplace);
    fx.setParam(satfx::kFxMix, mix);
    inplace.setParam(satfx::kFxMix, mix);
    fx.process(nullptr, nullptr, 0);
    fx.process(in.data(), out.data(), n);
    std::vector<float> aliased = in;
    inplace.process(aliased.data(), aliased.data(), n);
    if (!finiteAndBounded(out) || out != aliased) return false;
    const float firstMix = mix == 100 ? 1.f : 1.f - 1.f / 240.f;
    const float firstExpected = (1.f - firstMix) * in[0] + firstMix * wet[0];
    if (std::fabs(out[0] - firstExpected) > 1e-6f) return false;
    const float amount = mix * 0.01f;
    for (unsigned i = 256 * 2; i < out.size(); ++i) {
      const float expected = (1.f - amount) * in[i] + amount * wet[i];
      if (std::fabs(out[i] - expected) > 1e-6f) return false;
      if (mix == 0 && out[i] != in[i]) return false;
      if (mix == 100 && out[i] != wet[i]) return false;
    }
    fx.setParam(satfx::kFxMix, 100);
    fx.process(in.data(), out.data(), n);
    reference.process(in.data(), wet.data(), n);
    for (unsigned i = 256 * 2; i < out.size(); ++i) {
      if (std::fabs(out[i] - wet[i]) > 1e-6f) return false;
    }
  }
  return true;
}

static bool wetDryResetTest() {
  satfx::Fx fx;
  configureMixTest(fx);
  fx.setParam(satfx::kFxMix, -10);
  if (fx.getParam(satfx::kFxMix) != 0) return false;
  fx.setSceneCompMix(80);
  fx.reset();
  const float in[] = {0.001f, -0.3f};
  float out[2];
  fx.process(in, out, 1);
  if (out[0] != in[0] || out[1] != in[1]) return false;
  const float invalid[] = {std::numeric_limits<float>::quiet_NaN(), 0.2f};
  fx.process(invalid, out, 1);
  if (out[0] != 0.f || out[1] != 0.f) return false;
  fx.process(in, out, 1);
  if (out[0] != in[0] || out[1] != in[1]) return false;
  fx.setParam(satfx::kFxMix, 150);
  return fx.getParam(satfx::kFxMix) == 100;
}

int main() {
  const struct {
    const char* name;
    bool (*run)();
  } tests[] = {
    {"DSP transition/filter/crusher smoke", smokeTest},
    {"Crusher stereo preservation", stereoTest},
    {"Crusher mid crossfade", crusherFadeTest},
    {"Reset state and NaN recovery", resetTest},
    {"Distortion 220 Hz response", distortionBassTest},
    {"Long-running dither", longDitherTest},
    {"Overall wet/dry endpoints, blend, smoothing, and in-place processing", wetDryMixTest},
    {"Wet/dry limits and reset recovery", wetDryResetTest},
  };
  bool passed = true;
  for (const auto& test : tests) {
    const bool result = test.run();
    std::printf("%s: %s\n", test.name, result ? "PASS" : "FAIL");
    passed = result && passed;
  }
  return passed ? 0 : 1;
}
