# Local DSP test targets. For firmware, use the official SDK Makefile in a
# copy of platform/nts-3_kaoss/dummy-genericfx (see README_STEP3.md).
CXX ?= c++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Wpedantic -Werror -O2
.PHONY: test clean sdk-check

test: build/test_dsp
	./build/test_dsp

build/test_dsp: tests/test_dsp.cpp fx.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

sdk-check:
	@test -n "$(LOGUE_SDK_DIR)" || (echo 'Set LOGUE_SDK_DIR to your logue-sdk checkout.'; exit 2)
	@test -f "$(LOGUE_SDK_DIR)/platform/nts-3_kaoss/common/unit_genericfx.h" || (echo 'NTS-3 SDK header not found; check LOGUE_SDK_DIR and SDK version.'; exit 2)
	@test -x "$(LOGUE_SDK_DIR)/tools/gcc/gcc-arm-none-eabi-10.3-2021.10/bin/arm-none-eabi-gcc" || echo 'NOTE: bundled toolchain not found; SDK may use Docker or a system toolchain.'
	@echo 'NTS-3 SDK layout check: PASS (this target does not compile firmware).'

clean:
	rm -rf build
