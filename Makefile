# Linux x86-64 with AES-NI and PCLMULQDQ, or AArch64 with the AES and PMULL instructions (Linux, macOS). Needs gcc, make, git, python3.
CC      ?= gcc
SANFLAGS ?=
ARCH    := $(subst arm64,aarch64,$(shell uname -m))
AN      := deps/animagus
CO      := deps/concertina
# KECCAK=sha3 uses the SHA-3 instructions of AArch64. It has its own build and result directories.
KECCAK  ?= scalar
ifeq ($(KECCAK),sha3)
ifneq ($(ARCH),aarch64)
$(error KECCAK=sha3 needs an AArch64 processor)
endif
V       := -sha3
KCF     := -DKECCAK_SHA3
endif
B       := build$(V)
OUT     := results/local$(V)
ifeq ($(ARCH),aarch64)
ARCHCF  := -march=armv8-a+crypto
else
ARCHCF  := -maes -mpclmul -msse4.2 -mssse3
endif
CF      := -O3 -std=gnu11 $(ARCHCF) -Wall -Wextra -Wno-unused \
           -Wno-pointer-sign -fno-strict-aliasing -fwrapv $(KCF) $(SANFLAGS)
# the Animagus library is built like its meson release target (C11, -O3, no vector flags)
ANCF    := -O3 -std=c11 -Wall -Wextra -fno-strict-aliasing -fwrapv $(SANFLAGS)
ANINC   := -I$(AN)/include -I$(AN)/src -I$(AN)/third_party/linux-kernel -I$(B)/an
ANSRC   := animagus animagus_derived util aes animagus_ctr sha3 hmac_sha3
ifeq ($(ARCH),aarch64)
ANSRC   += sha3_arm64
AESASM  := aes-ce
REFASM  := $(B)/polyval_asm.o $(B)/hctr2_ref_arm64.o
# the reference calls its assembly through src/hctr2_ref_arm64.c, which saves v8-v15
REFCF   := -Dpmull_polyval_update=saved_polyval_update -Dpmull_polyval_mul=saved_polyval_mul \
           -Dce_aes_xctr_encrypt=saved_aes_xctr_encrypt
else
AESASM  := aesni-intel_asm
REFASM  := $(B)/polyval_asm.o $(B)/ctrby8_asm.o
endif
ANOBJ   := $(ANSRC:%=$(B)/an/%.o) $(B)/an/aes_ti.o $(B)/an/$(AESASM).o
REFINC  := -I$(B)/ref -Isrc
OBJ     := $(B)/wbbench.o $(B)/hctr2_ref_shared.o $(B)/hctr2_ref_asis.o $(B)/ref_support.o \
           $(B)/polyval.o $(B)/gf128.o $(B)/ref_aes.o $(B)/ref_xctr.o $(REFASM)

all: $(B)/wbbench
deps:
	scripts/fetch_deps.sh
check: $(B)/wbbench
	$(B)/wbbench --only=selftest
	@for r in 0 -5 abc; do if $(B)/wbbench --only=micro --rounds=$$r --out=/dev/null >/dev/null 2>&1; then echo "rounds=$$r was accepted"; exit 1; fi; done; echo "round-count validation: ok"
# Separate AddressSanitizer + UndefinedBehaviorSanitizer build (never used for timing): 100-round micro run and the 48-byte record path.
SAN := -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -O1 -g
sanitize:
	$(MAKE) B=build-san$(V) SANFLAGS="$(SAN)" build-san$(V)/wbbench
	build-san$(V)/wbbench --only=selftest
	build-san$(V)/wbbench --only=micro --out=/dev/null
	build-san$(V)/wbbench --only=micro --rounds=100 --out=/dev/null
	build-san$(V)/wbbench --only=setup --rounds=100 --out=/dev/null
	build-san$(V)/wbbench --only=rec --len=48 --out=/dev/null
	build-san$(V)/wbbench --only=rec --len=48 --rounds=100 --out=/dev/null
bench: $(B)/wbbench
	BIN=$(B)/wbbench scripts/run_all.sh $(OUT)
check-report:
	python3 scripts/report_tables.py results/reference-run --check REPORT.md
report:
	python3 scripts/analyze.py $(OUT) aes256 AES-256 $(OUT)/report_aes256.md
	python3 scripts/analyze.py $(OUT) aes128 AES-128 $(OUT)/report_aes128.md
clean:
	rm -rf build build-san build-sha3 build-san-sha3

$(B)/ref/.stamp: scripts/prepare_ref.sh
	@test -d $(AN) || { echo "run 'make deps' first"; exit 1; }
	scripts/prepare_ref.sh $(B)/ref && touch $@

$(B)/an/cbconfig.h:
	@mkdir -p $(B)/an
	@printf '#pragma once\n#define SYMBOLS_HAVE_UNDERSCORE_PREFIX 0\n' > $@
$(B)/an/%.o: $(AN)/src/%.c $(B)/an/cbconfig.h
	$(CC) $(ANCF) $(ANINC) -c $< -o $@
$(B)/an/aes_ti.o: $(AN)/third_party/linux-kernel/aes_ti.c $(B)/an/cbconfig.h
	$(CC) $(ANCF) $(ANINC) -c $< -o $@
$(B)/an/aesni-intel_asm.o: $(AN)/third_party/linux-kernel/x86_64/aesni-intel_asm.S $(B)/an/cbconfig.h
	$(CC) $(ANCF) $(ANINC) -c $< -o $@
$(B)/libanimagus.a: $(ANOBJ)
	ar rcs $@ $^

$(B)/wbbench.o: src/wbbench.c $(wildcard src/*.h) $(B)/ref/.stamp $(B)/libanimagus.a
	$(CC) $(CF) $(ANINC) -I$(CO)/src -I$(CO)/src/testvecs -Isrc -c $< -o $@
$(B)/hctr2_ref_shared.o: src/hctr2_ref_shared.c src/ref_wrap.inc $(wildcard src/*.h) $(B)/ref/.stamp
	$(CC) $(CF) $(REFINC) -c $< -o $@
$(B)/hctr2_ref_asis.o: src/hctr2_ref_asis.c src/ref_wrap.inc $(B)/ref/.stamp
	$(CC) $(CF) $(REFINC) -c $< -o $@
$(B)/ref_support.o: src/ref_support.c $(B)/ref/.stamp
	$(CC) $(CF) $(REFINC) -c $< -o $@
$(B)/polyval.o: $(B)/ref/.stamp
	$(CC) $(CF) $(REFCF) $(REFINC) -c $(B)/ref/polyval.c -o $@
$(B)/gf128.o: $(B)/ref/.stamp
	$(CC) $(CF) $(REFINC) -c $(B)/ref/gf128.c -o $@
$(B)/ref_aes.o: $(B)/ref/.stamp
	$(CC) $(CF) $(REFINC) -c $(B)/ref/aes.c -o $@
$(B)/ref_xctr.o: $(B)/ref/.stamp
	$(CC) $(CF) $(REFCF) $(REFINC) -c $(B)/ref/xctr.c -o $@
ifeq ($(ARCH),aarch64)
# On macOS the assembly is first translated to Apple's dialect by a script of the Animagus repository.
ifeq ($(shell uname -s),Darwin)
compile_asm = python3 $(AN)/benchmark/macho_asm.py $(1) $(@:.o=.s) $(CC) $(2) && $(CC) -c $(@:.o=.s) -o $@
else
compile_asm = $(CC) $(2) -c $(1) -o $@
endif
$(B)/an/aes-ce.o: $(AN)/third_party/linux-kernel/aarch64/aes-ce.S $(B)/an/cbconfig.h
	$(call compile_asm,$<,$(ANCF) $(ANINC))
$(B)/polyval_asm.o: $(B)/ref/.stamp
	$(call compile_asm,$(B)/ref/polyval-ce-core.S,$(CF) -I$(B)/ref)
$(B)/hctr2_ref_arm64.o: src/hctr2_ref_arm64.c
	$(CC) $(CF) -c $< -o $@
else
$(B)/polyval_asm.o: $(B)/ref/.stamp
	$(CC) $(CF) -I$(B)/ref -c $(B)/ref/polyval-clmulni_asm.S -o $@
$(B)/ctrby8_asm.o: $(B)/ref/.stamp
	$(CC) $(CF) -I$(B)/ref -c $(B)/ref/aes_ctrby8_avx-x86_64.S -o $@
endif

$(B)/wbbench: $(OBJ) $(B)/libanimagus.a
	$(CC) -Wno-pointer-sign $(OBJ) $(CO)/src/testvecs/hctr2_testvecs.c -I$(CO)/src/testvecs $(B)/libanimagus.a $(SANFLAGS) -o $@

.PHONY: all deps check sanitize bench report check-report clean
