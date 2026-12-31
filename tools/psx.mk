# The build of a PlayStation game. Each src/NAME/game.mk sets these and includes
# this file:
#
#   TARGET       the name of the game's folder
#   GAME         the name of the executable on the disc
#   LINKFLAGS    its options
#   EXTRA_UNITS  units that game.lnk doesn't list (optional)
#   EXTRA_FILES  files to build and compare besides the executable (optional)
#
# The Makefile in the root starts it.

SHELL       := /bin/bash
.SHELLFLAGS := -o pipefail -c
MAKEFLAGS   += --no-builtin-rules
.DELETE_ON_ERROR:
.PHONY: all build compare diff clean
all: compare

SRC  := src/$(TARGET)
OUT  := build/$(TARGET)
TMP  := $(OUT)/tmp
OBJ  := $(OUT)/obj
LINK := $(OUT)/link
ORIGINAL := original/$(TARGET)

# ---- Tools ----

# toolchain/setup.sh puts them there. wibo runs the Windows programs on Linux.
CC1     := toolchain/egcs-1.1.1/cc1plus
SDK     := toolchain/sdk
WIBO    := $(SDK)/bin/wibo
ASPSX   := $(SDK)/bin/ASPSX.EXE
DMPSX   := $(SDK)/bin/DMPSX.EXE
SLINK   := $(SDK)/bin/SLINK301.EXE
HEADERS := $(SDK)/include
TOOLS   := $(CC1) $(WIBO) $(ASPSX) $(DMPSX) $(SLINK) $(TABLE_SLINK)

# What SN's CCPSX 3.06 defines with -O2. GNU cpp stands in for its CPPPSX.EXE,
# which wibo cannot run, and adds no definition of its own.
DEFINITIONS := __GNUC__=2 __OPTIMIZE__ mips __mips__ __mips __psx__ __psx _PSYQ \
               __EXTENSIONS__ _MIPSEL __CHAR_UNSIGNED__
CPP       := cpp -undef -nostdinc $(DEFINITIONS:%=-D%) -I$(SRC) -I$(HEADERS)
CPP_CXX   := $(CPP) -D_LANGUAGE_C_PLUS_PLUS
CPP_ASM   := $(CPP) -D_LANGUAGE_ASSEMBLY -DLANGUAGE_ASSEMBLY
CXXFLAGS  := -quiet -O2 -fno-exceptions -fno-rtti -fvtable-thunks -G16 -msoft-float -mno-abicalls
# -0: a division without checks for zero and overflow.
ASFLAGS   := -0 -G16

# ---- Files ----

# The link script lists the units in the order of the original.
UNITS   := $(shell sed -n 's/.*INCLUDE "..\\obj\\\(.*\)\.obj".*/\1/p' $(SRC)/game.lnk)
OBJECTS := $(UNITS:%=$(OBJ)/%.obj)
# Keep them for the next run.
.PRECIOUS: $(OBJ)/%.obj $(TMP)/%.lnk
FILES   := $(GAME) $(EXTRA_FILES)

$(shell mkdir -p $(TMP) $(OBJ) $(LINK))

$(TOOLS):
	@echo "$@ is missing. See the setup in README.md." >&2; exit 1

# ---- Compile ----

# Assemble $(TMP)/NAME.s. ASPSX reads the line ends of DOS. It doesn't stop at
# some mistakes but repeats the message for ever, so its output is cut off.
define assemble
	@sed 's/$$/\r/' $(TMP)/$*.s > $(TMP)/$*.asm
	@rm -f $@
	$(WIBO) $(ASPSX) $(ASFLAGS) -o $@ $(TMP)/$*.asm 2>&1 | head -c 20000 > $(TMP)/$*.log; \
	    test -s $@ || { cat $(TMP)/$*.log; exit 1; }
endef

COMMON := $(TOOLS) tools/psx.mk $(SRC)/game.mk
DEPENDENCIES = -MD -MP -MF $(TMP)/$*.d -MT $@

# DMPSX puts the commands for the 3D coprocessor where Sony's INLINE_C.H has
# left marks. Assembly has the commands itself.
$(OBJ)/%.obj: $(SRC)/%.cpp $(COMMON)
	@$(CPP_CXX) $(DEPENDENCIES) $< -o $(TMP)/$*.i
	$(CC1) $(CXXFLAGS) $(TMP)/$*.i -o $(TMP)/$*.s
	$(assemble)
	@$(WIBO) $(DMPSX) $@ -b > $(TMP)/$*.log 2>&1 || { cat $(TMP)/$*.log; exit 1; }

$(OBJ)/%.obj: $(SRC)/%.S $(COMMON)
	@$(CPP_ASM) $(DEPENDENCIES) $< -o $(TMP)/$*.s
	$(assemble)

-include $(patsubst %,$(TMP)/%.d,$(UNITS) $(EXTRA_UNITS))

# ---- Link ----

# SLINK finds its settings, sn.ini, through SN_PATH.
$(LINK)/main.bin $(LINK)/main.map $(LINK)/main.sym &: $(SRC)/game.lnk toolchain/sn.ini $(OBJECTS)
	@sed 's/$$/\r/' $< > $(LINK)/main.lnk
	@rm -f $(LINK)/main.bin $(LINK)/main.map $(LINK)/main.sym
	cd $(LINK) && SN_PATH='..\..\..\toolchain' ../../../$(WIBO) ../../../$(SLINK) $(LINKFLAGS) \
	    @main.lnk,main.bin,main.sym,main.map > main.log 2>&1 || { cat main.log; exit 1; }

$(OUT)/$(GAME): $(LINK)/main.bin $(LINK)/main.map tools/psx_exe.sh
	bash tools/psx_exe.sh $(LINK)/main.bin $(LINK)/main.map $@

build: $(FILES:%=$(OUT)/%)

# ---- Compare ----

, := ,
# The originals are optional: what isn't there is not compared.
ORIGINALS = $(patsubst $(ORIGINAL)/%,%,$(wildcard $(FILES:%=$(ORIGINAL)/%)))

compare: build
	@echo "$(TARGET): built $(words $(FILES)) of $(words $(FILES)) files in $(OUT)"
	@for file in $(ORIGINALS); do cmp $(OUT)/$$file $(ORIGINAL)/$$file || wrong=1; done; test -z "$$wrong"
	@echo "$(TARGET): $(if $(ORIGINALS),$(words $(ORIGINALS)) compared with the original$(,) all identical,no original in $(ORIGINAL)$(,) so nothing was compared)"

diff: build
	@for file in $(ORIGINALS); do case $$file in \
	    $(GAME)) bash tools/diff.sh $(OUT)/$$file $(ORIGINAL)/$$file $(LINK)/main.map 2048 80010000 ;; \
	    *.bin) bash tools/diff.sh $(OUT)/$$file $(ORIGINAL)/$$file $(TMP)/$$(basename $$file .bin).map 0 0 ;; \
	    *) cmp $(OUT)/$$file $(ORIGINAL)/$$file || true ;; esac; done
	$(if $(ORIGINALS),,@echo "$(TARGET): no original in $(ORIGINAL)$(,) so nothing was compared")

clean:
	rm -rf build/$(TARGET)
