# Building, testing and benchmarking picolibc for the MC6809 / HD6309

This fork adds an MC6809 (and HD6309) port of picolibc, built with the
`llvm-mc6809` Clang/LLVM backend and exercised on the `usim` simulator,
6809 and HD6309 alike (MAME's `llvm6309` machine is an optional, slower
alternative for HD6309). The
harness cross-builds picolibc, runs the test suite on the emulators, and
records per-test cycle counts and pass/fail status to a SQLite ledger so
codegen trends are visible across commits and optimisation levels.

The build and test scripts under `scripts/` originally hard-coded one
developer's home directory. They now take every external location from
the environment, with **sibling-directory defaults**: by default the
other repositories are expected to sit next to this picolibc checkout.

## Directory layout (default)

```
<parent>/
├── picolibc/        ← this checkout
├── llvm-mc6809/     ← the LLVM backend, with a build dir at
│                       llvm/cmake-build-relassert-system/
├── usim/            ← the MC6809 simulator (usim09batch)
└── mame/            ← optional: MAME llvm6309 wrapper (run-mc6809-mame),
                        only needed with BENCH_HD6309_BACKEND=mame
```

If your checkouts live elsewhere, set the environment variables below —
nothing assumes a home-directory path.

## Prerequisites

1. **Build the compiler first** — the harness always uses your
   *just-built* clang from the LLVM tree:
   ```sh
   cd ../llvm-mc6809/llvm
   cmake -G Ninja -S . -B cmake-build-relassert-system \
         -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_ASSERTIONS=ON \
         -C ../clang/cmake/caches/MC6809.cmake          # once
   cmake --build cmake-build-relassert-system --target all -j 8
                                         # --target all: LTO needs a fresh ld.lld
   ```
   The default tree is optimised and has assertions on: it compiles
   picolibc about eight times as fast as a debug tree and writes the same
   code. To test another tree's compiler, a debug one say, name it in
   `LLVM_BUILD_SUBDIR`; a build directory set up for a different compiler
   is set up again when `tier2.sh` or `bench-parallel.sh` next builds it.
2. **Emulators** (the test runners): `usim09batch` runs everything,
   HD6309 included (`--hd6309`); the MAME-based `run-mc6809-mame` is an
   optional alternative for HD6309, selected with
   `BENCH_HD6309_BACKEND=mame`. With the default
   sibling layout these are found automatically; otherwise point the
   harness at them with the environment variables below.

## Environment variables

| Variable            | Default                                         | Purpose |
|---------------------|-------------------------------------------------|---------|
| `PICO`              | this repo (auto-detected from the script path)  | picolibc checkout root |
| `LLVM_REPO`         | `$PICO/../llvm-mc6809`                           | llvm-mc6809 checkout |
| `LLVM_BUILD_SUBDIR` | `llvm/cmake-build-relassert-system`             | build dir within `LLVM_REPO` |
| `LLVM_BIN`          | `$LLVM_REPO/$LLVM_BUILD_SUBDIR/bin`             | directory holding `clang`, `llvm-ar`, … |
| `USIM`              | `$PICO/../usim`                                 | usim checkout |
| `USIM09BATCH`       | `$USIM/usim09batch`                             | the simulator binary |
| `MAME_RUNNER`       | `$PICO/../mame/run-mc6809-mame`                 | MAME llvm6309 wrapper (HD6309 only) |
| `MC6809_BENCH_DB`   | `~/Documents/mc6809-bench/results.sqlite`       | bench results ledger |
| `MC6809_BENCH_RECORD_TAG` | unset                                     | a tag for a run that is not this machine's bench: every level it records is named with `-TAG` after it (`O0-ci`, `lit-ci`); the same as `bench-parallel.sh --record-tag TAG` |
| `MC6809_GATE_DIR`   | `~/Documents/mc6809-bench/gate`                 | where `quick-gate` keeps its own ledger, libc function sizes and logs |
| `MC6809_TOOLCHAIN`  | unset                                           | an installed bundle to use instead of a build tree (its `bin/` becomes `LLVM_BIN`); the ledger then records the commit its `clang` reports, and no build tree's builtins are touched |
| `BENCH_HD6309_BACKEND` | `usim`                                       | `mame` runs the 6309 levels on MAME |
| `NITROS9_USIM09PT`  | `usim09pt` on the PATH                          | the simulator NitrOS-9 boots on |
| `NITROS9_RECIPES`   | `~/Documents/NitrOS-9/nitros9/recipes/picothing` | NitrOS-9 build tree: the boot image and firmware are found there |
| `NITROS9_LEVEL`, `NITROS9_CPU` | `2`, `6809`                          | which NitrOS-9 to boot |
| `NITROS9_BOOT_DSK`, `NITROS9_FIRMWARE` | from `NITROS9_RECIPES`        | name the boot image and firmware outright |
| `MC6809_FP_MODULE`  | from the cross file                             | the FPO9 module to put on each OS-9 test disk |

`scripts/run-mc6809-os9`'s header lists the rest of its knobs (time limits,
the guest clock).

`bench-parallel.sh` exports `MAMELLVM6309=$MAME_RUNNER` and
`MC6809_HD6309_SIM=$BENCH_HD6309_BACKEND` for the lit Execution gate, so
its HD6309 tests run on the same emulator as the `-hd6309` levels (usim
unless you ask for MAME).

## Meson cross files are generated, not committed

Meson cross files must contain **absolute** paths to the toolchain, so
they are machine-specific. They are generated from a template and are
git-ignored:

```
scripts/cross-clang-mc6809-unknown-elf.txt.in   ← committed template
scripts/gen-mc6809-cross.sh                      ← generator
scripts/cross-clang-mc6809-unknown-elf.txt       ← generated (usim, DP=$00)
scripts/cross-clang-mc6809-unknown-elf-hd6309.txt ← generated (HD6309: usim, or MAME with BENCH_HD6309_BACKEND=mame; DP=$00)
scripts/cross-clang-mc6809-unknown-elf-dp7F.txt  ← generated (usim, DP=$7F)
scripts/cross-clang-mc6809-unknown-os9.txt.in   ← committed template (OS-9)
scripts/cross-clang-mc6809-unknown-os9.txt       ← generated (NitrOS-9 on usim09pt)
scripts/cross-clang-mc6809-unknown-decb.txt.in  ← committed template (DECB)
scripts/cross-clang-mc6809-unknown-decb.txt      ← generated (CoCo LOADM binaries)
```

Generate them after cloning (or whenever the toolchain moves):

```sh
./scripts/gen-mc6809-cross.sh           # uses the env vars / defaults above
LLVM_BIN=/opt/llvm-mc6809/bin ./scripts/gen-mc6809-cross.sh   # explicit override
```

`bench-parallel.sh` runs the generator automatically, so a normal bench
run needs no manual step.

## Scripts

| Script | Role |
|---|---|
| `bench-parallel.sh` | **Top-level orchestrator.** Per level: `meson setup` → scrub stale `*.c.o` → `ninja -k 0` build → one shared parallel test pool → record to the ledger. |
| `test-run-mc6809-os9` | Proves `run-mc6809-os9` finds the one firmware, loads `/J0` where an image needs it, and refuses an image that cannot reach the test disk, using stub tools. Takes seconds. |
| `test-bench-gates` | Proves the bench's exit status can fail and its one-at-a-time lock works, using a sandboxed copy of the bench and a stub lit. Takes seconds, touches nothing real. |
| `tier2.sh` | Validate a compiler change: libc.a at every level under the gates, then a bench of four levels, each level built once. `--quick` is the per-change form. Ends with the change in size of every libc function (`libc-fnsize`). |
| `quick-gate` | `tier2.sh --quick` for a change that is not committed yet: twelve benched levels and four libc-only by default, recorded in a ledger of its own (`$MC6809_GATE_DIR`), never the bench ledger. |
| `gate-compare` | Compare the cycles of two `quick-gate` runs level by level: totals, tests faster and slower, and those that moved most. |
| `debug-info-sweep` | Compile every C file of the library at the levels named with `-g` and with `-g0` and report those whose code differs (there must be none). About a minute a level; uses the levels' build directories without changing them. |
| `debug-info-compare` | The same for one compile command; what `debug-info-sweep` runs for each file. |
| `first-differing-pass` | Given two `-print-after-all` dumps of one file (say with and without `-g`), the first pass after which they differ, debug records and register numbers apart. |
| `gen-mc6809-cross.sh` | Generate the meson cross files from the template for this machine's toolchain location. |
| `run-mc6809-tests` | The recording test harness (`--record --multi LEVEL:DIR,…`) that `bench-parallel.sh` calls. |
| `run-mc6809-tests-local` | Lightweight local variant that sets the tool env vars and runs the harness. |
| `run-mc6809` | exe_wrapper: run one ELF on `usim09batch` (reads `$USIM09BATCH`). |
| `run-mc6809-mame` | exe_wrapper: run one ELF on HD6309 under MAME (reads `$MAME_LLVM6309_DIR`). |
| `run-mc6809-usim6309` | exe_wrapper: run one ELF on usim as a 6309 (`usim09batch --hd6309`). |
| `run-mc6809-os9` | exe_wrapper: run one OS-9 module under a real NitrOS-9 boot on `usim09pt`. |
| `mc6809-refresh` | Bring a builddir up to the compiler on disk (ninja cannot see a rebuilt clang). |
| `check-mc6809-toolchain` | The acceptance check for a rolled toolchain bundle (`--corpus` adds the picolibc test programs). |
| `sabotage-mc6809-check` | Breaks a copy of a bundle one way at a time and proves the check notices each. |
| `test-gen-mc6809-cross` | Proves the cross-file generator's output, using stub paths. |

## Build layout

One meson builddir per configuration: `builddir-mc6809-<LEVEL>`. Suffixes
stack: `-fp` (libm + stdio-float), `-lto` and `-hd6309` (6309 ISA), e.g.
`builddir-mc6809-Os-lto-hd6309-fp`. `-dp` on an LTO level (`Os-lto-dp`,
`Os-lto-hd6309-dp`) links with `-mlto-dp=64`, so the compiler puts global
variables in the direct page; each is its plain LTO level again with that
one flag, to compare against. `O0-hd6309` is the 6309 unoptimised, where
every local and argument lives in a stack slot. The 6309 levels run on usim unless
`BENCH_HD6309_BACKEND=mame`, and the ledger records them as `-hd6309-usim`
or `-hd6309-mame` to match.

## Quick start

```sh
# 1. Generate the cross files for your toolchain location.
./scripts/gen-mc6809-cross.sh

# 2. Configure and build one optimisation level by hand, with the bench's
#    options (the COMMON list in bench-parallel.sh).
meson setup builddir-mc6809-Os \
    --cross-file scripts/cross-clang-mc6809-unknown-elf.txt \
    -Doptimization=plain -Dc_args=-Os -Dcpp_args=-Os \
    -Dformat-default=integer -Dprintf-aliases=false -Dstdio-float=false \
    -Dposix-extensions=false -Dsearch-extensions=true -Dwant-libm=false \
    -Dmb-capable=false -Dio-long-long=false -Dio-percent-b=true \
    -Dmalloc-clear-allocated=false -Dtests=true \
    -Dtests-enable-stack-protector=false -Dfast-strcmp=false
ninja -C builddir-mc6809-Os

# 3. Run the test suite for that build dir.
./scripts/run-mc6809-tests-local --jobs 6 builddir-mc6809-Os
```

`-Doptimization=s` is not `-Os` here: for clang meson spells it `-Oz`, which
is what the `Oz` level is for. Every `Os` level is configured as above, with
no optimisation level of meson's and `-Os` given to the compiler. (On the
6309 it shares the argument with the processor:
`-Dc_args="['-Os','-mcpu=hd6309']"`.)

## Full parallel bench

`bench-parallel.sh` builds every optimisation level in parallel, runs the
full on-simulator test suite, and records cycle counts to the ledger.
With the default sibling layout no environment setup is needed, and with no
`--levels` it runs every level:

```sh
./scripts/bench-parallel.sh --build-jobs 5 --test-jobs 16
```

- 20 6809 levels + 8 HD6309 levels, all on usim, + 3 OS-9 levels + a lit
  gate (llvm-mc6809's `scripts/check-mc6809-lit.sh`, including the on-usim
  `test/MC/MC6809/Execution/` suite) = 32 ledger rows.  With
  `BENCH_HD6309_BACKEND=mame` the 8 HD6309 levels run on MAME instead,
  about 11x slower.
- Three OS-9 levels are in the default set as well: `os9-Os` (NitrOS-9
  Level 1), `os9-Os-fp` (Level 2) and `os9-Os-hd6309` (the 6309 build on the
  6309 NitrOS-9 Level 2), each booted on usim09pt. They are tallied one at
  a time rather than in the shared pool — a level is a NitrOS-9 level and
  CPU, which are environment variables, and one pool cannot hold two. They record no
  cycles: a boot is most of what a run costs, so a cycle count would be
  measuring the operating system. Their size column holds the OS-9 module's
  own size, the thing that has to fit in a task's blocks.
- Slow tests are **on by default** — pass `--fast` to opt out for a
  quick subset.

Run `./scripts/bench-parallel.sh --help` for the full option list.

### Lighter modes

A change still in the working tree is tried with `quick-gate`, which keeps
its results out of the bench ledger (about seven minutes):

```sh
./scripts/quick-gate before               # the compiler as committed
#   ... rebuild the compiler with the change ...
./scripts/quick-gate split-early          # a tag of your own, used once
./scripts/gate-compare before split-early
```

```sh
# one test, one level (~seconds) — reuses existing binaries
./scripts/bench-parallel.sh --skip-build --levels O1 --tests snprintf,asctime

# one level, full test set (~1–2 min)
PICOLIBC_BUILDDIR=$PWD/builddir-mc6809-O1 \
  ./scripts/run-mc6809-tests --record --jobs 8 --opt-level O1
```

## CI

`.github/workflows/mc6809.yml` runs on every push and pull request to
`mc6809-port`.  It is the quick check; the full bench above stays the gate
for a release.

It does not build a compiler.  It downloads an llvm-mc6809 release bundle,
named in the workflow (`DEFAULT_TOOLCHAIN_TAG`, a snapshot at present),
builds `usim09batch` and `usim09pt` from a pinned usim commit, builds
NitrOS-9's Pico-Thing mega images for Level 1 on the 6809 and Level 2 on the
6809 and the 6309 (from pinned commits of the main branches of NitrOS-9,
nitros9-languages and nitros9-apps), and runs the bench against the bundle
with a scratch ledger.  It does that in two jobs, side by side on runners of
their own: the bare-machine levels, and the OS-9 ones, which boot NitrOS-9
for every test and would otherwise double the run's length.  The OS-9 job
alone builds the images.

Every row the CI records is tagged (`--record-tag ci`): its levels are named
`O0-ci`, `os9-Os-ci` and so on, so a CI ledger can never be mistaken for the
full bench's, nor shadow its runs if the two are ever put together.

```sh
MC6809_TOOLCHAIN=/path/to/unpacked/bundle MC6809_BENCH_DB=/tmp/ci.sqlite \
    ./scripts/bench-parallel.sh \
    --levels O0,Os,Os-lto-fp,Os-hd6309 --fast --record-tag ci

NITROS9_RECIPES=/path/to/nitros9/recipes/picothing \
MC6809_TOOLCHAIN=/path/to/unpacked/bundle MC6809_BENCH_DB=/tmp/ci.sqlite \
    ./scripts/bench-parallel.sh \
    --levels os9-Os,os9-Os-fp,os9-Os-hd6309 --fast --record-tag ci
```

The same commands run locally against an unpacked bundle, which is how to
reproduce a CI failure.  Each job's verdict is its bench's exit status.

What it leaves out:

- the long-running tests (`--fast`) and the other 27 levels;
- the lit gate, which an installed toolchain has no tests for.

A change that needs a newer compiler than the named one fails here until
a release or snapshot with it is published and the name is moved.  The
workflow can be run by hand against another tag, and the bench run locally
against a build tree.

## ⚠️ The one mandatory gotcha — refresh after a compiler rebuild

**ninja cannot see that clang changed** (the compiler-binary mtime is
invisible to its dependency tracker), so after rebuilding LLVM a builddir
goes on testing objects built with the *old* compiler.

`bench-parallel.sh` takes care of it: it runs `ninja -t clean` on every level
before building, and refreshes the compiler-rt builtins when clang is newer
than they are.  For a level built by hand, `scripts/mc6809-refresh BUILDDIR`
does the same (see the OS-9 section below), and the runners refuse a program
older than the toolchain.  `meson setup --wipe BUILDDIR` remains the full
reset.

## One bench at a time

`bench-parallel.sh` and `run-mc6809-tests --record` share a kernel lock,
`$MC6809_BENCH_LOCK` (default `/tmp/mc6809-bench.lock`), held from start to
exit, and refuse to start if it is taken. The refusal lists the processes
holding it. It cannot go stale: there is nothing to clean up after a crash, and
the file itself is never removed. A killed bench's workers keep the lock until
they exit, because they can still write. Running `usim09batch` or an unrecorded
`run-mc6809-tests` by hand needs no lock and blocks nothing.

## The ledger

`$MC6809_BENCH_DB` (default `~/Documents/mc6809-bench/results.sqlite`) —
two tables:

- `runs(run_id, opt_level, timestamp, llvm_commit, picolibc_commit, …)`
  — one row per (level, run).
- `results(run_id, test_name, suite, status, wall_seconds, cycles, rc,
  opt_level, text_bytes)`.

Lit rows (`opt_level='lit'`) name a test by lit's identifier, such as
`LLVM :: CodeGen/MC6809/add.ll`. Rows from before that change hold the bare
file name, and `Runtime` for the one OS-9 case that was kept.

```sql
-- latest per-level tally
SELECT r.opt_level, res.status, COUNT(*)
  FROM results res JOIN runs r USING(run_id)
 WHERE r.run_id IN (SELECT MAX(run_id) FROM runs WHERE opt_level IS NOT NULL GROUP BY opt_level)
 GROUP BY r.opt_level, res.status ORDER BY r.opt_level, res.status;
```

Result statuses: `OK`, `EXPECTEDFAIL`, `SKIP`, `UNSUPPORTED`, `FAIL`,
`TIMEOUT`, `ERROR`, `UNEXPECTEDPASS`, `OSLIMIT`, and two for a test with no
program to run:

- `TOOBIG` — the program does not fit in 64K: a link that overflows a memory
  region or an OS-9 module, or one object the compiler or assembler cannot
  lay out.  Most of the math tests at the `-fp` levels.  It passes the bench,
  unless the test passed in the level's previous run.
- `BUILDFAIL` — it did not build for any other reason: the compiler failed,
  or the test calls a function the library does not have.  It fails the
  bench, and the harness prints the error behind it.  A test is offered only
  where the configuration builds the functions it calls (the conditions are
  in the `test/` build files), so there should be none.

## OS-9 / NitrOS-9 (`mc6809-unknown-os9`)

`gen-mc6809-cross.sh` also writes `cross-clang-mc6809-unknown-os9.txt`, for
building picolibc as OS-9 program modules.  Configure with:

```sh
meson setup builddir-mc6809-os9-Os \
    --cross-file scripts/cross-clang-mc6809-unknown-os9.txt \
    -Dpicocrt=false -Dsemihost=false -Dos-os9=true -Dposix-console=true \
    -Dtests=true -Doptimization=plain -Dc_args=-Os -Dcpp_args=-Os \
    -Dformat-default=integer -Dprintf-aliases=false -Dstdio-float=false \
    -Dposix-extensions=false -Dsearch-extensions=true -Dwant-libm=false \
    -Dmb-capable=false -Dio-long-long=false -Dio-percent-b=true \
    -Dmalloc-clear-allocated=false -Dtests-enable-stack-protector=false
```

For floating point, add `-Dstdio-float=true -Dwant-libm=true` and call the
directory `builddir-mc6809-os9-Os-fp`, exactly as the bare-metal `-fp` levels
do:

```sh
meson setup builddir-mc6809-os9-Os-fp \
    --cross-file scripts/cross-clang-mc6809-unknown-os9.txt \
    -Dpicocrt=false -Dsemihost=false -Dos-os9=true -Dposix-console=true \
    -Dtests=true -Doptimization=plain -Dc_args=-Os -Dcpp_args=-Os \
    -Dformat-default=integer -Dprintf-aliases=false -Dstdio-float=true \
    -Dposix-extensions=false -Dsearch-extensions=true -Dwant-libm=true \
    -Dmb-capable=false -Dio-long-long=false -Dio-percent-b=true \
    -Dmalloc-clear-allocated=false -Dtests-enable-stack-protector=false
```

A program that does floating point does not carry the MC6839 ROM: it links
the FPO9 module, which the compiler stages beside `mc6809-os9.lds` and which
the cross file passes to the test runner (`--fp-module`) to put on each test
disk.  Remember that the module shares the process's 64K address space with
the program and its data area, so a large floating-point program can run out
of room where the same program fits on bare metal -- the kernel says so
(`Error #207`, memory full) at start-up rather than half way through.

`-Dprintf-aliases=false` is not incidental.  Turning aliases on is a global
switch: it emits `-D_PICOLIBC_PRINTF` for every test built with
`printf_compile_args_d`, which pulls the double `vfprintf` into all of them,
and on a 64K target most of them then do not fit -- measured at Os-fp, build
failures go from 69 to 187, every one a section overflow.  A test that really
needs a particular printf variant opts in on its own rule, as
`libc-testsuite/sscanf` does with `-D_PICOLIBC_SCANF='d'` and a `--defsym`.
The consequence to remember is that any `printf_compile_args_*` a test asks
for here is **silently ignored**; if a test's diagnostics need floating point,
they have to be written another way (the math tests print bit patterns).

The start-up code, the `<os9.h>` system-call shims and `mc6809-os9.lds` come
from the compiler's OS-9 runtime (`libclang_rt.os9`, built by the LLVM tree's
`runtimes/builtins-mc6809-unknown-os9` target); the cross file's `os9_lds`
property points at the script and must exist before configuring.

Ninja has no edge from a test binary, or from `libc.a`'s objects, to the
compiler that built them -- not to `clang`, not to `libclang_rt.os9.a`, not to
`mc6809-os9.lds`.  So after rebuilding LLVM, `ninja -C builddir-…` relinks
nothing and rebuilds nothing, and the tests exercise the *previous* backend
while looking perfectly green.  One command puts a level right:

```sh
scripts/mc6809-refresh builddir-mc6809-os9-Os        # or any level
```

`run-mc6809-tests` and `bench-parallel.sh` do this themselves before every
measured run (it is `--refresh-only` of the same preflight), so the numbers
they report are always against the compiler on disk.  For anything run by
hand, the two runners compare the program against the toolchain and refuse
to run one that predates it -- exit 99, naming the command above.
`MC6809_ALLOW_STALE=1` runs it anyway.

Each test runs on a real NitrOS-9 boot (~2 s), driven by
`scripts/run-mc6809-os9` as meson's `exe_wrapper`:

```sh
export NITROS9_BOOT_DSK=…/NOS9_6809_L2_DEV_picothing_mega.dsk # has /J0
export NITROS9_FIRMWARE=…/rel_picothing.srec
export NITROS9_USIM09PT=…/usim/usim09pt
PICOLIBC_BUILDDIR=$PWD/builddir-mc6809-os9-Os \
    python3 scripts/run-mc6809-tests --jobs 8 --include-fake-fs
```

Both levels run the same binaries -- a level is a boot image, not a build,
since `U` is the data base wherever the kernel puts it:

```sh
NITROS9_LEVEL=1 PICOLIBC_BUILDDIR=$PWD/builddir-mc6809-os9-Os-fp \
    python3 scripts/run-mc6809-tests --jobs 8 --include-fake-fs \
            --opt-level os9-l1-Os-fp
```

`NITROS9_LEVEL` (default 2) picks the mega boot image out of
`NITROS9_RECIPES`, whose `/J0` descriptor is how the test disk is reached. The
firmware is the newest `rel_picothing.srec` there, since one REL boots every
level. An explicit `NITROS9_BOOT_DSK`/`NITROS9_FIRMWARE` still wins.

Give the run its own `--opt-level` label so the two levels get separate
ledger rows.

Expect a very different shape at Level 1: it has no DAT, so a program
shares the one 64K space with the system and the size limit is far lower
(measured on this boot image: 31804 bytes runs, 35568 is refused).  Level 1
refuses cleanly at every size, which is why the module-size gate is applied
only at Level 2, where the loader wedges instead.

The runner sets the guest's clock from the host at every boot (the kernel
starts at its 1986 epoch); `NITROS9_SETIME=off` leaves it alone, and
`NITROS9_SETIME='2026/08/19 12:00:00'` pins it.

### OS-9 text output

Descriptor-backed text output uses `I$WritLn`, so SCF sends CR with the
line-feed behavior selected by its path options (`PD.ALF`). RBF preserves
every byte; short writes at CR are handled by the existing flush loop.
Binary streams, raw `write`, memory streams
and cookie/custom callbacks retain their bytes. `fopen`, `fdopen` and
`freopen` honor `b` when choosing console output behavior.

Stdio does not translate CR or LF. Native newline character values are the
compiler's responsibility: the planned OS-9 clang change makes `\n` CR,
with `\l` for a physical LF. Released RC2 still defines `\n` as LF.

`test-os9-text` checks byte-preserving disk, binary, raw and cookie I/O,
seeks, mode changes and the compiler's newline delimiter. The companion
`test-os9-text-console` uses explicit CR, so it can test native console
behavior even with RC2; physical LF probes use octal `\012`. The runner
checks its raw emulator log for exact CR/LF text output and unchanged LF
binary/raw output before normalizing anything. Run both tests with
`-Dfast-bufio=false` and `true`.

### Shared OS-9 calls

The OS-9 build requires an LLVM runtime built with the canonical
[nitros9-c-libs](https://github.com/nitros9project/nitros9-c-libs) OS-call
provider (`NITROS9_OS_CALLS_ABI` in its installed `os9.h`). An older runtime
now produces an explicit compile-time error. Rebuild/install the LLVM OS-9
runtime and regenerate the cross file before configuring picolibc.

Picolibc keeps POSIX semantics and errno translation in `libos/os9`, and
calls the shared native assembly through the installed OS-9 header. It does
not vendor syscall implementations or add calling-convention wrappers.
The LLVM runtime pins the library revision and installs a source-hash
manifest alongside its runtime archive.
