# The E3 demo of May 2000, PSX.EXE, and its 3 code modules. "make thps2-e3-demo"
# runs this.

TARGET := thps2-e3-demo
GAME   := PSX.EXE

# Beta 3.01 writes the executable and the code of the modules, 4.00d the address
# tables of the modules. No version at hand writes all of them as on the disc.
TABLE_SLINK := toolchain/sdk/bin/SLINK400.EXE
# Case-sensitive names, clear .bss, write a plain binary. The executable also has
# /strip, which removes what nothing reaches. M3DASM is kept whole: only the unit
# itself reaches one of its labels.
MODULE_LINKFLAGS := /c /z /p
LINKFLAGS        := $(MODULE_LINKFLAGS) /strip -nostripfile M3DASM -nostripfile

# modules.txt has lines such as "credits: CREDITS": a module and its unit.
MODULE_LIST := src/$(TARGET)/modules.txt
MODULES     := $(shell sed -n 's/^\([a-z]*\): .*/\1/p' $(MODULE_LIST))
$(foreach module,$(MODULES),$(eval \
    unit_$(module) := $(shell sed -n 's/^$(module): //p' $(MODULE_LIST))))
EXTRA_UNITS := $(foreach module,$(MODULES),$(unit_$(module)))
EXTRA_FILES := $(MODULES:%=modules/%.bin) $(MODULES:%=modules/%.rel)

include tools/psx.mk

# ---- Modules ----

$(shell mkdir -p $(OUT)/modules)

# A module is linked at address 0 against the symbols of the executable. Its
# table lists the words that the game has to add the module's address to. Each
# version of the linker writes both files, and the one that is not used stays in
# the folder tmp.
.SECONDEXPANSION:
$(TMP)/%.lnk: src/$(TARGET)/module.lnk $(MODULE_LIST)
	@sed 's/UNIT/$(unit_$*)/; s/$$/\r/' $< > $@

# $(call link_module,LINKER,CODE,TABLE,MAP)
link_module = cd $(TMP) && SN_PATH='..\..\..\toolchain' ../../../$(WIBO) ../../../$(1) $(MODULE_LINKFLAGS) \
    '/rmips=$(3)' '@$*.lnk,$(2),,$(4)' > $(2).log 2>&1 || { cat $(2).log; exit 1; }

$(OUT)/modules/%.bin: $(TMP)/%.lnk $(LINK)/main.sym toolchain/sn.ini $(OBJ)/$$(unit_$$*).obj
	$(call link_module,$(SLINK),$*.code,$*.code.table,$*.map)
	@cp $(TMP)/$*.code $@

$(OUT)/modules/%.rel: $(TMP)/%.lnk $(LINK)/main.sym toolchain/sn.ini $(OBJ)/$$(unit_$$*).obj
	$(call link_module,$(TABLE_SLINK),$*.table.code,$*.table,$*.table.map)
	@cp $(TMP)/$*.table $@
