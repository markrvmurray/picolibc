#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include "os9-private.h"
#include "os9-dir.h"

ssize_t test_read(int, void *, size_t);
ssize_t test_write(int, const void *, size_t);
int test_close(int);
int test_rename(const char *, const char *);
int test_rmdir(const char *);

static int calls, fail, mode, restored;
static unsigned char directory_attribute;
enum { SIMPLE, RENAME_READ, RENAME_SEEK, RENAME_WRITE, RMDIR_DELETE };

int
_os_read(int p, void *b, int *n)
{
    (void)p;
    calls++;
    if ((mode == SIMPLE && fail) || mode == RENAME_READ)
        return 201;
    if (mode == RMDIR_DELETE)
        return OS9_E_EOF;
    if (mode != SIMPLE) {
        memset(b, 0, *n);
        memcpy(b, "old", 3);
        ((unsigned char *)b)[2] |= 0x80;
        return 0;
    }
    *n = 3;
    return 0;
}

int
_os_write(int p, const void *b, int *n)
{
    (void)p;
    (void)b;
    calls++;
    if ((mode == SIMPLE && fail) || mode == RENAME_WRITE)
        return 201;
    *n = 3;
    return 0;
}

int
_os_writeln(int p, const void *b, int *n)
{
    return _os_write(p, b, n);
}

int
_os_close(int p)
{
    (void)p;
    calls++;
    return mode == SIMPLE && fail ? 201 : 0;
}

int
_os_open(const char *name, int flags, int *fd)
{
    (void)name;
    (void)flags;
    *fd = 3;
    return 0;
}

int
n9_seek(struct n9_xu *position)
{
    (void)position;
    return mode == RENAME_SEEK ? 201 : 0;
}

int
n9_delete(const char *name)
{
    (void)name;
    return mode == RMDIR_DELETE ? 201 : 0;
}

int
n9_getstt_buf(int path, int fn, void *buf, int count)
{
    (void)path;
    (void)fn;
    memset(buf, 0, count);
    ((unsigned char *)buf)[0] = directory_attribute;
    return 0;
}

int
n9_setstt_buf(int path, int fn, const void *buf, int count)
{
    (void)path;
    (void)fn;
    assert(count == 1);
    directory_attribute = ((const unsigned char *)buf)[0];
    if (directory_attribute & 0x80)
        restored++;
    return 0;
}

int
main(void)
{
    char b[8];
    int previous, stage;

    fail = 1;
    calls = 0;
    errno = 17;
    assert(test_read(255, b, 8) == -1);
    assert(errno == EBADF);
    assert(calls == 1);
    calls = 0;
    errno = 17;
    assert(test_write(255, b, 8) == -1);
    assert(errno == EBADF);
    assert(calls == 1);
    calls = 0;
    errno = 17;
    assert(test_close(255) == -1);
    assert(errno == EBADF);
    assert(calls == 1);

    fail = 0;
    calls = 0;
    errno = 17;
    assert(test_read(0, b, 8) == 3);
    assert(errno == 17);
    assert(calls == 1);
    calls = 0;
    errno = 17;
    assert(test_write(1, b, 8) == 3);
    assert(errno == 17);
    assert(calls == 1);
    calls = 0;
    errno = 17;
    assert(test_close(3) == 0);
    assert(errno == 17);
    assert(calls == 1);

    for (previous = 0; previous <= 17; previous += 17) {
        for (stage = RENAME_READ; stage <= RENAME_WRITE; stage++) {
            mode = stage;
            errno = previous;
            assert(test_rename("old", "new") == -1);
            assert(errno == EBADF);
        }
        mode = RMDIR_DELETE;
        restored = 0;
        directory_attribute = 0x80;
        errno = previous;
        assert(test_rmdir("directory") == -1);
        assert(errno == EBADF);
        assert(restored == 1);
        assert(directory_attribute == 0x80);
    }
    return 0;
}
