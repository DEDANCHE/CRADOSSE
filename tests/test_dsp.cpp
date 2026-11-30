#include "../fx.h"
#include <cmath>
#include <algorithm>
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
  satfx::Fx fx;
  fx.init(48000.f);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; i++) {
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
  if (!finiteAndBounded(out)) return false;
  fx.reset();
  fx.setParam(satfx::kCrushRate, 100);
  fx.process(in.data(), out.data(), n);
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
  baseline.setParam(satfx::kCompAmt, 0);
  baseline.process(in.data(), dry.data(), n);
  for (int rate : {0, 1, 100}) {
    satfx::Fx fx;
    fx.init(48000.f);
    fx.setParam(satfx::kSatDrive, 0);
    fx.setParam(satfx::kCompAmt, 0);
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
  dry.setParam(satfx::kCompAmt, 0);
  crushed.setParam(satfx::kSatDrive, 0);
  crushed.setParam(satfx::kCompAmt, 0);
  const float in[] = {0.4f, 0.4f, -0.4f, -0.4f};
  float dryOut[4], crushedOut[4];
  crushed.setParam(satfx::kCrushRate, 100);
  dry.process(in, dryOut, 2);
  crushed.process(in, crushedOut, 2);
  for (unsigned i = 0; i < 4; ++i) {
    if (std::fabs(dryOut[i] - crushedOut[i]) > 0.005f) return false;
  }
  return true;
}

static bool resetTest() {
  satfx::Fx used, fresh;
  used.init(48000.f);
  fresh.init(48000.f);
  for (satfx::Fx* fx : {&used, &fresh}) {
    fx->setParam(satfx::kSatDrive, 45);
    fx->setParam(satfx::kDistDrive, 30);
    fx->setParam(satfx::kCompAmt, 80);
  }
  const unsigned n = 4096;
  std::vector<float> in(n * 2), out(n * 2), expected(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    const float s = 0.25f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
    in[2 * i] = s;
    in[2 * i + 1] = 0.8f * s;
  }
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

static bool infRecoveryTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  const float infIn[] = {std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
  float infOut[2] = {1.f, 1.f};
  fx.process(infIn, infOut, 1);
  if (infOut[0] != 0.f || infOut[1] != 0.f) return false;
  const unsigned n = 2048;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.3f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out) > 0.01;
}

static bool cleanBypassUnityGainTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.setSceneBits(16);
  const unsigned n = 48000;
  std::vector<float> in(n * 2), out(n * 2);
  // Small signal (-20 dBFS): must pass at unity gain (no +3.52 dB boost!)
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.1f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double ratio = energy(out, n / 2) / energy(in, n / 2);
  return finiteAndBounded(out) && ratio > 0.98 && ratio < 1.02;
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
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);  // RATE=0 must still apply bit depth reduction!
  fx.setSceneBits(2);
  const unsigned n = 4096;
  // Quiet tone above gate threshold (-34 dBFS) so gate stays open while testing 2-bit TPDF dither
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    const float s = 0.02f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
    in[2 * i] = s;
    in[2 * i + 1] = s;
  }
  for (unsigned block = 0; block < 256; ++block) {
    fx.process(in.data(), out.data(), n);
    if (!finiteAndBounded(out) || (block >= 16 && energy(out) < 0.01)) return false;
  }
  return true;
}

static bool crusherBitDepthAtZeroRateTest() {
  satfx::Fx dry, bits4;
  dry.init(48000.f);
  bits4.init(48000.f);
  for (satfx::Fx* fx : {&dry, &bits4}) {
    fx->setParam(satfx::kSatDrive, 0);
    fx->setParam(satfx::kDistDrive, 0);
    fx->setParam(satfx::kCompAmt, 0);
    fx->setParam(satfx::kCrushRate, 0);
  }
  bits4.setSceneBits(4);
  const unsigned n = 12000;
  std::vector<float> in(n * 2), outDry(n * 2), outBits(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.35f * std::sin(2.f * satfx::kPi * 330.f * i / 48000.f);
  }
  dry.process(in.data(), outDry.data(), n);
  bits4.process(in.data(), outBits.data(), n);
  double diffE = 0.;
  for (unsigned i = n; i < n * 2; ++i) {
    const double d = static_cast<double>(outBits[i]) - static_cast<double>(outDry[i]);
    diffE += d * d;
  }
  return finiteAndBounded(outBits) && diffE > 1.0;
}

static bool crusherSilenceGateTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  // CRUSH4-like heavy 4-bit preset
  fx.setParam(satfx::kSatDrive, 68);
  fx.setParam(satfx::kDistDrive, 44);
  fx.setParam(satfx::kCrushRate, 76);
  fx.setSceneBits(4);
  const unsigned n = 48000;
  std::vector<float> audio(4800 * 2), silence(n * 2, 0.f), out(n * 2);
  for (unsigned i = 0; i < 4800; ++i) {
    audio[2 * i] = audio[2 * i + 1] = 0.5f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(audio.data(), out.data(), 4800);
  fx.process(silence.data(), out.data(), n);
  float lateMax = 0.f;
  // Check the final 250 ms after the 60 ms detector + 40 ms gate release + 5 Hz DC tail settle
  for (unsigned i = (n * 3) / 2; i < n * 2; ++i) {
    const float a = std::fabs(out[i]);
    if (a > lateMax) lateMax = a;
  }
  return finiteAndBounded(out) && fx.getGateEnv() < 0.001f && lateMax < 1e-5f;
}

static bool softClipMonotonicityTest() {
  // Unity slope at 0, monotonically non-decreasing, bounded strictly to [-1.0, 1.0]
  if (std::fabs(satfx::softClip(0.01f) - 0.01f) > 1e-5f) return false;
  float prev = -2.f;
  for (int step = -3000; step <= 3000; ++step) {
    const float x = step * 0.001f;
    const float y = satfx::softClip(x);
    if (!std::isfinite(y) || y < -1.00001f || y > 1.00001f) return false;
    if (y < prev - 1e-6f) return false;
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
    in[2 * i] = in[2 * i + 1] = 0.25f * std::sin(2.f * satfx::kPi * 30.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double ratio = energy(out, n / 2) / energy(in, n / 2);
  // 5 Hz DC blocker should preserve >95% and not boost 30 Hz energy
  return finiteAndBounded(out) && ratio > 0.95 && ratio < 1.02;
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
  satfx::Fx offFx, onFx;
  offFx.init(48000.f);
  onFx.init(48000.f);
  onFx.setTouchActive(true, 0.8f, 0.9f);
  const unsigned n = 4096;
  std::vector<float> in(n * 2), outOff(n * 2), outOn(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.3f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  offFx.process(in.data(), outOff.data(), n);
  onFx.process(in.data(), outOn.data(), n);
  return finiteAndBounded(outOn) && energy(outOn, n / 2) > energy(outOff, n / 2);
}

static bool distortionFbStabilityTest() {
  for (int tone : {0, 50, 100}) {
    satfx::Fx fx;
    fx.init(48000.f);
    fx.setParam(satfx::kSatDrive, 0);
    fx.setParam(satfx::kDistDrive, 100);
    fx.setParam(satfx::kDistTone, tone);
    const unsigned n = 48000;
    std::vector<float> impulse(4800 * 2, 0.f), out1(4800 * 2), silence(n * 2, 0.f), out2(n * 2);
    impulse[0] = impulse[1] = 0.8f;
    fx.process(impulse.data(), out1.data(), 4800);
    fx.process(silence.data(), out2.data(), n);
    float lateMax = 0.f;
    for (unsigned i = n; i < n * 2; ++i) {
      float a = std::fabs(out2[i]);
      if (a > lateMax) lateMax = a;
    }
    if (!finiteAndBounded(out2) || lateMax >= 1e-4f) return false;
  }
  return true;
}

static bool gateCleanSidechainTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 90);
  fx.setParam(satfx::kDistDrive, 90);
  const unsigned n = 48000;
  std::vector<float> audio(4800 * 2), silence(n * 2, 0.f), out(n * 2);
  for (unsigned i = 0; i < 4800; ++i) {
    audio[2 * i] = audio[2 * i + 1] = 0.5f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(audio.data(), out.data(), 4800);
  fx.process(silence.data(), out.data(), n);
  return fx.getGateEnv() < 0.001f;
}

static bool exciterHpSubBassTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  // Actually enable saturation so the 3.2 kHz HP exciter runs!
  fx.setParam(satfx::kSatDrive, 60);
  fx.setParam(satfx::kSatType, satfx::kTube);
  fx.setParam(satfx::kCompAmt, 0);
  const unsigned n = 9600;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.4f * std::sin(2.f * satfx::kPi * 50.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  return finiteAndBounded(out) && energy(out, n / 2) > 0.1 * energy(in, n / 2);
}

static bool touchReleaseAntiPopTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTouchActive(true, 0.8f, 1.0f);
  const unsigned n = 4800;
  std::vector<float> in1(n * 2), in2(n * 2), out1(n * 2), out2(n * 2);
  // Continuous 440 Hz AC sine wave across release boundary (not decayed DC!)
  for (unsigned i = 0; i < n; ++i) {
    const float s1 = 0.35f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
    const float s2 = 0.35f * std::sin(2.f * satfx::kPi * 440.f * (n + i) / 48000.f);
    in1[2 * i] = in1[2 * i + 1] = s1;
    in2[2 * i] = in2[2 * i + 1] = s2;
  }
  fx.process(in1.data(), out1.data(), n);
  fx.setTouchActive(false, 0.8f, 1.0f);
  fx.process(in2.data(), out2.data(), n);
  const float boundaryStep = std::fabs(out2[0] - out1[2 * (n - 1)]);
  return finiteAndBounded(out2) && boundaryStep < 0.05f;
}

static bool resetPreservesTempoTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTempo(128.f);
  fx.reset();
  return std::fabs(fx.getTempo() - 128.f) < 1e-4f;
}

static bool agcBypassNoPopTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 85);
  fx.setParam(satfx::kDistDrive, 85);
  const unsigned n = 24000;
  std::vector<float> in1(n * 2), in2(256 * 2), out1(n * 2), out2(256 * 2);
  for (unsigned i = 0; i < n; ++i) {
    in1[2 * i] = in1[2 * i + 1] = 0.3f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
  }
  for (unsigned i = 0; i < 256; ++i) {
    in2[2 * i] = in2[2 * i + 1] = 0.3f * std::sin(2.f * satfx::kPi * 220.f * (n + i) / 48000.f);
  }
  fx.process(in1.data(), out1.data(), n);
  satfx::Fx reference = fx;
  std::vector<float> ref(512);
  reference.process(in2.data(), ref.data(), 256);
  // Turn off all stages: AGC must smoothly return to 1.0 without an instantaneous step pop
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.process(in2.data(), out2.data(), 256);
  // Compare against uninterrupted nonlinear waveform, not its natural slope.
  const float boundaryStep = std::fabs(out2[0] - ref[0]);
  return finiteAndBounded(out2) && boundaryStep < 0.06f;
}

static bool wowBlockSizeInvarianceTest() {
  satfx::Fx fx1, fx17, fx64, fx4096;
  for (satfx::Fx* fx : {&fx1, &fx17, &fx64, &fx4096}) {
    fx->init(48000.f);
    fx->setParam(satfx::kSatType, satfx::kTape);
    fx->setParam(satfx::kSatDrive, 60);
    fx->setParam(satfx::kDistDrive, 45);
    fx->setParam(satfx::kCompAmt, 55);
    fx->setParam(satfx::kCrushRate, 35);
    fx->setSceneBits(12);
  }
  const unsigned total = 12000;
  std::vector<float> in(total * 2), out1(total * 2), out17(total * 2), out64(total * 2), out4096(total * 2);
  for (unsigned i = 0; i < total; ++i) {
    const float s = 0.4f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
    in[2 * i] = s;
    in[2 * i + 1] = 0.7f * s;
  }
  for (unsigned off = 0; off < total; ++off) {
    fx1.process(in.data() + off * 2, out1.data() + off * 2, 1);
  }
  for (unsigned off = 0; off < total; off += 17) {
    const unsigned chunk = (off + 17 <= total) ? 17 : (total - off);
    fx17.process(in.data() + off * 2, out17.data() + off * 2, chunk);
  }
  for (unsigned off = 0; off < total; off += 64) {
    const unsigned chunk = (off + 64 <= total) ? 64 : (total - off);
    fx64.process(in.data() + off * 2, out64.data() + off * 2, chunk);
  }
  for (unsigned off = 0; off < total; off += 4096) {
    const unsigned chunk = (off + 4096 <= total) ? 4096 : (total - off);
    fx4096.process(in.data() + off * 2, out4096.data() + off * 2, chunk);
  }
  for (unsigned i = 0; i < total * 2; ++i) {
    if (std::fabs(out1[i] - out64[i]) > 1e-6f) return false;
    if (std::fabs(out17[i] - out64[i]) > 1e-6f) return false;
    if (std::fabs(out4096[i] - out64[i]) > 1e-6f) return false;
  }
  return finiteAndBounded(out64);
}

static bool transistorLowDriveBoundedTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatType, satfx::kTransistor);
  fx.setParam(satfx::kSatDrive, 5);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  const unsigned n = 12000;
  std::vector<float> in(n * 2), out(n * 2);
  for (unsigned i = 0; i < n; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.8f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), n);
  const double ratio = energy(out, n / 2) / energy(in, n / 2);
  // At 5% transistor drive, output energy must not blow up past input energy
  return finiteAndBounded(out) && ratio > 0.4 && ratio < 1.15;
}

static bool nanRecoveryPreservesHeldTouchTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setTouchActive(true, 0.75f, 0.85f);
  const float bad[] = {std::numeric_limits<float>::quiet_NaN(), 0.f};
  float badOut[2] = {1.f, 1.f};
  fx.process(bad, badOut, 1);
  // Held finger state must survive mid-stream NaN recovery
  return badOut[0] == 0.f && badOut[1] == 0.f && fx.isTouchActive();
}

static bool agcRelaxesOnSilenceTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 95);
  fx.setParam(satfx::kDistDrive, 95);
  fx.setParam(satfx::kCompAmt, 0);
  const unsigned n = 48000;
  std::vector<float> loud(n * 2), silence(n * 2, 0.f), probe(256 * 2), out(n * 2), probeOut1(256 * 2), probeOut2(256 * 2);
  for (unsigned i = 0; i < n; ++i) {
    loud[2 * i] = loud[2 * i + 1] = 0.9f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
  }
  for (unsigned i = 0; i < 256; ++i) {
    probe[2 * i] = probe[2 * i + 1] = 0.1f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(loud.data(), out.data(), n);
  // 2 seconds of true silence: AGC should relax back to ~unity
  fx.process(silence.data(), out.data(), n);
  fx.process(silence.data(), out.data(), n);
  fx.process(probe.data(), probeOut1.data(), 256);

  satfx::Fx fresh;
  fresh.init(48000.f);
  fresh.setParam(satfx::kSatDrive, 95);
  fresh.setParam(satfx::kDistDrive, 95);
  fresh.setParam(satfx::kCompAmt, 0);
  fresh.process(silence.data(), out.data(), 4800);
  fresh.process(probe.data(), probeOut2.data(), 256);
  const double e1 = energy(probeOut1, 64);
  const double e2 = energy(probeOut2, 64);
  return finiteAndBounded(probeOut1) && e2 > 1e-6 && (e1 / e2) > 0.7 && (e1 / e2) < 1.3;
}

static bool exactBypassTest() {
  satfx::Fx fx; fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0); fx.setParam(satfx::kCompAmt, 0);
  float in[] = {1.f, -1.f, 0.9f, -0.7f, 0.5f, 0.2f};
  float out[6] = {};
  fx.process(in, out, 3);
  return std::memcmp(in, out, sizeof(in)) == 0;
}
static bool rapidBitsTest() {
  satfx::Fx fx; fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0); fx.setParam(satfx::kCompAmt, 0);
  std::vector<float> in(128), out(128);
  for (unsigned b=0; b<1000; ++b) {
    fx.setSceneBits(2 + b % 15);
    fx.setParam(satfx::kCrushRate, b % 101);
    for (unsigned i=0;i<64;++i) in[2*i]=in[2*i+1]=0.4f*std::sin(0.03f*(b*64+i));
    fx.process(in.data(),out.data(),64);
    if (!finiteAndBounded(out)) return false;
    for(unsigned i=0;i<64;++i) if(out[2*i]!=out[2*i+1]) return false;
  }
  return true;
}
static bool decimatorAliasTest() {
  satfx::Decimator2x fir;
  double oldRe=0, oldIm=0, newRe=0, newIm=0;
  float prev=0;
  for (int i=0;i<8192;++i) {
    const float x=0.9f*std::sin(2.f*satfx::kPi*10000.f*i/48000.f);
    const float m=satfx::fast_tanh(5.f*(x+prev)*0.5f);
    const float e=satfx::fast_tanh(5.f*x);
    const float y=fir.process(m,e); prev=x;
    if(i<512) continue;
    const double phase=2.0*3.141592653589793*18000.0*i/48000.0;
    oldRe+=0.5*(m+e)*std::cos(phase); oldIm+=0.5*(m+e)*std::sin(phase);
    newRe+=y*std::cos(phase); newIm+=y*std::sin(phase);
  }
  const double ratio=(newRe*newRe+newIm*newIm)/(oldRe*oldRe+oldIm*oldIm);
  std::printf("Decimator alias power ratio: %.4f (%.2f dB)\n",ratio,10*std::log10(ratio));
  return ratio<0.8;
}
static bool delayAlignmentTest() {
  satfx::Delay2 delay;
  if (delay.process(1.f)!=0.f || delay.process(0.f)!=0.f || delay.process(0.f)!=1.f) return false;
  delay.reset();
  return delay.process(0.f)==0.f;
}
static bool extremeFiniteRecoveryTest() {
  satfx::Fx fx; fx.init(48000.f);
  float in[]={std::numeric_limits<float>::max(), 0.f, 0.f, 0.f};
  float out[4]={}; fx.process(in,out,2);
  for(float x:out) if(!std::isfinite(x) || x!=0.f) return false;
  return true;
}
static bool vintageRateTest() {
  const int rates[] = {32,44,58,52};
  const float expected[] = {40000.f,48000.f,26040.f,30000.f};
  for (int i=0;i<4;++i) {
    satfx::Fx fx; fx.init(48000.f);
    fx.setParam(satfx::kScene,8+i); fx.setParam(satfx::kCrushRate,rates[i]);
    fx.setTempo(120.f);
    float in[2]={},out[2]={}; fx.process(in,out,1);
    if (std::fabs(fx.crusherTargetHz()-expected[i])>1.f) return false;
    fx.setParam(satfx::kCrushRate,100); fx.process(in,out,1);
    if (!(fx.crusherTargetHz()<expected[i])) return false;
  }
  return true;
}
static bool vintageTransitionTest() {
  satfx::Fx fx; fx.init(48000.f); fx.setSceneBits(12);
  for(int i=0;i<20000;++i) {
    if(i%31==0) { fx.setParam(satfx::kScene, (i/31)%20); fx.setParam(satfx::kCrushRate,i%101); }
    float x=.4f*std::sin(i*.31f), in[2]={x,x},out[2]={}; fx.process(in,out,1);
    if(!std::isfinite(out[0]) || out[0]!=out[1] || std::fabs(out[0])>1.f) return false;
  }
  return true;
}
static bool presetRateMatrixTest() {
  for (float fs : {44100.f, 48000.f, 96000.f}) {
    satfx::Fx fx; fx.init(fs);
    for (int scene=0; scene<20; ++scene) {
      const int32_t vals[7]={80,scene%3,65,50,70,60,40};
      fx.applyPreset(scene, vals, 4+scene%13);
      std::vector<float> in(8192), out(8192);
      for (unsigned i=0;i<4096;++i) {
        in[2*i]=.6f*std::sin(2.f*satfx::kPi*997.f*i/fs);
        in[2*i+1]=.4f*std::sin(2.f*satfx::kPi*13001.f*i/fs);
      }
      fx.process(in.data(),out.data(),4096);
      if (!finiteAndBounded(out) || energy(out,2048)<.001) return false;
    }
  }
  return true;
}
static bool longSilenceBypassTest() {
  satfx::Fx fx; fx.init(48000.f);
  fx.setParam(satfx::kSatDrive,90);
  float in[2]={.5f,-.5f}, out[2]; fx.process(in,out,1);
  fx.setParam(satfx::kSatDrive,0); fx.setParam(satfx::kCompAmt,0);
  in[0]=in[1]=0.f;
  for(unsigned i=0;i<480000;++i) { fx.process(in,out,1); if(!std::isfinite(out[0]) || !std::isfinite(out[1])) return false; }
  in[0]=.9f; in[1]=-.7f; fx.process(in,out,1);
  return out[0]==in[0] && out[1]==in[1];
}
// Measure peak and energy-centroid latency; nonlinear tails are not a fixed delay.
static bool impulseMatrixTest() {
  constexpr unsigned N=4096;
  for(float fs : {44100.f,48000.f,96000.f}) for(int type=0;type<3;++type) for(int drive : {0,30,90}) {
    satfx::Fx fx; fx.init(fs); fx.setParam(satfx::kSatType,type);
    fx.setParam(satfx::kSatDrive,drive); fx.setParam(satfx::kCompAmt,0);
    std::vector<float> in(2*N),out(2*N);
    for(int b=0;b<32;++b) fx.process(in.data(),out.data(),N);
    in[0]=.5f; in[1]=-.25f; fx.process(in.data(),out.data(),N);
    if(!finiteAndBounded(out)) return false;
    double e=0,weighted=0; unsigned peak=0;
    for(unsigned i=0;i<N;++i){double v=out[2*i]; e+=v*v; weighted+=i*v*v; if(std::fabs(v)>std::fabs(out[2*peak]))peak=i;}
    if(e<=0 || (drive==0 && (peak!=0 || weighted!=0 || out[0]!=in[0] || out[1]!=in[1])))return false;
    std::printf("  impulse %.0f type %d drive %d peak %u centroid %.6f\n",fs,type,drive,peak,weighted/e);
  }
  return true;
}
// In-place rendering must match disjoint buffers during stereo BITS transitions.
static bool stereoInPlaceBitsTest() {
  satfx::Fx a,b; a.init(48000.f); b.init(48000.f);
  for(unsigned k=0;k<1000;++k){
    for(auto* f : {&a,&b}) {f->setSceneBits(2+k%15); f->setParam(satfx::kCrushRate,k%101);}
    float in[128],out[128],alias[128];
    for(unsigned i=0;i<64;++i){in[2*i]=.6f*std::sin(.037f*(k*64+i));in[2*i+1]=.3f*std::cos(.071f*(k*64+i));}
    std::memcpy(alias,in,sizeof in); a.process(in,out,64); b.process(alias,alias,64);
    if(std::memcmp(out,alias,sizeof out)!=0)return false;
    for(float v:out)if(!std::isfinite(v)||std::fabs(v)>1.00001f)return false;
  }
  return true;
}
// Coherent 64x reference: retain only harmonics below base-rate Nyquist.
// Compare folded third harmonic at 18 kHz for a 10 kHz input.
static bool oversampledReferenceTest() {
  constexpr int N=4800, OS=64;
  const double pi=std::acos(-1.0);
  for(float drive : {1.f, 3.f, 5.f, 10.f}) {
    double refRe=0,refIm=0, rawRe=0,rawIm=0, firRe=0,firIm=0;
    for(int i=0;i<N*OS;++i) {
      double t=double(i)/OS, phase=2*pi*18000*t/48000;
      float y=satfx::fast_tanh(drive*.9f*std::sin(2*pi*10000*t/48000));
      refRe+=y*std::cos(phase); refIm+=y*std::sin(phase);
    }
    satfx::Decimator2x fir;
    for(int i=-64;i<N;++i) {
      float x=.9f*std::sin(2*pi*10000*i/48000), prev=.9f*std::sin(2*pi*10000*(i-1)/48000);
      float raw=satfx::fast_tanh(drive*x), y=fir.process(satfx::fast_tanh(drive*(x+prev)*.5f),raw);
      if(i<0)continue;
      double phase=2*pi*18000*i/48000;
      rawRe+=raw*std::cos(phase); rawIm+=raw*std::sin(phase);
      firRe+=y*std::cos(phase); firIm+=y*std::sin(phase);
    }
    double ref=2*std::hypot(refRe,refIm)/(N*OS), raw=2*std::hypot(rawRe,rawIm)/N, filtered=2*std::hypot(firRe,firIm)/N;
    std::printf("  alias drive %.1f reference %.9f raw %.9f FIR %.9f reduction %.2f dB\n",drive,ref,raw,filtered,20*std::log10(filtered/raw));
    if(ref>1e-6 || !std::isfinite(filtered) || filtered>=raw*.95) return false;
  }
  return true;
}
// Measure gate envelope under held touch, across rates.
static bool heldTouchDynamicsTest() {
  for(float fs : {44100.f,48000.f,96000.f}) {
    satfx::Fx fx; fx.init(fs); fx.setParam(satfx::kSatDrive,80);
    fx.setParam(satfx::kCompAmt,80); fx.setTouchActive(true,.7f,.8f);
    float in[2]={0,0},out[2];
    for(int i=0;i<int(fs*.5f);++i) fx.process(in,out,1);
    int attack=-1, release=-1;
    for(int i=0;i<int(fs*.5f);++i) {
      in[0]=in[1]=.6f*std::sin(2.f*satfx::kPi*440.f*i/fs);
      fx.process(in,out,1);
      if(attack<0 && fx.getGateEnv()>=.9f) attack=i;
    }
    in[0]=in[1]=0;
    for(int i=0;i<int(fs*2);++i) {
      fx.process(in,out,1);
      if(release<0 && fx.getGateEnv()<=.1f) release=i;
      if(!std::isfinite(out[0]) || !std::isfinite(out[1])) return false;
    }
    std::printf("  gate %.0f Hz attack %.2f ms release %.2f ms\n",fs,1000*attack/fs,1000*release/fs);
    if(attack<0 || attack>fs*.05f || release<0 || release>fs*.8f || fx.getGateEnv()>.001f) return false;
  }
  return true;
}
// Constant-input transitions: measure peak jump including dither and smoothing.
static bool quantTransitionMetricTest() {
  satfx::Fx fx; fx.init(48000.f); fx.setTouchActive(true,.5f,.5f);
  fx.setParam(satfx::kSatDrive,0); fx.setParam(satfx::kDistDrive,0);
  fx.setParam(satfx::kCompAmt,0); fx.setParam(satfx::kCrushRate,70);
  float in[2]={.37f,.19f},out[2]={},prev[2]={}; float peak=0;
  for(int i=0;i<96000;++i) {
    if(i%997==0) fx.setSceneBits(4+(i/997)%9);
    fx.process(in,out,1);
    for(int c=0;c<2;++c) {
      if(!std::isfinite(out[c])) return false;
      if(i>4800) peak=std::fmax(peak,std::fabs(out[c]-prev[c]));
      prev[c]=out[c];
    }
  }
  std::printf("  quant transition peak delta %.6f\n",peak);
  return peak<.30f;
}
// Observe each gain independently of the final clipper and parallel mix.
static bool independentGainTest() {
  for (float fs : {44100.f, 48000.f, 96000.f}) {
    satfx::Fx fx; fx.init(fs);
    fx.setParam(satfx::kSatDrive,0); fx.setParam(satfx::kDistDrive,0);
    fx.setParam(satfx::kCrushRate,0); fx.setSceneBits(16);
    fx.setParam(satfx::kCompAmt,100); fx.setParam(satfx::kCompMix,100);
    fx.setTouchActive(true,0.f,0.f);
    float in[2], out[2]; float minComp=1.f, minAg=2.f, maxAg=0.f;
    for(int i=0;i<int(fs*2);++i) {
      in[0]=in[1]=.8f*std::sin(2.f*satfx::kPi*1000.f*i/fs);
      fx.process(in,out,1);
      const float c=fx.getCompressorGain(), a=fx.getAgcGain();
      if(!std::isfinite(c)||!std::isfinite(a)||c<0.f||c>1.00001f||a<.2499f||a>2.0001f) return false;
      minComp=std::fmin(minComp,c); minAg=std::fmin(minAg,a); maxAg=std::fmax(maxAg,a);
    }
    in[0]=in[1]=0.f;
    for(int i=0;i<int(fs*3);++i) fx.process(in,out,1);
    std::printf("  gains %.0f Hz comp min %.6f AGC range %.6f..%.6f recovery %.6f/%.6f\n",fs,minComp,minAg,maxAg,fx.getCompressorGain(),fx.getAgcGain());
    if(minComp>.5f || std::fabs(fx.getCompressorGain()-1.f)>.002f || std::fabs(fx.getAgcGain()-1.f)>.002f) return false;
  }
  return true;
}
// Isolated nonlinear kernels: coherent folded third harmonic, not full-chain alias.
static bool multibandAliasTest() {
  constexpr int N=4800, OS=64;
  const double pi=std::acos(-1.0);
  for(int mode=0;mode<3;++mode) for(int hz : {9000,10000,11000}) for(float drive : {3.f,10.f}) {
    auto shape=[=](float x) { return mode==0 ? satfx::fast_tanh(drive*x+.4f) : mode==1 ? satfx::fast_tanh(drive*x) : (x>=0 ? satfx::fast_tanh(drive*x) : .85f*satfx::fast_tanh(2*drive*x)); };
    const int bin=48000-3*hz;
    double rr=0,ri=0, ar=0,ai=0, fr=0,fi=0;
    for(int i=0;i<N*OS;++i){double t=double(i)/OS, p=2*pi*bin*t/48000; float y=shape(.9f*std::sin(2*pi*hz*t/48000));rr+=y*std::cos(p);ri+=y*std::sin(p);}
    satfx::Decimator2x fir;
    for(int i=-64;i<N;++i){float x=.9f*std::sin(2*pi*hz*i/48000), prev=.9f*std::sin(2*pi*hz*(i-1)/48000);float raw=shape(x), y=fir.process(shape(.5f*(x+prev)),raw);if(i<0)continue;double p=2*pi*bin*i/48000;ar+=raw*std::cos(p);ai+=raw*std::sin(p);fr+=y*std::cos(p);fi+=y*std::sin(p);}
    double ref=2*std::hypot(rr,ri)/(N*OS), raw=2*std::hypot(ar,ai)/N, filtered=2*std::hypot(fr,fi)/N;
    std::printf("  multiband mode %d Hz %d drive %.0f ref %.8f raw %.8f FIR %.8f dB %.2f\n",mode,hz,drive,ref,raw,filtered,20*std::log10(filtered/raw));
    if(ref>1e-5 || !std::isfinite(filtered) || filtered>=raw) return false;
  }
  return true;
}
static bool alternatingDynamicsTest() {
  for(float fs : {44100.f,48000.f,96000.f}) {
    satfx::Fx fx; fx.init(fs);
    fx.setParam(satfx::kSatDrive,0); fx.setParam(satfx::kDistDrive,0);
    fx.setParam(satfx::kCrushRate,0); fx.setSceneBits(16);
    fx.setParam(satfx::kCompAmt,100); fx.setParam(satfx::kCompMix,100);
    fx.setTouchActive(true,0.f,0.f);
    float in[2],out[2]; float prevC=1.f,prevA=1.f, maxC=0.f,maxA=0.f;
    int n=int(fs*.5f);
    for(int i=0;i<8*n;++i) {
      float amp=(i/n)%2 ? .8f : .025f;
      in[0]=in[1]=amp*std::sin(2.f*satfx::kPi*1000.f*i/fs);
      fx.process(in,out,1);
      float c=fx.getCompressorGain(),a=fx.getAgcGain();
      if(!std::isfinite(out[0])||!std::isfinite(out[1])||!std::isfinite(c)||!std::isfinite(a)||c<0.f||c>1.00001f||a<.2499f||a>2.0001f) return false;
      maxC=std::fmax(maxC,std::fabs(c-prevC)); maxA=std::fmax(maxA,std::fabs(a-prevA)); prevC=c;prevA=a;
    }
    std::printf("  alternating %.0f Hz max gain step comp %.8f AGC %.8f\n",fs,maxC,maxA);
    if(maxC>.03f||maxA>.01f) return false;
  }
  return true;
}
static bool saturationPlateauTest() {
  for(int i=-10000;i<=10000;++i) {
    float x=i*.001f, z=satfx::clampf(x,-3.f,3.f), z2=z*z;
    float ref=z*(27.f+z2)/(27.f+9.f*z2);
    if(satfx::fast_tanh(x)!=ref) return false;
  }
  return true;
}
static bool dynamicRecoveryTimeTest() {
  for(float fs : {44100.f,48000.f,96000.f}) {
    satfx::Fx fx; fx.init(fs);
    fx.setParam(satfx::kSatDrive,0); fx.setParam(satfx::kDistDrive,0);
    fx.setParam(satfx::kCrushRate,0); fx.setSceneBits(16);
    fx.setParam(satfx::kCompAmt,100); fx.setParam(satfx::kCompMix,100);
    fx.setTouchActive(true,0.f,0.f);
    float in[2],out[2]; int attack=-1,release=-1,ag=-1;
    for(int i=0;i<int(fs*2);++i) {
      in[0]=in[1]=.8f*std::sin(2.f*satfx::kPi*1000.f*i/fs);
      fx.process(in,out,1);
      if(attack<0 && fx.getCompressorGain()<.5f) attack=i;
    }
    in[0]=in[1]=0.f;
    for(int i=0;i<int(fs*3);++i) {
      fx.process(in,out,1);
      if(fx.getCompressorGain()<.99f) release=i;
      if(std::fabs(fx.getAgcGain()-1.f)>.01f) ag=i;
    }
    std::printf("  recovery %.0f Hz attack50 %.3f ms release99 %.3f ms AGC1pct %.3f ms\n",fs,1000.f*attack/fs,1000.f*(release+1)/fs,1000.f*(ag+1)/fs);
    if(attack<0 || attack>fs*.1f || release<0 || release>fs*2 || ag<0 || ag>fs*3-2) return false;
  }
  return true;
}
// Verify FIR response against its analytic five nonzero taps.
static bool firResponseTest() {
  for (double f : {0., 1000., 8000., 16000., 24000., 32000., 40000., 48000.}) {
    satfx::Decimator2x d;
    double err=0.;
    const double w=2.*3.141592653589793*f/96000.;
    const double h=.5+2.*.3125*std::cos(w)-2.*.0625*std::cos(3.*w);
    for(int i=0;i<2048;++i) {
      const float y=d.process(std::cos(w*(2*i-1)),std::cos(w*2*i));
      if(i>4) err=std::fmax(err,std::fabs(y-h*std::cos(w*(2*i-4))));
    }
    std::printf("  FIR %.0f Hz gain %.6f error %.9f\n",f,h,err);
    if(err>2e-6) return false;
  }
  return true;
}
static bool distortionExciterMatrixTest() {
  for(float fs : {44100.f,48000.f,96000.f}) for(int type : {0,1,2}) {
    satfx::Fx fx; fx.init(fs);
    fx.setParam(satfx::kSatDrive,100); fx.setParam(satfx::kSatType,type);
    fx.setParam(satfx::kDistDrive,100); fx.setParam(satfx::kDistTone,100);
    const unsigned n=static_cast<unsigned>(fs);
    std::vector<float> in(2*n),out(2*n);
    for(unsigned i=0;i<n;++i) { in[2*i]=.45f*std::sin(2.*satfx::kPi*9000.*i/fs)+.3f*std::sin(2.*satfx::kPi*11000.*i/fs); in[2*i+1]=-in[2*i]; }
    fx.process(in.data(),out.data(),n);
    if(!finiteAndBounded(out)||energy(out,n/2)<1.) return false;
    std::fill(in.begin(),in.end(),0.f); fx.process(in.data(),out.data(),n);
    if(!finiteAndBounded(out)||energy(out,3*n/4)>1e-4) return false;
  }
  return true;
}
static bool invalidControlTest() {
  for(float rate : {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN(), 1e30f, 0.f}) {
    satfx::Fx a,b; a.init(rate); b.init(48000.f);
    a.setParam(satfx::kSatDrive,90); b.setParam(satfx::kSatDrive,90);
    a.setTouchActive(true,.4f,.6f); b.setTouchActive(true,.4f,.6f);
    a.setTouchActive(true,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity());
    for(int i=0;i<4096;++i) { float in[2]={.3f*std::sin(i*.1f),.2f}, x[2],y[2]; a.process(in,x,1); b.process(in,y,1); if(x[0]!=y[0]||x[1]!=y[1]||!std::isfinite(x[0])) return false; }
  }
  return true;
}
static bool fullChainPartitionTest() {
  for(float fs : {44100.f,48000.f,96000.f}) {
    satfx::Fx a,b; a.init(fs); b.init(fs);
    for(int scene=0;scene<20;++scene) {
      const int32_t vals[7]={90,scene%3,80,90,80,70,60};
      a.applyPreset(scene,vals,2+scene%15); b.applyPreset(scene,vals,2+scene%15);
      a.setTouchActive(scene%2,.8f,.7f); b.setTouchActive(scene%2,.8f,.7f);
      std::vector<float> in(8192),x(8192),y(8192);
      for(unsigned i=0;i<4096;++i) {in[2*i]=.3f*std::sin(i*.17f)+.2f*std::sin(i*1.1f);in[2*i+1]=.25f*std::cos(i*.23f);}
      a.process(in.data(),x.data(),4096);
      for(unsigned i=0;i<4096;) {unsigned n=std::min(37U,4096-i);b.process(in.data()+2*i,y.data()+2*i,n);i+=n;}
      if(x!=y||!finiteAndBounded(x)) return false;
    }
  }
  return true;
}
// Compare equal-latency five-tap candidates without changing production voicing.
static bool firCandidateComparisonTest() {
  const double taps[][3]={{-.02266399,.27397708,.49737381},{-.03125,.28125,.5},{-.0625,.3125,.5}};
  for(const auto& t:taps) {
    double pass=0,stop=0;
    for(int i=0;i<=4800;++i) {
      double f=i*10.,w=2.*3.141592653589793*f/96000.;
      double h=t[2]+2*t[1]*std::cos(w)+2*t[0]*std::cos(3*w);
      if(f<=16000) pass=std::max(pass,std::fabs(1-h));
      if(f>=32000) stop=std::max(stop,std::fabs(h));
    }
    std::printf("  FIR candidate %.8f pass error %.6f stop peak %.6f\n",t[0],pass,stop);
    if(pass>.4||stop>.4) return false;
  }
  return true;
}
// End-to-end spectral fingerprint, not an ideal anti-alias reference.
static bool fullChainSpectrumTest() {
  constexpr int N=2048;
  for(float fs:{44100.f,48000.f,96000.f}) for(int scene=0;scene<20;++scene) {
    satfx::Fx fx;fx.init(fs);const int32_t vals[7]={90,scene%3,80,90,80,70,60};
    fx.applyPreset(scene,vals,2+scene%15);fx.setTouchActive(true,.8f,.7f);
    std::vector<float> in(2*N),out(2*N);
    for(int i=0;i<N;++i) in[2*i]=in[2*i+1]=.3f*std::sin(2*satfx::kPi*31*i/N)+.2f*std::sin(2*satfx::kPi*401*i/N);
    for(int j=0;j<32;++j) fx.process(in.data(),out.data(),N);
    double total=0,high=0;
    for(int k=0;k<=N/2;++k) {double re=0,im=0;for(int i=0;i<N;++i){double w=2.*3.141592653589793*k*i/N;re+=out[2*i]*std::cos(w);im+=out[2*i]*std::sin(w);}double e=(re*re+im*im)*(k==0||k==N/2?1:2)/(N*N);total+=e;if(k>=N/4)high+=e;}
    std::printf("  spectrum %.0f scene %d power %.9f high %.9f\n",fs,scene,total,high);
    if(!finiteAndBounded(out)||!std::isfinite(total)||total<1e-10||total>1.0001||high>total) return false;
  }
  return true;
}
// Independent double precision quantizer oracle, excluding rounding ties.
static bool isolatedQuantizerTest() {
  for(int bits=2;bits<=16;++bits) for(int asym=0;asym<2;++asym) {
    const double levels=std::ldexp(1.,bits-1);
    for(int i=-1024;i<=1024;++i) for(int n=-7;n<=7;++n) {
      const float x=i/997.f, noise=n/8.f;
      const double v=std::max(-1.,std::min(1.,double(x)));
      const double z=v*levels+(asym?(v>0?.25:v<0?-.25:0.):0.)+noise+.5;
      const double expected=bits==16?x:std::max(-levels,std::min(levels-1.,std::floor(z)))/levels;
      const float actual=satfx::quantize(x,bits,noise,asym!=0);
      if(!std::isfinite(actual)) return false;
      if(bits!=16 && std::fabs(z-std::round(z))<.005) continue;
      if(actual!=expected) return false;
    }
  }
  return true;
}
// Exact binary half-code ties: the documented floor(x + 0.5) rule.
static bool quantizerTieTest() {
  for (int bits=2; bits<16; ++bits) {
    const int levels=1 << (bits-1);
    for (int code=-levels; code<levels-1; ++code) {
      const float x=(static_cast<float>(code)+0.5f)/levels;
      if (satfx::quantize(x,bits,0.f,false) != static_cast<float>(code+1)/levels) return false;
    }
  }
  return true;
}

static bool resetMidTypeTransitionTest() {
  satfx::Fx mid, direct;
  mid.init(48000.f);
  direct.init(48000.f);
  mid.setParam(satfx::kSatDrive, 80);
  direct.setParam(satfx::kSatDrive, 80);
  float in[128], outA[128], outB[128];
  for (int i = 0; i < 64; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.4f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  mid.process(in, outA, 64);
  mid.setParam(satfx::kSatType, satfx::kTape);
  mid.process(in, outA, 8);
  // Queue a second TYPE change while xf_ < 1.f, then reset immediately
  mid.setParam(satfx::kSatType, satfx::kTransistor);
  mid.process(in, outA, 4);
  mid.reset();

  direct.setParam(satfx::kSatType, satfx::kTransistor);
  direct.reset();
  mid.process(in, outA, 64);
  direct.process(in, outB, 64);
  return std::memcmp(outA, outB, sizeof(outA)) == 0;
}

static bool nanBurstBoundedRecoveryTest() {
  satfx::Fx burst, single;
  burst.init(48000.f);
  single.init(48000.f);
  burst.setParam(satfx::kSatDrive, 75);
  single.setParam(satfx::kSatDrive, 75);
  float warm[128], warmOut[128];
  for (int i = 0; i < 64; ++i) warm[2 * i] = warm[2 * i + 1] = 0.3f;
  burst.process(warm, warmOut, 64);

  std::vector<float> bad(256, std::numeric_limits<float>::quiet_NaN());
  bad[10] = std::numeric_limits<float>::infinity();
  bad[20] = 100.f;
  std::vector<float> badOut(256, 1.f);
  burst.process(bad.data(), badOut.data(), 128);
  for (float v : badOut) {
    if (!std::isfinite(v) || v != 0.f) return false;
  }
  single.reset();
  float probe[128], outBurst[128], outSingle[128];
  for (int i = 0; i < 64; ++i) {
    probe[2 * i] = probe[2 * i + 1] = 0.35f * std::sin(2.f * satfx::kPi * 330.f * i / 48000.f);
  }
  burst.process(probe, outBurst, 64);
  single.process(probe, outSingle, 64);
  return std::memcmp(outBurst, outSingle, sizeof(outBurst)) == 0;
}

static bool fastPowAccuracyTest() {
  float maxErr = 0.f;
  for (int r = 100; r <= 10000; r += 37) {
    const float base = r * 0.01f;  // 1.0 .. 100.0
    for (float e : {-0.95f, -0.75f, -0.5f, -0.25f, -0.05f}) {
      const float exact = std::pow(base, e);
      const float approx = satfx::fastPowf(base, e);
      const float err = std::fabs(approx - exact);
      if (!std::isfinite(approx) || err > maxErr) maxErr = err;
    }
  }
  std::printf("  fastPowf max abs error: %.6f\n", maxErr);
  return maxErr < 0.002f;
}

static bool monoToStereoSideDitherSmoothTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.setSceneBits(4);
  // Ramp tiny side signal from 0 across the 1e-7f threshold to 2e-6f: no -24 dBFS dither pop!
  float in[2], out[2];
  float maxSide = 0.f;
  for (int i = 0; i < 4096; ++i) {
    const float mid = 0.3f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
    const float side = (i < 1024) ? 0.f : (2e-6f * static_cast<float>(i - 1024) / 3072.f);
    in[0] = mid + side;
    in[1] = mid - side;
    fx.process(in, out, 1);
    if (!std::isfinite(out[0]) || !std::isfinite(out[1])) return false;
    if (i < 1024 && out[0] != out[1]) return false;  // strict mono bit-exact
    const float outSide = std::fabs(0.5f * (out[0] - out[1]));
    if (outSide > maxSide) maxSide = outSide;
  }
  return maxSide < 0.002f;
}

static bool rapidBitsRetargetContinuityTest() {
  // Compare rapid 4..16-bit retargeting against steady 4-bit ZOH natural dither jump
  auto measurePeak = [](bool retarget) {
    satfx::Fx fx;
    fx.init(48000.f);
    fx.setParam(satfx::kSatDrive, 0);
    fx.setParam(satfx::kDistDrive, 0);
    fx.setParam(satfx::kCompAmt, 0);
    fx.setParam(satfx::kCrushRate, 40);
    fx.setSceneBits(4);
    float in[2] = {0.4f, 0.2f}, out[2] = {}, prev[2] = {};
    float maxDelta = 0.f;
    const int seq[] = {16, 8, 4, 12, 6, 10, 4, 16};
    for (int i = 0; i < 16000; ++i) {
      if (retarget && (i % 120 == 0)) fx.setSceneBits(seq[(i / 120) % 8]);
      fx.process(in, out, 1);
      for (int c = 0; c < 2; ++c) {
        if (!std::isfinite(out[c]) || std::fabs(out[c]) > 1.00001f) return 10.f;
        if (i > 1024) maxDelta = std::fmax(maxDelta, std::fabs(out[c] - prev[c]));
        prev[c] = out[c];
      }
    }
    return maxDelta;
  };
  const float zohBaseline = measurePeak(false);
  const float retargetPeak = measurePeak(true);
  std::printf("  rapid BITS retarget peak %.6f vs 4-bit ZOH baseline %.6f\n", retargetPeak, zohBaseline);
  // Retargeting must not exceed natural 4-bit ZOH step + small margin
  return retargetPeak <= zohBaseline + 0.05f && retargetPeak < 0.45f;
}

static bool tapeWowPhaseContinuityTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 60);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kSatType, satfx::kTape);
  std::vector<float> in(2048 * 2), out(2048 * 2);
  for (int i = 0; i < 2048; ++i) in[2 * i] = in[2 * i + 1] = 0.35f * std::sin(2.f * satfx::kPi * 220.f * i / 48000.f);
  fx.process(in.data(), out.data(), 2048);
  fx.setParam(satfx::kSatType, satfx::kTube);
  fx.process(in.data(), out.data(), 2048);
  fx.setParam(satfx::kSatType, satfx::kTape);
  fx.process(in.data(), out.data(), 2048);
  return finiteAndBounded(out) && energy(out, 1024) > 0.1;
}

static bool softKneeCompressorTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.setSceneBits(16);
  fx.setParam(satfx::kCompAmt, 50);  // th = -24 dB (~0.0631), ratio = 12:1
  fx.setParam(satfx::kCompMix, 100);
  // Measure steady gain below knee (-34 dB), inside knee at threshold (-24 dB), and above knee (-10 dB)
  auto measureGain = [&](float amp) {
    fx.reset();
    std::vector<float> in(4800 * 2), out(4800 * 2);
    for (int i = 0; i < 4800; ++i) {
      in[2 * i] = in[2 * i + 1] = amp * std::sin(2.f * satfx::kPi * 1000.f * i / 48000.f);
    }
    fx.process(in.data(), out.data(), 4800);
    return fx.getCompressorGain();
  };
  const float gLow = measureGain(0.02f);    // well below knee -> ~1.0
  const float gTh  = measureGain(0.075f);   // inside soft knee -> gently < 1.0
  const float gHi  = measureGain(0.40f);    // well above knee -> firmly compressed
  return gLow > 0.99f && gTh < 0.98f && gTh > gHi && gHi < 0.65f;
}

static bool reverbTailGatePreservationTest() {
  satfx::Fx fx;
  fx.init(48000.f);
  fx.setParam(satfx::kSatDrive, 80);  // Hot master bus drive, no crusher
  fx.setParam(satfx::kSatType, satfx::kTape);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.setSceneBits(16);
  std::vector<float> in(9600 * 2), out(9600 * 2);
  // -50 dBFS reverb tail (0.00316f) must remain open
  for (int i = 0; i < 9600; ++i) {
    in[2 * i] = in[2 * i + 1] = 0.00316f * std::sin(2.f * satfx::kPi * 440.f * i / 48000.f);
  }
  fx.process(in.data(), out.data(), 9600);
  const float tailGate = fx.getGateEnv();
  // Pure silence must still gate shut
  std::fill(in.begin(), in.end(), 0.f);
  for (int b = 0; b < 5; ++b) fx.process(in.data(), out.data(), 9600);
  return finiteAndBounded(out) && tailGate > 0.90f && fx.getGateEnv() < 0.001f;
}

static bool cubicInterp2xPassbandTest() {
  satfx::Interp2x interp;
  satfx::Decimator2x decCubic, decLin;
  float prev = 0.f;
  double eIn = 0., eCubic = 0., eLin = 0.;
  for (int i = 0; i < 4800; ++i) {
    const float x = 0.5f * std::sin(2.f * satfx::kPi * 12000.f * i / 48000.f);
    const float yc = decCubic.process(interp.mid(x), interp.end());
    interp.push(x);
    const float yl = decLin.process(0.5f * (x + prev), x);
    prev = x;
    if (i >= 256) {
      eIn += x * x;
      eCubic += yc * yc;
      eLin += yl * yl;
    }
  }
  const double gainCubic = std::sqrt(eCubic / eIn);
  const double gainLin = std::sqrt(eLin / eIn);
  // 4-tap cubic half-band must preserve 12 kHz passband significantly better than linear
  return gainCubic > 0.90 && gainCubic > gainLin + 0.05;
}

int main() {
  const struct {
    const char* name;
    bool (*run)();
  } tests[] = {
    {"Soft-knee 6 dB compressor curve", softKneeCompressorTest},
    {"FX4 reverb tail gate preservation (-50 dBFS)", reverbTailGatePreservationTest},
    {"4-tap cubic 2x interpolation passband (12 kHz)", cubicInterp2xPassbandTest},
    {"DSP transition/filter/crusher smoke", smokeTest},
    {"Isolated quantizer double precision oracle", isolatedQuantizerTest},
    {"Exact quantizer half-code ties", quantizerTieTest},
    {"Reset mid-TYPE transition reconciles requested type", resetMidTypeTransitionTest},
    {"NaN/Inf/over-range burst safe silence and recovery", nanBurstBoundedRecoveryTest},
    {"Fast IEEE-754 pow accuracy for compressor", fastPowAccuracyTest},
    {"Mono-to-stereo side dither smooth ramp", monoToStereoSideDitherSmoothTest},
    {"Rapid BITS retarget continuity", rapidBitsRetargetContinuityTest},
    {"Tape wow phase continuity across TYPE switches", tapeWowPhaseContinuityTest},
    {"Invalid sample rate and touch controls", invalidControlTest},
    {"Full chain partition invariance across scenes", fullChainPartitionTest},
    {"FIR analytic response", firResponseTest},
    {"FIR candidate comparison", firCandidateComparisonTest},
    {"Full chain spectral fingerprint", fullChainSpectrumTest},
    {"Distortion exciter two-tone stability matrix", distortionExciterMatrixTest},
    {"Saturation plateau equivalence", saturationPlateauTest},
    {"Dynamic recovery time", dynamicRecoveryTimeTest},
    {"Alternating level gain continuity", alternatingDynamicsTest},
    {"Multiband nonlinear folded harmonic", multibandAliasTest},
    {"Independent compressor and AGC gain recovery", independentGainTest},
    {"Held-touch gate dynamics", heldTouchDynamicsTest},
    {"Quantizer transition peak metric", quantTransitionMetricTest},
    {"64x reference folded harmonic regression", oversampledReferenceTest},
    {"Impulse latency matrix", impulseMatrixTest},
    {"Stereo in-place BITS transitions", stereoInPlaceBitsTest},
    {"Scene index and sample-rate stereo stress matrix", presetRateMatrixTest},
    {"Long silence and exact bypass recovery", longSilenceBypassTest},
    {"Vintage nominal rates", vintageRateTest},
    {"Vintage scene transition mono stress", vintageTransitionTest},
    {"Two-sample delay impulse", delayAlignmentTest},
    {"Extreme finite input recovery", extremeFiniteRecoveryTest},
    {"Decimator alias rejection at 18 kHz", decimatorAliasTest},
    {"Rapid bit depth/rate transitions preserve mono", rapidBitsTest},
    {"Crusher stereo preservation", stereoTest},
    {"Crusher mid crossfade", crusherFadeTest},
    {"Reset state and NaN recovery", resetTest},
    {"Inf input immediate recovery", infRecoveryTest},
    {"Exact full-scale bypass", exactBypassTest},
    {"Clean bypass unity gain (no +3.5 dB boost)", cleanBypassUnityGainTest},
    {"Distortion 220 Hz response", distortionBassTest},
    {"Long-running TPDF dither at RATE=0", longDitherTest},
    {"Crusher bit depth active at RATE=0", crusherBitDepthAtZeroRateTest},
    {"Crusher silence gated (no crackle)", crusherSilenceGateTest},
    {"Soft clip unity slope & monotonicity", softClipMonotonicityTest},
    {"Tempo sync audible sample rate", tempoSyncTest},
    {"Mono input preservation", monoPreservationTest},
    {"Sub-bass 30 Hz DC block transparency", subBass30HzTest},
    {"Dynamic gate clean tail response", dynamicGateCleanTailTest},
    {"2D touch XY morph", touch2DMorphTest},
    {"Distortion feedback stability on silence", distortionFbStabilityTest},
    {"Noise gate clean sidechain shut", gateCleanSidechainTest},
    {"Exciter HP sub-bass preservation", exciterHpSubBassTest},
    {"Touch 2D release anti-pop smoothness (AC)", touchReleaseAntiPopTest},
    {"Reset preserves host tempo", resetPreservesTempoTest},
    {"AGC bypass smooth ramp (no pop)", agcBypassNoPopTest},
    {"Strict bit-exact block-size invariance (1/17/64/4096)", wowBlockSizeInvarianceTest},
    {"Transistor low-drive bounded gain", transistorLowDriveBoundedTest},
    {"NaN recovery preserves held pad touch", nanRecoveryPreservesHeldTouchTest},
    {"AGC relaxes back to unity on silence", agcRelaxesOnSilenceTest},
  };
  bool passed = true;
  for (const auto& test : tests) {
    const bool result = test.run();
    std::printf("%s: %s\n", test.name, result ? "PASS" : "FAIL");
    passed = result && passed;
  }
  return passed ? 0 : 1;
}
