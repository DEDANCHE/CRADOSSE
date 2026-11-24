# CRADOSSE — cumulative roadmap, pass 10

Status: native validation only. No firmware generated. Prior passes: REVIEW_FIXES.md and CHANGELOG_STEP3.md. Permanent IDs below should be retained in subsequent passes.

| ID | Priority | Status | Location / remaining work | Acceptance criteria |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc mailbox: verify actual SDK callback scheduling and writer preemption; replace spin protocol if unsafe | Document SDK contract; concurrent stress and no blocking audio path |
| RT-02 | P0 | Blocked | SDK Makefile / ARM toolchain: compile official NTS-3 target | Clean ARM build, inspect ABI, imports and exported callbacks |
| RT-03 | P0 | Blocked | fx.h process: measure worst-case CPU including type transitions and all stages | On-device deadline margin documented at smallest supported block |
| DSP-01 | P1 | Partial | fx.h vintageProfile/recalc: nominal rates and simple filters implemented; verify clock values and model converter/filter responses | Reference recordings, measured frequency response, noise and distortion comparison |
| DSP-02 | P1 | Partial | fx.h decimator: 2x FIR implemented; improve interpolation and stopband if CPU permits | Multi-tone FFT sweep, alias energy relative to baseline, CPU budget |
| DSP-03 | P1 | Partial | fx.h final wet mix: four-sample dry history added; validate fractional transition alignment and distortion latency | Impulse and transition tests, no excessive comb filtering or clicks |
| DSP-04 | P1 | Partial | fx.h quantBlend: continuity offset implemented at first capture after BITS change; validate rapid repeated changes against dual quantizer reference | Rapid BITS changes, bounded discontinuities and deterministic dither |
| DSP-05 | P1 | Open | fx.h gate/AGC/compression interaction; factory preset steady tone and silence measured, attack/release and pumping still open | Measure attack/release, quiet tails, gain pumping and peak levels |
| DSP-06 | P1 | Open | fx.h touch nonlinearity and final soft clip: coherent-tone residual measured, alias-specific FFT still needed | Full-chain FFT with touch and output limiter enabled |
| OPT-01 | P2 | Open | fx.h process/recalc: profile redundant filter work, coefficient recalculation and pow/sqrt | Benchmark before/after, unchanged non-vintage behavior where intended |
| OPT-02 | P2 | Partial | fx.h zapAllDenormals: additional scalar smoother purge and 10-second silence test added; verify ARM timing | Long silence test and ARM timing without denormal spikes |
| QA-01 | P2 | Partial | tests/: native 42 tests; actual factory preset coherent-tone residual and silence matrix added; still need multi-frequency FFT and transition matrix | Repeatable numeric thresholds and sanitizer passes |
| QA-02 | P2 | Partial | .github/workflows: native CI exists; add pinned SDK ARM CI and reproducibility checks | Two clean builds with matching hashes or documented nondeterminism |
| QA-03 | P2 | Blocked | NTS-3 hardware: install, touch, tempo, suspend/resume and audio tests | Recorded hardware results and no dropouts |
| DOC-01 | P2 | Partial | README: reconcile vintage descriptions with measurements | Accurate rate mapping, limitations, build instructions |
| FUT-01 | P3 | Open | Optional alternate tempo-synced vintage mode, subject to UI constraints | User approval and regression tests |

## Completed work
Mailbox and atomic clock (SDK contract pending); touch geometry and lifecycle; preset deduplication; compression MIX migration and smoothing; signed quantization bounds; finite-input recovery; exact idle bypass; saturation/exciter FIR and partial latency alignment; native CI. Pass 6 adds vintage rate anchors, pre/post filtering and two tests.

## Next consolidated passes
1. DSP/QA: full-chain spectral harness, final bypass alignment, quantizer transition and AGC tests.
2. Performance/build: profile native hotspots, reduce redundant work, complete denormal audit, add pinned ARM build automation.
3. Hardware/reference validation: verify SDK scheduling, ARM timing, reference sampler calibration and release binary.

Estimate: 2–3 substantial software passes plus hardware/reference validation; not a fixed deadline. ARM compiler, SDK scheduling documentation and reference recordings/hardware are outstanding dependencies. No claim of hardware fidelity or real-time certification.

## Pass 6 validation
39/39 strict native tests and 39/39 UBSan/float-cast-overflow tests. New tests check nominal rate targets with host tempo present and mono stability during rapid scene changes. They do not measure filter accuracy or hardware timing. Design decision: fixed vintage clocks override tempo for scenes 8–11; bandwidth fractions are provisional.

## Pass 7 validation and decisions
41/41 native and UBSan/float-cast-overflow tests. Final dry branch now partially blends toward a four-sample delay during saturation fades, retaining exact idle bypass. This is an approximate alignment, not a measured latency guarantee. Added scalar denormal purge and stereo stress across 20 scene indices at 44.1/48/96 kHz with synthetic settings, plus ten seconds of silence and exact bypass recovery. No ARM compiler found. Remaining priorities and acceptance criteria above remain in force. Next: spectral measurements, quantizer old/new transition, AGC/gate dynamics, then profiling and SDK build. Estimate: 2–3 software passes plus hardware/reference validation.

## Pass 8 validation and decisions
42/42 native and UBSan/float-cast-overflow tests. BITS changes preserve held output at first new capture using a decaying continuity offset; not a dual quantizer crossfade. Factory preset matrix uses 867.1875 Hz mono tone at 48 kHz with touch active, measures RMS and non-fundamental residual, then checks silence after release. Residual includes harmonics, noise and aliasing and cannot isolate aliasing. All 20 presets passed. Next: multi-frequency FFT, dynamic envelope measurements, profiling and SDK build. All P0 dependencies remain. Estimate: 2 substantial software passes plus hardware/reference validation, subject to results.

## Pass 9 validation and decisions
43/43 strict native and UBSan/float-cast-overflow tests. Added 400 real-preset measurement conditions (20 presets × 5 coherent frequencies × 4 amplitude levels), touch held throughout. Frequencies: 140.625, 890.625, 5015.625, 14390.625, 20203.125 Hz. Each level lasts 1.024 s; log includes first/last block RMS, peak and non-fundamental residual. All conditions finite, bounded and mono-preserving; silence last-block RMS below 0.001. This is a single-bin spectral projection, not a full FFT or isolated alias measurement. Compression skips pow when ratio is exactly unity; no measured CPU improvement claimed. Native test runtime is not an ARM deadline benchmark.

### Next work by permanent ID
- RT-01/02/03: obtain official SDK scheduling contract and ARM toolchain; build and benchmark on target. Still blocked.
- DSP-01: obtain sampler reference recordings and fit filter/converter response.
- DSP-02/06: add full FFT, harmonic/alias separation using oversampled reference, compare FIR variants.
- DSP-03: impulse and bypass transition latency tests.
- DSP-04: compare continuity offset against dual quantizer, including rapid repeated changes.
- DSP-05: derive attack/release and pumping thresholds from stepped response; test quiet tails without touch release. Partial: sweep now available.
- OPT-01: profile stage-level cost, remove redundant inactive-state resets only with regression evidence.
- OPT-02: validate denormal behavior on ARM.
- QA-01: multifrequency residual and stepped levels now covered; full FFT and stereo transition matrix pending.
- QA-02/03: pinned SDK CI, reproducibility and hardware install tests.
- DOC-01: update measured limitations and final build instructions.
- FUT-01: optional tempo-synced vintage mode remains deferred.

Estimate: one or two substantial software passes for remaining measurable native work; hardware/reference dependencies are separate and cannot be scheduled reliably.

## Pass 10 — current status (supersedes earlier estimates)
44/44 strict native and UBSan/float-cast-overflow tests. Distortion, compressor and crusher inactive state clearing now occurs once per deactivation. Existing printed measurements unchanged in comparison before FFT addition. Added 60 full FFT conditions (20 presets × 3 coherent tones), Parseval check and separate in-band harmonic/non-harmonic RMS. Folded harmonics, noise and modulation are not uniquely identifiable from this measurement. Native benchmark covers 20 presets, 64-frame blocks, 640000 measured frames per preset; no paired baseline or ARM timing claim.

### Remaining work and acceptance
- RT-01 P0 blocked: verify SDK callback scheduling; stress mailbox under actual scheduling; no blocking audio path.
- RT-02 P0 blocked: obtain official SDK and ARM compiler; clean build and inspect ABI.
- RT-03 P0 blocked: measure worst-case on-device callback deadline, including transitions.
- DSP-01 P1 partial: fit vintage filters/converters to reference recordings; compare spectral response and noise.
- DSP-02 P1 partial: compare oversampled reference and FIR variants; quantify folded alias energy and CPU cost.
- DSP-03 P1 partial: measure full-chain impulse response and transition comb filtering; establish latency budget.
- DSP-04 P1 partial: compare dual quantizer reference against continuity offset on rapid changes and stereo dither.
- DSP-05 P1 partial: quantify attack/release and pumping from stepped levels, including quiet tails with touch held.
- DSP-06 P1 partial: full FFT now available; isolate alias with oversampled reference and explicit thresholds.
- OPT-01 P2 partial: inactive reset optimization implemented; paired repeated benchmarks and stage profiling pending.
- OPT-02 P2 partial: measure denormal timing on ARM.
- QA-01 P2 partial: FFT and Parseval covered; add spectral regression thresholds and stereo transitions.
- QA-02 P2 partial: pin SDK/toolchain and verify clean build hashes.
- QA-03 P2 blocked: install on hardware, verify touch/tempo/lifecycle/audio and dropouts.
- DOC-01 P2 partial: reconcile measured results and final build instructions after target validation.
- FUT-01 P3 deferred: optional tempo-synced vintage mode, only with user approval.

Next: paired benchmark and impulse/quantizer tests; then reference and target validation. No reliable fixed number of passes until dependencies are available.

## Pass 11 — current status
46/46 native and UBSan/float-cast-overflow tests. Removed unused rawHeld_ state and writes. Added 27 impulse conditions (three sample rates, three saturation types, three drives) and 1000 stereo BITS transitions comparing in-place and disjoint buffers bit exactly. Idle impulse is exact; active peak is at sample 4 in all tested conditions. Energy centroid varies substantially (up to 343.49 samples), reflecting tails, not a fixed delay. Paired native benchmark: five alternating runs per revision, pass 9 versus pass 11, median of per-preset percentage changes +0.19%; no demonstrated overall speedup. Raw runs in benchmark-comparison.csv.

### Remaining tasks and acceptance criteria (supersedes earlier status)
| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; verify mailbox under real callback concurrency, no audio blocking. |
| RT-02 | P0 | Blocked | Obtain official SDK and ARM compiler; clean build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time on NTS-3 including preset transitions; below device deadline. |
| DSP-01 | P1 | Partial | Obtain reference sampler recordings; fit filter and converter response. |
| DSP-02 | P1 | Partial | Compare FIR variants with oversampled reference; quantify alias reduction and cost. |
| DSP-03 | P1 | Advanced | Impulse peak measured; investigate long tails and transition comb filtering, establish latency budget. |
| DSP-04 | P1 | Partial | Stereo and in-place stress passed; compare continuity offset with dual quantizer and measure discontinuities. |
| DSP-05 | P1 | Partial | Measure attack/release and pumping with touch held, establish thresholds. |
| DSP-06 | P1 | Partial | Isolate folded alias using oversampled reference; FFT residual alone insufficient. |
| OPT-01 | P2 | Partial | Paired native benchmark done; profile stage hotspots and demonstrate repeatable gains. |
| OPT-02 | P2 | Blocked | Measure denormal behavior on ARM. |
| QA-01 | P2 | Partial | Add quantitative spectral regression thresholds and transition artifact tests. |
| QA-02 | P2 | Partial | Pin SDK/toolchain; compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile measured results and final target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next consolidated native pass: oversampled reference, transition artifact metrics and dynamic thresholds. Target and reference validation remain separate dependencies; no credible fixed remaining pass count.

## Pass 12 — current status
47/47 native and UBSan/float-cast-overflow tests. Added coherent 64x reference projection for the isolated fast_tanh + 2x FIR stage at 10 kHz, amplitude 0.9, four drives. At the folded 18 kHz bin, reference amplitude < 1e-6 and FIR reduction versus direct base-rate shaping is 8.93–12.22 dB. This measures a single folded bin, not total alias energy or the full chain. Regression threshold: FIR amplitude < 95% of raw amplitude. No production DSP changes in this pass.

### Remaining work (permanent IDs)
| ID | Status | Next action / acceptance |
|---|---|---|
| RT-01 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | Blocked | Obtain SDK and ARM compiler; clean build and ABI inspection. |
| RT-03 | Blocked | Measure worst-case target callback time below deadline. |
| DSP-01 | Partial | Fit vintage response to reference recordings. |
| DSP-02 | Partial | Compare FIR variants across frequency/drive grid, quantify total alias and CPU. |
| DSP-03 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | Partial | Compare dual quantizer against continuity offset with discontinuity metrics. |
| DSP-05 | Partial | Measure attack/release and pumping with touch held; establish thresholds. |
| DSP-06 | Partial | Extend isolated reference to all nonlinear stages and multiple folded bins. |
| OPT-01 | Partial | Stage profiling and repeated paired benchmarks. |
| OPT-02 | Blocked | Measure denormal timing on ARM. |
| QA-01 | Partial | Extend single-bin regression to full spectral and dynamic thresholds. |
| QA-02 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | Partial | Final measured limitations and target build instructions. |
| FUT-01 | Deferred | Optional BPM vintage mode only with user approval. |

Next: transition and dynamic metrics, then multi-bin reference comparison. No fixed pass count; target and reference dependencies remain.

## Pass 13 — current status
49 native and sanitizer tests passed. Held-touch gate attack (90%) 7.01–7.02 ms, release (10%) 388.57–388.62 ms across 44.1/48/96 kHz. Constant-input stereo BITS transition peak delta 0.371302, including dither and other active stages. Threshold 0.5 is a coarse regression guard, not an audibility criterion. No production DSP change.

All permanent IDs in pass 12 remain open with their stated acceptance criteria. DSP-05: gate timing now measured; next isolate compressor gain and AGC pumping with level steps. DSP-04: compare current offset against a dual quantizer with identical dither and input; reduce peak delta without changing steady-state spectrum. QA-01: tighten thresholds after comparative measurements. DSP-02/06: extend reference to multiple frequencies and nonlinear stages. RT-01/02/03, OPT-02 and QA-03 remain blocked on SDK/toolchain/hardware. DSP-01 requires reference recordings. DSP-03, OPT-01, QA-02 and DOC-01 retain pass 12 acceptance criteria; FUT-01 remains deferred. Next consolidated pass: dual quantizer experiment, compressor/AGC gain traces, multi-bin spectral reference. No reliable fixed pass count.

## Pass 14 — current status
Production crusher now crossfades old/new quantizers at shared sample captures using the same normalized TPDF draw. Steady-state quantization retains the previous arithmetic. Native and UBSan/float-cast-overflow: 49/49 each. Existing constant-input transition peak fell from 0.371302 to 0.291746 (21.4%); this includes other stages and is not an audibility metric. Rapid retargeting can restart from the previous target rather than the exact current blend; additional continuity work is needed. No ARM build.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Compare FIR variants across frequency/drive grid and CPU cost. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | In fx.h crusher, handle rapid retarget continuity and compare isolated steady-state spectra and peak deltas. |
| DSP-05 | P1 | Partial | Isolate compressor/AGC gain traces, attack/release and pumping. |
| DSP-06 | P1 | Partial | Extend oversampled reference to multiple folded bins and nonlinear stages. |
| OPT-01 | P2 | Partial | Profile stage hotspots; paired benchmark including dual quantizer transitions. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next consolidated pass: rapid retarget continuity, isolated quantizer tests, compressor/AGC traces and profiling. No reliable fixed pass count; target and reference dependencies remain.

## Pass 15 — current status
Latest requested BITS is coalesced until the running fade completes; no mid-fade restart. Two quantizers maximum. Native and UBSan: 50/50 each. Existing peak metric worsened from 0.291746 to 0.345763; do not claim overall audio improvement. Rapid retarget convergence test passes. Intermediate requests may be skipped; latency increases.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Compare FIR variants across frequency/drive grid and CPU cost. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | In fx.h crusher, queued latest-target transition implemented; improve peak delta (0.345763 vs 0.291746), measure request latency and isolated spectra. |
| DSP-05 | P1 | Partial | Isolate compressor/AGC gain traces, attack/release and pumping. |
| DSP-06 | P1 | Partial | Extend oversampled reference to multiple folded bins and nonlinear stages. |
| OPT-01 | P2 | Partial | Profile stage hotspots; paired benchmark including dual quantizer transitions. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next: compare queued fade with continuous weighted retarget or bounded offset; measure peak delta and latency, then isolate compressor/AGC and profile CPU. ARM and hardware remain blocked.

## Pass 16 — current status

Independent BITS fade coefficient, 4 ms time constant (previously 8 ms); 99.9% settling approximately 27.6 ms per fade instead of 55.3 ms. Native and UBSan 50/50. Peak threshold tightened to pass 15 baseline; rapid convergence limited to 3000 samples in test.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Compare FIR variants across frequency/drive grid and CPU cost. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | In fx.h crusher, 4 ms time constant selected from sweep; peak 0.344443, convergence 2544 samples in rapid test. Still worse than pass 14 (0.291746); compare continuous retarget and isolated spectra. |
| DSP-05 | P1 | Partial | Isolate compressor/AGC gain traces, attack/release and pumping. |
| DSP-06 | P1 | Partial | Extend oversampled reference to multiple folded bins and nonlinear stages. |
| OPT-01 | P2 | Partial | Profile stage hotspots; paired benchmark including dual quantizer transitions. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next: continuous retarget comparison, isolated AGC/compressor traces, transition CPU benchmark. Hardware and SDK blockers unchanged.

## Pass 17 — current status

Rollback to pass 14 DSP and test baseline after failed continuous-offset experiment. 49 native and sanitizer tests pass; queued-policy-specific test removed because policy reverted. Peak threshold tightened to 0.30.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Compare FIR variants across frequency/drive grid and CPU cost. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | Pass 14 restored: peak 0.291746; continuous offset candidate rejected (0.370253). Design isolated retarget test with fixed dither seed and capture-aligned requests; require peak <= 0.30 and bounded convergence before promotion. |
| DSP-05 | P1 | Partial | Isolate compressor/AGC gain traces, attack/release and pumping. |
| DSP-06 | P1 | Partial | Extend oversampled reference to multiple folded bins and nonlinear stages. |
| OPT-01 | P2 | Partial | Profile stage hotspots; paired benchmark including dual quantizer transitions. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |


Next: isolated retarget experiment, independent AGC/compressor traces, transition CPU benchmark. Do not promote candidates that fail the peak threshold. ARM and hardware remain blocked.

## Pass 18 — current status

AGC power-domain clamp; independent compressor/AGC gain test. 50/50 native and UBSan/float-cast tests. BITS architecture unchanged.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Compare FIR variants across frequency/drive grid and CPU cost. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | Pass 14 restored: peak 0.291746; continuous offset candidate rejected (0.370253). Design isolated retarget test with fixed dither seed and capture-aligned requests; require peak <= 0.30 and bounded convergence before promotion. |
| DSP-05 | P1 | Partial | Gain bounds and 3 s silence recovery verified at 44.1/48/96 kHz. Next: measure step attack/release and pumping under alternating levels; require bounded gain and rate-consistent timing. |
| DSP-06 | P1 | Partial | Extend oversampled reference to multiple folded bins and nonlinear stages. |
| OPT-01 | P2 | Partial | AGC skips division/sqrt when gain is clamped. Native benchmark recorded; next paired repeated benchmark and transition profiling; require no significant regression. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next: multiband nonlinear alias reference, dynamic step/pumping measurements, paired CPU benchmark. ARM/SDK/hardware remain blocked.

## Pass 19 — current status

Shared stereo compressor makeup gain; 18 isolated nonlinear spectral conditions. 51/51 native and UBSan/float-cast tests. BITS architecture unchanged.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Obtain SDK scheduling contract; stress mailbox under actual callback concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and ABI inspection. |
| RT-03 | P0 | Blocked | Measure worst-case callback time including transitions below hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters and converters to reference recordings. |
| DSP-02 | P1 | Partial | Existing FIR reduces selected folded bins by 8.11–16.24 dB across 18 isolated conditions; compare alternative FIRs and passband loss before promotion. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | Pass 14 restored: peak 0.291746; continuous offset candidate rejected (0.370253). Design isolated retarget test with fixed dither seed and capture-aligned requests; require peak <= 0.30 and bounded convergence before promotion. |
| DSP-05 | P1 | Partial | Gain bounds and 3 s silence recovery verified at 44.1/48/96 kHz. Next: measure step attack/release and pumping under alternating levels; require bounded gain and rate-consistent timing. |
| DSP-06 | P1 | Partial | Three static nonlinear shapes tested at 9/10/11 kHz, two drives, 64x reference. Extend to full production stages, feedback distortion and exciter. |
| OPT-01 | P2 | Partial | AGC skips division/sqrt when gain is clamped. Native benchmark recorded; next paired repeated benchmark and transition profiling; require no significant regression. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Partial | Add isolated quantizer and dynamic regression thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile final measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next: dynamic step/pumping measurements, paired CPU benchmark, full-chain spectral reference. ARM/SDK/hardware remain blocked.

## Pass 20 — current status

Production compressor combines parallel mix and fade into a shared effective stereo gain (algebraically equivalent, floating-point rounding differs). Alternating 0.025/0.8 amplitude at 1 kHz every 0.5 s, at three sample rates, verifies bounded gains and per-sample gain steps. Native benchmark recorded, no paired speedup claim.

| ID | Priority | Status | Next action / acceptance |
|---|---|---|---|
| RT-01 | P0 | Blocked | Verify official SDK callback scheduling and stress mailbox under actual concurrency. |
| RT-02 | P0 | Blocked | Obtain SDK/toolchain; clean ARM build and inspect ABI. |
| RT-03 | P0 | Blocked | Measure worst-case callback duration including transitions against hardware deadline. |
| DSP-01 | P1 | Partial | Fit vintage filters/converters to reference recordings; compare spectra and levels. |
| DSP-02 | P1 | Partial | Compare FIR variants, passband loss and CPU; retain current filter unless improved. |
| DSP-03 | P1 | Advanced | Measure transition comb filtering and impulse tails. |
| DSP-04 | P1 | Advanced | Keep pass 14 architecture; isolated retarget test with fixed seed; peak <= 0.30 and bounded convergence. |
| DSP-05 | P1 | Advanced | Alternating level gain steps bounded; measure settling times and audible pumping separately. |
| DSP-06 | P1 | Partial | Full-chain oversampled reference, feedback distortion and exciter; separate intentional crusher alias. |
| OPT-01 | P2 | Partial | Shared effective compressor gain; paired repeated benchmark and transition profiling; no significant regression. |
| OPT-02 | P2 | Blocked | Measure denormal timing on ARM. |
| QA-01 | P2 | Advanced | Gain step thresholds 0.03 compressor / 0.01 AGC; add isolated quantizer and spectral thresholds. |
| QA-02 | P2 | Partial | Pin SDK/toolchain and compare clean build hashes. |
| QA-03 | P2 | Blocked | Hardware install, touch, tempo, lifecycle and dropout tests. |
| DOC-01 | P2 | Partial | Reconcile measured limitations and target build instructions. |
| FUT-01 | P3 | Deferred | Optional BPM vintage mode only with user approval. |

Next: paired CPU benchmark, full-chain spectral reference, dynamic settling. No reliable remaining pass count until SDK/hardware access.

## Pass 21 — current status

`fx.h::fast_tanh` returns exact plateau values directly, avoiding rational evaluation outside ±3. `tests/test_dsp.cpp::saturationPlateauTest` compares 20,001 finite grid points exactly; `dynamicRecoveryTimeTest` measures threshold crossing and last excursion on silence at three rates. 54 native and UBSan tests pass. Paired native benchmark: three alternating runs per version, mean of 20 preset timings per run, median 133.4145 ns/frame (20) versus 119.7185 (21), -10.27%; not an ARM result. Full-chain spectral reference not completed.

| ID | Priority | Status | Files / next action and acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official SDK scheduling and concurrent mailbox stress | 1–2 sessions after SDK access |
| RT-02 | P0 | Blocked | Makefile: official ARM build and ABI check | 1 session after toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case target callback deadline | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h vintage profiles: reference recordings and spectral fit | 2–4 sessions after references |
| DSP-02 | P1 | Partial | Decimator2x: compare passband and alias rejection with CPU | 1–2 sessions |
| DSP-03 | P1 | Advanced | fx.h delays: transition comb and impulse tails | 1 session |
| DSP-04 | P1 | Advanced | crusher: isolated retarget, peak <=0.30 | 1–2 sessions |
| DSP-05 | P1 | Advanced | dynamicRecoveryTimeTest: measured attack50 ~4.15ms, release99 ~345ms, AGC within 1% ~1.39s; listening still needed | 1 session |
| DSP-06 | P1 | Partial | tests/test_dsp.cpp: full-chain reference, separate intentional crusher alias | 2–3 sessions |
| OPT-01 | P2 | Advanced | fast_tanh plateau; repeat target benchmark and transition profiling | 1–2 sessions |
| OPT-02 | P2 | Blocked | zapDenormal: target timing | 1 hardware session |
| QA-01 | P2 | Advanced | isolated quantizer and spectral thresholds | 1 session |
| QA-02 | P2 | Partial | Makefile: pin SDK and compare clean ARM hashes | 1 session after SDK |
| QA-03 | P2 | Blocked | install and hardware dropout/lifecycle tests | 1–2 sessions |
| DOC-01 | P2 | Partial | README: final target limitations and instructions | 1 session |
| FUT-01 | P3 | Deferred | BPM vintage mode only with approval | not estimated |

## Pass 22 — current status

`fx.h::distort` uses the exact linear-region ADAA integral (midpoint), avoiding cancellation and division. FIR coefficients unchanged; `firResponseTest` validates eight frequencies against analytic response (error <2e-6). `distortionExciterMatrixTest` checks nine two-tone configurations and silence recovery. 56 native and sanitizer tests pass. No full-chain spectral reference or paired CPU improvement established. ARM compiler unavailable.

| ID | Priority | Status | Files / next action and acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official SDK scheduling and concurrent mailbox stress | 1–2 sessions after SDK access |
| RT-02 | P0 | Blocked | Makefile: official ARM build and ABI check | 1 session after toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case target callback deadline | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h vintage profiles: reference recordings and spectral fit | 2–4 sessions after references |
| DSP-02 | P1 | Partial | Decimator2x: analytic response verified at 8 frequencies; compare alternate coefficients and CPU | 1–2 sessions |
| DSP-03 | P1 | Advanced | fx.h delays: transition comb and impulse tails | 1 session |
| DSP-04 | P1 | Advanced | crusher: isolated retarget, peak <=0.30 | 1–2 sessions |
| DSP-05 | P1 | Advanced | dynamicRecoveryTimeTest: measured attack50 ~4.15ms, release99 ~345ms, AGC within 1% ~1.39s; listening still needed | 1 session |
| DSP-06 | P1 | Partial | tests/test_dsp.cpp: two-tone distortion/exciter stability at 3 rates and 3 types passed; full-chain spectral reference still needed | 2–3 sessions |
| OPT-01 | P2 | Advanced | fast_tanh plateau and ADAA linear-region division removal; paired benchmark and transition profiling needed | 1–2 sessions |
| OPT-02 | P2 | Blocked | zapDenormal: target timing | 1 hardware session |
| QA-01 | P2 | Advanced | isolated quantizer and spectral thresholds | 1 session |
| QA-02 | P2 | Partial | Makefile: pin SDK and compare clean ARM hashes | 1 session after SDK |
| QA-03 | P2 | Blocked | install and hardware dropout/lifecycle tests | 1–2 sessions |
| DOC-01 | P2 | Partial | README: final target limitations and instructions | 1 session |
| FUT-01 | P3 | Deferred | BPM vintage mode only with approval | not estimated |


## Pass 23 — consolidated robustness and regression

`Fx::init` rejects nonfinite or out-of-range rates (fallback 48 kHz, upper guard 384 kHz); `Fx::setTouchActive` retains last valid coordinate independently; `Fx::process` shares stereo dry alignment coefficient. `invalidControlTest` and `fullChainPartitionTest` pass, including 60 scene/rate configurations with exact block partition equality. 58 native and UBSan tests pass. FIR and BITS algorithms unchanged. No paired CPU gain or full-chain spectral reference demonstrated. ARM compiler absent. Remaining estimates are planning estimates, not measured durations.

| ID | Priority | Status | Files / next action and acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official SDK scheduling and concurrent mailbox stress | 1–2 sessions after SDK access |
| RT-02 | P0 | Blocked | Makefile: official ARM build and ABI check | 1 session after toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case target callback deadline | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h vintage profiles: reference recordings and spectral fit | 2–4 sessions after references |
| DSP-02 | P1 | Partial | Decimator2x: analytic response verified at 8 frequencies; compare alternate coefficients and CPU | 1 consolidated session |
| DSP-03 | P1 | Advanced | fx.h delays: transition comb and impulse tails | 1 session |
| DSP-04 | P1 | Advanced | crusher: isolated retarget, peak <=0.30 | 1 consolidated session |
| DSP-05 | P1 | Advanced | dynamicRecoveryTimeTest: measured attack50 ~4.15ms, release99 ~345ms, AGC within 1% ~1.39s; listening still needed | 1 session |
| DSP-06 | P1 | Partial | tests/test_dsp.cpp: two-tone distortion/exciter stability at 3 rates and 3 types passed; full-chain spectral reference still needed | 1–2 consolidated sessions |
| OPT-01 | P2 | Advanced | fast_tanh plateau and ADAA linear-region division removal; shared stereo alignment coefficient; paired benchmark and transition profiling needed | 1 consolidated session |
| OPT-02 | P2 | Blocked | zapDenormal: target timing | 1 hardware session |
| QA-01 | P2 | Advanced | invalid controls and full-chain partition invariance passed; isolated quantizer and spectral thresholds | 1 session |
| QA-02 | P2 | Partial | Makefile: pin SDK and compare clean ARM hashes | 1 session after SDK |
| QA-03 | P2 | Blocked | install and hardware dropout/lifecycle tests | 1 consolidated session |
| DOC-01 | P2 | Partial | README: final target limitations and instructions | 1 session |
| FUT-01 | P3 | Deferred | BPM vintage mode only with approval | not estimated |


## Pass 24 — consolidated spectral work

Decimator2x: selected coefficients -0.0625, 0.3125, 0.5 (symmetric). Same state and delay; analytical maximum passband error 0.0625 versus 0.183321 (0–16 kHz), stopband peak 0.0625 versus 0.178069 (32–48 kHz), at 96 kHz internal. Folded harmonic attenuation 9.14–28.46 dB across 18 conditions. Full-chain DFT fingerprints across 60 configurations are descriptive, not independent reference validation. BITS peak unchanged 0.291746. 60 native and sanitizer tests passed. No paired CPU claim; ARM and listening remain blocked. Quantizer isolation and transition comb measurements remain open. Two consolidated local lots remain planned, not guaranteed.

| ID | Priority | Status | Files / next action and acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official SDK scheduling and concurrent mailbox stress | 1–2 sessions after SDK access |
| RT-02 | P0 | Blocked | Makefile: official ARM build and ABI check | 1 session after toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case target callback deadline | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h vintage profiles: reference recordings and spectral fit | 2–4 sessions after references |
| DSP-02 | P1 | Partial | Decimator2x: three equal-latency candidates compared; selected ±0.0625/0.3125/0.5 taps; hardware listening and CPU pending | 1 consolidated session |
| DSP-03 | P1 | Advanced | fx.h delays: transition comb and impulse tails | 1 session |
| DSP-04 | P1 | Advanced | crusher: isolated retarget, peak <=0.30 | 1 consolidated session |
| DSP-05 | P1 | Advanced | dynamicRecoveryTimeTest: measured attack50 ~4.15ms, release99 ~345ms, AGC within 1% ~1.39s; listening still needed | 1 session |
| DSP-06 | P1 | Partial | tests/test_dsp.cpp: two-tone distortion/exciter stability at 3 rates and 3 types passed; 60 full-chain spectral fingerprints recorded; independent ideal reference still needed | 1–2 consolidated sessions |
| OPT-01 | P2 | Advanced | fast_tanh plateau and ADAA linear-region division removal; shared stereo alignment coefficient; paired benchmark and transition profiling needed | 1 consolidated session |
| OPT-02 | P2 | Blocked | zapDenormal: target timing | 1 hardware session |
| QA-01 | P2 | Advanced | invalid controls and full-chain partition invariance passed; spectral power bounds added; isolated quantizer thresholds remain | 1 session |
| QA-02 | P2 | Partial | Makefile: pin SDK and compare clean ARM hashes | 1 session after SDK |
| QA-03 | P2 | Blocked | install and hardware dropout/lifecycle tests | 1 consolidated session |
| DOC-01 | P2 | Partial | README: final target limitations and instructions | 1 session |
| FUT-01 | P3 | Deferred | BPM vintage mode only with approval | not estimated |


## Pass 25 — quantizer and regression

Moved quantize to namespace scope for direct testing; reciprocal computed exactly by integer shift and power-of-two scaling for valid bit depths. Independent double precision oracle covers 921150 input combinations (2–16 bits, both ladder modes, 2049 inputs, 15 noise values); rounding boundaries within 0.005 code units excluded from equality check. 61 native and sanitizer tests passed. No new dynamic algorithm or CPU gain claim. Remaining local work includes final documentation/build checks and unresolved spectral/transition characterization.

| ID | Priority | Status | Files / next action and acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official SDK scheduling and concurrent mailbox stress | 1–2 sessions after SDK access |
| RT-02 | P0 | Blocked | Makefile: official ARM build and ABI check | 1 session after toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case target callback deadline | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h vintage profiles: reference recordings and spectral fit | 2–4 sessions after references |
| DSP-02 | P1 | Partial | Decimator2x: three equal-latency candidates compared; selected ±0.0625/0.3125/0.5 taps; hardware listening and CPU pending | 1 consolidated session |
| DSP-03 | P1 | Advanced | fx.h delays: transition comb and impulse tails | 1 session |
| DSP-04 | P1 | Advanced | crusher: isolated quantizer oracle passed; rapid retarget remains open, peak <=0.30 | 1 consolidated session |
| DSP-05 | P1 | Advanced | dynamicRecoveryTimeTest: measured attack50 ~4.15ms, release99 ~345ms, AGC within 1% ~1.39s; listening still needed | 1 session |
| DSP-06 | P1 | Partial | tests/test_dsp.cpp: two-tone distortion/exciter stability at 3 rates and 3 types passed; 60 full-chain spectral fingerprints recorded; independent ideal reference still needed | 1–2 consolidated sessions |
| OPT-01 | P2 | Advanced | fast_tanh plateau and ADAA linear-region division removal; shared stereo alignment coefficient; power-of-two reciprocal removes quantizer division; paired benchmark and transition profiling needed | 1 consolidated session |
| OPT-02 | P2 | Blocked | zapDenormal: target timing | 1 hardware session |
| QA-01 | P2 | Advanced | invalid controls and full-chain partition invariance passed; spectral power bounds added; isolated quantizer oracle passed; rounding ties and dither spectrum remain | 1 session |
| QA-02 | P2 | Partial | Makefile: pin SDK and compare clean ARM hashes | 1 session after SDK |
| QA-03 | P2 | Blocked | install and hardware dropout/lifecycle tests | 1 consolidated session |
| DOC-01 | P2 | Partial | README: final target limitations and instructions | 1 session |
| FUT-01 | P3 | Deferred | BPM vintage mode only with approval | not estimated |

## Pass 26 — local consolidation / target handoff

62 tests passed on GCC, Clang and GCC UBSan/float-cast-overflow. Exact symmetric half-code ties checked at 2–15 bits. Fixed misleading indentation in existing tests; production DSP unchanged. `make sanitize` instruments both C and C++ and is used by native CI (CI itself not run here). Native benchmark recorded; no paired gain claim. See VALIDATION_HARDWARE.md for release gates. No ARM compiler available. Local consolidation ends here; outstanding research is not marked complete.

| ID | Priority | Status | Files / acceptance | Estimate |
|---|---|---|---|---|
| RT-01 | P0 | Blocked | unit.cc: official scheduling and mailbox stress | 1–2 sessions with SDK |
| RT-02 | P0 | Blocked | official SDK ARM build and ABI | 1 session with toolchain |
| RT-03 | P0 | Blocked | unit_render: worst-case deadline on target | 1–2 hardware sessions |
| DSP-01 | P1 | Partial | fx.h: match vintage reference recordings | 2–4 sessions with references |
| DSP-02 | P1 | Advanced | Decimator2x: listening and target CPU | 1 hardware session |
| DSP-03 | P1 | Advanced | delays: transition comb and impulse tails | 1 research session |
| DSP-04 | P1 | Advanced | quantize: rapid retarget and dither spectrum; preserve peak <=0.30 | 1–2 research sessions |
| DSP-05 | P1 | Advanced | dynamics: listening and pumping | 1 hardware session |
| DSP-06 | P1 | Partial | independent full-chain spectral reference | 1–2 research sessions |
| OPT-01 | P2 | Advanced | paired transition CPU profiling | 1 session |
| OPT-02 | P2 | Blocked | target denormal timing | 1 hardware session |
| QA-01 | P2 | Advanced | exact symmetric ties passed; asymmetric ties and dither remain | 1 research session |
| QA-02 | P2 | Partial | Makefile native sanitizer target done; pin SDK and compare ARM hashes | 1 session with SDK |
| QA-03 | P2 | Blocked | install and lifecycle/dropout tests | 1 hardware session |
| DOC-01 | P2 | Local complete | README and VALIDATION_HARDWARE.md; update after target results | 1 session after validation |
| FUT-01 | P3 | Deferred | optional BPM vintage mode | not estimated |

## Audit post-passe 26 — réouverture du backlog

Voir [TODO_AUDIT.md](TODO_AUDIT.md) pour la liste consolidée des risques et corrections, critères de clôture, lots et dépendances. Les statuts de cet audit priment sur les anciennes conclusions de consolidation. Aucun changement de code dans cette livraison.
