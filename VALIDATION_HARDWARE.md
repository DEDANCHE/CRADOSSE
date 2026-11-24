# Target release gate — NTS-3

Native tests are not firmware certification. Record SDK commit (`git rev-parse HEAD`), compiler version, device firmware, build commands and SHA-256 of the unit. Follow README SDK copy/build instructions. Build twice in clean copies; compare hashes and investigate differences. Verify official header/ABI and callback scheduling before concurrent stress.

## Recorded Official SDK ARM Build (RT-02 / QA-02)
- **logue-sdk commit:** `e84899398dc1a71468a79e293fe68e3ab22e19b6`
- **ARM toolchain:** `arm-none-eabi-gcc (GNU Arm Embedded Toolchain 10.3-2021.10) 10.3.1 20210824 (release)`
- **Target / FPU:** `STM32H725xE` (`-mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Os -fno-math-errno`)
- **Sections (`cradosse.elf`):** `text = 26,688 B`, `data = 2,036 B`, `bss = 88 B` (`dec = 28,812 B`)
- **Stripped unit size (`cradosse.nts3unit`):** `29,980` bytes (`.rel.plt` = 10 entries, zero C++ helper PLT calls, zero `__aeabi_d*` software doubles)
- **Clean build #1 SHA-256:** `5FD6143428B77EA2D8357AF0089C5479B5A06B230743C6199C44905FB219F014`
- **Clean build #2 SHA-256:** `5FD6143428B77EA2D8357AF0089C5479B5A06B230743C6199C44905FB219F014` (bit-for-bit reproducible)

On device: install using Sound Librarian; exercise all 20 scenes, XY, rapid BITS/RATE changes, bypass, silence, reset, tempo and repeated loading. Check stereo, clicks, dropout and worst-case callback duration against frames/sample-rate deadline (including transitions). Capture impulse, sweeps and two-tone signals; compare with native fingerprints and independent references. Record vintage reference provenance and match levels before listening. Check denormal/silence CPU. Release only after RT-01/02/03 and QA-03 pass; report remaining sonic limitations separately.
