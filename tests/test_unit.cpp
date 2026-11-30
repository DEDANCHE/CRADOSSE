#include "unit_genericfx.h"
#include "../unit.cc"
#include <cstdio>
#include <cstring>
#include <vector>
#include <complex>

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
  return unit_header.default_mappings[1].assign == k_genericfx_param_assign_none &&
         unit_header.default_mappings[1].value == 22 &&
         unit_header.default_mappings[3].assign == k_genericfx_param_assign_y &&
         unit_header.default_mappings[4].assign == k_genericfx_param_assign_x &&
         unit_header.default_mappings[4].value == 68 &&
         unit_header.default_mappings[7].assign == k_genericfx_param_assign_depth;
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

  unit_set_param_value(satfx::kSatDrive, 54);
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
  float buf[2] = {};
  unit_render(buf, buf, 1);
  if (std::fabs(s_fx.getTempo() - 125.5f) > 1e-3f) return false;
  unit_reset();
  unit_render(buf, buf, 1);
  return std::fabs(s_fx.getTempo() - 125.5f) < 1e-3f;
}

static bool lifecycleTest() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  float buf[2] = {};
  unit_touch_event(0, k_unit_touch_phase_moved, 500, 500);
  unit_render(buf, buf, 1);
  if (s_fx.isTouchActive()) return false;
  unit_touch_event(0, k_unit_touch_phase_began, 500, 500);
  unit_render(buf, buf, 1);
  if (!s_fx.isTouchActive()) return false;
  unit_suspend(); unit_resume(); unit_render(buf, buf, 1);
  return !s_fx.isTouchActive();
}

static bool seqlockContentionAndResetRetentionTest() {
  auto desc = makeDesc();
  if (unit_init(&desc) != k_unit_err_none) return false;
  float buf[8] = {0.2f, -0.2f, 0.1f, -0.1f, 0.2f, -0.2f, 0.1f, -0.1f};
  unit_render(buf, buf, 4);

  // Simulate an interrupted control write (odd s_seq) + concurrent unit_reset
  unit_touch_event(0, k_unit_touch_phase_began, 600, 700);
  unit_render(buf, buf, 4);
  if (!s_fx.isTouchActive()) return false;

  s_seq.fetch_add(1U, std::memory_order_acq_rel);  // odd: writer preempted mid-update
  s_ctrl.params[satfx::kSatDrive] = 99;
  s_pendingReset.store(true, std::memory_order_release);
  // Audio callback must NOT spin, must NOT apply torn params[kSatDrive]=99, and MUST honor reset
  unit_render(buf, buf, 4);
  if (s_fx.getParam(satfx::kSatDrive) == 99 || s_fx.isTouchActive()) {
    s_seq.fetch_add(1U, std::memory_order_release);
    return false;
  }
  // Finish control write (even s_seq): next render applies snapshot cleanly
  s_seq.fetch_add(1U, std::memory_order_release);
  unit_render(buf, buf, 4);
  return s_fx.getParam(satfx::kSatDrive) == 99;
}
// Actual factory presets, coherent tones, touch enabled, spectral energy and quiet tail.
static bool factorySpectralMatrixTest() {
  constexpr int N = 2048;
  bool ok = true;
  for (int scene=0; scene<20; ++scene) {
    auto desc=makeDesc(); if(unit_init(&desc)!=k_unit_err_none) return false;
    unit_set_param_value(satfx::kScene,scene);
    unit_touch_event(0,k_unit_touch_phase_began,700,600);
    std::vector<float> in(2*N), out(2*N);
    for(int i=0;i<N;++i) in[2*i]=in[2*i+1]=.35f*std::sin(2.f*satfx::kPi*37*i/N);
    for(int b=0;b<32;++b) unit_render(in.data(),out.data(),N);
    double total=0, re=0, im=0;
    for(int i=0;i<N;++i) {
      double x=out[2*i]; if(!std::isfinite(x)||std::fabs(x)>1.00001||out[2*i]!=out[2*i+1]) return false;
      total+=x*x; re+=x*std::cos(2.*satfx::kPi*37*i/N); im+=x*std::sin(2.*satfx::kPi*37*i/N);
    }
    double fundamental=2*(re*re+im*im)/N;
    std::fill(in.begin(),in.end(),0.f);
    unit_touch_event(0,k_unit_touch_phase_ended,700,600);
    for(int b=0;b<96;++b) unit_render(in.data(),out.data(),N);
    double tail=0; for(float x:out) {if(!std::isfinite(x)) return false; tail+=x*x;}
    std::printf("  %s RMS %.6f residual %.6f tail RMS %.8f\n",kScenes[scene].name,std::sqrt(total/N),std::sqrt(std::max(0.,total-fundamental)/N),std::sqrt(tail/(2*N)));
    ok=ok && total/N>1e-8 && tail/(2*N)<1e-6;
  }
  return ok;
}
// Coherent frequency sweep and stepped amplitude response on real presets.
static bool factorySweepDynamicsTest() {
  constexpr int N=1024;
  std::vector<float> in(2*N),out(2*N);
  for(int scene=0;scene<20;++scene) {
    auto desc=makeDesc(); if(unit_init(&desc)!=k_unit_err_none) return false;
    unit_set_param_value(satfx::kScene,scene);
    unit_touch_event(0,k_unit_touch_phase_began,700,600);
    for(int bin : {3,19,107,307,431}) {
      for(float amp : {.001f,.1f,.8f,0.f}) {
        for(int i=0;i<N;++i) in[2*i]=in[2*i+1]=amp*std::sin(2.f*satfx::kPi*bin*i/N);
        double first=0,last=0,peak=0,re=0,im=0;
        for(int b=0;b<48;++b) {
          unit_render(in.data(),out.data(),N);
          double power=0;
          for(int i=0;i<N;++i) {
            double x=out[2*i];
            if(!std::isfinite(x)||std::fabs(x)>1.00001||x!=out[2*i+1]) return false;
            power+=x*x; peak=std::max(peak,std::fabs(x));
            if(b==47) {re+=x*std::cos(2.*satfx::kPi*bin*i/N); im+=x*std::sin(2.*satfx::kPi*bin*i/N);}
          }
          if(b==0) first=power/N;
          if(b==47) last=power/N;
        }
        double residual=std::sqrt(std::max(0.,last-2*(re*re+im*im)/(N*N)));
        std::printf("  sweep %s %.2fHz amp %.3f first %.7f last %.7f peak %.7f residual %.7f\n",kScenes[scene].name,48000.*bin/N,amp,std::sqrt(first),std::sqrt(last),peak,residual);
        if(amp==0.f && last>1e-6) return false;
      }
    }
  }
  return true;
}
// Full coherent FFT: separate unaliased harmonic bins from other energy.
// Folded harmonics can overlap other bins; residual is not pure aliasing.
static bool fftMatrixTest() {
  constexpr unsigned N=2048;
  std::vector<float> in(2*N),out(2*N);
  std::vector<std::complex<double>> a(N);
  for(int scene=0;scene<20;++scene) for(unsigned bin : {37U,211U,613U}) {
    auto d=makeDesc(); if(unit_init(&d)!=k_unit_err_none)return false;
    unit_set_param_value(satfx::kScene,scene); unit_touch_event(0,k_unit_touch_phase_began,700,600);
    for(unsigned i=0;i<N;++i)in[2*i]=in[2*i+1]=.35f*std::sin(2.*satfx::kPi*bin*i/N);
    for(int b=0;b<32;++b)unit_render(in.data(),out.data(),N);
    double time=0; for(unsigned i=0;i<N;++i){a[i]=out[2*i];time+=std::norm(a[i]);}
    for(unsigned i=1,j=0;i<N;++i){unsigned bit=N>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}
    for(unsigned len=2;len<=N;len*=2)for(unsigned i=0;i<N;i+=len)for(unsigned j=0;j<len/2;++j){auto u=a[i+j],v=a[i+j+len/2]*std::polar(1.,-2.*std::acos(-1.)*j/len);a[i+j]=u+v;a[i+j+len/2]=u-v;}
    double total=0,harm=0,other=0;
    for(unsigned k=0;k<N;++k){double e=std::norm(a[k])/N;total+=e;unsigned f=std::min(k,N-k);if(f && f%bin==0)harm+=e;else if(f)other+=e;}
    if(!std::isfinite(total)||std::fabs(total-time)>1e-8*std::max(1.,time)||total<=0)return false;
    std::printf("  FFT %s bin %u harmonic RMS %.8f other RMS %.8f\n",kScenes[scene].name,bin,std::sqrt(harm/N),std::sqrt(other/N));
  }
  return true;
}
int main() {
  const struct {
    const char* name;
    bool (*run)();
  } tests[] = {
    {"Full FFT factory matrix and Parseval", fftMatrixTest},
    {"Factory frequency and dynamics sweep", factorySweepDynamicsTest},
    {"Factory preset spectral and silence matrix", factorySpectralMatrixTest},
    {"Touch lifecycle and orphan move", lifecycleTest},
    {"Lock-free seqlock contention & reset retention", seqlockContentionAndResetRetentionTest},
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
