# Local DSP and unit callback tests. For NTS-3 unit builds, use the official
# SDK Makefile in a copy of platform/nts-3_kaoss/dummy-genericfx (see README.md).
CC ?= cc
CXX ?= c++
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Wpedantic -Werror -O2

NATIVE_DIR := build/native
SAN_DIR := build/sanitize
SAN_FLAGS := -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all

.PHONY: test sanitize benchmark clean sdk-check FORCE

test: $(NATIVE_DIR)/test_dsp $(NATIVE_DIR)/test_unit
	./$(NATIVE_DIR)/test_dsp
	./$(NATIVE_DIR)/test_unit

$(NATIVE_DIR)/flags.stamp: FORCE
	@mkdir -p $(NATIVE_DIR)
	@printf '%s\n' "$(CC)|$(CXX)|$(CFLAGS)|$(CXXFLAGS)" > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(NATIVE_DIR)/test_dsp: tests/test_dsp.cpp fx.h $(NATIVE_DIR)/flags.stamp
	$(CXX) $(CXXFLAGS) $< -o $@

$(NATIVE_DIR)/header.o: header.c tests/unit_genericfx.h $(NATIVE_DIR)/flags.stamp
	$(CC) $(CFLAGS) -Itests -c $< -o $@

$(NATIVE_DIR)/test_unit: tests/test_unit.cpp unit.cc fx.h tests/unit_genericfx.h $(NATIVE_DIR)/header.o $(NATIVE_DIR)/flags.stamp
	$(CXX) $(CXXFLAGS) -Itests $< $(NATIVE_DIR)/header.o -o $@

benchmark: $(NATIVE_DIR)/benchmark
	./$(NATIVE_DIR)/benchmark

$(NATIVE_DIR)/benchmark: tests/benchmark.cpp unit.cc fx.h tests/unit_genericfx.h $(NATIVE_DIR)/header.o $(NATIVE_DIR)/flags.stamp
	$(CXX) $(CXXFLAGS) -Itests $< $(NATIVE_DIR)/header.o -o $@

$(SAN_DIR)/flags.stamp: FORCE
	@mkdir -p $(SAN_DIR)
	@printf '%s\n' "$(CC)|$(CXX)|$(CFLAGS)|$(CXXFLAGS)|$(SAN_FLAGS)" > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(SAN_DIR)/test_dsp: tests/test_dsp.cpp fx.h $(SAN_DIR)/flags.stamp
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $< -o $@

$(SAN_DIR)/header.o: header.c tests/unit_genericfx.h $(SAN_DIR)/flags.stamp
	$(CC) $(CFLAGS) $(SAN_FLAGS) -Itests -c $< -o $@

$(SAN_DIR)/test_unit: tests/test_unit.cpp unit.cc fx.h tests/unit_genericfx.h $(SAN_DIR)/header.o $(SAN_DIR)/flags.stamp
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) -Itests $< $(SAN_DIR)/header.o -o $@

sanitize: $(SAN_DIR)/test_dsp $(SAN_DIR)/test_unit
	./$(SAN_DIR)/test_dsp
	./$(SAN_DIR)/test_unit

sdk-check:
	@test -n "$(LOGUE_SDK_DIR)" || (echo 'Set LOGUE_SDK_DIR to your logue-sdk checkout.'; exit 2)
	@test -f "$(LOGUE_SDK_DIR)/platform/nts-3_kaoss/common/unit_genericfx.h" || (echo 'NTS-3 SDK header not found; check LOGUE_SDK_DIR and SDK version.'; exit 2)
	@test -x "$(LOGUE_SDK_DIR)/tools/gcc/gcc-arm-none-eabi-10.3-2021.10/bin/arm-none-eabi-gcc" || echo 'NOTE: bundled toolchain not found; SDK may use Docker or a system toolchain.'
	@echo 'NTS-3 SDK layout check: PASS (this target does not compile firmware).'

clean:
	rm -rf build
