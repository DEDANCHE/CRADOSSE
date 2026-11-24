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
  // Turn off all stages: AGC must smoothly return to 1.0 without an instantaneous step pop
  fx.setParam(satfx::kSatDrive, 0);
  fx.setParam(satfx::kDistDrive, 0);
  fx.setParam(satfx::kCompAmt, 0);
  fx.setParam(satfx::kCrushRate, 0);
  fx.process(in2.data(), out2.data(), 256);
  const float boundaryStep = std::fabs(out2[0] - out1[2 * (n - 1)]);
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

int main() {
  const struct {
    const char* name;
    bool (*run)();
  } tests[] = {
    {"DSP transition/filter/crusher smoke", smokeTest},
    {"Crusher stereo preservation", stereoTest},
    {"Crusher mid crossfade", crusherFadeTest},
    {"Reset state and NaN recovery", resetTest},
    {"Inf input immediate recovery", infRecoveryTest},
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
