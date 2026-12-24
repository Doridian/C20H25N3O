# bash for pipefail (the C pipeline), wherever it is
SHELL     := $(shell command -v bash)
.SHELLFLAGS := -o pipefail -c

VERSION  := us
VERSIONS := us eu
ifeq ($(filter $(VERSION),$(VERSIONS)),)
$(error Unknown VERSION '$(VERSION)'; expected one of $(VERSIONS))
endif

# N2O is three programs, run one after the other (docs/LAYOUT.md, "The
# programs").  The targets without PROG do all three; `make PROG=n2o exe`
# and the like do one.  The tools read $PROG.
PROGS := boot new n2o
PROG  := n2o
ifeq ($(filter $(PROG),$(PROGS)),)
$(error Unknown PROG '$(PROG)'; expected one of $(PROGS))
endif
export PROG

# asm/ and assets/ hold one version at a time; leftovers from another
# VERSION would link in silently and only show as a sha1 mismatch.
ifneq ($(filter-out clean distclean setup selftest check symbols configs layout-check assets-check movies-check structs port port-test web web-test,$(or $(MAKECMDGOALS),all)),)
TREE_VERSION := $(shell cat .version 2>/dev/null)
ifneq ($(TREE_VERSION),)
ifneq ($(TREE_VERSION),$(VERSION))
$(error tree holds $(TREE_VERSION) output; run 'make clean' first)
endif
endif
endif

DISC_NAME_us := N2O - Nitrous Oxide (USA)
DISC_NAME_eu := N2O (Europe) (En,Fr,De,Es,It,Pt)
DISC_NAME    := $(DISC_NAME_$(VERSION))
EXE_boot_us  := SLUS_006.37
EXE_boot_eu  := SLES_008.09
EXE_new_us   := NEW.EXE
EXE_new_eu   := NEW.EXE
EXE_n2o_us   := N2O.EXE
EXE_n2o_eu   := N2O.EXE
EXE          := $(EXE_$(PROG)_$(VERSION))

# SHIFT=1: the same objects linked with SHIFT_PAD bytes of zeros at the
# start of .text, .data and .rdata (tools/ld_shift.py), into build/<v>-shift/;
# not sha1-checked.  Proves nothing depends on where things are.
SHIFT     ?= 0
SHIFT_PAD ?= 0x10
V_OBJ     = build/$(VERSION)
V_BUILD   = build/$(VERSION)$(if $(filter-out 0,$(SHIFT)),-shift)
OBJ_DIR   = $(V_OBJ)/$(PROG)
BUILD_DIR = $(V_BUILD)/$(PROG)
TOOLS_DIR = tools
VENV      = .env
PYTHON    = $(VENV)/bin/python3

CROSS     = mips-linux-gnu-
AS        = $(CROSS)as
LD        = $(CROSS)ld

# The compiler, for the game's own code (docs/DECOMPILING.md, "The
# compiler"): its GCC, ASPSX and each program's -G are in
# tools/cc_flags.mk, which tools/cc.sh reads too.  cc1's output goes through
# maspsx in place of Psy-Q's assembler, then GNU as.  --use-comm-section
# keeps a tentative definition (`int x;`) a common, as Psy-Q's compiler did;
# --macro-inc lets the INCLUDE_ASM functions' .s use splat's macros.
include $(TOOLS_DIR)/cc_flags.mk
VERSION_DEFINE := -DVERSION_$(shell echo $(VERSION) | tr a-z A-Z)=1
CPP          = cpp -P -undef -nostdinc
CPPFLAGS     = -I include $(VERSION_DEFINE)
CC1          = $(TOOLS_DIR)/gcc/$(GCC)/cc1
CFLAGS       = -quiet -G$(G_$(PROG)) $(CHAR_$(PROG))
OPT_FLAGS    = -O2
MASPSX       = $(PYTHON) $(TOOLS_DIR)/maspsx.py
MASPSX_FLAGS = --aspsx-version=$(ASPSX) -G$(G_$(PROG)) --use-comm-section --macro-inc

# The PlayStation's R3000A: MIPS I, little-endian, no $gp-relative data
# but what the asm says (-G0), and the GTE's instructions as macros.
ASFLAGS   = -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -G0 -I include

CONFIG    = config/$(PROG)/$(VERSION).yaml
LD_SCRIPT = $(OBJ_DIR)/splat.ld
ELF       = $(BUILD_DIR)/$(PROG).elf
ifneq ($(SHIFT),0)
LINK_LD   = $(BUILD_DIR)/shift.ld
EXE_FLAGS = --fit
else
LINK_LD   = $(LD_SCRIPT)
EXE_FLAGS =
endif
EXE_OUT   = $(BUILD_DIR)/$(EXE)
TRACK1    = $(V_BUILD)/n2o.$(VERSION).01.bin
CUE       = $(V_BUILD)/n2o.$(VERSION).cue
CHECKSUM  = $(V_BUILD)/CHECKSUM.BIN
exe_out   = $(V_BUILD)/$(1)/$(EXE_$(1)_$(VERSION))
# us's disc has a second build of boot (docs/LAYOUT.md, "us's leftover
# SLES_008.09"): the same objects but for the C, compiled with LEFTOVER.
LEFTOVER_us  := SLES_008.09
LEFTOVER     := $(LEFTOVER_$(VERSION))
LEFTOVER_OUT  = $(if $(LEFTOVER),$(V_BUILD)/boot/$(LEFTOVER))
ALL_EXES  = $(foreach p,$(PROGS),$(call exe_out,$(p))) $(LEFTOVER_OUT)

# splat writes the linker script; every object it names is built below.
O_FILES  := $(shell grep -o 'build/[^ ()]*\.o' $(LD_SCRIPT) 2>/dev/null | sort -u)
C_OBJS   := $(filter %.c.o,$(O_FILES))
# splat's undefined_syms_auto.txt less what the C defines (below)
UNDEF_SYMS = $(OBJ_DIR)/undefined_syms.txt
UNDEF     = $(UNDEF_SYMS) $(OBJ_DIR)/undefined_funcs_auto.txt

# sector framing in C (tools/cdsector.py falls back to Python)
CDSECTOR_LIB = build/tools/libcdsector.so
# the packing, the sounds and the streams in C (tools/pack.py, vag.py, movie.py)
ASSET_LIBS = build/tools/libpack.so build/tools/libvag.so build/tools/libmovie.so

each = @set -e; for p in $(PROGS); do $(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT=$(SHIFT) PROG=$$p $(1); done

# a compile that fails leaves no old or half object for the next make to link
.DELETE_ON_ERROR:

.PHONY: leftover all setup check stamp extract extract-prog exe exes disc clean distclean selftest \
	layout-check configs find-abs find-abs-prog symbols assets assets-kept views assets-check movies-check \
	move-check always \
	shift-build shift-check \
	progress nonmatching-check nonmatching-check-prog equiv structs \
	port port-test port-record port-check port-coverage pilot web web-test disc-free-check

all: disc

setup:
	git submodule update --init --recursive
	test -d $(VENV) || python3 -m venv $(VENV)
	$(VENV)/bin/pip install -q -r requirements.txt
	$(TOOLS_DIR)/get_gcc.sh
	$(TOOLS_DIR)/get_psyq_sigs.sh
	$(MAKE) $(CDSECTOR_LIB) $(ASSET_LIBS)

# The disc images come from the zips in this directory (Redump's names);
# every track is sha1-checked against n2o.<v>.sha1.
check: .disc.$(VERSION).ok

.disc.$(VERSION).ok: n2o.$(VERSION).sha1
	@test -f "disc/$(VERSION)/$(DISC_NAME).cue" || { \
		test -f "$(DISC_NAME).zip" || { echo "need '$(DISC_NAME).zip' (or its tracks in disc/$(VERSION)/)"; exit 1; }; \
		mkdir -p disc/$(VERSION) && unzip -q -o "$(DISC_NAME).zip" -d disc/$(VERSION); }
	cd disc/$(VERSION) && sha1sum -c --quiet ../../$<
	@touch $@

stamp:
	@echo $(VERSION) > .version

# The data track becomes assets/disc/ (checked to rebuild), each program's
# config is generated from its executable, and splat splits it into asm/<prog>/.
extract: check assets-kept stamp $(CDSECTOR_LIB)
	$(PYTHON) $(TOOLS_DIR)/disc.py extract $(VERSION)
	$(call each,extract-prog)

extract-prog:
	@mkdir -p $(OBJ_DIR)
	$(PYTHON) $(TOOLS_DIR)/layout.py $(VERSION)
	$(PYTHON) -m splat split $(CONFIG) 2>&1 | grep -vE '%\||it/s\]' | grep -v "^File split suggestions" || true
	$(PYTHON) $(TOOLS_DIR)/postsplit.py $(VERSION)

# addresses in the images left without a relocation (should be 0)
find-abs: exes
	$(call each,find-abs-prog)

find-abs-prog: $(ELF) $(if $(filter boot,$(PROG)),$(LEFTOVER_OUT))
	$(PYTHON) $(TOOLS_DIR)/find_abs.py $(VERSION) $(ELF)
	$(if $(filter boot,$(PROG)),$(if $(LEFTOVER),$(PYTHON) $(TOOLS_DIR)/find_abs.py $(VERSION) $(BUILD_DIR)/leftover.elf))

# how much of each program's text and data is C (docs/DECOMPILING.md)
progress: exes
	$(PYTHON) $(TOOLS_DIR)/progress.py $(VERSION) -v

# the near misses (#ifdef NON_MATCHING) differ in no more words than their
# comments record
nonmatching-check: exes
	$(call each,nonmatching-check-prog)

nonmatching-check-prog:
	$(PYTHON) $(TOOLS_DIR)/nonmatching.py --check $(VERSION)

# every struct defined once and checked for size, the headers compile together
structs:
	$(PYTHON) $(TOOLS_DIR)/structs.py --check

# Psy-Q's library names (config/<prog>/symbol_addrs.<v>.txt, below its
# marker) and objects (lib_objects.<v>.txt), from the signatures
# (docs/LIBRARIES.md), for both versions, then the configs.  Then extract
# again for splat to use them.
symbols:
	$(TOOLS_DIR)/get_psyq_sigs.sh
	@set -e; for p in $(PROGS); do for v in $(VERSIONS); do PROG=$$p $(PYTHON) $(TOOLS_DIR)/gen_symbols.py $$v; done; done
	$(MAKE) configs

# The generated configs written again, or checked to be what the tools write:
# the objects (objects.<v>.txt), us's names for eu's addresses
# (vermap.eu.txt), then splat's configs (docs/LAYOUT.md, "Objects" and
# "Versions").
configs:
	@set -e; for p in $(PROGS); do PROG=$$p $(PYTHON) $(TOOLS_DIR)/objects.py; PROG=$$p $(PYTHON) $(TOOLS_DIR)/vermap.py; done
	@set -e; for p in $(PROGS); do for v in $(VERSIONS); do PROG=$$p $(PYTHON) $(TOOLS_DIR)/layout.py $$v; done; done

layout-check:
	@set -e; for p in $(PROGS); do PROG=$$p $(PYTHON) $(TOOLS_DIR)/objects.py --check; PROG=$$p $(PYTHON) $(TOOLS_DIR)/vermap.py --check; done
	@set -e; for p in $(PROGS); do for v in $(VERSIONS); do PROG=$$p $(PYTHON) $(TOOLS_DIR)/layout.py --check $$v; done; done
	$(PYTHON) $(TOOLS_DIR)/structs.py --check

# The executables: assembled, linked, made a PS-X EXE, sha1-checked against
# the originals (config/<prog>/<v>.yaml's sha1).
exes:
	$(call each,exe)
	$(if $(LEFTOVER),@$(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT=$(SHIFT) PROG=boot leftover)

exe: $(EXE_OUT)

$(OBJ_DIR)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# C (src/<prog>/<object>.c): cpp, cc1, maspsx, as.  The functions not yet C
# are INCLUDE_ASM'd from asm/<prog>/nonmatchings/; as --MD lists them, cpp
# -MMD the headers.  GCC puts read-only data in .rdata, which maspsx calls
# .rodata, as splat's linker script does.
$(OBJ_DIR)/src/%.c.o: src/%.c $(TOOLS_DIR)/cc_flags.mk $(TOOLS_DIR)/maspsx.py
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) -MMD -MP -MT $@ -MF $(@:.o=.d) $< \
		| $(CC1) $(CFLAGS) $(OPT_FLAGS) -o - \
		| $(MASPSX) $(MASPSX_FLAGS) \
		| $(AS) $(ASFLAGS) --MD $@.md -o $@
	@{ sed -e 's/\bstdin\b//' $@.md; \
		tr ' \\' '\n\n' < $@.md | grep -v ':$$' | grep . | grep -vx stdin | sed 's/$$/:/'; } > $(@:.o=.asd); rm -f $@.md

-include $(C_OBJS:.o=.d) $(C_OBJS:.o=.asd)

### Per-file flags (paths under src/, the same in every version), e.g.
#   $(OBJ_DIR)/src/n2o/83C.c.o: OPT_FLAGS = -O1
# so far every object has the flags above.

$(BUILD_DIR)/shift.ld: $(LD_SCRIPT) $(TOOLS_DIR)/ld_shift.py
	@mkdir -p $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/ld_shift.py $< $@ $(SHIFT_PAD)

# Before the link: every C object's data is where data_split.txt places it,
# and what the C defines is taken out of undefined_syms_auto.txt (an
# assignment there would win over the C's definition, and stay where it is in
# a shifted build).
DATA_SPLIT = $(wildcard config/$(PROG)/data_split.txt)
$(UNDEF_SYMS): $(C_OBJS) $(OBJ_DIR)/undefined_syms_auto.txt $(DATA_SPLIT) $(TOOLS_DIR)/data_split.py
	$(PYTHON) $(TOOLS_DIR)/data_split.py $(VERSION) --prelink $@ $(C_OBJS)

$(ELF): $(O_FILES) $(LINK_LD) $(UNDEF)
	$(LD) -EL $(addprefix -T ,$(UNDEF)) \
		-T $(LINK_LD) -Map $(BUILD_DIR)/$(PROG).map --no-check-sections --emit-relocs -o $@

$(EXE_OUT): $(ELF) $(TOOLS_DIR)/psxexe.py $(CONFIG)
	$(PYTHON) $(TOOLS_DIR)/psxexe.py $(VERSION) $< $@ $(EXE_FLAGS)
ifeq ($(SHIFT),0)
	@echo "$$(grep '^sha1:' $(CONFIG) | cut -d' ' -f2)  $@" | sha1sum -c --quiet && echo "$@: OK"
endif

ifeq ($(PROG),boot)
LEFTOVER_OBJ = $(OBJ_DIR)/leftover/2F1C.c.o
leftover: $(LEFTOVER_OUT)

$(LEFTOVER_OBJ): src/boot/2F1C.c $(OBJ_DIR)/src/boot/2F1C.c.o
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) -DLEFTOVER=1 $< | $(CC1) $(CFLAGS) $(OPT_FLAGS) -o - \
		| $(MASPSX) $(MASPSX_FLAGS) | $(AS) $(ASFLAGS) -o $@

$(BUILD_DIR)/leftover.elf: $(O_FILES) $(LEFTOVER_OBJ) $(LINK_LD) $(UNDEF)
	sed 's|$(OBJ_DIR)/src/boot/2F1C.c.o|$(LEFTOVER_OBJ)|' $(LINK_LD) > $(@:.elf=.ld)
	$(LD) -EL $(addprefix -T ,$(UNDEF)) \
		-T $(@:.elf=.ld) -Map $(@:.elf=.map) --no-check-sections --emit-relocs -o $@

$(BUILD_DIR)/$(LEFTOVER): $(BUILD_DIR)/leftover.elf $(TOOLS_DIR)/psxexe.py $(CONFIG)
	$(PYTHON) $(TOOLS_DIR)/psxexe.py $(VERSION) $< $@ --fit --area Europe
ifeq ($(SHIFT),0)
	@cd $(@D) && sha1sum -c --quiet $(CURDIR)/config/boot/leftover.$(VERSION).sha1 && echo "$@: OK"
endif
endif

# The disc: the data track rebuilt from assets/disc/ with the built
# executables in it, the audio tracks as they are, and a cue sheet naming
# them; every track sha1-checked (build/<v>/n2o.<v>.cue is the image).
disc: exes
	@$(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT=$(SHIFT) $(CUE)

# With make assets, the files made from assets/game/ are what goes on the disc.
# CHECK=0 leaves out the disc's sha1s, for a game with changed files.
CHECK     ?= 1
GAME_FILES = build/$(VERSION)-assets
GAME_STAMP = $(if $(wildcard assets/game),$(GAME_FILES)/.stamp)

# the sums of the files n2o loads, which it checks them against
SUMMED = SHIP.TMD SHIP.TIM PSXSND.SND PSXMAP.TRM
$(CHECKSUM): $(TOOLS_DIR)/checksum.py assets/disc/layout.yaml $(GAME_STAMP)
	@mkdir -p $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/checksum.py $(VERSION) $@ $(if $(GAME_STAMP),$(foreach f,$(SUMMED),$(f)=$(GAME_FILES)/$(f)))

$(TRACK1): $(ALL_EXES) $(CHECKSUM) $(TOOLS_DIR)/disc.py $(TOOLS_DIR)/cdsector.py assets/disc/layout.yaml $(GAME_STAMP)
	$(PYTHON) $(TOOLS_DIR)/disc.py build $(VERSION) $@ $(if $(GAME_STAMP),--files $(GAME_FILES)) CHECKSUM.BIN=$(CHECKSUM) $(foreach p,$(PROGS),$(EXE_$(p)_$(VERSION))=$(call exe_out,$(p))) $(if $(LEFTOVER),$(LEFTOVER)=$(LEFTOVER_OUT))

$(CUE): $(TRACK1) n2o.$(VERSION).sha1
	$(PYTHON) $(TOOLS_DIR)/disc.py image $(VERSION) $(V_BUILD) $(if $(filter-out 0,$(SHIFT))$(filter 0,$(CHECK)),--no-check)

$(GAME_FILES)/.stamp: $(ASSET_LIBS) always
	$(PYTHON) $(TOOLS_DIR)/assets.py build $(VERSION) $(GAME_FILES)

always:

# The disc's files as ones to read and change (docs/ASSETS.md) in
# assets/game/, from which make then builds the disc.  What was changed there
# is deleted only with FORCE=1 (assets-kept).
assets: assets-kept assets/disc/layout.yaml $(ASSET_LIBS)
	$(PYTHON) $(TOOLS_DIR)/assets.py extract $(VERSION)

assets-kept:
	@python3 $(TOOLS_DIR)/edited.py check

# models as .obj, the levels unrolled, the packed pictures (tools/views.py):
# one way
views: $(ASSET_LIBS)
	$(if $(wildcard assets/game),,$(error make assets first))$(PYTHON) $(TOOLS_DIR)/views.py $(VERSION)

# every such file of both discs there and back, byte for byte
assets-check: $(foreach v,$(VERSIONS),.disc.$(v).ok) $(ASSET_LIBS)
	$(PYTHON) $(TOOLS_DIR)/assets.py test $(VERSIONS)

# every stream of both discs decodes, its pictures and its sound
movies-check: $(foreach v,$(VERSIONS),.disc.$(v).ok) $(ASSET_LIBS)
	$(PYTHON) $(TOOLS_DIR)/movie.py check $(VERSIONS)

# The shift check: the shifted build played against the original in
# libretro's PCSX-ReARMed (tools/get_psx_core.sh), headless, driven by
# tools/src/psx_run.c with tools/inputs/<script>.<v>.txt on the pads: every
# frame's picture and sound, VRAM, SPU RAM and main RAM (through the link
# maps) compared (tools/shift_check.py, docs/LAYOUT.md).  The core's HLE
# BIOS boots the disc; $PSX_BIOS names a real one to use instead.
# SHIFT_CHECK_FLAGS goes to shift_check.py (--keep DIR).
PSX_CORE      = build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so
PSX_RUN       = build/tools/psx_run
SHIFT_INPUTS ?= oneplayer twoplayer attract

shift-check: shift-build $(PSX_RUN)
	@set -e; for i in $(SHIFT_INPUTS); do \
		$(PYTHON) $(TOOLS_DIR)/shift_check.py $(VERSION) --input $(TOOLS_DIR)/inputs/$$i.$(VERSION).txt $(SHIFT_CHECK_FLAGS); \
	done

shift-build:
	$(MAKE) VERSION=$(VERSION) SHIFT=0 disc
	$(MAKE) VERSION=$(VERSION) SHIFT=1 disc

# (built once: build/tools/ may be shared by worktrees, whose scripts are
# newer than it.  Remove build/tools/pcsx_rearmed/ to build it again.)
$(PSX_CORE): | $(TOOLS_DIR)/get_psx_core.sh
	$(TOOLS_DIR)/get_psx_core.sh

# (put in place by a rename, as the core is: others may be running it)
$(PSX_RUN): $(TOOLS_DIR)/src/psx_run.c | $(PSX_CORE)
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -o $@.new.$$$$ $< -I build/tools/pcsx_rearmed -ldl -lm && mv -f $@.new.$$$$ $@

# the near misses do what the original does: both run from the same states,
# real ones and changed ones (tools/equiv.py).  EQUIV_FLAGS: more for it
# (--check, --self-test, --cases N, functions)
equiv: disc build/equiv/equiv build/equiv/psx_run
	$(PYTHON) $(TOOLS_DIR)/equiv.py -v $(VERSION) $(EQUIV_FLAGS)

build/equiv/equiv: $(TOOLS_DIR)/src/equiv.c port/tests/r3000.c port/tests/r3000.h port/gte/gte.c port/gte/gte.h
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -Wextra -o $@ $(filter %.c,$^) -I port/tests -I port/gte

# (one of its own: build/tools/ may be shared by worktrees, with an older one)
build/equiv/psx_run: $(TOOLS_DIR)/src/psx_run.c | $(PSX_CORE)
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -o $@ $< -I build/tools/pcsx_rearmed -ldl -lm

# the original's disc with its files grown, and so moved, played against the
# original in the shift check's emulator (tools/move_check.py)
move-check: assets/disc/layout.yaml $(PSX_RUN)
	$(PYTHON) $(TOOLS_DIR)/move_check.py $(VERSION)

# (put in place by a rename: build/tools/ may be shared by worktrees)
build/tools/lib%.so: $(TOOLS_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -shared -fPIC -o $@.$$$$ $< && mv $@.$$$$ $@

# the PC port (docs/PORT.md): no disc needed to build it, nor for most of its
# tests.  PORT_FLAGS: more for CMake
port:
	cmake -S port -B build/port-$(VERSION) -G Ninja -DPORT_VERSION=$(VERSION) $(PORT_FLAGS)
	cmake --build build/port-$(VERSION)

port-test: port
	$(PYTHON) port/tools/no_js_check.py
	ctest --test-dir build/port-$(VERSION) --output-on-failure

# the port in the browser (docs/PORT.md, "In the browser"), with Emscripten's
# emcc in the PATH and `npm ci` done once (its TypeScript): the page is
# WEB_SITE/index.html with VERSION's module beside it (both versions' in turn
# into one WEB_SITE outside build/, for a page that plays both).  web-test
# also builds it for node, and checks both (port/tools/web_check.mts, in each
# of WEB_BROWSERS), with the player's disc where it is.  WEB_CHECK_FLAGS:
# more for it (--only NAME)
WEB_BROWSERS ?= chromium firefox webkit
WEB_SITE ?= build/web-$(VERSION)/site
WEB_MODULE = build/web-$(VERSION)/c20h25n3o-$(VERSION)
WEB_DISCS  = build/web-discs-$(VERSION)
web:
	@command -v emcmake > /dev/null || { echo "no emscripten: source its emsdk_env.sh first (docs/PORT.md)"; exit 1; }
	emcmake cmake -S port -B build/web-$(VERSION) -G Ninja -DPORT_VERSION=$(VERSION) -DPORT_WASM_TARGET=web $(PORT_FLAGS)
	cmake --build build/web-$(VERSION)
	mkdir -p "$(WEB_SITE)"
	cp $(WEB_MODULE).html "$(WEB_SITE)/index.html"
	cp $(WEB_MODULE).js $(WEB_MODULE).wasm "$(WEB_SITE)/"

web-test: web port
	npm run typecheck
	emcmake cmake -S port -B build/web-node-$(VERSION) -G Ninja -DPORT_VERSION=$(VERSION) $(PORT_FLAGS)
	cmake --build build/web-node-$(VERSION)
	ctest --test-dir build/web-node-$(VERSION) --output-on-failure
	$(PYTHON) port/tools/make_disc.py --version $(VERSION) $(WEB_DISCS)
	$(PYTHON) port/tools/make_disc.py --version $(VERSION) --zip $(WEB_DISCS)
	@set -e; set --; d="disc/$(VERSION)/$(DISC_NAME).cue"; z="$(DISC_NAME).zip"; \
	if [ -f "$$d" ]; then set -- --real "$$d"; fi; if [ -f "$$d" ] && [ -f "$$z" ]; then set -- "$$@" --zip "$$z"; fi; \
	for b in $(WEB_BROWSERS); do echo "== $$b"; \
		node port/tools/web_check.mts --version $(VERSION) --page "$(WEB_SITE)" --browser $$b \
			--node build/web-node-$(VERSION)/c20h25n3o.js --work build/web-check-$(VERSION)-$$b \
			--native build/port-$(VERSION)/c20h25n3o --discs $(WEB_DISCS) \
			"$$@" $(WEB_CHECK_FLAGS); \
	done

# that the native programs, node's and the page's have nothing of the disc's
# files in them (docs/PORT.md, "What a build carries")
disc-free-check:
	$(PYTHON) port/tools/disc_free_check.py --version $(VERSION) build/port-$(VERSION)/c20h25n3o \
		$(wildcard build/web-node-$(VERSION)/c20h25n3o.wasm $(WEB_SITE)) $(DISC_FREE_FILES)

# what the original feeds the GPU (in some ranges of frames) and the SPU,
# recorded in the shift check's emulator for the port's test `replay`.  They
# hold the game's data: never committed
PORT_REC_attract_us   = 200-240,1000-1040,2650-2690,3000-3040,5000-5060
PORT_REC_attract_eu   = 200-240,1000-1040,7000-7040,8700-8740,11000-11060
PORT_REC_oneplayer_us = 900-960,2400-2460,3600-3660,4300-4400
PORT_REC_oneplayer_eu = 900-960,2000-2060,2900-2960,3400-3500
PORT_REC_twoplayer_us = 2000-2060,2600-2660,3200-3300
PORT_REC_twoplayer_eu = 1700-1760,2200-2260,2700-2800
PORT_REC_LAST_attract_us   = 5100
PORT_REC_LAST_attract_eu   = 11100
PORT_REC_LAST_oneplayer_us = 4950
PORT_REC_LAST_oneplayer_eu = 3900
PORT_REC_LAST_twoplayer_us = 3800
PORT_REC_LAST_twoplayer_eu = 3300
port-record: disc $(PSX_RUN)
	@set -e; mkdir -p $(addprefix build/port-rec/$(VERSION)/,oneplayer twoplayer attract); $(foreach i,oneplayer twoplayer attract,\
		PSX_RUN_GPULOG=build/port-rec/$(VERSION)/$(i).gpulog PSX_RUN_GPULOG_FRAMES=$(PORT_REC_$(i)_$(VERSION)) \
		PSX_RUN_SPULOG=build/port-rec/$(VERSION)/$(i).spulog PSX_RUN_SPULOG_CD=1 \
		$(PSX_RUN) $(PSX_CORE) build/$(VERSION)/n2o.$(VERSION).cue build/port-rec/$(VERSION)/$(i) \
			$(PORT_REC_LAST_$(i)_$(VERSION)) $(TOOLS_DIR)/inputs/$(i).$(VERSION).txt;)

# the port against the original in the shift check's emulator, picture by
# picture (port/tools/port_check.py; docs/PORT.md, "Checking the port
# against the emulator"): PROG=boot or new.  The port is built once more, with
# the emulator's MDEC.
ifeq ($(PROG),n2o)
# (n2o follows the emulator's timing, and its state is compared: PORT_CHECK_INPUTS
# of tools/inputs/, PORT_CHECK_JOBS at a time; each script says how long it is)
PORT_CHECK_INPUTS ?= $(sort $(patsubst $(TOOLS_DIR)/inputs/%.$(VERSION).txt,%,$(wildcard $(TOOLS_DIR)/inputs/*.$(VERSION).txt)))
PORT_CHECK_JOBS ?= 4
PORT_CHECK_BUILD = build/port-check-n2o-$(VERSION)
PORT_CHECK_TOOLS = --version $(VERSION) --elf build/$(VERSION)/n2o/n2o.elf --exe build/$(VERSION)/n2o/N2O.EXE \
	--runner build/equiv/psx_run --core $(PSX_CORE) --disc build/$(VERSION)/n2o.$(VERSION).cue
port-check: disc build/equiv/psx_run
	cmake -S port -B $(PORT_CHECK_BUILD) -G Ninja -DPORT_VERSION=$(VERSION) -DPORT_TIMING=ON -DPORT_SDL=OFF
	cmake --build $(PORT_CHECK_BUILD)
	$(PYTHON) port/tools/state_check.py $(PORT_CHECK_TOOLS) --build $(PORT_CHECK_BUILD) --jobs $(PORT_CHECK_JOBS) \
		$(foreach i,$(PORT_CHECK_INPUTS),$(TOOLS_DIR)/inputs/$(i).$(VERSION).txt) $(PORT_CHECK_FLAGS)

# which of the game's lines the scripts run, in a build of its own that plays
# along port-check's recordings too (port/tools/coverage.py)
port-coverage: disc build/equiv/psx_run
	cmake -S port -B build/port-cov-$(VERSION) -G Ninja -DPORT_VERSION=$(VERSION) -DPORT_TIMING=ON -DPORT_SDL=OFF -DPORT_COVERAGE=ON
	cmake --build build/port-cov-$(VERSION)
	find build/port-cov-$(VERSION) -name '*.gcda' -delete
	$(MAKE) port-check PORT_CHECK_FLAGS='$(PORT_CHECK_FLAGS) --also build/port-cov-$(VERSION)'
	$(PYTHON) port/tools/coverage.py --build build/port-cov-$(VERSION) $(COVERAGE_FLAGS)

# an input script for it written by playing the original in the emulator:
# PILOT_RUN, a run of port/tools/pilot_runs.py, to PILOT_OUT
PILOT_OUT ?= $(TOOLS_DIR)/inputs/$(PILOT_RUN).$(VERSION).txt
pilot: disc build/equiv/psx_run
	$(PYTHON) port/tools/pilot.py $(PILOT_RUN) $(PORT_CHECK_TOOLS) --work build/pilot-$(VERSION)/$(PILOT_RUN) --out $(PILOT_OUT) $(PILOT_FLAGS)
else
port-check: disc $(PSX_RUN)
	cmake -S port -B build/port-check-$(VERSION) -G Ninja -DPORT_VERSION=$(VERSION) \
		-DPORT_MDEC_PCSX=$(realpath $(dir $(PSX_CORE)))/src/libpcsxcore
	cmake --build build/port-check-$(VERSION)
	$(PYTHON) port/tools/port_check.py --version $(VERSION) --prog $(PROG) --port build/port-check-$(VERSION)/c20h25n3o \
		--pictures build/port-check-$(VERSION)/gpu_pictures --runner $(PSX_RUN) --core $(PSX_CORE) \
		--disc build/$(VERSION)/n2o.$(VERSION).cue --work build/port-check-$(VERSION)/runs $(PORT_CHECK_FLAGS)
endif

# what CI checks without a disc
selftest: $(CDSECTOR_LIB) $(ASSET_LIBS)
	$(PYTHON) $(TOOLS_DIR)/disc.py selftest
	$(PYTHON) $(TOOLS_DIR)/edited.py selftest
	$(PYTHON) $(TOOLS_DIR)/pack.py selftest
	$(PYTHON) $(TOOLS_DIR)/vag.py
	$(PYTHON) $(TOOLS_DIR)/movie.py selftest
	$(PYTHON) $(TOOLS_DIR)/assets.py selftest
	$(PYTHON) $(TOOLS_DIR)/state_map.py --headers
	$(PYTHON) -m py_compile $(TOOLS_DIR)/*.py

clean: assets-kept
	rm -rf asm assets .version $(foreach v,$(VERSIONS),build/$(v) $(addprefix build/$(v)-,shift assets views moved))
	rm -f include/macro.inc include/labels.inc include/gte_macros.inc include/include_asm.h

distclean: clean
	rm -rf build disc .disc.*.ok
