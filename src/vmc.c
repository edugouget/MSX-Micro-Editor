/*
 * vmc.c - store (memory mapper) operations for MICRO.
 * Linked right after vm.s so that it lies in page 0: between vm_map() and
 * vm_unmap() only page 0/3 code and data may be used (no globals here, no
 * library calls; locals live on the stack in page 3).
 */
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;

u8  *vm_map(u16 st, u16 a) __sdcccall(0);
void vm_unmap(void) __sdcccall(0);
void mem_move(u8 *dst, const u8 *src, u16 n) __sdcccall(0);
u16  count_nl(const u8 *p, u16 n) __sdcccall(0);
u16  scan_nl(const u8 *p, u16 n) __sdcccall(0);
u16  rscan_nl(const u8 *pend, u16 n) __sdcccall(0);
u16  nth_nl(const u8 *p, u16 n, u16 *lines) __sdcccall(0);
u16  mem_search(const u8 *hay, u16 hlen, const u8 *needle, u16 nlen) __sdcccall(0);
extern u8 vm_bb[], vm_nd[];
extern u8 vm_st;          /* store of the scanners (page 0) */

#define BBSZ 512
#define WIN 0x4000u

/* largest chunk at d (<= c) that is entirely outside pages 1-2, or 0 */
static u16 low_room(u16 d, u16 c)
{
    if (d >= 0xC000u) return c;
    if (d < 0x4000u) return (c > 0x4000u - d) ? 0x4000u - d : c;
    return 0;
}

/* store -> memory */
void vm_rd(u16 st, u16 a, u8 *d, u16 n) __sdcccall(0)
{
    u16 c, k;
    while (n) {
        c = n > WIN ? WIN : n;
        k = low_room((u16)d, c);
        if (k) {
            c = k;
            mem_move(d, vm_map(st, a), c);
            vm_unmap();
        } else {
            if (c > BBSZ) c = BBSZ;
            mem_move(vm_bb, vm_map(st, a), c);
            vm_unmap();
            mem_move(d, vm_bb, c);
        }
        a += c; d += c; n -= c;
    }
}
/* memory -> store */
void vm_wr(u16 st, u16 a, const u8 *s, u16 n) __sdcccall(0)
{
    u16 c, k;
    while (n) {
        c = n > WIN ? WIN : n;
        k = low_room((u16)s, c);
        if (k) {
            c = k;
            mem_move(vm_map(st, a), s, c);
            vm_unmap();
        } else {
            if (c > BBSZ) c = BBSZ;
            mem_move(vm_bb, s, c);
            mem_move(vm_map(st, a), vm_bb, c);
            vm_unmap();
        }
        a += c; s += c; n -= c;
    }
}
/* store -> store, safe for overlapping ranges of the same store */
void vm_cp(u16 dst, u16 da, u16 src, u16 sa, u16 n) __sdcccall(0)
{
    u16 c;
    u8 back = (dst == src && da > sa);
    if (back) { da += n; sa += n; }
    while (n) {
        c = n > BBSZ ? BBSZ : n;
        if (back) { da -= c; sa -= c; }
        mem_move(vm_bb, vm_map(src, sa), c);
        mem_move(vm_map(dst, da), vm_bb, c);
        vm_unmap();
        if (!back) { da += c; sa += c; }
        n -= c;
    }
}

/* scanners of store vm_st (normally the text, 0) */
u16 vm_count_nl(u16 a, u16 n) __sdcccall(0)
{
    u16 t = 0, c;
    while (n) {
        c = n > WIN ? WIN : n;
        t += count_nl(vm_map(vm_st, a), c);
        vm_unmap();
        a += c; n -= c;
    }
    return t;
}
/* index of the first '\n' in [a, a+n), or n */
u16 vm_scan_nl(u16 a, u16 n) __sdcccall(0)
{
    u16 o = 0, c, r;
    while (n) {
        c = n > WIN ? WIN : n;
        r = scan_nl(vm_map(vm_st, a), c);
        vm_unmap();
        if (r < c) return o + r;
        o += c; a += c; n -= c;
    }
    return o;
}
/* bytes before e up to (not including) a '\n', at most n */
u16 vm_rscan_nl(u16 e, u16 n) __sdcccall(0)
{
    u16 o = 0, c, r;
    while (n) {
        c = n > WIN ? WIN : n;
        e -= c;
        r = rscan_nl(vm_map(vm_st, e) + c, c);
        vm_unmap();
        if (r < c) return o + r;
        o += c; n -= c;
    }
    return o;
}
/* skip up to *lines newlines in [a, a+n): offset just after the last one
   skipped (0 if none); *lines -= skipped */
u16 vm_nth_nl(u16 a, u16 n, u16 *lines) __sdcccall(0)
{
    u16 o = 0, res = 0, c, r, l = *lines;
    while (n && l) {
        c = n > WIN ? WIN : n;
        r = nth_nl(vm_map(vm_st, a), c, &l);
        vm_unmap();
        if (r) res = o + r;
        o += c; a += c; n -= c;
    }
    *lines = l;
    return res;
}
/* first match of needle (nlen <= 256) in [a, a+n): index or 0xFFFF */
u16 vm_search(u16 a, u16 n, const u8 *needle, u16 nlen) __sdcccall(0)
{
    u16 o = 0, k, c, r;
    if (!nlen || nlen > 256 || n < nlen) return 0xFFFF;
    mem_move(vm_nd, needle, nlen);
    k = n - nlen + 1;              /* candidate positions */
    while (k) {
        c = k > 0x3F00u ? 0x3F00u : k;
        r = mem_search(vm_map(vm_st, a), c + nlen - 1, vm_nd, nlen);
        vm_unmap();
        if (r != 0xFFFF) return o + r;
        o += c; a += c; k -= c;
    }
    return 0xFFFF;
}
