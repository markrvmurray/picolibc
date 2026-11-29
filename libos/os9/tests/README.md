# Native errors and POSIX errno

OS-9 native ABI 2 returns the OS error code without modifying errno.
POSIX adapters translate that returned code themselves. In particular,
OS9_RESULT evaluates its call once and maps the returned value, not an
unrelated previous errno value.

Run the host regression against the shared library's declarations:

```sh
bash libos/os9/tests/run-errno-bindings.sh /path/to/nitros9-c-libs
```

It compiles the real read/write/close adapters against stubs that leave
errno unchanged. Six assertions check failure translation to EBADF,
successful byte counts, preserved errno on success, and single evaluation.

The target OS-9 objects and the same contract probe were also built with
LLVM MC6809 and executed in NitrOS-9 under MAME. The underlying kernel's
16-bit transfer limits are unchanged.
