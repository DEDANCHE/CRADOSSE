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
  for (unsigned block = 0; block < 1024; ++block) {
    fx.process(in.data(), out.data(), n);
    if (!finiteAndBounded(out) || (block >= 128 && energy(out) < 0.001)) return false;
  }
  return true;
}

static bool softClipMonotonicityTest() {
  // Test no foldover: output must be monotonically non-decreasing and bounded to [-1.0, 1.0]
  float prev = -2.f;
  for (int step = -3000; step <= 3000; ++step) {
    const float x = step * 0.001f;
    const float y = satfx::softClip(x);
    if (!std::isfinite(y) || y < -1.00001f || y > 1.00001f) return false;
    if (y < prev - 1e-6f) return false;  // Must not fold over!
    prev = y;
  }
  return true;
}

static bool tempoSyncTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTempo(120.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kCrushRate, 50);
  fx.setSceneBits(16);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.5f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out, n / 2) > 0.01;
}

static bool monoPreservationTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kCrushRate, 80);
  fx.setSceneBits(8);
  const unsigned n = 4096;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    const float s = 0.3f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
    in[2 * i] = s;
    in[2 * i + 1] = s;
  }
  fx.process(in.data(), out.data(), n);
  if (!finiteAndBounded(out)) return false;
  double sideEnergy = 0.;
  for (unsigned i = n / 2; i < n; ++i) {
    const float side = 0.5f * (out[2 * i] - out[2 * i + 1]);
    sideEnergy += static_cast<double>(side * side);
  }
  return sideEnergy < 1e-4;
}

static bool subBass30HzTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.5f * std::sin(2.f * satfx::kPi * 30.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double inE = energy(in, n / 2);
  const double outE = energy(out, n / 2);
  // 5 Hz DC blocker should preserve at least 95% of 30 Hz energy
  return finiteAndBounded(out) && (outE / inE) > 0.95;
}

static bool dynamicGateCleanTailTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  // Quiet signal (-46 dBFS)
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.005f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double outE = energy(out, n / 2);
  return finiteAndBounded(out) && outE > 1e-5;
}

static bool touch2DMorphTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTouchActive(true, 0.8f, 0.9f);
  const unsigned n = 4096;
  std::vector<float> in(n * 2, 0.3f), out(n * 2);
  fx.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out) > 0.01;
}

static bool distortionFbStabilityTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 100);
  fx.setParam(satfx::kDistTone, 50);
  const unsigned n = 48000;
  std::vector<float> impulse(n * 2, 0.f), out1(n * 2), silence(n * 2, 0.f), out2(n * 2);
  impulse[0] = impulse[1] = 0.8f;
  fx.process(impulse.data(), out1.data(), 4800);
  fx.process(silence.data(), out2.data(), n);
  float lateMax = 0.f;
  for (unsigned i = n; i < n * 2; ++i) {
    float a = std::fabs(out2[i]);
    if (a > lateMax) lateMax = a;
  }
  return lateMax < 1e-4f;
}

static bool gateCleanSidechainTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 90);
  fx.setParam(satfx::kDistDrive, 90);
  const unsigned n = 48000;
  std::vector<float> audio(4800 * 2, 0.5f), silence(n * 2, 0.f), out(n * 2);
  fx.process(audio.data(), out.data(), 4800);
  fx.process(silence.data(), out.data(), n);
  return fx.getGateEnv() < 0.001f;
}

static bool exciterHpSubBassTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  const unsigned n = 4800;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.5f * std::sin(2.f * satfx::kPi * 50.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out, n / 2) > 0.01;
}

static bool touchReleaseAntiPopTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTouchActive(true, 0.8f, 1.0f);
  const unsigned n = 4800;
  std::vector<float> in(n * 2, 0.3f), out(n * 2);
  fx.process(in.data(), out.data(), n);
  fx.setTouchActive(false, 0.8f, 1.0f);
  fx.process(in.data(), out.data(), n);
  float maxDelta = 0.f;
  for (unsigned i = 1; i < 64; ++i) {
    float d = std::fabs(out[2 * i] - out[2 * (i - 1)]);
    if (d > maxDelta) maxDelta = d;
  }
  return maxDelta < 0.01f;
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
    {"Soft clip monotonicity (no foldover)", softClipMonotonicityTest},
    {"Tempo sync audible sample rate", tempoSyncTest},
    {"Mono input preservation", monoPreservationTest},
    {"Sub-bass 30 Hz DC block transparency", subBass30HzTest},
    {"Dynamic gate clean tail response", dynamicGateCleanTailTest},
    {"2D touch XY morph", touch2DMorphTest},
    {"Distortion feedback stability on silence", distortionFbStabilityTest},
    {"Noise gate clean sidechain shut", gateCleanSidechainTest},
    {"Exciter HP sub-bass preservation", exciterHpSubBassTest},
    {"Touch 2D release anti-pop smoothness", touchReleaseAntiPopTest},
  };
  bool passed = true;
  for (const auto& test : tests) {
    const bool result = test.run();
    std::printf("%s: %s\n", test.name, result ? "PASS" : "FAIL");
    passed = result && passed;
  }
  return passed ? 0 : 1;
}
