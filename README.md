# CRADOSSE v1.24.0 — NTS-3 genericfx

**CRADOSSE** is a custom stereo 48 kHz `genericfx` unit for the **Korg Nu:Tekt NTS-3 kaoss pad kit** (logue SDK v2), designed as a permanent **Insert / Master Bus colorizer**. It chains 2× oversampled Tube/Tape/Transistor saturation, anti-aliased ADAA distortion, parallel VCA/opto-style bus compression, a mid/side vintage sampler crusher (4–16 bit with classic clock flavors like MPC60, S950, SP-1200, and Mirage), adaptive noise gating, AGC, and a unity-gain soft clipper. It ships with **20 curated presets** across 5 banks, leaves Touchpad X/Y unassigned and immune to raw touch events so other NTS-3 FX slots can be played freely, and maps **DRIVE** to the **FX DEPTH** slider.

The installable file is `cradosse.nts3unit` (user effect unit, not device firmware or a firmware update).

## Version

**v1.24.0** (`0x00011800U`)

Developer ID: `DD72` (`0x44443732U`, four ASCII characters).

## Parameters

**PRESETS** is the first parameter. It shows the current preset name and loads that preset when changed. If you modify any parameter away from the preset default, an asterisk `*` appears after the preset name (e.g. `CLEAN*`, `SP1200*`).

| # | Name | Type | Range | Role |
|---|------|------|-------|------|
| 0 | **PRESETS** | strings | 0–19 | Preset name (with `*` when modified) |
| 1 | DRIVE | % | 0–100 | Saturation drive (mapped to FX DEPTH slider, linear) |
| 2 | TYPE | strings | 0–2 | TUBE / TAPE / TRANS |
| 3 | DIST | % | 0–100 | Distortion drive |
| 4 | TONE | % | 0–100 | Distortion tone 500 Hz–16 kHz |
| 5 | COMP | % | 0–100 | Parallel compression amount (also raises ratio) |
| 6 | MIX | % | 0–100 | Parallel compression mix |
| 7 | RATE | % | 0–100 | Sample-rate reduction |

Bit depth is set by the preset and is not a separate parameter.

## Insert / Bus Routing on NTS-3

`CRADOSSE` is configured by default as an **Insert / Master Bus colorizer**:
- **Touchpad X and Y are unassigned by default** (`none`), and raw touchpad events (`unit_touch_event`) are ignored (no hidden XY morph, no accidental double-tap scene switch) so you can freely play other FX slots on the pad while `CRADOSSE` stays locked on your bus.
- **FX DEPTH slider** controls **DRIVE** (`0–100`, linear) to dial overall analog saturation warmth on the fly.
- **Recommended slot placement:** `FX4` (master bus / resampler glue) or `FX1` (source preamp / tone shaper), always in **series** (avoid pure parallel routing with un-delayed dry due to the ~2-sample 2× oversampling FIR latency).

## How to use presets

- Turn the **PRESETS** parameter knob to choose a preset (0 to 19).
- You can still tweak any parameter after loading a preset (or manually assign X/Y on the NTS-3 if desired). The preset name will indicate `NAME*`. The next preset change overwrites them.

## Presets (20)

Values are: **DRIVE / TYPE / DIST / TONE / COMP / MIX / RATE / Bits**.

### Banque 1 : Studio & Warmth
| # | Name | Values | Description |
|---|------|--------|-------------|
| 0 | CLEAN | 22 / Tube / 0 / 68 / 15 / 41 / 0 / 16 | Studio tube preamp & subtle parallel opto-compression. Transparent boot default. |
| 1 | VOCAL | 28 / Tube / 6 / 82 / 45 / 33 / 0 / 16 | Air presence boost (Tone 82) + leveling compression to make vocals and leads pop forward. |
| 2 | TAPE | 42 / Tape / 10 / 58 / 30 / 47 / 6 / 14 | Master reel-to-reel tape saturation with subtle analog flutter and high-frequency head damping. |
| 3 | DRUM | 48 / Tape / 22 / 52 / 78 / 39 / 4 / 16 | Heavy parallel compression bus glue (COMP 78) + tape drive for punchy, sustained drums. |

### Banque 2 : Vintage Analog Color & Crunch
| # | Name | Values | Description |
|---|------|--------|-------------|
| 4 | CASSET | 58 / Tape / 16 / 46 / 38 / 51 / 12 / 12 | 4-track lo-fi cassette tape: hot tape saturation, darker analog damping, nostalgic wobble. |
| 5 | SUB808 | 44 / Tube / 12 / 64 / 62 / 43 / 0 / 16 | Tuned for 808s and bass: 2nd harmonic tube overtones cut through small speakers while keeping 5 Hz sub clean. |
| 6 | ACID | 68 / Trans / 48 / 76 / 36 / 47 / 16 / 12 | Piercing diode overdrive with high sparkle (Tone 76) for 303 acid lines and resonant synth leads. |
| 7 | RODENT | 74 / Trans / 62 / 44 / 42 / 50 / 18 / 12 | Classic vintage op-amp hard-clipping distortion (RAT style pedal crunch) with sustained body. |

### Banque 3 : Samplers de Légende
| # | Name | Values | Description |
|---|------|--------|-------------|
| 8 | MPC60 | 36 / Trans / 12 / 60 / 26 / 42 / 32 / 12 | Akai MPC60 (1988): 12-bit ZOH downsampling (40 kHz nominal at default RATE), crisp transistor DAC punch, classic boom-bap boom. |
| 9 | S950 | 46 / Tape / 18 / 50 / 32 / 46 / 44 / 12 | Akai S950 (1988): 12-bit tape-warmth analog input stage (48 kHz nominal at default RATE), round analog filtering. |
| 10 | SP1200 | 54 / Trans / 24 / 38 / 34 / 48 / 58 / 12 | E-mu SP-1200 (1985): 12-bit gritty transistor DAC, dark filtering (38%), crunchy vintage ring (26.04 kHz nominal at default RATE). |
| 11 | MIRAGE | 48 / Trans / 20 / 42 / 28 / 46 / 52 / 8 | Ensoniq Mirage (1984): 8-bit vintage sampler grain with Curtis-style analog filter character. |

### Banque 4 : Lo-Fi Digital & Chiptune
| # | Name | Values | Description |
|---|------|--------|-------------|
| 12 | RADIO | 62 / Trans / 38 / 28 / 55 / 55 / 38 / 10 | Telephone / AM radio: bandpass-style boxy midrange with crunchy drive; great for intro drops and breaks. |
| 13 | GAME8 | 42 / Trans / 18 / 72 / 22 / 49 / 65 / 8 | Chiptune 8-bit: bright Game Boy / NES style square-wave downsampling with sparkling presence. |
| 14 | LOFI8 | 48 / Tape / 24 / 40 / 34 / 49 / 62 / 8 | Retro 8-bit sampler: darker, warmer 8-bit sample reduction with symmetric dither and tape compression. |
| 15 | CRUSH4 | 68 / Trans / 44 / 28 / 32 / 52 / 76 / 4 | Raw 4-bit sampler crusher: heavy staircase quantization for aggressive, percussive step texture. |

### Banque 5 : Heavy Distortion & Destruction
| # | Name | Values | Description |
|---|------|--------|-------------|
| 16 | FUZZ | 65 / Trans / 55 / 40 / 40 / 51 / 22 / 12 | Dense transistor fuzz with thick sustain and stage-aware dynamic stereo widening (+12%). |
| 17 | PUNCH | 38 / Tube / 18 / 62 / 75 / 40 / 0 / 16 | Aggressive VCA compressor slam with tube drive for extreme dynamic impact and punch. |
| 18 | HEAVY | 84 / Tube / 70 / 52 / 65 / 44 / 46 / 10 | Saturated tube into ADAA distortion with 10-bit grit for aggressive industrial synths and drums. |
| 19 | DEST | 92 / Trans / 86 / 34 / 60 / 50 / 78 / 6 | Total sound destruction: high drive, 6-bit clipping, and heavy sample reduction with stabilized feedback. |

## DSP chain

Input → 2D XY morph with ~5 ms anti-pop slew (Pad X: broadband harmonic edge, Pad Y: input boost) → saturation with pre/de-emphasis (Tube / Tape+wow / Transistor) → ADAA1 distortion (contractive stable feedback + tone + 80 Hz clarity HP + smooth wet curve up to 100%) → parallel compression (ratio 4:1→20:1, 150 Hz SC HPF, RMS/powf every 8 samples, smoothed makeup) → mid/side vintage sampler crusher (Zero-Order Hold, 100% DAC bit-depth active even at RATE=0, TPDF dither, mono-exact) → adaptive noise gate (keyed on clean input, post-crusher for silent pauses, bypassed when idle) → progressive dynamic stereo width → smooth AGC (gate-locked, click-free bypass) → harmonic exciter (3.2 kHz high-pass sidechain, TYPE-crossfaded) → transparent 5 Hz DC block → NaN/Inf guard → unity-gain C1 soft clip.

## Comp Amount curve

COMP controls both threshold and ratio:

| COMP | Approx. ratio | Character |
|------|---------------|-----------|
| 0–25 | ~4:1 – 8:1 | Mild |
| 25–60 | ~8:1 – 14:1 | Classic parallel |
| 60–100 | ~14:1 – 20:1 | Aggressive |

Makeup gain affects the wet path only. MIX is a linear 0–100% wet control. Preset MIX values migrated to preserve the previous blend approximately.

## Build the genericfx unit

1. Copy `header.c`, `unit.cc`, `fx.h`, and `config.mk` into a copy of the official SDK's `platform/nts-3_kaoss/dummy-genericfx` project, keeping its SDK Makefile.
2. Keep the configured developer ID `DD72` in `header.c` for CRADOSSE builds; use your own developer ID for a separately distributed fork.
3. Run `make` to compile the unit, then `make install` to place `cradosse.nts3unit` in the SDK project's installation directory.

The repository's own Makefile runs local DSP tests; it does not build the
installable unit. The SDK's `make install` prepares the unit file locally;
it does not transfer it to the device.

Load `cradosse.nts3unit` onto the NTS-3 using the NTS-3 Sound Librarian.
Do not use a firmware updater or flash the intermediate `.bin` or `.hex` files.

Building requires logue SDK v2 and an ARM cross-compilation toolchain.
Running the unit requires NTS-3 device firmware ≥ 1.0.0.

## Local DSP tests

Run `make test` with a C++11 compiler. The tests cover DSP transitions, stereo
preservation, crusher crossfades, reset and NaN recovery, the distortion
high-pass response, sustained dither, soft clip monotonicity, audible tempo sync,
30 Hz sub-bass preservation, dynamic noise gating, and 2D touch morphing.

## Files

- `header.c` — unit header
- `unit.cc` — SDK callbacks, presets, qualified double-tap
- `fx.h` — DSP
- `comp_amount_curve.svg` — Comp Amount curve diagram
- `CHANGELOG_STEP3.md` — version history
- `LICENSE` — GNU General Public License v3.0

## License

This project is licensed under the **GNU General Public License v3.0** (GPL-3.0) — see the [LICENSE](LICENSE) file for details.

### DSP remediation pass 2
Crusher bit-depth changes ramp the quantization contribution. Saturation and exciter use midpoint averaging as an experimental alias-reduction measure; this is not full filtered oversampling. Native CI tests are provided; ARM performance and spectral validation remain pending.

### Pass 3 DSP validation
Saturation and exciter use 2x midpoint interpolation with a 9-tap half-band FIR decimator. The processed branch has two samples of decimator delay; this is not a fully latency-compensated oversampling architecture. A targeted 10 kHz nonlinear kernel test shows 5.94 dB less alias power at 18 kHz than midpoint averaging. Native tests: 35/35. Vintage presets remain artistic approximations. See REVIEW_FIXES.md for remaining hardware and spectral validation.

### Pass 4 DSP notes
The saturation and exciter now use filtered 2x processing (superseding the earlier midpoint-only description). The exciter main path is delayed by two samples at full saturation fade. Quantization is limited to signed N-bit codes, including dither. Vintage presets remain creative approximations, not calibrated hardware models. See REVIEW_FIXES.md for outstanding validation.

Pass 5: saturation dry branch delay is blended during activation and release; saturation filter state is cleared once on deactivation. Final bypass latency is not fully compensated.

### Pass 6 vintage profiles
Scenes 8–11 use fixed nominal clock anchors (40, 48, 26.04 and 30 kHz respectively), capped at host sample rate. RATE offsets the clock exponentially; host tempo does not override these four scenes. Other scenes retain the existing tempo mapping. First-order input and reconstruction filters use creative bandwidth fractions, not measured circuit responses. See ROADMAP.md.

## Pass 7
Partial final dry latency alignment during saturation fades; expanded scalar denormal cleanup; 41/41 native and sanitizer tests. Synthetic scene-index stereo stress at three sample rates and long-silence bypass recovery. See ROADMAP.md for outstanding tasks. No ARM build or hardware validation.

### Pass 8
BITS transition continuity offset replaces raw-to-quantized fade; actual factory preset tone/residual/silence matrix added. 42/42 native and sanitizer tests pass. See ROADMAP.md for remaining work. No ARM build or hardware validation.

### Native validation (pass 9)
`make test` includes a 20-preset, five-frequency, four-amplitude sweep with touch held. Logs report first/last block RMS, peak and non-fundamental residual. Residual is not an alias-only metric. ARM build and hardware timing remain unverified.

### Native profiling and FFT (pass 10)
`make clean && make benchmark` measures host throughput for all 20 presets (not ARM deadlines). `make test` includes a 2048-point FFT matrix and Parseval check. Non-harmonic energy includes modulation, noise and folded components; it is not an isolated alias measurement. See ROADMAP.md for outstanding work.

### Pass 11 native validation
46 tests pass, including 27 impulse conditions and stereo in-place BITS stress. See ROADMAP.md and benchmark-comparison.csv. Active impulse peak is four samples in the tested saturation configurations; this is not a universal latency guarantee. No overall native speedup established against pass 9. No ARM binary supplied.

### Pass 12 validation
`make test` includes a 64x coherent reference projection for the isolated saturation FIR; not a full-chain alias measurement.

## Pass 13 validation
49 native tests; gate timing and quantizer peak metrics added. See ROADMAP.md for limitations.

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

Pass 20: compressor mix/fade algebraically combined; native dynamic regression added. See ROADMAP.md.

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
