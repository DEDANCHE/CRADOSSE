# CRADOSSE v1.21.0 — NTS-3 genericfx

Custom `genericfx` effect unit for the Korg Nu:Tekt NTS-3 kaoss pad kit,
built with logue SDK v2. The installable file is `cradosse.nts3unit`.
It is a user effect unit, not device firmware or a firmware update.

## Version

**v1.21.0** (`0x00011500U`)

Developer ID: `DD72` (`0x44443732U`, four ASCII characters).

## Parameters

**PRESETS** is the first parameter. It shows the current preset name and loads that preset when changed. If you modify any parameter away from the preset default, an asterisk `*` appears after the preset name (e.g. `CLEAN*`, `SP1200*`).

| # | Name | Type | Role |
|---|------|------|------|
| 0 | **PRESETS** | strings | Preset name (with `*` when modified) |
| 1 | DRIVE | % | Saturation drive (mapped to Pad Y) |
| 2 | TYPE | strings | TUBE / TAPE / TRANS |
| 3 | DIST | % | Distortion drive (mapped to FX DEPTH slider) |
| 4 | TONE | % | Distortion tone (500 Hz to 16 kHz) |
| 5 | COMP | % | Parallel compression amount (also raises ratio) |
| 6 | MIX | % | Parallel compression mix |
| 7 | RATE | % | Sample-rate reduction (mapped to Pad X) |

Bit depth is set by the preset and is not a separate parameter.

## How to use presets

- Turn the **PRESETS** parameter knob to choose a preset.
- Or **double-tap** the pad (two quick taps < 125 ms within ~300 ms) to go to the next preset. Rhythmic performance and held touches do not falsely trigger preset changes.
- You can still tweak any parameter after loading a preset. The preset name will indicate `NAME*`. The next preset change overwrites them.

## Presets (19)

Values are: **DRIVE / TYPE / DIST / TONE / COMP / MIX / RATE / Bits**.

### Clean / soft
| # | Name | Values | Description |
|---|------|--------|-------------|
| 0 | CLEAN | 22 / Tube / 0 / 68 / 15 / 35 / 0 / 16 | Light tube, clear tone, gentle parallel compression. No distortion or crush. |
| 1 | SOFT | 32 / Tube / 4 / 78 / 12 / 28 / 0 / 16 | A little more tube, brighter, minimal compression. Clean and airy. |
| 2 | VOCAL | 28 / Tube / 8 / 82 / 50 / 22 / 0 / 16 | Soft tube, very clear tone, moderate compression (low mix). Helps sustain. |
| 3 | AMBI | 18 / Tape / 0 / 62 / 8 / 18 / 12 / 14 | Very light tape, slight rate, 14-bit. Fine texture for pads. |

### Tape / body
| # | Name | Values | Description |
|---|------|--------|-------------|
| 4 | TAPE | 42 / Tape / 12 / 58 / 32 / 48 / 8 / 14 | Tape saturation with light wow, mild crush. Classic analog grit. |
| 5 | DRUM | 48 / Tape / 22 / 52 / 78 / 28 / 4 / 16 | Tape + moderate distortion + strong parallel compression. Body and sustain. |

### Crunch / fuzz
| # | Name | Values | Description |
|---|------|--------|-------------|
| 6 | CRNCH | 58 / Trans / 42 / 72 / 48 / 42 / 18 / 12 | Asymmetric transistor, open tone, light rate. Musical crunch. |
| 7 | FUZZ | 68 / Trans / 58 / 42 / 42 / 52 / 22 / 12 | Heavier transistor, darker tone. Short, dense fuzz. |

### Compression / heavy
| # | Name | Values | Description |
|---|------|--------|-------------|
| 8 | PUNCH | 38 / Tube / 18 / 62 / 72 / 32 / 0 / 16 | Moderate tube + aggressive parallel compression. Punch and sustain. |
| 9 | HEAVY | 82 / Tube / 72 / 52 / 68 / 38 / 48 / 10 | Strong tube, high distortion, rate 48, 10-bit. Saturated and heavy. |

### Classic 12-bit samplers
| # | Name | Values | Description |
|---|------|--------|-------------|
| 10 | MPC60 | 38 / Trans / 12 / 58 / 28 / 38 / 32 / 12 | Inspired by Akai MPC60: 12-bit, moderate rate. Subtle grit, still clean. |
| 11 | S950 | 48 / Tape / 18 / 50 / 32 / 42 / 42 / 12 | Inspired by Akai S950: 12-bit, tape character, medium rate. Warmer and rounder than the MPC60, less harsh than the SP-1200. |
| 12 | SP1200 | 52 / Trans / 22 / 38 / 34 / 44 / 58 / 12 | Inspired by E-mu SP-1200: 12-bit, lower rate. More grain, darker, classic lo-fi punch. |

### Lo-fi 8-bit
| # | Name | Values | Description |
|---|------|--------|-------------|
| 13 | LOFI8 | 48 / Trans / 28 / 38 / 38 / 48 / 62 / 8 | Transistor, high rate, 8-bit. Classic lo-fi, still readable. |
| 14 | BIT8 | 38 / Tape / 18 / 46 / 22 / 42 / 52 / 8 | Tape version of 8-bit. Softer and rounder than LOFI8. |

### Lo-fi 4-bit
| # | Name | Values | Description |
|---|------|--------|-------------|
| 15 | LOFI4 | 52 / Trans / 32 / 32 / 28 / 58 / 68 / 4 | 4-bit + high rate. Strong quantization, dark tone. |
| 16 | BIT4 | 62 / Tube / 38 / 28 / 32 / 48 / 72 / 4 | Warm tube into 4-bit and high rate. |
| 17 | CRUSH4 | 72 / Trans / 48 / 22 / 38 / 52 / 82 / 4 | Very high rate, 4-bit. Maximum crush, almost percussive. |

### Destroy
| # | Name | Values | Description |
|---|------|--------|-------------|
| 18 | DEST | 92 / Trans / 88 / 32 / 62 / 48 / 78 / 6 | Everything high. Full destruction. |

## DSP chain

Input → 2D XY morph with ~5 ms anti-pop slew (Pad X: HF sparkle, Pad Y: drive) → saturation with pre/de-emphasis (Tube / Tape+wow / Transistor) → ADAA distortion (contractive stable feedback + tone + 80 Hz clarity HP) → parallel compression (ratio 4:1→20:1, 150 Hz SC HPF, sub-sampled powf) → adaptive noise gate (keyed on clean input) → mid/side vintage sampler crusher (Zero-Order Hold, LSB-proportional ladder glitch, mono-safe) → dynamic stereo width → AGC (sub-sampled ratio) → harmonic exciter (3.2 kHz high-pass sidechain) → transparent 5 Hz DC block → soft clip.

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
