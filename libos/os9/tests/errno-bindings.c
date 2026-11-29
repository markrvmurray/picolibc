#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
ssize_t test_read(int,void *,size_t);
ssize_t test_write(int,const void *,size_t);
int test_close(int);
static int calls, fail;
int _os_read(int p,void *b,int *n) { (void)p;(void)b;calls++; if(fail)return 201; *n=3;return 0; }
int _os_write(int p,const void *b,int *n) { (void)p;(void)b;calls++; if(fail)return 201; *n=3;return 0; }
int _os_writeln(int p,const void *b,int *n) { return _os_write(p,b,n); }
int _os_close(int p) { (void)p;calls++;return fail?201:0; }
int main(void) {
 char b[8];
 fail=1;calls=0;errno=17;assert(test_read(255,b,8)==-1&&errno==EBADF&&calls==1);
 calls=0;errno=17;assert(test_write(255,b,8)==-1&&errno==EBADF&&calls==1);
 calls=0;errno=17;assert(test_close(255)==-1&&errno==EBADF&&calls==1);
 fail=0;calls=0;errno=17;assert(test_read(0,b,8)==3&&errno==17&&calls==1);
 calls=0;errno=17;assert(test_write(1,b,8)==3&&errno==17&&calls==1);
 calls=0;errno=17;assert(test_close(3)==0&&errno==17&&calls==1);
 return 0;
}
