# MagicMenu - AmigaOS 3.x / m68k cross-build with GCC 16.
#
# The compiler is GCC 16.2.1b (AmigaDev amiga16.2-gf7cd37bc2, libnix), run
# from its Docker image by tools/gcc16.sh.
#
# Toolchain layout (override TOOLCHAIN to relocate):
#   docker with the image tools/gcc16.sh names (run as "sudo -n docker")
#   $(TOOLCHAIN)/bin/vasmm68k_mot       assembles the original .a sources
#   $(TOOLCHAIN)/ndk39/NDK_3.9          assembler includes for vasm
#   $(TOOLCHAIN)/mui5/SDK/MUI/C/include MUI 5 SDK, MagicMenuPrefs only
#
# The commodity needs no MUI SDK: "make MagicMenu" builds with MUIINC unset.
# The host-side steps need tools of their own - awk for the message ids, a host
# cc for the catalogs, python3 for the readme and the checks, jlha for the archive.
#
#   make            build both binaries into release/
#   make MagicMenu  the commodity only
#   make MagicMenuPrefs  the editor only
#   make catalogs   compile locale/*.ct into release/Catalogs/
#   make dist       assemble the archive tree under build/dist/
#                   (or under /tmp when the repository is on a Windows mount)
#   make archive    pack that tree into release/MagicMenu_<version>.lha
#   make readme     regenerate install/MagicMenu.readme from README.md
#   make checkcatalogs  verify the built catalogs against the header
#   make checkbuild verify the binaries (see tools/checkbuild.py)
#   make bannertest verify the built-in banner's chunky-to-planar pass
#   make storetest  verify saving and loading the settings on a simulated disk
#   make bannerdata regenerate src/bannerdata.c from the banner PNG
#   make clean

TOOLCHAIN ?= $(HOME)/amiga-toolchain
HOSTPATH  := $(PATH)
# tools/gcc16.sh mounts it into the container, for the MUI SDK.
export TOOLCHAIN
export PATH := $(TOOLCHAIN)/bin:$(PATH)

ASMINC  := $(TOOLCHAIN)/ndk39/NDK_3.9/Include/include_i
# MUI 5 SDK headers, for MagicMenuPrefs only (it runs from MUI 3.8, V19).
MUIINC  := $(TOOLCHAIN)/mui5/SDK/MUI/C/include

CC   := sh tools/gcc16.sh m68k-amigaos-gcc
AS   := vasmm68k_mot

# -m68000: runs on every 68k Amiga. -std=gnu99: GCC 16 defaults to C23. -Os:
# smallest code. -Wno-pointer-sign: STRPTR is unsigned char, every string
# literal passed as one would warn. -s at link only: m68k-amigaos-strip on a
# finished binary drops its relocs.
CPU     := -m68000
CFLAGS  := $(CPU) -std=gnu99 -Os -noixemul -Wall -Wextra -Wno-pointer-sign \
           -Isrc -Iinclude -I$(MUIINC)
LDFLAGS := $(CPU) -noixemul -s
ASFLAGS := -Fhunk -quiet -nowarn=62 -I$(ASMINC)
LIBS    := -lamiga

BUILD   := build
# Everything shippable; $(BUILD) keeps the intermediates.
RELEASE := release
CATALOG := src/locale/magicmenu.h

# stubs.a reads the saved vectors as absolute _Old<name>: GCC without
# -fbaserel does not use the a4 small-data model.
MAIN_C  := main.c misc.c data.c wedge.c windowglyphs.c memory.c menuboxes.c \
           dointuimenu.c sendintuimessage.c storage.c common.c
PREFS_C := edit.c prefsgui.c demoimagedata.c storage.c common.c storedata.c banner.c bannerdata.c
# Not built: src/Assert.c, only for DEBUG (see src/Assert.h).

# There is no -MMD here: every object depends on every header, or objects with
# the old and the new size of struct MMPrefs would link together.
HDRS := $(wildcard src/*.h include/*.h include/*/*.h) $(CATALOG) tools/gcc16.sh

MAIN_OBJ    := $(addprefix $(BUILD)/,$(MAIN_C:.c=.o))  $(BUILD)/stubs.o $(BUILD)/remap.o
PREFS_OBJ   := $(addprefix $(BUILD)/,$(PREFS_C:.c=.o)) $(BUILD)/remap.o

# Or a truncated header from a failed cd2h.awk would look up to date.
.DELETE_ON_ERROR:

# Short names for the files in $(RELEASE): a binary is relinked only when an
# object is newer, so a tested one keeps its date.
.PHONY: all clean catalogs checkcatalogs checkbuild readme dist archive MagicMenu MagicMenuPrefs bannerdata bannertest storetest
all: MagicMenu MagicMenuPrefs
MagicMenu MagicMenuPrefs: %: $(RELEASE)/%

# tools/cd2h.awk replaces CatComp, an Amiga binary.
$(CATALOG): locale/MagicMenu.cd tools/cd2h.awk
	@mkdir -p $(dir $@)
	LC_ALL=C awk -v SRC=$< -f tools/cd2h.awk $< > $@

$(BUILD)/%.o: src/%.c $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

# The MUI SDK passes &tags on from an __inline varargs MUI_NewObject().
# Inlined, GCC drops the tag list and every MUI object fails to build. A
# CFLAGS given on the command line would lose the flag, so the rule refuses to
# run without it.
$(BUILD)/prefsgui.o: CFLAGS += -fno-inline
$(BUILD)/prefsgui.o: src/prefsgui.c $(HDRS) | $(BUILD)
	$(if $(filter -fno-inline,$(CFLAGS)),,$(error prefsgui.o needs -fno-inline, see the Makefile))
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: src/%.a | $(BUILD)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD) $(RELEASE):
	@mkdir -p $@

# The map is what checkbuild reads: -s leaves no symbols in the binary.
$(RELEASE)/MagicMenu: $(MAIN_OBJ) | $(RELEASE)
	$(CC) $(LDFLAGS) -Wl,-Map,$(BUILD)/$(@F).map -o $@ $(MAIN_OBJ) $(LIBS)

$(RELEASE)/MagicMenuPrefs: $(PREFS_OBJ) | $(RELEASE)
	$(CC) $(LDFLAGS) -Wl,-Map,$(BUILD)/$(@F).map -o $@ $(PREFS_OBJ) $(LIBS)

# src/bannerdata.c is generated and committed: the build needs neither python3
# nor the PNG.
BANNER_PNG := graphics/banner/magicmenuprefs.png

bannerdata:
	python3 tools/png2banner.py $(BANNER_PNG) src/bannerdata.c

bannertest: | $(BUILD)
	python3 tools/png2banner.py --planar $(BANNER_PNG) $(BUILD)/banner-expected.bin
	$(HOSTCC) -O2 -DBANNER_HOST_TEST -Isrc -o $(BUILD)/bannertest tools/bannertest.c
	$(BUILD)/bannertest $(BUILD)/banner-expected.bin

# tools/fsshim.h stands in for dos.library and the NDK headers; exec/types.h
# is an empty file.
storetest: | $(BUILD)
	@mkdir -p $(BUILD)/storetest/exec
	@: > $(BUILD)/storetest/exec/types.h
	$(HOSTCC) -g -w -fsanitize=address,undefined -fno-sanitize-recover=all \
		-I$(BUILD)/storetest -Isrc -include tools/fsshim.h -D'RawDoFmt(a,b,c,d)=((void)0)' \
		-o $(BUILD)/storetest/storetest tools/storetest.c src/storage.c src/storedata.c
	$(BUILD)/storetest/storetest

clean:
	rm -rf $(BUILD) $(RELEASE) $(dir $(CATALOG)) $(STAGE)

# The output drawer is named after the .ct file: the archivers mangle or drop
# a name that is not ASCII. install/Install copies each drawer to its real
# name, so a new language needs a line there.
#
# HOSTCC comes from the PATH before the cross-toolchain: a "cc" inside it
# would produce a 68k binary.
HOSTCC ?= $(shell PATH="$(HOSTPATH)" command -v cc || echo cc)
CT2CAT := $(BUILD)/ct2catalog

$(CT2CAT): tools/ct2catalog.c | $(BUILD)
	$(HOSTCC) -O2 -o $@ $<

catalogs: $(CT2CAT) $(wildcard locale/*.ct) locale/MagicMenu.cd | $(RELEASE)
	@rm -rf $(RELEASE)/Catalogs
	@for ct in locale/*.ct; do \
		lang=`basename $$ct .ct`; \
		mkdir -p $(RELEASE)/Catalogs/$$lang; \
		$(CT2CAT) locale/MagicMenu.cd $$ct \
			$(RELEASE)/Catalogs/$$lang/MagicMenu.catalog || exit 1; \
	done
	@echo "catalogs in $(RELEASE)/Catalogs/"

# The archive is named after the version in src/MagicMenu_rev.h.
VER := $(shell sed -n 's/^.define VERS[[:space:]]*"MagicMenu \([^"]*\)"$$/\1/p' src/MagicMenu_rev.h)
# A Windows drive in WSL rewrites every byte of a file name that is not ASCII,
# so there the staging tree goes to /tmp, with the uid in its name. Without
# GNU "stat -f -c" it stays under $(BUILD).
STAGE := $(shell if stat -f -c %T . 2>/dev/null | grep -qE 'v9fs|drvfs|9p|cifs|fuseblk|vfat|msdos'; then echo $${TMPDIR:-/tmp}/magicmenu-dist-`id -u`; else echo $(BUILD)/dist; fi)
DIST := $(STAGE)/MagicMenu
# The "lha" of most Linux systems is Lhasa, which only extracts; jlha is in
# jlha-utils.
LHA  ?= jlha

# cp -p: each file keeps its own date in the archive.
dist: all checkcatalogs checkbuild readme
	@rm -rf $(STAGE)
	@mkdir -p $(DIST)/WBStartup $(DIST)/Prefs $(DIST)/Icons
	@cp -p install/Install            $(DIST)/
	@cp -p install/MagicMenu.readme   $(DIST)/
	@cp -p graphics/icons/original/MagicMenu.readme.info $(DIST)/
# The archive itself wears the original MagicWB icons; both sets are under
# Icons/.
	@cp -p graphics/icons/original/Install.info $(DIST)/
	@cp -p AUTHORS ../ChangeLog ../LICENSE $(DIST)/
	@cp -p $(RELEASE)/MagicMenu       $(DIST)/WBStartup/
	@cp -p $(RELEASE)/MagicMenuPrefs  $(DIST)/Prefs/
# A magicmenuprefs.pic beside the editor would replace the built-in banner, so
# none is shipped.
	@cp -rp $(RELEASE)/Catalogs      $(DIST)/
	@cp -rp graphics/icons/Ken      $(DIST)/Icons/DualPNG
	@cp -rp graphics/icons/original $(DIST)/Icons/MagicWB
	@rm -f $(DIST)/Icons/DualPNG/MagicMenuDrawer.info \
	       $(DIST)/Icons/MagicWB/MagicMenuDrawer.info
# The drawer icon belongs beside the drawer and is named after it.
	@cp -p graphics/icons/original/MagicMenuDrawer.info $(STAGE)/MagicMenu.info
	@echo "staged in $(DIST)"

archive: dist
	@test -n "$(VER)" || { echo "VER is empty: no #define VERS in src/MagicMenu_rev.h"; exit 1; }
	@cd $(STAGE) && $(LHA) a MagicMenu.lha MagicMenu MagicMenu.info
	@mv $(STAGE)/MagicMenu.lha $(RELEASE)/MagicMenu_$(VER).lha
	@cp -p install/MagicMenu.readme $(RELEASE)/MagicMenu_$(VER).readme
	@echo "$(RELEASE)/MagicMenu_$(VER).lha"

# install/aminet-header.txt supplies the fields Aminet reads.
readme:
	@MAGICMENU=$(CURDIR)/ python3 tools/mkreadme.py

# A wrong id would mistranslate silently.
checkcatalogs: catalogs $(CATALOG)
	@MAGICMENU=$(CURDIR)/ python3 tools/checkcatalogs.py

# What would otherwise break only on a user's machine, see
# tools/checkbuild.py.
checkbuild: all
	python3 tools/checkbuild.py
