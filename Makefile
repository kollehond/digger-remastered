# Digger Remastered Xbox 360 port - GPL-2.0-or-later, see COPYING and README.md
# Digger Remastered for Xbox 360 (libxenon).  UNTESTED on hardware.
# Compare flags/rules with any Makefile in libxenon's example directory;
# those are the authority for your toolchain revision.
ifeq ($(strip $(DEVKITXENON)),)
$(error Set DEVKITXENON, e.g. /usr/local/xenon)
endif

CC      = xenon-gcc
OBJCOPY = xenon-objcopy
DATADIR ?= uda:/digger/

ARCH    = -m32 -mno-altivec -fno-pic -mpowerpc64 -mhard-float -std=gnu89
CFLAGS  = -O2 -w $(ARCH) -DXENON -DXENON_DATA_DIR=\"$(DATADIR)\" \
          -include xenon_compat.h -I$(DEVKITXENON)/usr/include
LDFLAGS = $(ARCH) -n -T $(DEVKITXENON)/app.lds -L$(DEVKITXENON)/xenon/lib/32 \
          -L$(DEVKITXENON)/usr/lib
LIBS    = -lxenon -lm

CORE = main digger drawing monster bags sound newsnd newsnd2 record scores \
       input sprite ini title cgagrafx vgagrafx alpha
PLAT = xenon_hw xenon_input xenon_vid xenon_snd xenon_main xenon_title xenon_menu xenon_plat_xe
OBJ  = $(addsuffix .o,$(CORE) $(PLAT))

all: digger.elf32

# main.c's main() becomes digger_main(); xenon_main.c owns the real main().
main.o: main.c
	$(CC) $(CFLAGS) -Dmain=digger_main -c $< -o $@
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

digger.elf: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) $(LIBS) -o $@
digger.elf32: digger.elf
	$(OBJCOPY) -O elf32-powerpc --adjust-vma 0x80000000 $< $@

# Compiled shaders -> C arrays (ps_psu[], vs_vsu[]). Uses only od/sed (no xxd).
define MKHDR
	@{ printf 'const unsigned char __attribute__((aligned(16))) $(2)[] = {\n'; \
	   od -An -v -tu1 $(1) | sed -e 's/[0-9][0-9]*/&,/g'; \
	   printf '};\n'; } > $(3)
	@test `wc -l < $(3)` -gt 3 || { rm -f $(3); echo "failed to generate $(3)"; false; }
endef
ps.h: ps.psu
	$(call MKHDR,$<,ps_psu,$@)
vs.h: vs.vsu
	$(call MKHDR,$<,vs_vsu,$@)
xenon_plat_xe.o: ps.h vs.h

%.psu %.vsu:
	@echo "Missing $@ : compile shaders/*.hlsl with shadercompiler (see shaders/README.txt)"; false

clean:
	rm -f *.o digger.elf digger.elf32 ps.h vs.h
