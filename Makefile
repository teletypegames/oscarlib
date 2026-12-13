# oscarlib's checks: the self-test on the host and on Oscar64's emulator, the
# C64 build of every module (Oscar64), platform/uci on cc65, the core/ttg check.
#   make test      the self-test (cc and oscar64 -e)
#   make check     everything CI runs
OSCARLIB_DIR := .
include oscarlib.mk
CC ?= cc
OSCAR64 ?= oscar64
CL65 ?= cl65
SHARED = $(OSCARLIB_ERROR) $(OSCARLIB_UCI) $(OSCARLIB_DOS) $(OSCARLIB_CBM) $(OSCARLIB_IEC_STATUS) $(OSCARLIB_UCI_SIM)

.PHONY: test test-host test-sim build-c64 build-cc65 check clean

test: test-host test-sim

test-host:
	@mkdir -p build/root && rm -rf build/root/*
	$(CC) -std=c99 -Wall -Wextra -Werror -O1 -DHOST_TEST -Itest -Icore -o build/host_test test/host_test.c $(SHARED) $(OSCARLIB_IEC_HOST)
	TEST_ROOT=$(CURDIR)/build/root build/host_test

test-sim:
	@mkdir -p build
	$(OSCAR64) -tm=c64 -O1 -dNOFLOAT -dNOLONG -dSIM_TEST -i=test -i=core -e -o=build/sim_test.prg test/host_test.c $(SHARED) \
	  > build/sim_test.log 2>&1 || { grep -v ': warning 20' build/sim_test.log; exit 1; }
	@grep -v -e '^Running emulation' -e ': warning 20' build/sim_test.log; grep -q 'Emulation result 0' build/sim_test.log

# Every C64 module in one program (test/c64_main.c calls each once).
build-c64:
	@mkdir -p build
	$(OSCAR64) -tm=c64 -O1 -i=test -i=core -o=build/c64.prg test/c64_main.c $(OSCARLIB_ERROR) $(OSCARLIB_UCI) $(OSCARLIB_UCI_BUS) \
	  $(OSCARLIB_CLOCK) $(OSCARLIB_DOS) $(OSCARLIB_CBM) $(OSCARLIB_IEC_STATUS) $(OSCARLIB_IEC)

build-cc65:
	@mkdir -p build
	$(CL65) -t c64 -c -Itest -Icore -o build/uci.o $(OSCARLIB_UCI)
	$(CL65) -t c64 -c -Itest -Icore -o build/error.o $(OSCARLIB_ERROR)

check:
	sh tools/check-core-ttg.sh
	$(MAKE) test build-c64 build-cc65

clean:
	rm -rf build
