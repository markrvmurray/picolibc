# Native errors and POSIX errno

OS-9 native ABI 2 returns the OS error code without modifying errno.
POSIX adapters translate that returned code themselves. In particular,
OS9_RESULT evaluates its call once and maps the returned value, not an
unrelated previous errno value.

Run the host regression against the shared library's declarations:

```sh
bash libos/os9/tests/run-errno-bindings.sh /path/to/nitros9-c-libs
```

It compiles the real read/write/close/rename/rmdir adapters against native
stubs that leave errno unchanged. It checks error translation, successful
byte counts, errno preservation on success, and single evaluation. Directory
cases inject read, seek and write failures during rename, and a delete
failure during rmdir, each with errno initially zero and stale. The rmdir
case also checks that the directory attribute is restored after failure.
