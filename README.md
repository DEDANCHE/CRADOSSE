# CRADOSSE v1.23.0 — NTS-3 genericfx

Custom `genericfx` effect unit for the Korg Nu:Tekt NTS-3 kaoss pad kit,
built with logue SDK v2. The installable file is `cradosse.nts3unit`.
It is a user effect unit, not device firmware or a firmware update.

## Version

**v1.23.0** (`0x00011700U`)

Developer ID: `DD72` (`0x44443732U`, four ASCII characters).

## Parameters

**PRESETS** is the first parameter. It shows the current preset name and loads that preset when changed. If you modify any parameter away from the preset default, an asterisk `*` appears after the preset name (e.g. `CLEAN*`, `SP1200*`).

| # | Name | Type | Range | Role |
|---|------|------|-------|------|
| 0 | **PRESETS** | strings | 0–19 | Preset name (with `*` when modified) |
| 1 | DRIVE | % | 0–100 | Saturation drive (mapped to Pad Y) |
| 2 | TYPE | strings | 0–2 | TUBE / TAPE / TRANS |
| 3 | DIST | % | 0–100 | Distortion drive (mapped to FX DEPTH slider) |
| 4 | TONE | % | 0–100 | Distortion tone (500 Hz to 16 kHz) |
| 5 | COMP | % | 0–100 | Parallel compression amount (also raises ratio) |
| 6 | MIX | % | 0–100 | Parallel compression mix |
| 7 | RATE | % | 0–100 | Sample-rate reduction (mapped to Pad X) |

Bit depth is set by the preset and is not a separate parameter.

## How to use presets

- Turn the **PRESETS** parameter knob to choose a preset (0 to 19).
- Or **double-tap** the pad (two quick taps < 125 ms within ~300 ms) to cycle to the next preset. Rhythmic performance and held touches do not falsely trigger preset changes.
- You can still tweak any parameter after loading a preset. The preset name will indicate `NAME*`. The next preset change overwrites them.

## Presets (20)

Values are: **DRIVE / TYPE / DIST / TONE / COMP / MIX / RATE / Bits**.

### Banque 1 : Studio & Warmth
| # | Name | Values | Description |
|---|------|--------|-------------|
| 0 | CLEAN | 22 / Tube / 0 / 68 / 15 / 35 / 0 / 16 | Studio tube preamp & subtle parallel opto-compression. Transparent boot default. |
| 1 | VOCAL | 28 / Tube / 6 / 82 / 45 / 25 / 0 / 16 | Air presence boost (Tone 82) + leveling compression to make vocals and leads pop forward. |
| 2 | TAPE | 42 / Tape / 10 / 58 / 30 / 45 / 6 / 14 | Master reel-to-reel tape saturation with subtle analog flutter and high-frequency head damping. |
| 3 | DRUM | 48 / Tape / 22 / 52 / 78 / 32 / 4 / 16 | Heavy parallel compression bus glue (COMP 78) + tape drive for punchy, sustained drums. |

### Banque 2 : Vintage Analog Color & Crunch
| # | Name | Values | Description |
|---|------|--------|-------------|
| 4 | CASSET | 58 / Tape / 16 / 46 / 38 / 52 / 12 / 12 | 4-track lo-fi cassette tape: hot tape saturation, darker analog damping, nostalgic wobble. |
| 5 | SUB808 | 44 / Tube / 12 / 64 / 62 / 38 / 0 / 16 | Tuned for 808s and bass: 2nd harmonic tube overtones cut through small speakers while keeping 5 Hz sub clean. |
| 6 | ACID | 68 / Trans / 48 / 76 / 36 / 44 / 16 / 12 | Piercing diode overdrive with high sparkle (Tone 76) for 303 acid lines and resonant synth leads. |
| 7 | RODENT | 74 / Trans / 62 / 44 / 42 / 50 / 18 / 12 | Classic vintage op-amp hard-clipping distortion (RAT style pedal crunch) with sustained body. |

### Banque 3 : Samplers de Légende
| # | Name | Values | Description |
|---|------|--------|-------------|
| 8 | MPC60 | 36 / Trans / 12 / 60 / 26 / 36 / 32 / 12 | Akai MPC60 (1988): 12-bit ZOH downsampling (~8.3 kHz free / 12.3 kHz @ 120 BPM), crisp transistor DAC punch, classic boom-bap boom. |
| 9 | S950 | 46 / Tape / 18 / 50 / 32 / 42 / 44 / 12 | Akai S950 (1988): 12-bit tape-warmth analog input stage (~4.8 kHz free / 8.2 kHz @ 120 BPM), round analog filtering. |
| 10 | SP1200 | 54 / Trans / 24 / 38 / 34 / 46 / 58 / 12 | E-mu SP-1200 (1985): 12-bit gritty transistor DAC, dark filtering (38%), crunchy vintage ring (~2.9 kHz free / 4.1 kHz @ 120 BPM). |
| 11 | MIRAGE | 48 / Trans / 20 / 42 / 28 / 42 / 52 / 8 | Ensoniq Mirage (1984): 8-bit vintage sampler grain with Curtis-style analog filter character. |

### Banque 4 : Lo-Fi Digital & Chiptune
| # | Name | Values | Description |
|---|------|--------|-------------|
| 12 | RADIO | 62 / Trans / 38 / 28 / 55 / 60 / 38 / 10 | Telephone / AM radio: bandpass-style boxy midrange with crunchy drive; great for intro drops and breaks. |
| 13 | GAME8 | 42 / Trans / 18 / 72 / 22 / 48 / 65 / 8 | Chiptune 8-bit: bright Game Boy / NES style square-wave downsampling with sparkling presence. |
| 14 | LOFI8 | 48 / Tape / 24 / 40 / 34 / 48 / 62 / 8 | Retro 8-bit sampler: darker, warmer 8-bit sample reduction with symmetric dither and tape compression. |
| 15 | CRUSH4 | 68 / Trans / 44 / 28 / 32 / 54 / 76 / 4 | Raw 4-bit sampler crusher: heavy staircase quantization for aggressive, percussive step texture. |

### Banque 5 : Heavy Distortion & Destruction
| # | Name | Values | Description |
|---|------|--------|-------------|
| 16 | FUZZ | 65 / Trans / 55 / 40 / 40 / 52 / 22 / 12 | Dense transistor fuzz with thick sustain and stage-aware dynamic stereo widening (+12%). |
| 17 | PUNCH | 38 / Tube / 18 / 62 / 75 / 34 / 0 / 16 | Aggressive VCA compressor slam with tube drive for extreme dynamic impact and punch. |
| 18 | HEAVY | 84 / Tube / 70 / 52 / 65 / 40 / 46 / 10 | Saturated tube into ADAA distortion with 10-bit grit for aggressive industrial synths and drums. |
| 19 | DEST | 92 / Trans / 86 / 34 / 60 / 50 / 78 / 6 | Total sound destruction: high drive, 6-bit clipping, and heavy sample reduction with stabilized feedback. |

## DSP chain

Input → 2D XY morph with ~5 ms anti-pop slew (Pad X: broadband harmonic edge, Pad Y: input boost) → saturation with pre/de-emphasis (Tube / Tape+wow / Transistor) → ADAA1 distortion (contractive stable feedback + tone + 80 Hz clarity HP + smooth wet curve up to 100%) → parallel compression (ratio 4:1→20:1, 150 Hz SC HPF, sub-sampled RMS/powf, smoothed makeup) → mid/side vintage sampler crusher (Zero-Order Hold, 100% DAC bit-depth active even at RATE=0, TPDF dither, mono-exact) → adaptive noise gate (keyed on clean input, post-crusher for silent pauses, bypassed when idle) → progressive dynamic stereo width → smooth AGC (gate-locked, click-free bypass) → harmonic exciter (3.2 kHz high-pass sidechain, TYPE-crossfaded) → transparent 5 Hz DC block → NaN/Inf guard → unity-gain C1 soft clip.

## Comp Amount curve

COMP controls both threshold and ratio:

| COMP | Approx. ratio | Character |
|------|---------------|-----------|
| 0–25 | ~4:1 – 8:1 | Mild |
| 25–60 | ~8:1 – 14:1 | Classic parallel |
| 60–100 | ~14:1 – 20:1 | Aggressive |

Makeup gain affects the wet path only. MIX is normalized.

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
