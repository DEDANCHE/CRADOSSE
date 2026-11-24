# Consolidated remediation

Implemented: audio-owned DSP with nonblocking mailbox acquisition, atomic sample clock, normalized touch geometry, orphan move rejection, lifecycle reset, restored edited indicator, saturation normalization and filter reset, compressor smoothing and linear MIX with preset migration, crusher rate smoothing, full-scale idle bypass and output transition, reduced compressor math cadence, no redundant coefficient recalculation on unchanged parameters.

Remaining: ARM SDK build and timing, host callback scheduling contract (control callbacks must not preempt one another while holding the mailbox), bit-depth transition smoothing, saturation/exciter anti-aliasing, vintage converter/filter calibration, full denormal audit, further CPU optimization, preset table deduplication, CI and reproducible binary, spectral and hardware validation. The old binary was removed to avoid distributing stale firmware. Native tests do not establish hardware compatibility.

## Pass 2
Added smoothed crusher quantization contribution and mid mix, midpoint nonlinear evaluation for saturation and exciter (approximate anti-aliasing, not a proper oversampling/decimation filter), expanded state denormal cleanup, rapid bit/rate mono stress test and native CI workflow. Midpoint averaging changes the frequency response and increases nonlinear CPU cost; spectral and ARM benchmarks remain required. Quantization fade is not a dual-engine seamless crossfade. Vintage calibration, preset deduplication, SDK concurrency contract, ARM CI and reproducibility remain open. No hardware binary supplied.

## Pass 3
Replaced midpoint averaging with a 2x linear-interpolation nonlinear path and 9-tap half-band FIR decimator (five nonzero taps), independent histories per saturation type/channel and exciter channel, reset and denormal cleanup. The decimator adds two base-rate samples of delay in the processed branch; parallel dry paths remain undelayed, so high-frequency phase/color changes are possible. A coherent single-tone projection measures -5.94 dB alias power at 18 kHz relative to pass 2 for a 10 kHz driven tanh input. This is a kernel test, not a full-chain FFT or general alias guarantee. The AGC transition test now compares the first changed sample to an uninterrupted copy of the same DSP state, avoiding conflation with natural waveform slope. Consolidated preset values, bit depth, names and edited labels into one table without changing values. 35 native tests pass with and without UBSan/float-cast-overflow. ARM compiler unavailable; no firmware produced. Vintage calibration, CPU timing, broader spectral validation and SDK scheduling remain open.

## Pass 4
Quantizer now saturates to the signed N-bit code range after dither, rather than allowing out-of-range codes. Rejects extreme finite inputs above 16 full-scale to prevent power detector overflow. Skips periodic saturation normalization while inactive. Exciter main branch is gradually delayed by two samples as saturation fades in, aligning its FIR contribution at steady state; saturation stage and final bypass crossfades remain unaligned. Added delay impulse and extreme-input recovery tests. 37 native tests pass, including UBSan/float-cast-overflow. Vintage sample rates and analog filter calibration are unchanged; no ARM toolchain or hardware validation available.

## Pass 5
Added continuously updated two-sample dry delay for the saturation stage, blended during stage fades; this aligns the FIR branch at steady state but does not eliminate all transition phase coloration or final bypass latency mismatch. Saturation state cleanup now runs once on transition to inactive instead of on every idle sample. Native strict and UBSan/float-cast-overflow suites both pass (37 tests each). Vintage calibration, full-chain spectral analysis, ARM build and hardware timing remain open.

## Pass 6
Vintage scenes 8–11 now use nominal clock anchors and smoothed first-order pre/post filters in mid/side. Tempo override is intentionally disabled for these scenes; other scenes retain previous mapping. Nominal rates and bandwidths are provisional design choices, not verified against hardware recordings. Added clock-target and rapid scene transition tests. 39 native tests pass under strict and UBSan/float-cast-overflow builds. See ROADMAP.md for remaining work.

## Pass 7
Partial final dry latency alignment during saturation fades; expanded scalar denormal cleanup; 41/41 native and sanitizer tests. Synthetic scene-index stereo stress at three sample rates and long-silence bypass recovery. See ROADMAP.md for outstanding tasks. No ARM build or hardware validation.

### Pass 8
BITS transition continuity offset replaces raw-to-quantized fade; actual factory preset tone/residual/silence matrix added. 42/42 native and sanitizer tests pass. See ROADMAP.md for remaining work. No ARM build or hardware validation.

## Pass 9
Added 400-condition factory sweep and stepped dynamics regression; 43/43 native and sanitizer tests. Avoid pow at exact unity compression ratio. See ROADMAP.md and cradosse-tests.log for measured results and limitations.

## Pass 10
Inactive distortion/compression/crusher reset work reduced; 44 native and sanitizer tests pass. Added FFT matrix and native benchmark. No firmware built; see ROADMAP.md for remaining validation.

## Pass 11
Removed unused rawHeld_ state; added impulse and in-place stereo regression tests; paired benchmark against pass 9. 46/46 native and sanitizer tests pass. Remaining issues and acceptance criteria in ROADMAP.md.

## Pass 12
Single-bin folded alias regression added; full-chain alias validation remains open. See ROADMAP.md.

## Pass 13
Gate timing and quantizer transition metrics added; dual quantizer comparison and AGC/compressor isolation remain open.

## Pass 14
Dual quantizer crossfade with shared TPDF draw at capture; existing transition peak 0.371302 -> 0.291746. Native and UBSan/float-cast-overflow 49/49. Rapid retarget continuity and target CPU remain unverified. See ROADMAP.md.

## Pass 15
BITS requests are coalesced until the current crossfade completes. Native and UBSan 50/50. Peak delta 0.345763 versus 0.291746 previously: a tradeoff, not an overall improvement. See ROADMAP.md for remaining work. No ARM build.

## Pass 16
Independent 4 ms BITS fade time constant; other stage fades unchanged. Peak delta 0.344443 (pass 15: 0.345763; pass 14: 0.291746). Rapid convergence 2544 samples at 48 kHz. Native and UBSan 50/50. No ARM build or CPU comparison. See ROADMAP.md.


## Pass 17
Restored pass 14 DSP and tests after continuous offset candidate failed peak regression (0.370253). Production peak 0.291746; threshold 0.30. 49/49 native and UBSan tests. Queued-policy test no longer applicable. Earlier pass 15/16 notes are historical. No ARM binary.


### Pass 18
AGC clamps in power domain before division/sqrt; gain diagnostics and independent recovery test at three sample rates. 50/50 native and sanitizer tests. No measured comparative CPU gain claimed. See ROADMAP.md. No ARM binary.


## Pass 19
Shared stereo compressor makeup multiplication (floating-point rounding order changes). Added 18 coherent 64x reference conditions for isolated nonlinear shapes, 9–11 kHz, drive 3/10. Selected folded-bin attenuation 8.11–16.24 dB with existing FIR; not a full-chain alias measurement. 51 native and sanitizer tests passed. CPU benefit not established; ARM and hardware unverified. See ROADMAP.md.

Pass 20: shared effective compressor gain; alternating-level gain continuity test. See ROADMAP.md for outstanding work.

## Pass 21
Exact saturation plateau early return; 54 native and sanitizer tests pass. Three paired native benchmark runs show median mean preset timing 133.4145 to 119.7185 ns/frame. Dynamic threshold recovery measured at three rates. ARM and full-chain spectral reference remain pending. See ROADMAP.md.

## Pass 22

ADAA linear-region midpoint replaces subtract/divide, reducing cancellation. FIR analytic response and two-tone distortion/exciter stability tests added. 56 native and UBSan tests pass. FIR unchanged; full-chain spectral reference and target CPU remain unverified.


### Pass 23

Invalid sample rates fall back to 48 kHz; invalid XY coordinates retain their previous values. Shared stereo dry alignment calculation. Added full-chain block partition regression across 60 scene/rate combinations. 58 native and sanitizer tests pass; target build and spectral reference remain outstanding.

## Pass 24

Updated symmetric decimator coefficients to -0.0625, 0.3125, 0.5; unchanged group delay. Three candidates compared analytically; 60 native and sanitizer tests passed, including full-chain spectral fingerprints. See ROADMAP.md and fir-baseline-pass23.log for comparison. Target CPU and listening not validated.


## Pass 25
Exact power-of-two quantizer reciprocal; isolated double precision oracle; 61 native and sanitizer tests passed. ARM and hardware validation pending.

## Pass 26 — local consolidation

62 native tests on GCC and Clang, plus GCC sanitizers. Exact symmetric quantizer ties verified. Added `make sanitize`, corrected test indentation and aligned native CI. Production DSP unchanged. See ROADMAP.md and VALIDATION_HARDWARE.md. No ARM build or hardware certification.

## Pass 27 — lock-free seqlock, Cortex-M7 PLT cleanup, and reproducible official SDK build

Replaced spin-waiting `ControlGuard` in `unit.cc` with a zero-spin seqlock (`SeqWriteGuard`) + dedicated atomic `s_pendingReset` and bounded O(1) `ControlSnapshot` copy in `unit_render` (`RT-01`, `RT-04`, `RT-05`). Marked `Delay2` and `Decimator2x` hidden + `always_inline` and removed `exp2f`/`fminf`/`__fpclassifyf` PLT calls on ARM Cortex-M7 (`.rel.plt` reduced from 17 to 10 entries). Reconciled `reset()` mid-`TYPE` transition (`DSP-08`), isolated `excStateLive_` (`DSP-10`), bounded consecutive invalid-frame bursts via `cleanSinceReset_` (`DSP-12`/`OPT-08`), separated `build/native` and `build/sanitize` with compiler/flag stamps (`QA-04`, `QA-05`), enabled GCC/Clang CI matrix (`QA-06`), and verified two bit-for-bit reproducible official `logue-sdk` v2 ARM builds (`RT-02`, `QA-02`, SHA-256 `5FD6143428B77EA2D8357AF0089C5479B5A06B230743C6199C44905FB219F014`). 65/65 strict and UBSan/float-cast-overflow tests pass. On-device timing (`RT-03`) and hardware listening (`QA-03`) remain open.

## Pass 28 (v1.24.0) — Lots B & C (DSP continuity + Cortex-M7 CPU optimizations)

Removed final dry/wet double-weighting (`DSP-07`), improved rapid `BITS` retarget continuity (`DSP-09`), added smooth mono→stereo side-dither ramp from -140 to -60 dBFS while keeping strict mono bit-exact (`DSP-11`), cached per-parameter transcendental recalculations in `recalc()` (`OPT-03`), skipped per-sample smoothing on inactive stages (`OPT-04`) and `fastSin2Pi` outside `TAPE` (`OPT-06`), and replaced compressor audio-loop `std::pow` with IEEE-754 `fastPowf` (max abs error `0.000069`, zero `powf` calls in `process()`, `OPT-07`). Host benchmark improved ~17–34% across presets (`CLEAN` 181.36 → 119.21 ns/frame, `MPC60` 301.47 → 249.99 ns/frame). Bumped version to `v1.24.0` (`0x00011800U`, `DOC-02`). 69/69 strict and UBSan/float-cast-overflow tests pass; official `logue-sdk` v2 ARM build is bit-for-bit reproducible (`SHA-256 AC5F1B59DBF8703EFA2F3E672A8EBE4E4B54A05626E57DB05116227F0CF20C7B`, 30,328 bytes). Hardware deadline (`RT-03`) and listening (`QA-03`) remain the final release gate.
