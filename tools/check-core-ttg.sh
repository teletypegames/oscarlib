#!/bin/sh
# Fails when the general code refers to the TTG-specific part: a file in a source folder
# other than ttg/ (tools/, test/ and the files at the root, such as the wiring file, are not
# checked) naming a path through ttg/ or a symbol with the TTG prefix (ttg_, TTG_, Ttg).
# ttg/ may use the general code, never the other way round.
set -eu
cd "$(dirname "$0")/.."
dirs=$(find . -mindepth 1 -maxdepth 1 -type d ! -name '.*' ! -name ttg ! -name tools ! -name test ! -name build | sort)
hits=
# find + grep, not grep -r --exclude: busybox grep (the alpine CI image) has no --exclude
[ -z "$dirs" ] || hits=$(find $dirs -type f ! -name '*.md' -exec grep -nE '(^|[^A-Za-z0-9_])(ttg/|ttg_|TTG_|Ttg[A-Z.])' /dev/null {} + || true)
if [ -n "$hits" ]; then
  echo "check-core-ttg: the general code must not refer to ttg/:"
  echo "$hits"
  exit 1
fi
echo "check-core-ttg: ok"
