#include "unit_genericfx.h"
#include "../unit.cc"
#include <chrono>
#include <cstdio>
int main() {
  unit_runtime_genericfx_context_t ctx={1024U,1024U,nullptr};
  unit_runtime_desc_t d{}; d.target=UNIT_TARGET_PLATFORM|k_unit_module_genericfx; d.api=UNIT_API_VERSION; d.samplerate=48000; d.frames_per_buffer=64; d.input_channels=d.output_channels=2; d.hooks.runtime_context=&ctx;
  float in[128],out[128]; for(int i=0;i<64;++i){in[2*i]=.4f*std::sin(2.f*satfx::kPi*i/64);in[2*i+1]=.3f*std::cos(2.f*satfx::kPi*i/64);}
  volatile float sink=0;
  for(int scene=0;scene<20;++scene){if(unit_init(&d)!=k_unit_err_none)return 1;unit_set_param_value(satfx::kScene,scene);unit_touch_event(0,k_unit_touch_phase_began,700,600);for(int b=0;b<1000;++b)unit_render(in,out,64);auto start=std::chrono::steady_clock::now();for(int b=0;b<10000;++b){unit_render(in,out,64);sink+=out[b%128];}auto end=std::chrono::steady_clock::now();std::printf("%s %.2f ns/frame\n",kScenes[scene].name,std::chrono::duration<double,std::nano>(end-start).count()/640000.);}
  return std::isfinite(sink)?0:1;
}
