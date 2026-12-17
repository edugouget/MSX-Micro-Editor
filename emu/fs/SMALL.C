/*
 * MICRO for MSX2 / MSX-DOS2
 * A text editor inspired by micro (https://micro-editor.github.io):
 * micro's keybindings, status line, command bar and syntax highlighting.
 *
 * Target: MSX2 with V9938 and 128 KB VRAM, SCREEN 7 (512x212, 16 colours),
 *         85x26 characters; MSX-DOS 2.x / Nextor.
 * Text is kept as UTF-8; files can be UTF-8 or the MSX character set.
 * Build : SDCC (z80).
 */
#include <stdint.h>
#include <setjmp.h>

typedef uint8_t u8;
typedef uint16_t u16;

/* ---------------------------------------------------------------- asm */
typedef struct { u8 a, b, c; u16 de, hl, ix; } regs_t;
void bdos(regs_t *r) __sdcccall(0);
void bios_call(u16 addr) __sdcccall(0);
void vdp_reg(u16 reg, u16 val) __sdcccall(0);
void mem_move(u8 *dst, const u8 *src, u16 n) __sdcccall(0);
u16  count_nl(const u8 *p, u16 n) __sdcccall(0);
void abort_entry(void);
void mem_fill(u8 *dst, u16 val, u16 n) __sdcccall(0);
u16  mem_diff(const u8 *a, const u8 *b, u16 n) __sdcccall(0);
u16  scan_nl(const u8 *p, u16 n) __sdcccall(0);
u16  rscan_nl(const u8 *pend, u16 n) __sdcccall(0);
u16  crlf_conv(void) __sdcccall(0);
u16  nth_nl(const u8 *p, u16 n, u16 *lines) __sdcccall(0);
u16  strip_cr(u8 *p, u16 n) __sdcccall(0);
u16  cf_span(const u8 *p, u16 n, u16 mask) __sdcccall(0);
u16  cf_cspan(const u8 *p, u16 n, u16 mask) __sdcccall(0);
u16  mem_chr(const u8 *p, u16 n, u16 c) __sdcccall(0);
u16  ascii_run(const u8 *p, u16 n) __sdcccall(0);
u16  mem_search(const u8 *hay, u16 hlen, const u8 *needle, u16 nlen) __sdcccall(0);
/* vdp7.s */
void vwrite(u16 lo, u16 hi, const u8 *src, u16 n) __sdcccall(0);
void vread(u16 lo, u16 hi, u8 *dst, u16 n) __sdcccall(0);
void set_palette(const u8 *p32) __sdcccall(0);
u16  rdslt_rom(u16 addr) __sdcccall(0);
void vdp_wait(void) __sdcccall(0);
void vdp_cmd(const u8 *r15) __sdcccall(0);
void draw_cell(u16 x, u16 y, u16 g, u16 s) __sdcccall(0);
void draw_row(u16 y, const u8 *newc, u8 *oldc) __sdcccall(0);
void fill_cells(u8 *p, u16 g, u16 s, u16 n) __sdcccall(0);
u16  layout(const u8 *g, const u8 *c, u16 n, u8 *out, u16 left, u16 max, u16 tab) __sdcccall(0);
void font_line(u16 lo, u16 hi, const u8 *fp, const u8 *tbl) __sdcccall(0);

u8 *cv_src, *cv_dst;
u16 cv_left, cv_room;
extern u8 heap_start;

/* ------------------------------------------------------- system vars */
#define LINL40  (*(volatile u8 *)0xF3AE)
#define RG7SAV  (*(volatile u8 *)0xF3E6)
#define RG8SAV  (*(volatile u8 *)0xFFE7)
#define RG9SAV  (*(volatile u8 *)0xFFE8)
#define PUTPNT  (*(u8 *volatile *)0xF3F8)
#define GETPNT  (*(u8 *volatile *)0xF3FA)
