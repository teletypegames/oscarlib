# oscarlib

The Oscar64 C layers that the Teletype Games C64 tools share: the C64 Ultimate's Command
Interface and its DOS target, IEC drives through the KERNAL, CBM DOS names and directory
lines, the program's error, the clock, and the host models the tests run them on.

A common library of Teletype Games, for TTG's own projects. It may hold TTG-specific
parts (the TTG splash, the house look, TTG services); the WarpEngine platform templates,
the Toolbox and the engine never refer to it.

Issues: [Common Libs](https://pm.teletypegames.org/projects/common-libs) (category oscarlib).
Wiki: <https://wiki.teletypegames.org/development/common-libs/oscarlib>.

## Using it in a project

```sh
ttg-lib add oscarlib vX.Y.Z      # git subtree into lib/oscarlib/ (SOURCE/lib/oscarlib/ in a DOS program)
ttg-lib update oscarlib vX.Y.Z
ttg-lib status
```

`ttg-lib` comes with the ttg Claude Code plugin (tools/ttg-marketplace). Never edit
`lib/oscarlib/` in the project: what a project needs differently becomes a switch, a hook or
a replaceable part here, a new tag, then `ttg-lib update`.

### Wiring

`core/` has the folders of a project's `src/` (`platform/`, `model/`, `repository/`), so the
project's `#include "platform/uci.h"` finds the lib once `core/` is on the include path.
Every header includes the project's own `common.h` first, which gives `u8`, `u16`, `u32`
(and the project's pragmas, which then apply to the lib's code too).

The Makefile:

```make
include lib/oscarlib/oscarlib.mk
OFLAGS += $(OSCARLIB_INCLUDE)                  # -i=lib/oscarlib/core, after -i=src
SOURCES += $(OSCARLIB_SOURCES)                 # every module but platform/host/
TEST_SOURCES += $(OSCARLIB_HOST)               # host tests: every module but platform/c64/
SIM_SOURCES += $(OSCARLIB_SIM)                 # Oscar64 emulator tests: neither
HOST_CFLAGS += $(OSCARLIB_CINCLUDE)            # -Ilib/oscarlib/core
```

Oscar64 compiles the whole program and drops what is never called, so taking the whole
folder costs nothing. A build that replaces a module (a demo with its own DOS port)
takes the per-module lists instead (`OSCARLIB_UCI`, `OSCARLIB_DOS`, `OSCARLIB_IEC` ...).

The WarpEngine c64 pipeline builds the same with one marker line:

```yaml
platform: c64
build: oscar64
sources: lib/oscarlib/core
```

An emulator test that needs a host model includes it from `test/sim/`
(`#include "platform/host/uci_sim.c"`), as the pipeline leaves `host/` out there.

## Layout

| Folder | What |
|---|---|
| `core/` | the general code |
| `ttg/` | the TTG-specific part; it may use `core/`, `core/` never refers to it (`tools/check-core-ttg.sh`, run by CI) |

TTG-specific symbols carry the `ttg_` / `TTG_` / `Ttg` prefix.

## Contract

| Module | Gives | Switches |
|---|---|---|
| `error.c/h` | `error_set`, `error_text`, `error_any`, `error_clear`: the one failure of the program | `ERROR_MAX` (48: the kept text with its end) |
| `platform/uci.c/h`, `uci_bus.h`, `c64/uci_bus.c` | the Command Interface ($DF1C-$DF1F): `uci_present`, `uci_call`, `uci_send`, `uci_accept`, `uci_abort`, `uci_reply`, `uci_status_text` ...; plain C89 that cc65 also compiles | – |
| `repository/dos.h`, `uci/dos.c` | the Ultimate's DOS targets ($01, $02): folders, listing, stat, open/read/write/seek, copy, rename, mount, the clock | `PATH_MAX_LEN` (160), `NAME_MAX_LEN` (64) |
| `platform/iec.h`, `c64/iec.c`, `iec_status.c/h` | drives on the IEC bus through the KERNAL: `iec_list` (header, ID, files, folders of an SD2IEC / CMD drive), channels 2-3, DOS commands on 15, the status | – |
| `model/cbm_name`, `cbm_dir`, `entry`, `file_info.h` | PETSCII and ASCII names, CBM file names from long names, directory lines, entry attributes and types | – |
| `platform/clock.h`, `c64/clock.c` | `clock_ticks`: the jiffy clock | – |
| `platform/host/uci_sim.c/h` | the Command Interface's registers for the tests: a project registers a handler for each target byte (`UciSimTarget`: command, next packet, abort) | – |
| `platform/host/iec.c`, `iec_model.h` | drives on host folders (`TEST_ROOT/IEC8/...`), folders as DIR entries, every DOS command noted | – |
| `platform/host/clock.c` | a clock that moves 10 ticks a call | – |

The self-test (`make test`, `test/host_test.c`) runs on the host and on Oscar64's
emulator; `make check` also builds every C64 module in one program and the UCI layer with
cc65. `test/common.h` is the smallest `common.h` a project can give.

## Releases

Semver tags `vX.Y.Z`, the same as `VERSION`, only on a green pipeline.

## License

MIT, see [LICENSE](LICENSE).
