/*
 * ARM Compiler 5 (armcc) AEABI & hardfp runtime compatibility shims and
 * minimal newlib heap/syscall support for GNU arm-none-eabi-gcc builds.
 *
 * Prebuilt archives (emWin_M4F.lib, tunerlib3.lib, arm_cortexM7lfsp_math.lib)
 * reference AEABI memory helpers and __hardfp_* math entry points.
 */

#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------------- */
/* ARM AEABI memory helper routines                                          */
/* Note: __aeabi_memset takes (dest, n, c) -- argument order differs from C  */
/* memset(dest, c, n)!                                                       */
/* ------------------------------------------------------------------------- */

void __aeabi_memcpy(void *dest, const void *src, size_t n)
{
    memcpy(dest, src, n);
}

void __aeabi_memcpy4(void *dest, const void *src, size_t n)
{
    memcpy(dest, src, n);
}

void __aeabi_memcpy8(void *dest, const void *src, size_t n)
{
    memcpy(dest, src, n);
}

void __aeabi_memmove(void *dest, const void *src, size_t n)
{
    memmove(dest, src, n);
}

void __aeabi_memmove4(void *dest, const void *src, size_t n)
{
    memmove(dest, src, n);
}

void __aeabi_memmove8(void *dest, const void *src, size_t n)
{
    memmove(dest, src, n);
}

void __aeabi_memset(void *dest, size_t n, int c)
{
    memset(dest, c, n);
}

void __aeabi_memset4(void *dest, size_t n, int c)
{
    memset(dest, c, n);
}

void __aeabi_memset8(void *dest, size_t n, int c)
{
    memset(dest, c, n);
}

void __aeabi_memclr(void *dest, size_t n)
{
    memset(dest, 0, n);
}

void __aeabi_memclr4(void *dest, size_t n)
{
    memset(dest, 0, n);
}

void __aeabi_memclr8(void *dest, size_t n)
{
    memset(dest, 0, n);
}

/* ------------------------------------------------------------------------- */
/* ARM Compiler 5 hardfp math entry points referenced by emWin_M4F.lib       */
/* Compiled with -mfloat-abi=hard, double arguments/returns use VFP d0,      */
/* matching the calling convention expected by emWin_M4F.lib.                */
/* ------------------------------------------------------------------------- */

double __hardfp_ceil(double x)
{
    return ceil(x);
}

double __hardfp_floor(double x)
{
    return floor(x);
}

double __hardfp_sqrt(double x)
{
    return sqrt(x);
}

/* ------------------------------------------------------------------------- */
/* Bounded heap allocator (_sbrk) for newlib using linker heap region        */
/* ------------------------------------------------------------------------- */

extern char __HeapBase[];
extern char __HeapLimit[];

void *_sbrk(ptrdiff_t incr)
{
    static char *heap_end = __HeapBase;
    char *prev_heap_end = heap_end;

    if (heap_end + incr > __HeapLimit || heap_end + incr < __HeapBase)
    {
        errno = ENOMEM;
        return (void *)-1;
    }

    heap_end += incr;
    return prev_heap_end;
}

/* Minimal newlib bare-metal syscall stubs (suppresses libnosys link warnings) */
int _close(int fd)
{
    (void)fd;
    return -1;
}

int _lseek(int fd, int ptr, int dir)
{
    (void)fd;
    (void)ptr;
    (void)dir;
    return 0;
}

int _read(int fd, char *ptr, int len)
{
    (void)fd;
    (void)ptr;
    (void)len;
    return 0;
}

int _write(int fd, char *ptr, int len)
{
    (void)fd;
    (void)ptr;
    return len;
}

int _isatty(int fd)
{
    (void)fd;
    return 1;
}

int _fstat(int fd, void *st)
{
    (void)fd;
    (void)st;
    return 0;
}
