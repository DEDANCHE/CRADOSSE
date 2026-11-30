# Target release gate — NTS-3

Native tests are not firmware certification. Record SDK commit (`git rev-parse HEAD`), compiler version, device firmware, build commands and SHA-256 of the unit. Follow README SDK copy/build instructions. Build twice in clean copies; compare hashes and investigate differences. Verify official header/ABI and callback scheduling before concurrent stress.

## Recorded Official SDK ARM Build (RT-02 / QA-02 — v1.24.0)
- **logue-sdk commit:** `e84899398dc1a71468a79e293fe68e3ab22e19b6`
- **ARM toolchain:** `arm-none-eabi-gcc (GNU Arm Embedded Toolchain 10.3-2021.10) 10.3.1 20210824 (release)`
- **Target / FPU:** `STM32H725xE` (`-mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Os -fno-math-errno`)
- **Sections (`cradosse.elf`):** `text = 26,932 B`, `data = 2,120 B`, `bss = 56 B` (`dec = 29,108 B`)
- **Stripped unit size (`cradosse.nts3unit`):** `30,304` bytes (`.rel.plt` = 10 entries, zero C++ helper PLT calls, zero audio-loop `powf`/`sinf`/`floorf`/`finitef`, hardware `vsqrt.f32`)
- **Clean build #1 SHA-256:** `421296069470D40B0D14607CF0A37C873C41EDF49DA0B70725228B7FB30ACD34`
- **Clean build #2 SHA-256:** `421296069470D40B0D14607CF0A37C873C41EDF49DA0B70725228B7FB30ACD34` (bit-for-bit reproducible)

On device: install using Sound Librarian; exercise all 20 scenes, XY, rapid BITS/RATE changes, bypass, silence, reset, tempo and repeated loading. Check stereo, clicks, dropout and worst-case callback duration against frames/sample-rate deadline (including transitions). Capture impulse, sweeps and two-tone signals; compare with native fingerprints and independent references. Record vintage reference provenance and match levels before listening. Check denormal/silence CPU. Release only after RT-01/02/03 and QA-03 pass; report remaining sonic limitations separately.
