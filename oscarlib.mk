# oscarlib: included by a project's Makefile.
#   include lib/oscarlib/oscarlib.mk
#   OFLAGS += $(OSCARLIB_INCLUDE)            Oscar64: -i=lib/oscarlib/core (after -i=src)
#   HOST_CFLAGS += $(OSCARLIB_CINCLUDE)      the host compiler: -Ilib/oscarlib/core
# The sources are in the same folders as in a project's src/ (platform/, model/,
# repository/), so #include "platform/uci.h" finds them; every header includes the
# project's "common.h" (u8, u16, u32 and the project's pragmas).
#
# Each list is one module, the C64 build's files; *_HOST are the host-test
# replacements. A project takes the lists it uses.
OSCARLIB_DIR      ?= lib/oscarlib
OSCARLIB_CORE     := $(OSCARLIB_DIR)/core
OSCARLIB_INCLUDE  := -i=$(OSCARLIB_CORE)
OSCARLIB_CINCLUDE := -I$(OSCARLIB_CORE)

OSCARLIB_ERROR    := $(OSCARLIB_CORE)/error.c
OSCARLIB_UCI      := $(OSCARLIB_CORE)/platform/uci.c
OSCARLIB_UCI_BUS  := $(OSCARLIB_CORE)/platform/c64/uci_bus.c
OSCARLIB_CLOCK    := $(OSCARLIB_CORE)/platform/c64/clock.c
OSCARLIB_CLOCK_HOST := $(OSCARLIB_CORE)/platform/host/clock.c
OSCARLIB_DOS      := $(OSCARLIB_CORE)/repository/uci/dos.c
OSCARLIB_CBM      := $(OSCARLIB_CORE)/model/cbm_dir.c $(OSCARLIB_CORE)/model/cbm_name.c $(OSCARLIB_CORE)/model/entry.c
OSCARLIB_IEC_STATUS := $(OSCARLIB_CORE)/platform/iec_status.c
OSCARLIB_IEC      := $(OSCARLIB_CORE)/platform/c64/iec.c
OSCARLIB_IEC_HOST := $(OSCARLIB_CORE)/platform/host/iec.c

# The whole lib, as a folder of sources the way src/ is: the C64 build takes
# every file but platform/host/, the host tests every file but platform/c64/,
# Oscar64's emulator tests neither (a test/sim/ file includes a host one it needs).
OSCARLIB_ALL      := $(shell find $(OSCARLIB_CORE) -name '*.c' | LC_ALL=C sort)
OSCARLIB_SOURCES  := $(filter-out $(OSCARLIB_CORE)/platform/host/%,$(OSCARLIB_ALL))
OSCARLIB_HOST     := $(filter-out $(OSCARLIB_CORE)/platform/c64/%,$(OSCARLIB_ALL))
OSCARLIB_SIM      := $(filter-out $(OSCARLIB_CORE)/platform/c64/% $(OSCARLIB_CORE)/platform/host/%,$(OSCARLIB_ALL))

OSCARLIB_HEADERS  := $(wildcard $(OSCARLIB_CORE)/*.h $(OSCARLIB_CORE)/*/*.h $(OSCARLIB_CORE)/*/*/*.h)
OSCARLIB_UCI_SIM  := $(OSCARLIB_CORE)/platform/host/uci_sim.c
