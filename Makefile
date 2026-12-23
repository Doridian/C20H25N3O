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
ifneq ($(filter-out clean distclean setup selftest check symbols configs layout-check structs,$(or $(MAKECMDGOALS),all)),)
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
MASPSX       = $(PYTHON) $(TOOLS_DIR)/maspsx/maspsx.py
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
exe_out   = $(V_BUILD)/$(1)/$(EXE_$(1)_$(VERSION))
ALL_EXES  = $(foreach p,$(PROGS),$(call exe_out,$(p)))

# splat writes the linker script; every object it names is built below.
O_FILES  := $(shell grep -o 'build/[^ ()]*\.o' $(LD_SCRIPT) 2>/dev/null | sort -u)
C_OBJS   := $(filter %.c.o,$(O_FILES))
# splat's undefined_syms_auto.txt less what the C defines (below)
UNDEF_SYMS = $(OBJ_DIR)/undefined_syms.txt
UNDEF     = $(UNDEF_SYMS) $(OBJ_DIR)/undefined_funcs_auto.txt

# sector framing in C (tools/cdsector.py falls back to Python)
CDSECTOR_LIB = build/tools/libcdsector.so

each = @set -e; for p in $(PROGS); do $(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT=$(SHIFT) PROG=$$p $(1); done

.PHONY: all setup check stamp extract extract-prog exe exes disc clean distclean selftest \
	layout-check configs find-abs find-abs-prog symbols progress nonmatching-check \
	nonmatching-check-prog structs

all: disc

setup:
	git submodule update --init --recursive
	test -d $(VENV) || python3 -m venv $(VENV)
	$(VENV)/bin/pip install -q -r requirements.txt
	$(TOOLS_DIR)/get_gcc.sh
	$(TOOLS_DIR)/get_psyq_sigs.sh
	$(MAKE) $(CDSECTOR_LIB)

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
extract: check stamp $(CDSECTOR_LIB)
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

find-abs-prog: $(ELF)
	$(PYTHON) $(TOOLS_DIR)/find_abs.py $(VERSION) $(ELF)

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

exe: $(EXE_OUT)

$(OBJ_DIR)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# C (src/<prog>/<object>.c): cpp, cc1, maspsx, as.  The functions not yet C
# are INCLUDE_ASM'd from asm/<prog>/nonmatchings/; as --MD lists them, cpp
# -MMD the headers.  GCC puts read-only data in .rdata, which maspsx calls
# .rodata, as splat's linker script does.
$(OBJ_DIR)/src/%.c.o: src/%.c $(TOOLS_DIR)/cc_flags.mk
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) -MMD -MP -MT $@ -MF $(@:.o=.d) $< \
		| $(CC1) $(CFLAGS) $(OPT_FLAGS) -o - \
		| $(MASPSX) $(MASPSX_FLAGS) \
		| $(AS) $(ASFLAGS) --MD $(@:.o=.asd) -o $@
	@sed -i -e 's/ stdin\b//' $(@:.o=.asd)
	@tr ' \\' '\n\n' < $(@:.o=.asd) | grep -v ':$$' | grep . | sed 's/$$/:/' >> $(@:.o=.asd) || true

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

# The disc: the data track rebuilt from assets/disc/ with the built
# executables in it, the audio tracks as they are, and a cue sheet naming
# them; every track sha1-checked (build/<v>/n2o.<v>.cue is the image).
disc: exes
	@$(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT=$(SHIFT) $(CUE)

$(TRACK1): $(ALL_EXES) $(TOOLS_DIR)/disc.py $(TOOLS_DIR)/cdsector.py assets/disc/layout.yaml
	$(PYTHON) $(TOOLS_DIR)/disc.py build $(VERSION) $@ $(foreach p,$(PROGS),$(EXE_$(p)_$(VERSION))=$(call exe_out,$(p)))

$(CUE): $(TRACK1) n2o.$(VERSION).sha1
	$(PYTHON) $(TOOLS_DIR)/disc.py image $(VERSION) $(V_BUILD) $(if $(filter-out 0,$(SHIFT)),--no-check)

$(CDSECTOR_LIB): $(TOOLS_DIR)/src/cdsector.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -shared -fPIC -o $@ $<

# what CI checks without a disc
selftest: $(CDSECTOR_LIB)
	$(PYTHON) $(TOOLS_DIR)/disc.py selftest
	$(PYTHON) -m py_compile $(TOOLS_DIR)/*.py

clean:
	rm -rf asm assets build/us build/eu build/us-shift build/eu-shift .version
	rm -f include/macro.inc include/labels.inc include/gte_macros.inc include/include_asm.h

distclean: clean
	rm -rf build disc .disc.*.ok
