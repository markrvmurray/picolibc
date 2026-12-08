#!/bin/bash
# tier2.sh — validate a compiler change: libc.a at every level, then a
# Tier-2 bench, building each level once.
#
# The usual sequence, a libc.a build at every level followed by
#   bench-parallel.sh --levels O2,Og,Os,Os-hd6309
# compiles libc twice at the bench levels: bench-parallel wipes and sets up
# their build directories again, and rebuilds them from nothing. Here one
# build wave does both jobs:
#   1. refresh the compiler-rt builtins if the compiler is newer;
#   2. at every level, delete the compiled objects and archives (ninja is
#      blind to the compiler's mtime); at the bench levels also run
#      `ninja -t clean` and build everything (tests too), elsewhere build
#      libc.a only;
#   3. gate: libc.a at every level; at the bench levels no verifier hits and
#      no level with under half the test binaries of the best; libc
#      compiled again under the machine verifier at O0, O2, Os-hd6309 and
#      os9-Os (llvm-mc6809's scripts/verify-picolibc.sh, about 45 s);
#   4. bench-parallel.sh --skip-build over the bench levels: lit gate,
#      tests, ledger.
#
# --quick is the check to run after each change. The build is nearly all of
# the time, and most of the build is libc.a at the thirty levels that are
# not benched, so --quick builds only:
#   * the bench levels, in full (libc, tests): O2, Og (which compiles under
#     the machine verifier), Os, Os-hd6309;
#   * libc.a alone at O0, os9-Os and Os-hd6309-fp: no optimisation, the OS-9
#     target, and floating point with the wide arithmetic of libm.
# The plain form, every level, is for the end of a piece of work and before
# a full bench. --libc-levels names the libc-only levels yourself ("all" is
# the plain form's); with --levels it narrows a run to what a change can
# reach, e.g. `--levels Os-hd6309 --libc-levels O2` for a 6309-only change.
#
# Either way the run ends with what the change did to the size of every
# libc function at the levels built (scripts/libc-fnsize): against the
# nearest earlier compiler that was measured.
#
# LLVM_BUILD_SUBDIR picks the LLVM build tree whose compiler is tested
# (default llvm/cmake-build-relassert-system: optimised, with assertions,
# which compiles libc about eight times as fast as a debug tree and writes
# the same code). A level set up for another tree's compiler is set up
# again for this one first.
#
# Otherwise the build directories are used as configured. bench-parallel's setup
# (meson --wipe, from the level's options) is what keeps their options
# current; after changing options or the cross files, run a full
# bench-parallel once first.
#
# Usage: tier2.sh [--quick] [--levels LIST] [--libc-levels LIST|all]
#                 [--build-jobs N] [--test-jobs N]
#                 [--libc-only] [--no-verify] [other bench-parallel options]
#   --quick       libc.a at O0, os9-Os and Os-hd6309-fp only (see above)
#   --levels      bench levels, default O2,Og,Os,Os-hd6309
#   --libc-levels levels to build libc.a alone at, default all
#   --libc-only   stop after the gate (no bench)
#   --no-verify   skip the machine-verifier compile of libc
# Other options go to bench-parallel.sh unchanged.

set -u

PICO=${PICO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}
PARENT=$(cd "$PICO/.." && pwd)
LLVM_REPO=${LLVM_REPO:-$PARENT/llvm-mc6809}
LLVM_BUILD_SUBDIR=${LLVM_BUILD_SUBDIR:-llvm/cmake-build-relassert-system}
LLVM_BIN=${LLVM_BIN:-$LLVM_REPO/$LLVM_BUILD_SUBDIR/bin}
# bench-parallel, run from here, must look in the same places.
export PICO LLVM_REPO LLVM_BUILD_SUBDIR LLVM_BIN

ts() { date '+%H:%M:%S'; }
LOGDIR=${TIER2_LOGDIR:-/tmp/tier2}
mkdir -p "$LOGDIR"

# --- one level's build (run in parallel) ------------------------------------
_level() {
  local bd="$1" bench="$2" log
  log="$LOGDIR/$(basename "$bd").log"
  : > "$log"
  if [ ! -f "$bd/build.ninja" ]; then
    echo "$bd: not configured -- run bench-parallel.sh once" >>"$log"
    echo "$(basename "$bd") 99"
    return
  fi
  find "$bd" \( -name '*.c.o' -o -name '*.cpp.o' -o -name '*.S.o' \
                -o -name libc.a -o -name libm.a \) -delete 2>/dev/null
  if [ "$bench" = 1 ]; then
    ninja -C "$bd" -t clean >>"$log" 2>&1
    # The archives first: the tests name them (libc.a, libsemihost.a) by
    # absolute path, which ninja does not know as the archive rules' outputs
    # (those are relative), so with the archives gone a whole build stops
    # before it starts. Build each under the name its rule has.
    local archives
    archives=$(grep -o "$bd/[^ ]*\.a" "$bd/build.ninja" | sort -u | sed "s|^$bd/||")
    # shellcheck disable=SC2086
    ninja -C "$bd" $archives >>"$log" 2>&1
    # Non-zero is expected for FP-gated targets; the gate below decides.
    ninja -C "$bd" -k 0 >>"$log" 2>&1
  else
    ninja -C "$bd" libc.a >>"$log" 2>&1
  fi
  echo "$(basename "$bd") $?"
}
# A parallel job: build one level and report. Before the options are read,
# which would take its arguments for bench-parallel's.
if [ "${1:-}" = "__level" ]; then shift; _level "$@"; exit 0; fi

levels="O2,Og,Os,Os-hd6309"
libc_levels=all
build_jobs=6
test_jobs=16
libc_only=0
verify=1
pass=()
while [ $# -gt 0 ]; do
  case "$1" in
    --levels)     levels="$2"; shift 2 ;;
    --quick)      libc_levels="O0,os9-Os,Os-hd6309-fp"; shift ;;
    --libc-levels) libc_levels="$2"; shift 2 ;;
    --build-jobs) build_jobs="$2"; shift 2 ;;
    --test-jobs)  test_jobs="$2"; shift 2 ;;
    --libc-only)  libc_only=1; shift ;;
    --no-verify)  verify=0; shift ;;
    -h|--help)    sed -n '2,/^$/p' "$0"; exit 0 ;;
    *)            pass+=("$1"); shift ;;
  esac
done


# --- lock: no bench may run while we scrub ---------------------------------
BENCH_LOCK=${MC6809_BENCH_LOCK:-/tmp/mc6809-bench.lock}
exec 9>>"$BENCH_LOCK" || { echo "tier2: cannot open $BENCH_LOCK" >&2; exit 1; }
if ! python3 -c 'import fcntl; fcntl.flock(9, fcntl.LOCK_EX | fcntl.LOCK_NB)' \
     2>/dev/null; then
  echo "tier2: a bench is running; aborting" >&2
  exit 1
fi

# --- 1. builtins ------------------------------------------------------------
clang="$LLVM_BIN/clang"
for bins in "$LLVM_REPO/$LLVM_BUILD_SUBDIR"/runtimes/builtins-mc6809-*-bins; do
  [ -d "$bins" ] || continue
  if [ -z "$(find "$bins" \( -name '*.obj' -o -name '*.o' \) -newer "$clang" \
               -print -quit 2>/dev/null)" ]; then
    echo "==[ $(ts) builtins $(basename "$bins" -bins) older than clang -- rebuilding ]=="
    find "$bins" \( -name '*.obj' -o -name '*.o' -o -name '*.a' \) -delete
    cmake --build "$bins" >"$LOGDIR/builtins.log" 2>&1 \
      || { echo "tier2: builtins rebuild failed ($LOGDIR/builtins.log)"; exit 1; }
  fi
done

# --- 2. build ---------------------------------------------------------------
IFS=, read -ra LEVEL_LIST <<< "$levels"
is_bench() { local l; for l in "${LEVEL_LIST[@]}"; do [ "$1" = "$l" ] && return 0; done; return 1; }
for l in "${LEVEL_LIST[@]}"; do
  [ -d "$PICO/builddir-mc6809-$l" ] || { echo "tier2: no builddir-mc6809-$l"; exit 1; }
done
# The levels built at all: the bench levels and the libc-only ones.
BUILT=()
for bd in "$PICO"/builddir-mc6809-*; do
  [ -d "$bd" ] || continue
  l=${bd##*/builddir-mc6809-}
  if is_bench "$l" || [ "$libc_levels" = all ] || [[ ",$libc_levels," == *",$l,"* ]]; then
    BUILT+=("$l")
  fi
done
IFS=, read -ra LIBC_LIST <<< "$libc_levels"
if [ "$libc_levels" != all ]; then
  for l in "${LIBC_LIST[@]}"; do
    [ -d "$PICO/builddir-mc6809-$l" ] || { echo "tier2: no builddir-mc6809-$l"; exit 1; }
  done
fi

# A build directory names its compiler by absolute path, from the cross file
# as it stood when the directory was set up. One set up for another LLVM
# build tree (LLVM_BUILD_SUBDIR), or never set up, is set up for this one:
# bench-parallel's own set-up of a level, about 20 seconds each.
stale=()
for l in "${BUILT[@]}"; do
  grep -q -F "$clang " "$PICO/builddir-mc6809-$l/build.ninja" 2>/dev/null || stale+=("$l")
done
if [ ${#stale[@]} -gt 0 ]; then
  echo "==[ $(ts) set up for $clang: ${stale[*]} ]=="
  printf '%s\0' "${stale[@]}" \
    | xargs -0 -P "$build_jobs" -n 1 "$PICO/scripts/bench-parallel.sh" _setup_wave
fi

# Logs from an earlier run would read as this one's until a level starts.
rm -f "$LOGDIR"/builddir-mc6809-*.log
if [ "$libc_levels" = all ]; then
  echo "==[ $(ts) build: libc.a at every level, everything at $levels ]=="
else
  echo "==[ $(ts) build: libc.a at $libc_levels, everything at $levels ]=="
fi
jobs_list=$(mktemp)
for l in "${BUILT[@]}"; do
  bd="$PICO/builddir-mc6809-$l"
  if is_bench "$l"; then echo "$bd 1"; else echo "$bd 0"; fi
done > "$jobs_list"
results=$(xargs -P "$build_jobs" -L 1 "$0" __level < "$jobs_list")
rm -f "$jobs_list"
echo "==[ $(ts) build done ]=="

# --- 3. gate ----------------------------------------------------------------
fail=0
nlev=0
for l in "${BUILT[@]}"; do
  bd="$PICO/builddir-mc6809-$l"
  nlev=$((nlev + 1))
  # Each job reports "<builddir> <rc>"; a level that never reported never
  # built, and what lies in it is from some earlier compiler.
  if ! printf '%s\n' "$results" | grep -q "^builddir-mc6809-$l "; then
    echo "  FAIL $l: its build never ran"
    fail=1
    continue
  fi
  a=$(find "$bd" -maxdepth 2 -name libc.a -newer "$clang" -print -quit)
  if [ -z "$a" ]; then
    echo "  FAIL $l: no libc.a built by this clang (see $LOGDIR/builddir-mc6809-$l.log)"
    fail=1
  fi
done
echo "  libc.a: $nlev levels checked"
max_bin=0
for l in "${LEVEL_LIST[@]}"; do
  n=$(find "$PICO/builddir-mc6809-$l/test" -type f -perm -u+x -newer "$clang" -not -path '*.p/*' 2>/dev/null | wc -l | tr -d ' ')
  [ "$n" -gt "$max_bin" ] && max_bin=$n
done
for l in "${LEVEL_LIST[@]}"; do
  n=$(find "$PICO/builddir-mc6809-$l/test" -type f -perm -u+x -newer "$clang" -not -path '*.p/*' 2>/dev/null | wc -l | tr -d ' ')
  v=$(grep -c '\*\*\* Bad machine code:' "$LOGDIR/builddir-mc6809-$l.log" 2>/dev/null)
  f=$(grep -c '^FAILED: ' "$LOGDIR/builddir-mc6809-$l.log" 2>/dev/null)
  tag=ok
  if [ "$max_bin" -eq 0 ] || [ "$n" -lt $((max_bin / 2)) ]; then tag=FAIL; fail=1; fi
  if [ "${v:-0}" -gt 0 ]; then tag=FAIL; fail=1; fi
  printf '  %-18s bins=%-4s failed=%-4s verify=%-3s %s\n' "$l" "$n" "${f:-0}" "${v:-0}" "$tag"
done
# libc again under the machine verifier, at the levels the script picks.
# The build above shows verifier hits only where a level was built with it.
if [ "$verify" -eq 1 ]; then
  vscript="$LLVM_REPO/scripts/verify-picolibc.sh"
  if [ ! -x "$vscript" ]; then
    echo "  FAIL verify: no $vscript (--no-verify to skip)"
    fail=1
  elif "$vscript" "$PICO" >"$LOGDIR/verify.log" 2>&1; then
    echo "  $(tail -1 "$LOGDIR/verify.log")"
  else
    sed 's/^/  /' "$LOGDIR/verify.log"
    fail=1
  fi
fi
# What the change did to the size of each libc function, said last.
sizes() {
  local IFS=,
  "$PICO/scripts/libc-fnsize" --nm "$LLVM_BIN/llvm-nm" --llvm "$LLVM_REPO" \
      --pico "$PICO" --levels "${BUILT[*]}"
}
if [ "$fail" -ne 0 ]; then
  echo "==[ $(ts) tier2: gate FAILED; no bench ]=="
  exit 1
fi
if [ "$libc_only" -eq 1 ]; then
  sizes
  echo "==[ $(ts) tier2: gate passed ]=="
  exit 0
fi

# --- 4. bench (it takes the lock itself) ------------------------------------
exec 9>&-
echo "==[ $(ts) bench-parallel --skip-build --levels $levels ]=="
"$PICO/scripts/bench-parallel.sh" --skip-build --levels "$levels" \
     --build-jobs "$build_jobs" --test-jobs "$test_jobs" "${pass[@]+"${pass[@]}"}"
rc=$?
sizes
echo "==[ $(ts) tier2 END, exit $rc ]=="
exit "$rc"
