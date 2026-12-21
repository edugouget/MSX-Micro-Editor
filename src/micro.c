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
u16  count_b(const u8 *p, u16 n, u16 c) __sdcccall(0);
u16  dec8(const u8 *s, u16 n, u8 *o, const u8 *tbl, u16 msx) __sdcccall(0);
u16  scan8(const u8 *p, u16 n, u16 *hist) __sdcccall(0);
u16  enc8(const u8 *s, u16 n, u8 *o, const u8 *tbl, u16 crlf) __sdcccall(0);
extern u8 s8_pend, s8_bad;
extern u16 e8_out;
/* vdp7.s */
void vwrite(u16 lo, u16 hi, const u8 *src, u16 n) __sdcccall(0);
void vread(u16 lo, u16 hi, u8 *dst, u16 n) __sdcccall(0);
void set_palette(const u8 *p32) __sdcccall(0);
u16  rdslt_rom(u16 addr) __sdcccall(0);
void vdp_wait(void) __sdcccall(0);
void vdp_cmd(const u8 *r15) __sdcccall(0);
void draw_cell(u16 x, u16 y, u16 g, u16 s) __sdcccall(0);
void draw_row(u16 y, const u8 *newc, u16 oldoff) __sdcccall(0);
/* the screen shadow (what is on screen, SH*ROWB bytes of (glyph,set)) lives in
   a mapper segment; these access it */
void scr_rd(u8 *dst, u16 off, u16 n) __sdcccall(0);
void scr_move(u16 doff, u16 soff, u16 n) __sdcccall(0);
void scr_fill(u16 v, u16 pairs) __sdcccall(0);
u16  scr_peek2(u16 off) __sdcccall(0);
void scr_poke(u16 off, u16 v) __sdcccall(0);
void fill_cells(u8 *p, u16 g, u16 s, u16 n) __sdcccall(0);
u16  layout(const u8 *g, const u8 *c, u16 n, u8 *out, u16 left, u16 max, u16 tab) __sdcccall(0);
void font_line(u16 lo, u16 hi, const u8 *fp, const u8 *tbl, u16 n) __sdcccall(0);
/* vm.s / vmc.c: memory mapper stores */
u16  vm_init(u16 nseg) __sdcccall(0);
u8   vm_peek(u16 st, u16 a) __sdcccall(0);
void vm_poke(u16 st, u16 a, u16 v) __sdcccall(0);
void vm_rd(u16 st, u16 a, u8 *d, u16 n) __sdcccall(0);
void vm_wr(u16 st, u16 a, const u8 *s, u16 n) __sdcccall(0);
void vm_cp(u16 dst, u16 da, u16 src, u16 sa, u16 n) __sdcccall(0);
u16  vm_count_nl(u16 a, u16 n) __sdcccall(0);
u16  vm_scan_nl(u16 a, u16 n) __sdcccall(0);
u16  vm_rscan_nl(u16 e, u16 n) __sdcccall(0);
u16  vm_nth_nl(u16 a, u16 n, u16 *lines) __sdcccall(0);
u16  vm_search(u16 a, u16 n, const u8 *needle, u16 nlen) __sdcccall(0);
extern u8 lb[], chc[], iob[];   /* page 0 buffers (vm.s) */
extern u8 vm_st;
#define IOBSZ 1024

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
#define NEWKEY6 (*(volatile u8 *)0xFBEB)
#define KEYBUF  ((u8 *)0xFBF0)
#define KEYEND  ((u8 *)0xFC18)
#define TPATOP  (*(u16 *)0x0006)
#define INITXT  0x006C

/* -------------------------------------------------------------- screen */
#define SW 85                 /* 512 / 6 */
#define SH 26                 /* 212 / 8 */
#define ROWB (SW * 2)         /* bytes per row of (glyph,set) cells */
#define TROWS 24
#define STATROW 24
#define MSGROW 25
#define LMAX 320              /* bytes of a line that are displayed */
/* mapper stores (indexes into vm_seg): text 64 KB, clipboard and undo 32 KB each */
#define ST_T 0
#define ST_C 5
#define ST_U 8
#define ST_X 11               /* scratch: help text */
#define NSEG 14               /* + 1 segment for the screen shadow (vm.s SCRSEG) */
#define MINSEG 32             /* 512 KB mapper required */
#define TEXTSZ 0xFF00u
#define CLIPSZ 32000u

/* colour sets (pre-rendered fonts in VRAM page 1) */
enum { S_NORMAL, S_COMMENT, S_STATEMENT, S_TYPE, S_CONST, S_STRING, S_SPECIAL,
       S_LINENUM, S_SELECT, S_STATUS, NSETS };
static const u8 setfg[NSETS] = { 1, 2, 3, 4, 5, 6, 7, 8, 15, 0 };
static const u8 setbg[NSETS] = { 0, 0, 0, 0, 0, 0, 0, 0, 9, 10 };
/* palette: R<<4|B, G */
static const u8 palette[32] = {
    0x00,0, 0x66,6, 0x33,4, 0x71,6, 0x33,7, 0x76,3, 0x37,6, 0x71,4,
    0x34,3, 0x15,2, 0x66,6, 0x64,6, 0x11,4, 0x65,2, 0x55,5, 0x77,7 };
static const u8 defpal[32] = {
    0x00,0, 0x00,0, 0x11,6, 0x33,7, 0x17,1, 0x27,3, 0x51,1, 0x27,6,
    0x71,1, 0x73,3, 0x61,6, 0x64,6, 0x11,4, 0x65,2, 0x55,5, 0x77,7 };

u16 set_y[NSETS], set_ex[NSETS], set_ey[NSETS];
u8  set_bgc[NSETS];
#include "extfont.h"
#define EXT0 0x0A            /* extra glyphs are 0x0A.. with bit 6 in the set */

static u8 rowc[ROWB];         /* row being built */
static u8 lc[LMAX];           /* colour classes of the line in lb */
static u8 force_redraw;
static u8 cur_vis, cur_x, cur_y, cur_g, cur_s, cur_set;

/* ------------------------------------------------------- text buffer */
/* the text is a gap buffer in mapper store ST_T: store addresses [0,bsize) */
static u16 bsize, gs, ge;          /* gap [gs,ge) */
static u8 *tmp;                    /* low memory scratch (syntax/help files, save) */
static u16 tmpsz;
#define GAPL (ge - gs)
#define TLEN (bsize - GAPL)

#define UNDOSZ 32000u
static u16 cliplen;
static u16 upos, uend;   /* undo log in mapper store ST_U */
static u8 ugroup, ufirst, ucoalesce;

static u16 cur, cline, topline, leftcol, wantcol, nlines;
static u16 sel;  /* anchor, NONE when no selection */
#define NONE 0xFFFF
static u8 modified, crlf = 1, ruler = 1, autoindent = 1, overwrite, tabsize = 4;
#define ENC_MSX 0
#define ENC_UTF8 1
#define ENC_1252 2
#define ENC_U16LE 3
#define ENC_U16BE 4
static const char *const enc_name[] = { "msx", "utf-8", "cp1252", "utf-16le", "utf-16be" };
static u8 enc = ENC_MSX, defenc = ENC_MSX, bom;
static u8 lastcut, sticky;
static u8 deadkeys = 1, dead, starting;   /* dead keys: pending accent in dead */
static u8 dirty;          /* 0 = text unchanged, 1 = only line dirty_line, 2 = all,
                             3 = lines dirty_line..+dirty_k changed, lines below shifted by dirty_k */
static u16 dirty_line;
static int dirty_k;
static u16 last_top = NONE, last_left, last_sa, last_sb;
static u8 last_gutter, last_tab, last_synver, synver;
static u8 gutter, textw;
static char fname[80];
static char msg[160];
static char findstr[64];
static char cmdline[80];
static char progdir[64];
static regs_t R;
static jmp_buf jb;
static u8 quit;
static u8 fh = 0xFF;   /* open file handle */

/* --------------------------------------------------------- utilities */
static u16 slen(const char *s) { u16 n = 0; while (s[n]) n++; return n; }
static void scpy(char *d, const char *s) { while ((*d++ = *s++)); }
static void scat(char *d, const char *s) { scpy(d + slen(d), s); }
static char *utoa_(u16 v, char *p)
{
    char t[6]; u8 i = 0;
    do { t[i++] = '0' + v % 10; v /= 10; } while (v);
    while (i) *p++ = t[--i];
    *p = 0;
    return p;
}
static u16 atou(const char *s, u8 *ok)
{
    u16 v = 0; *ok = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s++ - '0'); *ok = 1; }
    if (*s) *ok = 0;
    return v;
}
static u8 lower(u8 c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static u8 streqi(const char *a, const char *b)
{
    while (*a && lower(*a) == lower(*b)) { a++; b++; }
    return *a == 0 && *b == 0;
}

/* ----------------------------------------------------- character sets */
/* MSX international character set 0x80..0xFF -> Unicode (0 = no equivalent) */
static const u16 msx_uni[128] = {
    0x00C7,0x00FC,0x00E9,0x00E2,0x00E4,0x00E0,0x00E5,0x00E7,0x00EA,0x00EB,0x00E8,0x00EF,0x00EE,0x00EC,0x00C4,0x00C5,
    0x00C9,0x00E6,0x00C6,0x00F4,0x00F6,0x00F2,0x00FB,0x00F9,0x00FF,0x00D6,0x00DC,0x00A2,0x00A3,0x00A5,0x20A7,0x0192,
    0x00E1,0x00ED,0x00F3,0x00FA,0x00F1,0x00D1,0x00AA,0x00BA,0x00BF,0x2310,0x00AC,0x00BD,0x00BC,0x00A1,0x00AB,0x00BB,
    0x00C3,0x00E3,0x0128,0x0129,0x00D5,0x00F5,0x0168,0x0169,0x0132,0x0133,0x00BE,0x223D,0x25CA,0x2030,0x00B6,0x00A7,
    0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0, 0x0394,0x2021,0x03C9,0x2588,0x2584,0x258C,0x2590,0x2580,
    0x03B1,0x00DF,0x0393,0x03C0,0x03A3,0x03C3,0x00B5,0x03C4,0x03A6,0x0398,0x03A9,0x03B4,0x221E,0x2205,0x2208,0x2229,
    0x2261,0x00B1,0x2265,0x2264,0x2320,0x2321,0x00F7,0x2248,0x00B0,0x2219,0x00B7,0x221A,0x207F,0x00B2,0x25A0,0
};
/* Latin-1 U+00C0..U+00FF folded to a plain letter when MSX has no glyph */
static const char fold_c0[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";

/* MSX code -> Unicode code point (codes without equivalent go to U+F700+code) */
static u16 msx_cp(u8 b)
{
    u16 u;
    if (b < 0x80) return b;
    u = msx_uni[b - 0x80];
    return u ? u : 0xF700 + b;
}
/* Unicode -> MSX code; *exact = 0 when folded; returns 0 if impossible */
static u8 uni_msx(u16 cp, u8 *exact)
{
    u8 i;
    *exact = 1;
    if (cp < 0x80) return cp;
    if (cp >= 0xF700 && cp < 0xF800) return cp - 0xF700;
    for (i = 0; i < 128; i++) if (msx_uni[i] == cp) return 0x80 + i;
    *exact = 0;
    if (cp >= 0xC0 && cp <= 0xFF) return fold_c0[cp - 0xC0];
    switch (cp) {
    case 0x00A0: return ' ';
    case 0x2018: case 0x2019: case 0x00B4: return '\'';
    case 0x201C: case 0x201D: return '"';
    case 0x2013: case 0x2014: return '-';
    case 0x2022: return 0xF9;
    case 0x03B2: return 0xE1;
    }
    return 0;
}
/* Windows-1252 0x80..0x9F (undefined codes map to themselves) */
static const u16 w1252[32] = {
    0x20AC,0x0081,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,0x02C6,0x2030,0x0160,0x2039,0x0152,0x008D,0x017D,0x008F,
    0x0090,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x02DC,0x2122,0x0161,0x203A,0x0153,0x009D,0x017E,0x0178 };
static u8 uni_1252(u16 cp, u8 *exact)
{
    u8 i;
    *exact = 1;
    if (cp < 0x80 || (cp >= 0xA0 && cp <= 0xFF)) return cp;
    for (i = 0; i < 32; i++) if (w1252[i] == cp) return 0x80 + i;
    *exact = 0;
    switch (cp) {
    case 0x2219: return 0xB7;
    case 0x2264: return '<';
    case 0x2265: return '>';
    case 0x2248: return '~';
    }
    return '?';
}
/* code point of byte b in the current 8-bit encoding */
static u16 byte_cp(u8 b)
{
    if (enc == ENC_1252) return (b >= 0x80 && b < 0xA0) ? w1252[b - 0x80] : b;
    return msx_cp(b);
}
static u8 enc_utf8(u16 cp, u8 *o)
{
    if (cp < 0x80) { o[0] = cp; return 1; }
    if (cp < 0x800) { o[0] = 0xC0 | (cp >> 6); o[1] = 0x80 | (cp & 0x3F); return 2; }
    o[0] = 0xE0 | (cp >> 12); o[1] = 0x80 | ((cp >> 6) & 0x3F); o[2] = 0x80 | (cp & 0x3F);
    return 3;
}
static u8 u8len(u8 b) { return b < 0xC0 ? 1 : b < 0xE0 ? 2 : b < 0xF0 ? 3 : 4; }
#define ISCONT(b) (((b) & 0xC0) == 0x80)
/* decode at p (n bytes available); returns length, code point in *cp */
static u8 dec_utf8(const u8 *p, u16 n, u16 *cp)
{
    u8 b = p[0], l, i;
    if (b < 0x80) { *cp = b; return 1; }
    l = u8len(b);
    if (b < 0xC2 || l > n) { *cp = 0xFFFD; return 1; }
    if (l == 4) { *cp = 0xFFFD; }
    else *cp = (l == 2) ? (b & 0x1F) : (b & 0x0F);
    for (i = 1; i < l; i++) {
        if (!ISCONT(p[i])) { *cp = 0xFFFD; return i; }
        if (l < 4) *cp = (*cp << 6) | (p[i] & 0x3F);
    }
    return l;
}
/* convert an MSX-charset string (from the keyboard) to UTF-8 */
static u16 msx_to_u8str(const char *s, u8 *o)
{
    u16 n = 0;
    while (*s) n += enc_utf8(msx_cp((u8)*s++), o + n);
    o[n] = 0;
    return n;
}

/* ---------------------------------------------------------- keyboard */
static u8 key_avail(void) { return GETPNT != PUTPNT; }
static u8 key_get(void)
{
    u8 *p, c;
    while (GETPNT == PUTPNT) {
        __asm
        ei
        halt
        __endasm;
    }
    p = GETPNT; c = *p; p++;
    if (p == KEYEND) p = KEYBUF;
    GETPNT = p;
    return c;
}
#define SHIFT_DOWN (!(NEWKEY6 & 1))
#define CTRL_DOWN  (!(NEWKEY6 & 2))

/* -------------------------------------------------------- gap buffer */
/* logical text [a, a+n) -> memory */
static void text_rd(u8 *d, u16 a, u16 n)
{
    u16 k = 0;
    if (a < gs) { k = gs - a; if (k > n) k = n; vm_rd(ST_T, a, d, k); }
    if (k < n) vm_rd(ST_T, a + k + GAPL, d + k, n - k);
}
/* logical text [a, a+n) -> store st at address d */
static void text_to(u8 st, u16 d, u16 a, u16 n)
{
    u16 k = 0;
    if (a < gs) { k = gs - a; if (k > n) k = n; vm_cp(st, d, ST_T, a, k); }
    if (k < n) vm_cp(st, d + k, ST_T, a + k + GAPL, n - k);
}

/* ch(): byte at logical offset p, through a small cache */
static u16 chb, chl;
static u8 ch(u16 p)
{
    u16 l = TLEN, n;
    if ((u16)(p - chb) < chl) return chc[p - chb];
    if (p >= l) return 0;
    chb = p >= 32 ? p - 32 : 0;
    n = l - chb; if (n > 64) n = 64;
    text_rd(chc, chb, n);
    chl = n;
    return chc[p - chb];
}

static void move_gap(u16 p)
{
    if (p < gs) {
        u16 n = gs - p;
        vm_cp(ST_T, ge - n, ST_T, p, n);
        gs = p; ge -= n;
    } else if (p > gs) {
        u16 n = p - gs;
        vm_cp(ST_T, gs, ST_T, ge, n);
        gs = p; ge += n;
    }
}

static u16 nl_between(u16 a, u16 b)  /* newlines in [a,b) */
{
    u16 n = 0;
    if (a >= b) return 0;
    if (a < gs) { u16 e = b < gs ? b : gs; n += vm_count_nl(a, e - a); a = e; }
    if (a < b) n += vm_count_nl(a + GAPL, b - a);
    return n;
}

static u16 line_start(u16 p)
{
    u16 n;
    if (p > gs) {
        n = p - gs;
        n -= vm_rscan_nl(ge + n, n);
        if (n) return gs + n;
        p = gs;
    }
    return p - vm_rscan_nl(p, p);
}
static u16 line_end(u16 p)
{
    u16 l = TLEN, n;
    if (p < gs) {
        n = vm_scan_nl(p, gs - p);
        if (p + n < gs) return p + n;
        p = gs;
    }
    return p + vm_scan_nl(p + GAPL, l - p);
}
/* copy [a,b) (at most LMAX bytes) into lb */
static u16 get_line(u16 a, u16 b)
{
    u16 n = b - a;
    if (n > LMAX) n = LMAX;
    text_rd(lb, a, n);
    return n;
}

static u16 col_of(u16 p)
{
    u16 s = line_start(p), c = 0;
    u8 b;
    while (s < p) {
        b = ch(s);
        if (b == '\t') c += tabsize - c % tabsize;
        else if (!ISCONT(b)) c++;
        s++;
    }
    return c;
}
static u16 next_char(u16 p)
{
    u16 l = TLEN;
    if (p < l) { p++; while (p < l && ISCONT(ch(p))) p++; }
    return p;
}
static u16 prev_char(u16 p)
{
    if (p) { p--; while (p && ISCONT(ch(p))) p--; }
    return p;
}
static u16 pos_at_col(u16 s, u16 col)
{
    u16 c = 0, l = TLEN, w; u8 x;
    while (s < l && (x = ch(s)) != '\n') {
        w = (x == '\t') ? tabsize - c % tabsize : 1;
        if (c + w > col) break;
        c += w;
        s = next_char(s);
    }
    return s;
}

static void goto_pos(u16 p)
{
    if (p > TLEN) p = TLEN;
    if (p > cur) cline += nl_between(cur, p);
    else cline -= nl_between(p, cur);
    cur = p;
}

static u16 line_pos(u16 ln)  /* offset of start of line ln (0 based) */
{
    u16 p, l = TLEN;
    if (!ln) return 0;
    p = vm_nth_nl(0, gs, &ln);
    if (!ln) return p;
    p = gs + vm_nth_nl(ge, l - gs, &ln);
    if (ln) return line_start(l);
    return p;
}

/* ======================================================= syntax engine */
/* Syntax files live in <program dir>\SYNTAX\*.SYN (see README). */
#define KWSZ 1536
#define F_ID   1
#define F_IDC  2
#define F_DIG  4
#define F_STR  8
#define F_LCOM 16
#define F_BLK  32
#define F_NUMP 64
#define F_WS  128
static u8 kws[KWSZ];
static u16 kwlen, kwh[32];
u8 *cf;          /* class flags, 256-byte aligned (set up in main) */
struct {
    u8 on, icase, nlc, nblk, esc, pre;
    char lc[2][6];
    char bo[3][6], bc[3][6];
    u8 bcls[3];
    char strd[6];
    char name[12];
} syn;

#define CKSTEP 32
#define CKMAX 64
static u16 ck_off[CKMAX];
static u8 ck_st[CKMAX], ck_n = 1;
static u8 rowst[TROWS + 1];

static u8 kwhash(const u8 *s, u8 n) { return ((n << 3) + s[0] + s[n - 1]) & 31; }
static void kw_add(const u8 *w, u8 n, u8 cls)
{
    u8 h, i, t[32];
    if (n > 31 || kwlen + 4 + n > KWSZ) return;
    for (i = 0; i < n; i++) t[i] = syn.icase ? lower(w[i]) : w[i];
    h = kwhash(t, n);
    kws[kwlen] = kwh[h] & 255; kws[kwlen + 1] = kwh[h] >> 8;
    kws[kwlen + 2] = cls; kws[kwlen + 3] = n;
    mem_move(kws + kwlen + 4, t, n);
    kwh[h] = kwlen + 1;
    kwlen += 4 + n;
}
static u8 kw_find(const u8 *w, u8 n)
{
    u8 t[32], i;
    u16 e;
    if (n > 31) return 0;
    if (syn.icase) { for (i = 0; i < n; i++) t[i] = lower(w[i]); w = t; }
    e = kwh[kwhash(w, n)];
    while (e) {
        u8 *k = kws + e - 1;
        if (k[3] == n && !mem_diff(k + 4, w, n)) return k[2];
        e = k[0] | (k[1] << 8);
    }
    return 0;
}
/* does s match at q (q < e)? */
static u8 match_p(const u8 *q, const u8 *e, const char *s)
{
    u8 x;
    while ((x = *s++)) {
        if (q >= e) return 0;
        if (syn.icase ? lower(*q) != lower(x) : *q != x) return 0;
        q++;
    }
    return 1;
}
/* first match of s in [q, e), or 0 */
static const u8 *find_p(const u8 *q, const u8 *e, const char *s)
{
    while (q < e) {
        q += mem_chr(q, e - q, (u8)s[0]);
        if (q >= e) break;
        if (match_p(q, e, s)) return q;
        q++;
    }
    return 0;
}
static u8 *hc;              /* colour output of hl_line, 0 = state only */
static const u8 *hp;        /* start of the line being highlighted */
static void paint(const u8 *a, const u8 *b, u8 k)
{
    if (hc && b > a) mem_fill(hc + (a - hp), k, b - a);
}

/* highlight one line: p[0..n), entry state st (0 or block+1). c may be 0.
   Returns the state at the end of the line. */
static u8 hl_line(const u8 *p, u16 n, u8 st, u8 *c)
{
    const u8 *q = p, *e = p + n, *t;
    u8 k, f, b, mk, l;
    hc = c; hp = p;
    paint(p, e, S_NORMAL);
    if (!syn.on) return 0;
    if (st) {
        k = st - 1;
        t = find_p(q, e, syn.bc[k]);
        if (!t) { paint(q, e, syn.bcls[k]); return st; }
        t += slen(syn.bc[k]);
        paint(q, t, syn.bcls[k]);
        q = t;
    } else {
        if (syn.pre) {
            t = q + cf_span(q, n, F_WS);
            if (t < e && *t == syn.pre) { paint(q, e, S_SPECIAL); return 0; }
        }
        if (!c) {   /* state only: without a block opener the line ends in state 0 */
            for (k = 0; k < syn.nblk; k++)
                if ((syn.icase && (cf[(u8)syn.bo[k][0]] & F_ID)) ||
                    mem_search(p, n, (const u8 *)syn.bo[k], slen(syn.bo[k])) != NONE) break;
            if (k == syn.nblk) return 0;
        }
    }
    mk = c ? 0x7F : F_BLK | F_LCOM | F_STR;    /* without colours only these matter */
    while (q < e) {
        q += cf_cspan(q, e - q, mk);
        if (q >= e) break;
        b = *q; f = cf[b];
        if (f & F_BLK) {
            for (k = 0; k < syn.nblk; k++) if (match_p(q, e, syn.bo[k])) break;
            if (k < syn.nblk) {
                t = find_p(q + slen(syn.bo[k]), e, syn.bc[k]);
                if (!t) { paint(q, e, syn.bcls[k]); return k + 1; }
                t += slen(syn.bc[k]);
                paint(q, t, syn.bcls[k]);
                q = t;
                continue;
            }
        }
        if (f & F_LCOM) {
            for (k = 0; k < syn.nlc; k++) {
                const char *m = syn.lc[k];
                if (match_p(q, e, m)) {
                    if (cf[(u8)m[0]] & F_ID) {   /* word marker, e.g. REM */
                        l = slen(m);
                        if (q > p && (cf[q[-1]] & F_IDC)) continue;
                        if (q + l < e && (cf[q[l]] & F_IDC) && (cf[(u8)m[l - 1]] & F_IDC)) continue;
                    }
                    paint(q, e, S_COMMENT);
                    return 0;
                }
            }
        }
        if (f & F_STR) {
            t = q + 1;
            for (;;) {
                const u8 *z = t + mem_chr(t, e - t, b), *x;
                if (syn.esc && (x = t + mem_chr(t, z - t, syn.esc)) < z) { t = x + 2; if (t > e) t = e; continue; }
                t = z < e ? z + 1 : e;
                break;
            }
            paint(q, t, S_STRING);
            q = t;
            continue;
        }
        if (((f & F_DIG) || ((f & F_NUMP) && q + 1 < e && (cf[q[1]] & F_IDC))) &&
            (q == p || !(cf[q[-1]] & F_IDC))) {
            t = q + 1;
            while (t < e && ((cf[*t] & F_IDC) || *t == '.')) t++;
            paint(q, t, S_CONST);
            q = t;
            continue;
        }
        if (f & F_ID) {
            t = q + 1;
            t += cf_span(t, e - t, F_IDC);
            if (c && t - q < 32 && (k = kw_find(q, t - q))) paint(q, t, k);
            q = t;
            continue;
        }
        q++;
    }
    return 0;
}

/* syntax state at the start of line 'line' (uses checkpoints every CKSTEP lines) */
static u8 state_at(u16 line)
{
    u16 p, l, le, n;
    u8 k, st;
    if (!syn.on || !syn.nblk) return 0;
    k = line / CKSTEP;
    if (k >= ck_n) k = ck_n - 1;
    p = ck_off[k]; st = ck_st[k]; l = (u16)k * CKSTEP;
    while (l < line) {
        /* read a block of lines into iob and scan the lines it holds whole */
        u16 tl = TLEN, b = p, c = tl - p, i = 0, e;
        if (c > IOBSZ) c = IOBSZ;
        text_rd(iob, b, c);
        for (;;) {
            e = scan_nl(iob + i, c - i);
            if (i + e == c && b + c < tl) break;     /* line not whole in iob */
            n = e > LMAX ? LMAX : e;                 /* as displayed (see get_line) */
            st = hl_line(iob + i, n, st, 0);
            p = b + i + e + 1; l++;
            i += e + 1;
            if (!(l % CKSTEP) && l / CKSTEP == ck_n && ck_n < CKMAX) {
                ck_off[ck_n] = p; ck_st[ck_n] = st; ck_n++;
            }
            if (l >= line || i >= c) break;
        }
        if (i == 0) {                                /* a line longer than iob */
            le = line_end(p);
            n = get_line(p, le);
            st = hl_line(lb, n, st, 0);
            p = le + 1; l++;
            if (!(l % CKSTEP) && l / CKSTEP == ck_n && ck_n < CKMAX) {
                ck_off[ck_n] = p; ck_st[ck_n] = st; ck_n++;
            }
        }
    }
    return st;
}

static const char *const syn_keys[] = {
    "statement", "type", "constant", "special", 0 };
static const u8 syn_cls[] = { S_STATEMENT, S_TYPE, S_CONST, S_SPECIAL };

/* parse one "word word word" value into keywords of class cls */
static void add_words(u8 *v, u8 cls)
{
    u8 *w;
    while (*v) {
        while (*v == ' ' || *v == '\t') v++;
        w = v;
        while (*v && *v != ' ' && *v != '\t') v++;
        if (v > w) kw_add(w, v - w, cls);
    }
}
static void copy_tok(char *d, u8 **v, u8 max)
{
    u8 n = 0;
    while (**v == ' ' || **v == '\t') (*v)++;
    while (**v && **v != ' ' && **v != '\t') { if (n < max - 1) d[n++] = **v; (*v)++; }
    d[n] = 0;
}

static u8 *syn_tmp;   /* file contents (in tmp) */
static u16 syn_tlen;

/* call fn(key, value) for each "key: value" line; returns 1 if fn stopped */
static u8 syn_detect_ok;
static const char *syn_ext;
/* index of the "detect:" lines of all syntax files, built by the first full
   scan: entries "NAME.SYN\0words\0" */
static char sidx[320];
static u16 sidx_n;
static u8 sidx_ok, sidx_build;
static void sidx_add(const char *s)
{
    u16 l = slen(s) + 1;
    if (!sidx_build) return;
    if (sidx_n + l + 1 > sizeof(sidx)) { sidx_build = 0; return; }
    scpy(sidx + sidx_n, s);
    sidx_n += l - 1;
}
static void syn_line(char *key, u8 *val, u8 pass)
{
    u8 i;
    if (pass == 0) {   /* detection only */
        if (streqi(key, "detect")) {
            char w[8];
            sidx_add((char *)val); sidx_add(" ");
            while (*val) {
                copy_tok(w, &val, 8);
                if (w[0] && streqi(w, syn_ext)) syn_detect_ok = 1;
            }
        }
        return;
    }
    if (streqi(key, "filetype")) { copy_tok(syn.name, &val, 12); return; }
    if (streqi(key, "ignorecase")) { syn.icase = (val[0] == 'y' || val[0] == 'Y'); return; }
    if (streqi(key, "comment")) {
        while (syn.nlc < 2) { copy_tok(syn.lc[syn.nlc], &val, 6); if (!syn.lc[syn.nlc][0]) break; syn.nlc++; }
        return;
    }
    if (streqi(key, "block") || streqi(key, "blockstring")) {
        if (syn.nblk < 3) {
            copy_tok(syn.bo[syn.nblk], &val, 6);
            copy_tok(syn.bc[syn.nblk], &val, 6);
            if (syn.bo[syn.nblk][0] && syn.bc[syn.nblk][0]) {
                syn.bcls[syn.nblk] = key[5] ? S_STRING : S_COMMENT;
                syn.nblk++;
            }
        }
        return;
    }
    if (streqi(key, "string")) { while (*val) { if (*val != ' ') cf[*val] |= F_STR; val++; } return; }
    if (streqi(key, "escape")) { while (*val == ' ') val++; syn.esc = *val; return; }
    if (streqi(key, "preproc")) { while (*val == ' ') val++; syn.pre = *val; return; }
    if (streqi(key, "numberprefix")) { while (*val) { if (*val != ' ') cf[*val] |= F_NUMP; val++; } return; }
    if (streqi(key, "wordchars")) { while (*val) { if (*val != ' ') cf[*val] |= F_ID | F_IDC; val++; } return; }
    for (i = 0; syn_keys[i]; i++)
        if (streqi(key, syn_keys[i])) { add_words(val, syn_cls[i]); return; }
}
static void syn_parse(u8 pass)
{
    u16 i = 0, ls;
    while (i < syn_tlen) {
        u8 *k, *v;
        ls = i;
        while (i < syn_tlen && syn_tmp[i] != '\n') i++;
        syn_tmp[i] = 0;        /* terminate line */
        i++;
        k = syn_tmp + ls;
        while (*k == ' ' || *k == '\t') k++;
        v = k;
        while (*v && *v != ':') v++;
        if (*k != '#' && *v) {
            u8 *e = v - 1;
            *v++ = 0;
            while (e >= k && (*e == ' ' || *e == '\t')) *e-- = 0;   /* trim key */
            syn_line((char *)k, v, pass);
            v[-1] = ':';            /* restore for the next pass */
        }
        syn_tmp[i - 1] = '\n';
    }
}

static u8 read_small(const char *path, u8 *dst, u16 max, u16 *len)
{
    R.de = (u16)path; R.a = 1; R.c = 0x43; bdos(&R);
    if (R.a) return 0;
    fh = R.b;
    R.b = fh; R.de = (u16)dst; R.hl = max; R.c = 0x48; bdos(&R);
    *len = (R.a == 0) ? R.hl : 0;
    R.b = fh; R.c = 0x45; bdos(&R); fh = 0xFF;
    return 1;
}

static void syn_reset(void)
{
    u16 i;
    mem_fill((u8 *)&syn, 0, sizeof(syn));
    kwlen = 0;
    mem_fill((u8 *)kwh, 0, sizeof(kwh));
    for (i = 0; i < 256; i++) {
        u8 f = 0;
        if ((i >= 'a' && i <= 'z') || (i >= 'A' && i <= 'Z') || i == '_' || i >= 0x80) f = F_ID | F_IDC;
        if (i >= '0' && i <= '9') f = F_DIG | F_IDC;
        if (i == ' ' || i == '\t') f = F_WS;
        cf[i] = f;
    }
    ck_n = 1; ck_off[0] = 0; ck_st[0] = 0;
    synver++;
}

/* load a syntax file; ext != 0: only if its "detect:" lists ext */
static u8 syn_load(const char *path, const char *ext)
{
    u16 n, max = tmpsz;
    u8 k;
    if (max > 4096) max = 4096;
    syn_tmp = tmp;
    if (!read_small(path, syn_tmp, max - 1, &n)) return 0;
    syn_tlen = strip_cr(syn_tmp, n);
    syn_tmp[syn_tlen] = '\n';
    if (ext) {
        syn_ext = ext; syn_detect_ok = 0;
        syn_parse(0);
        if (!syn_detect_ok) return 0;
    }
    syn_reset();
    syn_parse(1);
    for (k = 0; k < syn.nlc; k++) cf[(u8)syn.lc[k][0]] |= F_LCOM;
    for (k = 0; k < syn.nblk; k++) cf[(u8)syn.bo[k][0]] |= F_BLK;
    if (!syn.name[0]) scpy(syn.name, "text");
    syn.on = 1;
    return 1;
}

static const char *file_ext(const char *f)
{
    const char *e = 0;
    while (*f) { if (*f == '.') e = f + 1; else if (*f == '\\' || *f == ':') e = 0; f++; }
    return (e && *e) ? e : 0;
}

static void syn_detect(void)
{
    char path[80], full[80], *p, *q;
    u8 off;
    static u8 fib[64];
    const char *ext = file_ext(fname);
    syn_reset();
    if (!ext) return;
    scpy(path, progdir); scat(path, "SYNTAX\\");
    p = path + slen(path);
    off = (u8)(u16)p - (u8)(u16)path;
    scpy(p, ext); scat(p, ".SYN");
    if (syn_load(path, ext)) return;
    scpy(full, path);
    if (sidx_ok) {                       /* look the extension up in the index */
        for (q = sidx; *q; ) {
            char *name = q, w[8], *v;
            q += slen(q) + 1;
            v = q;
            q += slen(q) + 1;
            while (*v) {
                copy_tok(w, (u8 **)&v, 8);
                if (w[0] && streqi(w, ext)) {
                    scpy(full + off, name);
                    if (syn_load(full, ext)) return;
                }
            }
        }
        syn_reset();
        return;
    }
    scpy(p, "*.SYN");
    sidx_n = 0; sidx_build = 1;
    R.de = (u16)path; R.b = 0; R.ix = (u16)fib; R.c = 0x40; bdos(&R);   /* _FFIRST */
    while (!R.a) {
        scpy(full + off, (char *)fib + 1);
        sidx_add((char *)fib + 1); sidx_n++;
        if (syn_load(full, ext)) { sidx_build = 0; return; }
        if (sidx_build) sidx[sidx_n++] = 0;
        R.ix = (u16)fib; R.de = (u16)fib; R.c = 0x41; bdos(&R);        /* _FNEXT */
    }
    if (sidx_build) { sidx[sidx_n] = 0; sidx_ok = 1; }
    sidx_build = 0;
    syn_reset();
}
static void syn_by_name(const char *name)
{
    char path[80];
    scpy(path, progdir); scat(path, "SYNTAX\\"); scat(path, name); scat(path, ".SYN");
    if (!syn_load(path, 0)) { syn_reset(); scpy(msg, "Syntax file not found: "); scat(msg, path); }
}

/* -------------------------------------------------------------- undo */
static void undo_clear(void) { upos = uend = 0; }
static void uget(u16 i, u8 *d, u16 n) { vm_rd(ST_U, i, d, n); }
static void uput(u16 i, const u8 *s, u16 n) { vm_wr(ST_U, i, s, n); }
static u16 rd16(u16 i) { return vm_peek(ST_U, i) | (vm_peek(ST_U, i + 1) << 8); }
static void wr16(u16 i, u16 v) { vm_poke(ST_U, i, v & 255); vm_poke(ST_U, i + 1, v >> 8); }
static u8 ub(u16 i) { return vm_peek(ST_U, i); }
static void ubset(u16 i, u8 v) { vm_poke(ST_U, i, v); }
/* copy text [a, a+n) to the undo log at i */
static void uput_text(u16 i, u16 a, u16 n) { text_to(ST_U, i, a, n); }

static void undo_push(u8 type, u16 pos, u16 len, u16 srcpos)
{
    u16 need = 7 + len;
    uend = upos;
    if (need > UNDOSZ) { undo_clear(); return; }
    while (uend + need > UNDOSZ) {
        u16 t = 7 + rd16(3);
        vm_cp(ST_U, 0, ST_U, t, uend - t);   /* drop the oldest record */
        uend -= t; upos -= t;
        if (uend) ubset(0, ub(0) & 0x7F);
    }
    if (ugroup && !ufirst) type |= 0x80;
    ufirst = 0;
    ubset(uend, type); wr16(uend + 1, pos); wr16(uend + 3, len);
    uput_text(uend + 5, srcpos, len);
    wr16(uend + 5 + len, need);
    uend += need; upos = uend;
}
static void group_begin(void) { ugroup = 1; ufirst = 1; ucoalesce = 0; }
static void group_end(void) { ugroup = 0; }

/* ------------------------------------------------------ edit primitives */
/* k = number of lines added (>0) or removed (<0) by the edit at line cline */
static void mark_dirty(int k)
{
    u8 c = cline / CKSTEP + 1;
    if (ck_n > c) ck_n = c;
    if (!k) {
        if (dirty == 0 || (dirty == 1 && dirty_line == cline)) { dirty = 1; dirty_line = cline; }
        else if (dirty == 3 && cline >= dirty_line && cline <= dirty_line + (dirty_k > 0 ? dirty_k : 0)) ;
        else dirty = 2;
    } else {
        if (dirty == 0 || (dirty == 1 && dirty_line == cline)) { dirty = 3; dirty_line = cline; dirty_k = k; }
        else if (dirty == 3 && k > 0 && dirty_k > 0 && cline >= dirty_line && cline <= dirty_line + dirty_k) dirty_k += k;
        else dirty = 2;
    }
}
/* make room for n bytes at cur (the caller then fills store [gs, gs+n)) */
static u8 ins_room(u16 n)
{
    if (n > GAPL) { scpy(msg, "Out of memory: buffer full"); return 0; }
    move_gap(cur);
    return 1;
}
static void ins_done(u16 n)
{
    u16 k = vm_count_nl(gs, n);
    gs += n;
    chl = 0;
    mark_dirty(k);
    cur += n; cline += k; nlines += k;
    modified = 1; sel = NONE;
}
static u8 ins_raw(const u8 *s, u16 n)
{
    if (!ins_room(n)) return 0;
    vm_wr(ST_T, gs, s, n);
    ins_done(n);
    return 1;
}
/* insert n bytes from store st at address a (no undo) */
static u8 ins_store(u8 st, u16 a, u16 n)
{
    if (!ins_room(n)) return 0;
    vm_cp(ST_T, gs, st, a, n);
    ins_done(n);
    return 1;
}
static void del_raw(u16 n)
{
    u16 k;
    if (cur + n > TLEN) n = TLEN - cur;
    move_gap(cur);
    chl = 0;
    k = vm_count_nl(ge, n);
    mark_dirty(-(int)k);
    ge += n; nlines -= k;
    modified = 1; sel = NONE;
}

static void ed_insert(const u8 *s, u16 n)
{
    u16 p = cur;
    if (ucoalesce == 1 && !ugroup && upos == uend && upos >= 7 && n <= 4 && *s != '\n') {
        u16 t = rd16(upos - 2), r = upos - t, len = rd16(r + 3);
        if (ub(r) == 'I' && rd16(r + 1) + len == p && len < 64 && upos + n <= UNDOSZ) {
            if (!ins_raw(s, n)) return;
            uput(upos - 2, s, n);
            wr16(r + 3, len + n);
            upos += n; uend = upos;
            wr16(upos - 2, t + n);
            return;
        }
    }
    if (!ins_raw(s, n)) return;
    undo_push('I', p, n, p);
    ucoalesce = (n <= 4 && *s != '\n');
}
static void ed_insert_st(u8 st, u16 a, u16 n)
{
    u16 p = cur;
    if (!ins_store(st, a, n)) return;
    undo_push('I', p, n, p);
    ucoalesce = 0;
}
static void ed_delete(u16 n)
{
    if (cur + n > TLEN) n = TLEN - cur;
    if (!n) return;
    undo_push('D', cur, n, cur);
    del_raw(n);
    ucoalesce = 0;
}

static u8 has_sel(void) { return sel != NONE && sel != cur; }
static u16 sel_a(void) { return sel < cur ? sel : cur; }
static u16 sel_b(void) { return sel < cur ? cur : sel; }
static void del_sel(void)
{
    u16 a = sel_a(), b = sel_b();
    sel = NONE;
    goto_pos(a);
    ed_delete(b - a);
}

static u8 undo_ins(u16 r, u16 len)   /* insert the text of record r at cur */
{
    return ins_store(ST_U, r + 5, len);
}
static void do_undo(void)
{
    u8 more;
    if (!upos) { scpy(msg, "Nothing to undo"); return; }
    do {
        u16 t = rd16(upos - 2), r = upos - t, pos = rd16(r + 1), len = rd16(r + 3);
        u8 type = ub(r);
        goto_pos(pos);
        if ((type & 0x7F) == 'I') del_raw(len);
        else if (!undo_ins(r, len)) break;
        upos = r;
        more = (type & 0x80) && upos;
    } while (more);
    scpy(msg, "Undid action");
    ucoalesce = 0;
}
static void do_redo(void)
{
    if (upos == uend) { scpy(msg, "Nothing to redo"); return; }
    do {
        u16 r = upos, pos = rd16(r + 1), len = rd16(r + 3);
        goto_pos(pos);
        if ((ub(r) & 0x7F) == 'I') { if (!undo_ins(r, len)) break; }
        else del_raw(len);
        upos += 7 + len;
    } while (upos < uend && (ub(upos) & 0x80));
    scpy(msg, "Redid action");
    ucoalesce = 0;
}

/* ------------------------------------------------------------ screen */
static void cmd_fill(u16 x, u16 y, u16 w, u16 h, u8 col)
{
    u8 r[15];
    r[0] = r[1] = r[2] = r[3] = 0;
    r[4] = x & 255; r[5] = x >> 8; r[6] = y & 255; r[7] = y >> 8;
    r[8] = w & 255; r[9] = w >> 8; r[10] = h & 255; r[11] = h >> 8;
    r[12] = (col << 4) | col; r[13] = 0; r[14] = 0xC0;      /* HMMV */
    vdp_cmd(r);
}

static u8 orig_linl;
static void screen_init(void)
{
    u16 i, fa = 0, n;
    u8 tbl[192], s, k, band, row, px[4];
    char path[80];
    vdp_reg(1, 0x20);                    /* display off while setting up */
    vdp_reg(0, 0x0A);                    /* GRAPHIC 6 */
    vdp_reg(8, (RG8SAV & 0xF0) | 0x0A);  /* sprites off */
    vdp_reg(9, (RG9SAV & 0x02) | 0x80);  /* 212 lines */
    vdp_reg(2, 0x1F);
    vdp_reg(7, 0);
    vdp_reg(23, 0);
    vdp_reg(14, 0);
    set_palette(palette);
    cmd_fill(0, 0, 512, 256, 0);
    vdp_wait();                          /* the fill must end before the CPU writes VRAM */
    /* MICRO.FNT (international MSX font) if present, else the ROM font */
    scpy(path, progdir); scat(path, "MICRO.FNT");
    R.de = (u16)path; R.a = 1; R.c = 0x43; bdos(&R);     /* _OPEN */
    if (R.a) fa = rdslt_rom(4) | (rdslt_rom(5) << 8);     /* CGTABL */
    else fh = R.b;
    /* glyphs g in 3 bands of 85 per colour set: VRAM page 1, y = 256 + set * 24 */
    for (band = 0; band < 3; band++) {
        n = 0;
        if (fh != 0xFF) {
            R.b = fh; R.de = (u16)iob; R.hl = 85 * 8; R.c = 0x48; bdos(&R);
            if (!R.a) n = R.hl;
        }
        if (n != 85 * 8) {
            if (!fa) { close_fh(); fa = rdslt_rom(4) | (rdslt_rom(5) << 8); band = 0xFF; continue; }
            for (i = 0; i < 85 * 8; i++) iob[i] = rdslt_rom(fa + band * 85 * 8 + i);
        }
        for (s = 0; s < NSETS; s++) {
            /* 6 pixels -> 3 bytes: tbl[i*3+k] is the byte for pixel pair k of i */
            px[0] = (setbg[s] << 4) | setbg[s]; px[3] = (setfg[s] << 4) | setfg[s];
            px[1] = (setbg[s] << 4) | setfg[s]; px[2] = (setfg[s] << 4) | setbg[s];
            for (i = 0, k = 0; i < 64; i++) {
                tbl[k++] = px[i >> 4];
                tbl[k++] = px[(i >> 2) & 3];
                tbl[k++] = px[i & 3];
            }
            for (row = 0; row < 8; row++) {
                u16 y = 256 + s * 24 + band * 8 + row;
                font_line((y & 255) << 8, 1, iob + row, tbl, 85);
            }
            if (band) continue;
            set_y[s] = 256 + s * 24;
            set_bgc[s] = (setbg[s] << 4) | setbg[s];
            /* extra glyphs: page 0 below the visible area, 3 sets per line */
            set_ex[s] = (s % 3) * 144;
            set_ey[s] = 212 + (s / 3) * 8;
            for (row = 0; row < 8; row++)
                font_line(((set_ey[s] + row) << 8) + set_ex[s] / 2, 0, ext_font + row, tbl, NEXT);
        }
    }
    close_fh();
    vdp_wait();
    scr_fill(' ' | (S_NORMAL << 8), SW * SH);
    vdp_reg(1, 0x60);
    force_redraw = 1;
}
static void screen_done(void)
{
    vdp_wait();
    vdp_reg(1, 0x20);
    set_palette(defpal);
    vdp_reg(8, RG8SAV);
    vdp_reg(9, RG9SAV);
    vdp_reg(14, 0);
    LINL40 = orig_linl;
    bios_call(INITXT);
    vdp_reg(7, RG7SAV);
}

/* ----------------------------------------------------------- cursor */
static void cursor_hide(void)
{
    u16 o, v;
    if (!cur_vis) return;
    o = cur_y * ROWB + cur_x * 2;
    v = scr_peek2(o);
    if ((v & 255) == cur_g && (v >> 8) == cur_set) { scr_poke(o + 1, cur_s); draw_cell(cur_x, cur_y, cur_g, cur_s); }
    cur_vis = 0;
}
static void cursor_show(u8 x, u8 y, u8 set)
{
    u16 o = y * ROWB + x * 2, v;
    cursor_hide();
    v = scr_peek2(o);
    cur_g = v & 255; cur_s = v >> 8;
    cur_set = set | (cur_s & 0x40);
    scr_poke(o + 1, cur_set);
    draw_cell(x, y, cur_g, cur_set);
    cur_x = x; cur_y = y; cur_vis = 1;
}

/* ------------------------------------------------------------ render */
static u8 digits(u16 v) { u8 d = 1; while (v >= 10) { v /= 10; d++; } return d; }

static void clr_row(u8 set) { fill_cells(rowc, ' ', set, SW); }
static void put_str(u8 x, const char *s, u8 set)
{
    while (*s && x < SW) { rowc[x * 2] = *s++; rowc[x * 2 + 1] = set; x++; }
}

static u16 ccol;
static void ensure_visible(void)
{
    u16 c;
    gutter = 0;
    if (ruler) { u8 d = digits(nlines + 1); if (d < 2) d = 2; gutter = d + 2; }
    textw = SW - gutter;
    if (cline < topline) topline = cline;
    if (cline >= topline + TROWS) topline = cline - TROWS + 1;
    ccol = c = col_of(cur);
    if (c < leftcol) leftcol = c > 8 ? c - 8 : 0;
    if (c >= leftcol + textw) leftcol = c - textw + 9;
}

static char stat_last[160], msg_last[SW + 1];
static u8 seq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
static void draw_status(void)
{
    char t[160], *p;
    p = t;
    scpy(p, fname[0] ? fname : "No name"); p += slen(p);
    if (modified) { scpy(p, " +"); p += 2; }
    scpy(p, " ("); p += 2;
    p = utoa_(cline + 1, p); *p++ = ',';
    p = utoa_(ccol + 1, p);
    scpy(p, ") | ft:"); p += slen(p);
    scpy(p, syn.on ? syn.name : "unknown"); p += slen(p);
    scpy(p, crlf ? " | dos | " : " | unix | "); p += slen(p);
    scpy(p, enc_name[enc]); p += slen(p);
    if (deadkeys) { scpy(p, " | DK"); p += 5; if (dead) { *p++ = dead; *p = 0; } }
    scpy(p, overwrite ? " | OVR" : " | INS");
    if (seq(t, stat_last)) return;
    scpy(stat_last, t);
    clr_row(S_STATUS);
    put_str(1, t, S_STATUS);
    {   /* the key hint on the right, shortened so it never touches the left */
        static const char *const hint[] = { "Ctrl-g: help  Ctrl-e: cmd ", "Ctrl-g: help " };
        u16 l = slen(t) + 2, i;
        for (i = 0; i < 2; i++)
            if (l + slen(hint[i]) <= SW) { put_str(SW - slen(hint[i]), hint[i], S_STATUS); break; }
    }
    draw_row(STATROW, rowc, STATROW * ROWB);
}
static void draw_msg(void)
{
    msg[SW] = 0;
    if (seq(msg, msg_last)) return;
    scpy(msg_last, msg);
    clr_row(S_NORMAL);
    put_str(0, msg, S_NORMAL);
    draw_row(MSGROW, rowc, MSGROW * ROWB);
}

/* move n text rows from row src to row dst (VRAM, shadow and row states) */
static void vmove(u8 src, u8 dst, u8 n)
{
    u8 r[15];
    u16 sy = src * 8, dy = dst * 8, ny = n * 8;
    if (!n) return;
    r[13] = 0;
    if (dst > src) { sy += ny - 1; dy += ny - 1; r[13] = 0x08; }   /* bottom-up */
    r[0] = 0; r[1] = 0; r[2] = sy & 255; r[3] = sy >> 8;
    r[4] = 0; r[5] = 0; r[6] = dy & 255; r[7] = dy >> 8;
    r[8] = 510 & 255; r[9] = 510 >> 8; r[10] = ny & 255; r[11] = ny >> 8;
    r[12] = 0; r[14] = 0xD0;
    vdp_cmd(r);
    scr_move(dst * ROWB, src * ROWB, n * ROWB);
    mem_move(rowst + dst, rowst + src, n + 1);
}
static void vscroll(int d)
{
    if (d > 0) vmove(d, 0, TROWS - d);
    else vmove(0, -d, TROWS + d);
}

/* UTF-8 line in lb/lc -> one glyph byte per character (in place); returns new length */
static u16 to_glyphs(u16 n)
{
    u16 i = 0, o = 0, cp;
    u8 b, l, g, cls, ex;
    while (i < n) {
        b = lb[i]; cls = lc[i];
        if (b < 0x80) { l = 1; g = b; }
        else {
            l = dec_utf8(lb + i, n - i, &cp);
            g = uni_msx(cp, &ex);
            if (!ex) {
                u8 e;
                for (e = 0; e < NEXT; e++) if (ext_cp[e] == cp) break;
                if (e < NEXT) { g = EXT0 + e; cls |= 0x40; goto put; }
            }
            if (!g || g == 0xFF) { g = '?'; if (cls != S_SELECT) cls = S_SPECIAL; }
            else if (g < 0x20) cls |= 0x80;      /* MSX graphic glyph, not a control */
        }
    put:
        lb[o] = g; lc[o] = cls; o++;
        i += l;
    }
    return o;
}

/* build the cells of the text line starting at *pp (line number ln); returns end state */
static u8 build_text_row(u16 *pp, u8 st, u16 ln, u16 sa, u16 sb)
{
    u16 ls = *pp, le = line_end(ls), n, i, s1 = 0, x;
    char num[7];

    clr_row(S_NORMAL);
    if (ruler) {
        utoa_(ln + 1, num);
        put_str(gutter - 1 - slen(num), num, S_LINENUM);
    }
    n = get_line(ls, le);
    st = hl_line(lb, n, st, lc);
    if (sa != NONE && sa <= le && sb > ls) {      /* selection inside this line */
        i = sa > ls ? sa - ls : 0;
        s1 = sb - ls;
        if (s1 > n) s1 = n;
        if (i < s1) mem_fill(lc + i, S_SELECT, s1 - i);
    }
    if (ascii_run(lb, n) < n) n = to_glyphs(n);
    x = layout(lb, lc, n, rowc + gutter * 2, leftcol, textw, tabsize);
    /* selected end of line */
    if (sa != NONE && sa <= le && sb > le && le < TLEN && x < textw)
        rowc[(gutter + x) * 2 + 1] = S_SELECT;
    *pp = le + 1;
    return st;
}

/* rebuild rows first..last-1; with cascade, continue while the syntax state changes */
static void build_rows(u8 first, u8 last, u8 cascade, u8 cy, u16 sa, u16 sb)
{
    u16 p, ln, k;
    u8 y, old;
    if (first >= last) return;
    p = line_start(cur);
    if (first <= cy) { k = cy - first; while (k--) p = line_start(p - 1); }
    else { k = first - cy; while (k--) p = line_end(p) + 1; }
    ln = topline + first;
    for (y = first; y < last; y++, ln++) {
        old = rowst[y + 1];
        if (ln > nlines) { clr_row(S_NORMAL); rowst[y + 1] = 0; }
        else rowst[y + 1] = build_text_row(&p, rowst[y], ln, sa, sb);
        draw_row(y, rowc, y * ROWB);
        if (cascade && y + 1 == last && last < TROWS && rowst[y + 1] != old) last++;
    }
}

/* rows y0..y1-1 were moved: redraw their line numbers */
static void renumber(u8 y0, u8 y1)
{
    char num[7];
    u8 y;
    if (!ruler) return;
    for (y = y0; y < y1; y++) {
        scr_rd(rowc, y * ROWB, ROWB);
        fill_cells(rowc, ' ', S_NORMAL, gutter);
        if (topline + y <= nlines) {
            utoa_(topline + y + 1, num);
            put_str(gutter - 1 - slen(num), num, S_LINENUM);
        }
        draw_row(y, rowc, y * ROWB);
    }
}

static void render(void)
{
    u16 sa = NONE, sb = NONE;
    u8 cy, curx = 0xFF, first = 0, last = TROWS, partial = 0, same, r0, k, f2 = 0, l2 = 0, n0 = 0, n1 = 0;
    int d = 0;

    ensure_visible();
    if (has_sel()) { sa = sel_a(); sb = sel_b(); }
    cy = cline - topline;
    if (ccol >= leftcol && ccol - leftcol < textw) curx = gutter + ccol - leftcol;
    cursor_hide();

    same = (last_top != NONE && !force_redraw && leftcol == last_left && gutter == last_gutter &&
            tabsize == last_tab && synver == last_synver && sa == last_sa && sb == last_sb);
    if (same) {
        d = (int)topline - (int)last_top;
        if (d >= TROWS || d <= -TROWS) same = 0;
    }
    if (same && dirty == 0) {
        if (d) vscroll(d);
        if (d > 0) first = TROWS - d;
        else if (d < 0) last = -d;
        else last = 0;
    } else if (same && dirty == 1 && d == 0 && dirty_line == cline) {
        first = cy; last = cy + 1; partial = 1;
    } else if (same && dirty == 3 && d == 0 && dirty_line >= topline && dirty_line - topline < TROWS) {
        r0 = dirty_line - topline;
        partial = 1;
        first = r0;
        if (dirty_k > 0) {                       /* lines inserted below row r0 */
            k = dirty_k >= TROWS ? TROWS : dirty_k;
            if (r0 + 1 + k < TROWS) {
                vmove(r0 + 1, r0 + 1 + k, TROWS - (r0 + 1 + k));
                n0 = r0 + 1 + k; n1 = TROWS;
            }
            last = r0 + 1 + k; if (last > TROWS) last = TROWS;
        } else {                                 /* lines removed below row r0 */
            k = -dirty_k >= TROWS ? TROWS : -dirty_k;
            if (r0 + 1 + k < TROWS) {
                vmove(r0 + 1 + k, r0 + 1, TROWS - (r0 + 1 + k));
                f2 = TROWS - k; l2 = TROWS;
                n0 = r0 + 1; n1 = f2;
                last = r0 + 1;
            } else last = TROWS;
        }
    } else if (d && same) same = 0;
    if (first == 0 && last) rowst[0] = state_at(topline);
    last_top = topline; last_left = leftcol; last_gutter = gutter; last_synver = synver;
    last_sa = sa; last_sb = sb; last_tab = tabsize; dirty = 0; force_redraw = 0;

    build_rows(first, last, partial, cy, sa, sb);
    if (f2 < l2) build_rows(f2 > last ? f2 : last, l2, 0, cy, sa, sb);
    if (n0 < n1) renumber(n0 > last ? n0 : last, n1);
    draw_status();
    draw_msg();
    if (curx != 0xFF) cursor_show(curx, cy, overwrite ? S_SELECT : S_STATUS);
}

/* ---------------------------------------------------------- dead keys */
/* accent key followed by a letter gives the accented letter (as in the
   US-International layout): ' acute (and 'c = c cedilla), ` grave, ^ circumflex,
   ~ tilde, " diaeresis; accent + space gives the accent itself. */
static const char dk_acc[] = "'`^~\"";
static const u8 dk_tab[] = {
    '\'','a',0xE1, '\'','e',0xE9, '\'','i',0xED, '\'','o',0xF3, '\'','u',0xFA, '\'','y',0xFD, '\'','c',0xE7,
    '\'','A',0xC1, '\'','E',0xC9, '\'','I',0xCD, '\'','O',0xD3, '\'','U',0xDA, '\'','Y',0xDD, '\'','C',0xC7,
    '`','a',0xE0, '`','e',0xE8, '`','i',0xEC, '`','o',0xF2, '`','u',0xF9,
    '`','A',0xC0, '`','E',0xC8, '`','I',0xCC, '`','O',0xD2, '`','U',0xD9,
    '^','a',0xE2, '^','e',0xEA, '^','i',0xEE, '^','o',0xF4, '^','u',0xFB,
    '^','A',0xC2, '^','E',0xCA, '^','I',0xCE, '^','O',0xD4, '^','U',0xDB,
    '~','a',0xE3, '~','o',0xF5, '~','n',0xF1, '~','A',0xC3, '~','O',0xD5, '~','N',0xD1,
    '"','a',0xE4, '"','e',0xEB, '"','i',0xEF, '"','o',0xF6, '"','u',0xFC, '"','y',0xFF,
    '"','A',0xC4, '"','E',0xCB, '"','I',0xCF, '"','O',0xD6, '"','U',0xDC,
    0 };
/* mode 0: no dead keys, 1: text, 2: command line (quotes are dead keys
   only after a letter, and accent + space gives both) */
static u8 is_dead(u8 c, u8 mode, u8 prev)
{
    u8 i;
    if (!deadkeys || !mode) return 0;
    for (i = 0; dk_acc[i] && dk_acc[i] != c; i++) ;
    if (!dk_acc[i]) return 0;
    if (mode == 2 && (c == '\'' || c == '"'))
        return prev >= 0x80 || (lower(prev) >= 'a' && lower(prev) <= 'z');
    return 1;
}
/* feed a printable key: up to 2 code points to insert go to o; returns their number */
static u8 dk_feed(u8 c, u16 *o, u8 mode, u8 prev)
{
    u8 i, d, n = 0;
    if (dead) {
        d = dead; dead = 0;
        for (i = 0; dk_tab[i]; i += 3)
            if (dk_tab[i] == d && dk_tab[i + 1] == c) { o[0] = dk_tab[i + 2]; return 1; }
        o[n++] = d;
        if (c == ' ' && mode != 2) return n;
        if (c != d && is_dead(c, mode, d)) { dead = c; return n; }
        o[n++] = msx_cp(c);
        return n;
    }
    if (is_dead(c, mode, prev)) { dead = c; return 0; }
    o[0] = msx_cp(c);
    return 1;
}

/* ------------------------------------------------------------- prompt */
static u8 prompt(const char *label, char *s, u8 max, u8 mode)
{
    u8 n = slen(s), pl = slen(label), c, i, x;
    for (;;) {
        clr_row(S_NORMAL);
        put_str(0, label, S_NORMAL);
        x = pl;
        i = 0;
        if (pl + n >= SW - 1) i = pl + n - (SW - 2);
        for (; i < n && x < SW; i++, x++) { rowc[x * 2] = s[i]; rowc[x * 2 + 1] = S_NORMAL; }
        cursor_hide();
        msg_last[0] = 1;
        draw_row(MSGROW, rowc, MSGROW * ROWB);
        if (x < SW) cursor_show(x, MSGROW, S_STATUS);
        c = key_get();
        if ((c < 0x20 || c == 0x7F) && dead) {   /* a pending accent is typed as is */
            if (c != 0x1B && c != 0x08 && n < max - 1) { s[n++] = dead; s[n] = 0; }
            dead = 0;
        }
        if (c == 0x0D) { msg[0] = 0; return 1; }
        if (c == 0x1B) { msg[0] = 0; return 0; }
        if (c == 0x08 || c == 0x1D) { if (n) s[--n] = 0; continue; }
        if (c == 0x18 && CTRL_DOWN) { n = 0; s[0] = 0; continue; }
        if (c >= 0x20 && c != 0x7F) {
            u16 cp[2];
            u8 k = dk_feed(c, cp, mode, n ? s[n - 1] : ' '), j, ex, m;
            for (j = 0; j < k && n < max - 1; j++) {
                m = uni_msx(cp[j], &ex);   /* prompts hold MSX codes */
                s[n++] = m ? m : '?'; s[n] = 0;
            }
        }
    }
}
static u8 ask(const char *q, const char *keys)
{
    u8 c, i;
    for (;;) {
        scpy(msg, q);
        cursor_hide();
        draw_msg();
        cursor_show(slen(q) < SW ? slen(q) : SW - 1, MSGROW, S_STATUS);
        c = lower(key_get());
        if (c == 0x1B) { msg[0] = 0; return 0xFF; }
        for (i = 0; keys[i]; i++) if (keys[i] == c) { msg[0] = 0; return i; }
    }
}

/* --------------------------------------------------------------- files */
static void dos_err(const char *what, u8 code)
{
    static char e[64];
    R.b = code; R.de = (u16)e; R.c = 0x66; bdos(&R);   /* _EXPLAIN */
    scpy(msg, what); scat(msg, e);
}
static void close_fh(void)
{
    if (fh != 0xFF) { R.b = fh; R.c = 0x45; bdos(&R); fh = 0xFF; }
}

static void new_buffer(void)
{
    gs = 0; ge = bsize; cur = cline = topline = leftcol = wantcol = 0;
    nlines = 0; sel = NONE; modified = 0; undo_clear();
    dirty = 2; bom = 0; chl = 0;
    enc = defenc;
}

/* UTF-16 s[0..n) -> UTF-8 at o (CR dropped); returns length. o: room for 3n/2 */
static u16 dec16(const u8 *s, u16 n, u8 *o)
{
    u16 i = 0, r = 0, cp;
    while (i + 1 < n) {
        cp = enc == ENC_U16LE ? s[i] | (s[i + 1] << 8) : (s[i] << 8) | s[i + 1];
        i += 2;
        if (cp >= 0xD800 && cp < 0xE000) { if (cp >= 0xDC00) continue; cp = 0xFFFD; }
        if (cp == 0x0D) continue;
        if (cp < 0x80) o[r++] = cp;
        else r += enc_utf8(cp, o + r);
    }
    return r;
}

/* convert the UTF-16 file in store [i0, n) to UTF-8 at [0, m); returns m or NONE */
static u16 convert16(u16 i0, u16 n)
{
    u16 base = 0, i, o = 0, c, k;
    u8 pass;
    for (pass = 0; pass < 2; pass++) {
        i = i0; o = 0;
        while (i < n) {
            c = n - i; if (c > 340) c = 340;
            vm_rd(ST_T, base + i, iob, c);
            k = dec16(iob, c, tmp);
            i += c;
            if (pass) vm_wr(ST_T, o, tmp, k);
            /* output must never reach input not yet read (at bsize - n + i) */
            else if ((uint32_t)o + k + n > (uint32_t)bsize + i) return NONE;
            o += k;
        }
        if (!pass) { vm_cp(ST_T, bsize - n, ST_T, 0, n); base = bsize - n; }
    }
    return o;
}

/* convert the 8-bit file in store [0, n) (without CRs) to UTF-8 in place.
   hist: counts of the bytes 80h..FFh, n01: number of 01h bytes. Returns m or NONE */
static u16 hist[128];
static u16 convert8(u16 n, u16 n01)
{
    u8 *tbl = tmp, k, msx = enc == ENC_MSX;
    uint32_t m = n;
    u16 i = n, o, c, w;
    for (k = 0; k < 128; k++) {
        tbl[k * 4] = enc_utf8(byte_cp(0x80 + k), tbl + k * 4 + 1);
        m += (uint32_t)hist[k] * (tbl[k * 4] - 1);
    }
    if (msx) m += n01;               /* a GRAPH pair 01h xx grows by one byte */
    if (m > bsize) return NONE;
    /* decode backwards: the output end (m) never overtakes the input */
    o = m;
    while (i) {
        c = i > 256 ? 256 : i;
        vm_rd(ST_T, i - c, iob + 768, c);
        if (msx && c < i && iob[768] >= 0x40 && iob[768] < 0x60 && vm_peek(ST_T, i - c - 1) == 0x01) {
            c--;                      /* keep the GRAPH pair together */
            vm_rd(ST_T, i - c, iob + 768, c);
        }
        w = dec8(iob + 768, c, iob, tbl, msx);
        o -= w;
        vm_wr(ST_T, o, iob, w);
        i -= c;
    }
    if (o) vm_cp(ST_T, 0, ST_T, o, (u16)m - o);
    return (u16)m - o;
}

static void too_large(void)
{
    char *p = msg;
    scpy(p, "File too large: at most ");
    p = utoa_(bsize, p + slen(p));
    scpy(p, " bytes of text fit in memory");
}
static u8 load_file(const char *name)
{
    u16 n = 0, r, k, hi = 0, lo = 0, n01 = 0;
    u8 nonascii = 0, eof = 0;
    char *p;
    new_buffer();
    scpy(fname, name);
    mem_fill((u8 *)hist, 0, sizeof(hist));
    s8_pend = s8_bad = 0;
    cv_room = 0;
    R.de = (u16)name; R.a = 1; R.c = 0x43; bdos(&R);    /* _OPEN read-only */
    if (R.a) {
        if (R.a == 0xD7) { scpy(msg, "New file"); crlf = 1; syn_detect(); return 1; }
        dos_err("Open: ", R.a); return 0;
    }
    fh = R.b;
    /* read the file into the text store: 8-bit and UTF-8 files lose their CRs,
       BOM and end mark (1Ah) on the way; statistics for the encoding guess */
    while (!eof) {
        R.b = fh; R.de = (u16)iob; R.hl = IOBSZ; R.c = 0x48; bdos(&R);   /* _READ */
        if (R.a == 0xC7) break;
        if (R.a) { dos_err("Read: ", R.a); close_fh(); new_buffer(); return 0; }
        r = R.hl;
        k = 0;
        if (!n && r >= 2 && ((iob[0] == 0xFF && iob[1] == 0xFE) || (iob[0] == 0xFE && iob[1] == 0xFF))) {
            enc = iob[0] == 0xFF ? ENC_U16LE : ENC_U16BE;
            bom = 1; k = 2;
        }
        if (enc < ENC_U16LE) {
            if (!n && r >= 3 && iob[0] == 0xEF && iob[1] == 0xBB && iob[2] == 0xBF) { bom = 1; k = 3; }
            if (mem_chr(iob, r, 0x1A) < r) eof = 1;
            r = strip_cr(iob + k, r - k);     /* also stops at 1Ah */
            n01 += count_b(iob + k, r, 0x01);
            if (scan8(iob + k, r, hist)) nonascii = 1;
        } else {
            if (mem_chr(iob, r, 0x0D) < r) cv_room = 1;
            r -= k;
        }
        if (r > bsize - n) { close_fh(); new_buffer(); fname[0] = 0; too_large(); return 0; }
        vm_wr(ST_T, n, iob + k, r);
        n += r;
    }
    close_fh();
    crlf = cv_room || !n;
    for (k = 0; k < 64; k++) { lo += hist[k]; hi += hist[k + 64]; }
    if (enc < ENC_U16LE) {
        if (bom || (nonascii && !s8_bad && !s8_pend)) enc = ENC_UTF8;
        else if (nonascii) enc = (!n01 && (hi > lo || defenc == ENC_1252)) ? ENC_1252 : ENC_MSX;
        k = (enc == ENC_UTF8 || !nonascii) ? n : convert8(n, n01);
    } else k = convert16(0, n);
    if (k == NONE) { new_buffer(); fname[0] = 0; too_large(); return 0; }
    n = k;
    gs = n; ge = bsize;
    nlines = vm_count_nl(0, n);
    cur = cline = 0;                          /* the gap stays at the end */
    syn_detect();
    p = msg;
    scpy(p, "Opened "); scat(p, name); scat(p, " (");
    p = utoa_(nlines + 1, p + slen(p));
    scpy(p, " lines, "); scat(p, enc_name[enc]); scat(p, ")");
    return 1;
}

static void scr_lost(void)
{
    stat_last[0] = msg_last[0] = 1;
    scr_fill(0xFFFF, SW * SH);
    cur_vis = 0;
    force_redraw = 1;
}
/* UTF-8 iob[0..n) -> file bytes at ob (at most 4 * n bytes); counts lost chars */
static u16 lost;
static u8 *etbl;           /* U+0080..U+00FF -> byte (0: not exact), see save_file */
static u16 encode(u16 n, u8 *ob)
{
    u16 i = 0, o = 0, k, cp;
    u8 b, ex, len;
    if (enc == ENC_UTF8) {
        if (!crlf) { mem_move(ob, iob, n); return n; }
        cv_src = iob; cv_left = n; cv_dst = ob;
        return crlf_conv();
    }
    while (i < n) {
        if (enc < ENC_U16LE) {               /* the common characters, in asm */
            i += enc8(iob + i, n - i, ob + o, etbl, crlf);
            o += e8_out;
            if (i >= n) break;
        }
        len = dec_utf8(iob + i, n - i, &cp);
        i += len;
        if (enc >= ENC_U16LE) {
            if (cp == '\n' && crlf) {
                if (enc == ENC_U16LE) { ob[o++] = 0x0D; ob[o++] = 0; } else { ob[o++] = 0; ob[o++] = 0x0D; }
            }
            if (enc == ENC_U16LE) { ob[o++] = cp; ob[o++] = cp >> 8; } else { ob[o++] = cp >> 8; ob[o++] = cp; }
        } else if (enc == ENC_MSX && cp >= 0xF700 && cp < 0xF720) {
            ob[o++] = 0x01; ob[o++] = 0x40 + (cp - 0xF700);
        } else {
            b = enc == ENC_MSX ? uni_msx(cp, &ex) : uni_1252(cp, &ex);
            if (!b || !ex) lost++;
            ob[o++] = b ? b : '?';
        }
    }
    return o;
}
static u8 save_file(const char *name)
{
    u16 l = TLEN, i = 0, c, j, o;
    R.de = (u16)name; R.a = 0; R.b = 0; R.c = 0x44; bdos(&R);   /* _CREATE */
    if (R.a) { dos_err("Save: ", R.a); return 0; }
    fh = R.b;
    lost = 0;
    etbl = tmp + 1024;
    for (c = 0; c < 128; c++) etbl[c] = (enc == ENC_1252 && (c >= 0x20 || w1252[c] == 0x80 + c)) ? 0x80 + c : 0;
    if (enc == ENC_MSX)
        for (c = 128; c--;) if (msx_uni[c] >= 0x80 && msx_uni[c] < 0x100) etbl[msx_uni[c] - 0x80] = 0x80 + c;
    if (bom) {
        static const u8 boms[3][3] = { { 0xEF, 0xBB, 0xBF }, { 0xFF, 0xFE, 0 }, { 0xFE, 0xFF, 0 } };
        if (enc == ENC_UTF8 || enc >= ENC_U16LE) {
            c = enc == ENC_UTF8 ? 0 : enc - 2;
            R.b = fh; R.de = (u16)boms[c]; R.hl = c ? 2 : 3; R.c = 0x49; bdos(&R);
            if (R.a) goto werr;
        }
    }
    while (i < l) {
        c = l - i; if (c > (enc >= ENC_U16LE ? 256 : 512)) c = enc >= ENC_U16LE ? 256 : 512;
        text_rd(iob, i, c);
        if (i + c < l) {                     /* do not split a UTF-8 sequence */
            j = c - 1;
            while (j && ISCONT(iob[j])) j--;
            if (j && j + u8len(iob[j]) > c) c = j;
        }
        o = encode(c, tmp);
        i += c;
        R.b = fh; R.de = (u16)tmp; R.hl = o; R.c = 0x49; bdos(&R);
        if (R.a) goto werr;
    }
    close_fh();
    if (name != fname) {
        scpy(fname, name);
        syn_detect();          /* new name: pick the syntax by its extension */
    }
    modified = 0;
    scpy(msg, "Saved "); scat(msg, name);
    if (lost) {
        char t[8];
        utoa_(lost, t);
        scat(msg, " ("); scat(msg, t); scat(msg, " chars approximated in "); scat(msg, enc_name[enc]); scat(msg, ")");
    }
    return 1;
werr:
    dos_err("Write: ", R.a); close_fh();
    return 0;
}

static u8 do_save(void)
{
    if (!fname[0]) {
        char t[64]; t[0] = 0;
        if (!prompt("Filename: ", t, 63, 0) || !t[0]) { scpy(msg, "Save cancelled"); return 0; }
        return save_file(t);
    }
    return save_file(fname);
}

static u8 confirm_close(void)
{
    u8 r;
    char q[SW];
    if (!modified) return 1;
    scpy(q, "Save changes to ");
    scat(q, fname[0] ? fname : "No name");
    scat(q, " before closing? (y,n,esc) ");
    r = ask(q, "yn");
    if (r == 0) return do_save();
    return r == 1;
}

/* -------------------------------------------------------------- search */
static u8 needle[200];
/* first match of s (n bytes) that starts in [from, to - n], or NONE */
static u16 text_search(u16 from, u16 to, const u8 *s, u16 n)
{
    u16 r, a, b;
    if (!n || from > to || to - from < n) return NONE;
    if (from < gs) {
        b = gs < to ? gs : to;
        if (b - from >= n && (r = vm_search(from, b - from, s, n)) != NONE) return from + r;
        if (b == gs && gs < to) {             /* matches across the gap */
            a = gs - from < n - 1 ? from : gs - (n - 1);
            b = to - gs < n - 1 ? to : gs + (n - 1);
            if (b - a >= n) {
                text_rd(iob, a, b - a);
                if ((r = mem_search(iob, b - a, s, n)) != NONE) return a + r;
            }
        }
        from = gs;
    }
    if (to - from >= n && (r = vm_search(from + GAPL, to - from, s, n)) != NONE) return from + r;
    return NONE;
}
static u16 find(u16 from, const u8 *s, u16 n, u8 back)
{
    u16 l = TLEN, p, tries;
    if (!n || n > l) return NONE;
    if (from > l) from = l;
    if (!back) {
        p = text_search(from, l, s, n);
        if (p != NONE) return p;
        return text_search(0, l, s, n);
    }
    for (tries = 0; tries < 2; tries++) {
        u16 best = NONE, q = 0, lim = tries ? l : from;
        for (;;) {
            p = text_search(q, l, s, n);
            if (p == NONE || p >= lim) break;
            best = p; q = best + 1;
        }
        if (best != NONE) return best;
    }
    return NONE;
}
static void find_next(u8 back)
{
    u16 p, from, n;
    if (!findstr[0]) { scpy(msg, "No search term"); return; }
    n = msx_to_u8str(findstr, needle);
    if (back) from = has_sel() ? sel_a() : cur;
    else from = has_sel() ? sel_a() + 1 : cur;
    if (from > TLEN) from = 0;
    p = find(from, needle, n, back);
    if (p == NONE) { scpy(msg, "No matches found"); return; }
    sel = NONE;
    goto_pos(p);
    sel = p;
    goto_pos(p + n);
    msg[0] = 0;
}

static u16 find_nowrap(u16 from, const u8 *s, u16 n) { return text_search(from, TLEN, s, n); }

static void replace(const char *a, const char *b, u8 all)
{
    static u8 rb[200];
    u16 p, la, lb_, cnt = 0;
    u8 r = 0;
    char *q;
    la = msx_to_u8str(a, needle);
    lb_ = msx_to_u8str(b, rb);
    if (!la) return;
    sel = NONE;
    group_begin();
    p = find_nowrap(0, needle, la);
    while (p != NONE) {
        if (!all) {
            goto_pos(p); sel = p; goto_pos(p + la);
            render();
            r = ask("Perform replacement (y,n,esc,!)? ", "yn!");
            sel = NONE;
            if (r == 0xFF) break;
            if (r == 2) all = 1;
        }
        if (all || r == 0) {
            goto_pos(p);
            ed_delete(la);
            if (lb_) ed_insert(rb, lb_);
            cnt++;
            p = cur;
        } else p++;
        p = find_nowrap(p, needle, la);
    }
    group_end();
    q = utoa_(cnt, msg);
    scpy(q, cnt == 1 ? " replacement made" : " replacements made");
}

/* ------------------------------------------------------------ clipboard */
/* the clipboard lives in mapper store ST_C */
static void copy_range(u16 a, u16 b, u8 append)
{
    u16 n = b - a;
    if (!append) cliplen = 0;
    if (n > CLIPSZ - cliplen) { scpy(msg, "Selection too large for clipboard"); return; }
    text_to(ST_C, cliplen, a, n);
    cliplen += n;
}
static void line_range(u16 *a, u16 *b)
{
    *a = line_start(cur);
    *b = line_end(cur);
    if (*b < TLEN) (*b)++;
}
static void cut_line(void)
{
    u16 a, b;
    line_range(&a, &b);
    if (a == b) return;
    copy_range(a, b, lastcut);
    if (msg[0] == 'S') return;
    sel = NONE;
    goto_pos(a);
    group_begin(); ed_delete(b - a); group_end();
    scpy(msg, "Cut line");
}
static void paste(void)
{
    if (!cliplen) { scpy(msg, "Clipboard is empty"); return; }
    group_begin();
    if (has_sel()) del_sel();
    ed_insert_st(ST_C, 0, cliplen);
    group_end();
    if (msg[0] == 'O') return;
    scpy(msg, "Pasted clipboard");
}

/* --------------------------------------------------------------- help */
/* help text is read from MICRO.HLP in the program directory */
static void show_help(const char *name)
{
    char path[80];
    u16 n = 0, top = 0, nl = 0, i, p, e, r;
    u8 y, x, k, c, l;
    if (slen(name) > 8) { scpy(msg, "Invalid help name"); return; }
    scpy(path, progdir); scat(path, name); scat(path, ".HLP");
    R.de = (u16)path; R.a = 1; R.c = 0x43; bdos(&R);     /* _OPEN */
    if (R.a) { scpy(msg, "Help file not found: "); scat(msg, path); return; }
    fh = R.b;
    for (;;) {                                /* read it into the scratch store */
        R.b = fh; R.de = (u16)iob; R.hl = IOBSZ; R.c = 0x48; bdos(&R);
        if (R.a || !R.hl) break;
        r = strip_cr(iob, R.hl);
        if (r > 16000 - n) r = 16000 - n;
        vm_wr(ST_X, n, iob, r);
        nl += count_nl(iob, r);
        n += r;
    }
    close_fh();
    vm_st = ST_X;
    cursor_hide();
    for (;;) {
        p = 0;
        for (i = 0; i < top; i++) p += vm_scan_nl(p, n - p) + 1;
        for (y = 0; y < TROWS; y++) {
            clr_row(S_NORMAL);
            if (p < n) {
                e = vm_scan_nl(p, n - p);
                l = e > SW ? SW : e;
                vm_rd(ST_X, p, lb, l);
                for (x = 0; x < l; x++) rowc[x * 2] = lb[x];
                for (x = 0; x + 5 < l; x++)
                    if (lb[x] == 'C' && lb[x + 1] == 't' && lb[x + 4] == '-')
                        for (k = 0; k < 6 && x + k < SW; k++) rowc[(x + k) * 2 + 1] = S_STATEMENT;
                if (e && e == l && lb[e - 1] == ':' && lb[0] != ' ') for (x = 0; x < l; x++) rowc[x * 2 + 1] = S_TYPE;
                p += e + 1;
            }
            draw_row(y, rowc, y * ROWB);
        }
        scpy(msg, "Help: Up/Down, CTRL+Up/Down scroll - any other key returns");
        draw_msg();
        c = key_get();
        k = CTRL_DOWN ? TROWS - 1 : 1;
        if (c == 0x1F) { while (k-- && top + TROWS <= nl) top++; }
        else if (c == 0x1E) { while (k-- && top) top--; }
        else break;
    }
    vm_st = 0;
    msg[0] = 0;
    force_redraw = 1;
}

/* ------------------------------------------------------------ commands */
static char *args[4];
static u8 tokenize(char *s)
{
    u8 n = 0;
    while (*s && n < 4) {
        while (*s == ' ') s++;
        if (!*s) break;
        if (*s == '\'' || *s == '"') {
            char q = *s++;
            args[n++] = s;
            while (*s && *s != q) s++;
        } else {
            args[n++] = s;
            while (*s && *s != ' ') s++;
        }
        if (*s) *s++ = 0;
    }
    return n;
}
static void goto_line(const char *a)
{
    u8 ok; u16 n = atou(a, &ok);
    if (!ok || !n) { scpy(msg, "Invalid line number"); return; }
    sel = NONE;
    if (n - 1 > nlines) n = nlines + 1;
    cur = line_pos(n - 1);
    cline = n - 1;
    msg[0] = 0;
}
static void open_cmd(const char *name)
{
    if (!confirm_close()) return;
    load_file(name);
}
static void run_command(char *s)
{
    u8 n = tokenize(s), ok;
    char *c;
    if (!n) return;
    c = args[0];
    if (streqi(c, "save") || streqi(c, "w")) { if (n > 1) save_file(args[1]); else do_save(); }
    else if (streqi(c, "quit") || streqi(c, "q")) { if (confirm_close()) quit = 1; }
    else if (streqi(c, "open") || streqi(c, "o")) { if (n > 1) open_cmd(args[1]); else scpy(msg, "Usage: open filename"); }
    else if (streqi(c, "goto")) { if (n > 1) goto_line(args[1]); }
    else if (streqi(c, "help")) show_help(n > 1 ? args[1] : "MICRO");
    else if (streqi(c, "replace")) {
        if (n < 3) scpy(msg, "Usage: replace 'search' 'value' [-a]");
        else replace(args[1], args[2], n > 3 && streqi(args[3], "-a"));
    }
    else if (streqi(c, "replaceall")) {
        if (n < 3) scpy(msg, "Usage: replaceall 'search' 'value'");
        else replace(args[1], args[2], 1);
    }
    else if (streqi(c, "set")) {
        char *o, *v;
        if (n < 3) { scpy(msg, "Usage: set option value"); return; }
        o = args[1]; v = args[2];
        if (streqi(o, "tabsize")) {
            u16 t = atou(v, &ok);
            if (ok && t > 0 && t <= 16) tabsize = t; else scpy(msg, "Invalid tabsize");
        } else if (streqi(o, "ruler")) ruler = streqi(v, "on") || streqi(v, "true");
        else if (streqi(o, "autoindent")) autoindent = streqi(v, "on") || streqi(v, "true");
        else if (streqi(o, "fileformat")) { crlf = streqi(v, "dos"); modified = 1; }
        else if (streqi(o, "encoding")) {
            u8 e;
            for (e = 0; e < 5; e++) if (streqi(v, enc_name[e])) break;
            if (streqi(v, "utf8")) e = ENC_UTF8;
            else if (streqi(v, "ansi") || streqi(v, "windows-1252") || streqi(v, "latin1")) e = ENC_1252;
            else if (streqi(v, "utf-16")) e = ENC_U16LE;
            if (e > 4) { scpy(msg, "Encodings: utf-8, msx, cp1252, utf-16le, utf-16be"); return; }
            if (starting) defenc = e;
            else { if (e != ENC_UTF8) bom = e >= ENC_U16LE; enc = e; modified = 1; }
        }
        else if (streqi(o, "deadkeys")) { deadkeys = streqi(v, "on") || streqi(v, "true"); dead = 0; }
        else if (streqi(o, "filetype") || streqi(o, "syntax")) {
            if (streqi(v, "off")) syn_reset(); else syn_by_name(v);
        }
        else scpy(msg, "Unknown option");
    }
    else {
        atou(c, &ok);
        if (ok) goto_line(c);
        else { scpy(msg, "Unknown command: "); scat(msg, c); }
    }
}

/* -------------------------------------------------------------- moves */
static u8 isword(u8 c) { return (c >= '0' && c <= '9') || (lower(c) >= 'a' && lower(c) <= 'z') || c == '_' || c >= 0x80; }

static void mv_up(u16 n)
{
    u16 p = line_start(cur);
    while (n-- && p) p = line_start(p - 1);
    goto_pos(pos_at_col(p, wantcol));
}
static void mv_down(u16 n)
{
    u16 p = cur, e;
    while (n--) { e = line_end(p); if (e >= TLEN) break; p = e + 1; }
    if (p == cur) return;
    goto_pos(pos_at_col(line_start(p), wantcol));
}
static void word_right(void)
{
    u16 l = TLEN, p = cur;
    while (p < l && !isword(ch(p))) p++;
    while (p < l && isword(ch(p))) p++;
    goto_pos(p);
}
static void word_left(void)
{
    u16 p = cur;
    while (p && !isword(ch(p - 1))) p--;
    while (p && isword(ch(p - 1))) p--;
    goto_pos(p);
}
static void home(void)
{
    u16 s = line_start(cur), p = s;
    while (ch(p) == ' ' || ch(p) == '\t') p++;
    if (p >= TLEN) p = s;
    goto_pos(cur == p ? s : p);
}

static void insert_newline(void)
{
    u8 ind[80], n = 0;
    u16 s = line_start(cur);
    if (autoindent) while (n < 79 && s < cur && (ch(s) == ' ' || ch(s) == '\t')) ind[n++] = ch(s++);
    group_begin();
    if (has_sel()) del_sel();
    ed_insert((const u8 *)"\n", 1);
    if (n) ed_insert(ind, n);
    group_end();
}

/* ------------------------------------------------------------- abort */
void abort_hook(u16 code) __sdcccall(0)
{
    close_fh();
    longjmp(jb, code ? code : 1);
}

/* --------------------------------------------------------------- main */
static void type_char(u16 cp)
{
    u8 t[4], n = enc_utf8(cp, t);
    if (has_sel()) {
        group_begin(); del_sel(); ed_insert(t, n); group_end();
    } else if (overwrite && cur < TLEN && ch(cur) != '\n') {
        group_begin(); ed_delete(next_char(cur) - cur); ed_insert(t, n); group_end();
    } else {
        if (ucoalesce == 2) ucoalesce = 0;
        ed_insert(t, n);
    }
    sticky = 0;
}

static void backspace(void)
{
    u16 p, k;
    if (has_sel()) { group_begin(); del_sel(); group_end(); return; }
    if (!cur) return;
    p = prev_char(cur);
    k = cur - p;
    /* coalesce backspaces into one undo record */
    if (ucoalesce == 2 && upos == uend && upos >= 7 && ch(p) != '\n') {
        u16 t = rd16(upos - 2), r = upos - t, len;
        if (ub(r) == 'D' && rd16(r + 1) == cur && rd16(r + 3) < 64 && upos + k <= UNDOSZ) {
            len = rd16(r + 3);
            goto_pos(p);
            uget(r + 5, lb, len); uput(r + 5 + k, lb, len);
            uput_text(r + 5, p, k);
            wr16(r + 1, p); wr16(r + 3, len + k);
            upos += k; uend = upos; wr16(upos - 2, t + k);
            del_raw(k);
            ucoalesce = 2;
            return;
        }
    }
    goto_pos(p); ed_delete(k); ucoalesce = 2;
}

static void handle_key(u8 c)
{
    u8 ctrl = CTRL_DOWN, shift = SHIFT_DOWN, move = 0, keepcol = 0, wascut = 0;
    u16 oldcur = cur;

    msg[0] = 0;
    /* some BIOSes (e.g. C-BIOS) do not translate CTRL+letter: do it here */
    if (ctrl && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) c &= 0x1F;
    if ((c < 0x20 || c == 0x7F) && dead) {   /* a pending accent is typed as is */
        u8 d = dead;
        dead = 0;
        if (c != 0x1B && c != 0x08) type_char(d);
    }
    if (c == 0x01) {
        if (ctrl) { sel = 0; goto_pos(TLEN); sticky = 0; return; }   /* Ctrl-A select all */
        c = key_get();                                                 /* GRAPH character */
        if (c >= 0x40 && c < 0x60) type_char(0xF700 + c - 0x40);
        goto done;
    }

    switch (c) {
    case 0x1C: move = 1; if (ctrl) word_right(); else goto_pos(next_char(cur)); break;
    case 0x1D: move = 1; if (ctrl) word_left(); else goto_pos(prev_char(cur)); break;
    case 0x1E: move = 1; keepcol = 1; mv_up(ctrl ? TROWS - 1 : 1); break;
    case 0x1F: move = 1; keepcol = 1; mv_down(ctrl ? TROWS - 1 : 1); break;
    case 0x0B:
        if (ctrl) { cut_line(); wascut = 1; }
        else { move = 1; home(); }
        break;
    case 0x0C:
        if (ctrl) {
            char t[8]; t[0] = 0;
            if (prompt("> goto ", t, 7, 0)) goto_line(t);
        } else if (shift) {
            move = 1; shift = 0; goto_pos(line_end(cur));
        } else { move = 1; home(); }
        break;
    case 0x12:
        if (ctrl) { ruler = !ruler; scpy(msg, ruler ? "Enabled ruler" : "Disabled ruler"); }
        else overwrite = !overwrite;
        break;
    case 0x18:
        if (ctrl) {
            if (has_sel()) { copy_range(sel_a(), sel_b(), 0); if (msg[0] != 'S') { group_begin(); del_sel(); group_end(); scpy(msg, "Cut selection"); } }
            else { cut_line(); wascut = 1; }
        } else {
            if (sticky || has_sel()) { sticky = 0; sel = NONE; }
            else { sticky = 1; sel = cur; scpy(msg, "Mark set"); }
        }
        break;
    case 0x1B: sel = NONE; sticky = 0; break;
    case 0x11: if (confirm_close()) quit = 1; break;
    case 0x13: do_save(); break;
    case 0x0F: {
        char t[64]; t[0] = 0;
        if (prompt("> open ", t, 63, 0) && t[0]) open_cmd(t);
        break; }
    case 0x05:
        cmdline[0] = 0;
        if (prompt("> ", cmdline, 79, 2)) run_command(cmdline);
        break;
    case 0x07: show_help("MICRO"); break;
    case 0x06:
        if (prompt("Find: ", findstr, 63, 1)) find_next(0);
        break;
    case 0x0E: find_next(0); break;
    case 0x10: find_next(1); break;
    case 0x1A: sel = NONE; do_undo(); break;
    case 0x19: sel = NONE; do_redo(); break;
    case 0x03:
        if (has_sel()) { copy_range(sel_a(), sel_b(), 0); if (msg[0] != 'S') scpy(msg, "Copied selection"); }
        else { u16 a, b; line_range(&a, &b); copy_range(a, b, 0); if (msg[0] != 'S') scpy(msg, "Copied line"); }
        break;
    case 0x16: paste(); break;
    case 0x04: {
        u16 a = line_start(cur), b = line_end(cur), n = b - a, c0 = col_of(cur);
        if (n + 1 > GAPL) { scpy(msg, "Out of memory"); break; }
        sel = NONE;
        goto_pos(b);
        group_begin();
        ed_insert((const u8 *)"\n", 1);
        move_gap(cur);
        if (n) ed_insert_st(ST_T, a, n);
        group_end();
        wantcol = c0;
        goto_pos(pos_at_col(line_start(cur), c0));
        scpy(msg, "Duplicated line");
        break; }
    case 0x0D: insert_newline(); break;
    case 0x08: backspace(); break;
    case 0x7F:
        if (has_sel()) { group_begin(); del_sel(); group_end(); }
        else ed_delete(next_char(cur) - cur);
        break;
    case 0x09: type_char('\t'); break;
    case 0x14:
        deadkeys = !deadkeys;
        scpy(msg, deadkeys ? "Dead keys on: ' ` ^ ~ \" then a letter (' c = \x87)" : "Dead keys off");
        break;
    default:
        if (c < 0x20) break;
        {
            u16 cp[2];
            u8 k = dk_feed(c, cp, 1, 0), j;
            for (j = 0; j < k; j++) type_char(cp[j]);
        }
        break;
    }

    if (move) {
        if (shift || sticky) { if (sel == NONE) sel = oldcur; }
        else sel = NONE;
        ucoalesce = 0;
    }
done:
    if (!keepcol) wantcol = col_of(cur);
    lastcut = wascut;
}

static void parse_args(char *out)
{
    u8 n = *(u8 *)0x80, i = 0;
    char *s = (char *)0x81;
    while (n && *s == ' ') { s++; n--; }
    while (n && *s != ' ' && i < 79) { out[i++] = *s++; n--; }
    out[i] = 0;
}

static void find_progdir(void)
{
    char *p, *last = 0;
    R.hl = (u16)"PROGRAM"; R.de = (u16)progdir; R.b = 63; R.c = 0x6B; bdos(&R);   /* _GENV */
    if (R.a || !progdir[0]) { scpy(progdir, "\\MICRO\\"); return; }
    for (p = progdir; *p; p++) if (*p == '\\') last = p;
    if (last) last[1] = 0; else scpy(progdir, "\\MICRO\\");
}

static void env_options(void)
{
    char env[80], *p = env, *q, c;
    R.hl = (u16)"MICRO"; R.de = (u16)env; R.b = 79; R.c = 0x6B; bdos(&R);   /* _GENV */
    if (R.a) return;
    starting = 1;
    while (*p) {
        for (q = p; *q && *q != ';'; q++) ;
        c = *q; *q = 0;
        scpy(cmdline, "set "); scat(cmdline, p);
        run_command(cmdline);
        if (!c) break;
        p = q + 1;
    }
    starting = 0;
}

static void say(const char *s)
{
    R.de = (u16)s; R.c = 9; bdos(&R);
}

int main(void)
{
    u16 top, heap, r;
    char arg[80];

    R.b = 0; R.c = 0x6F; bdos(&R);        /* _DOSVER */
    if (R.b < 2) {
        R.de = (u16)"MICRO requires MSX-DOS 2\r\n$"; R.c = 9; bdos(&R);
        return 0;
    }
    /* the screen shadow is mapped in page 1 while draw_row() reads rowc */
    if ((u16)rowc < 0x8000) { say("MICRO: bad memory layout\r\n$"); return 0; }
    parse_args(arg);
    find_progdir();

    /* low memory: [heap .. top) scratch, then the class table, then the stack */
    heap = (u16)&heap_start;
    top = (TPATOP - 1024) & 0xFF00;
    top -= 256;
    cf = (u8 *)top;
    if (top < heap + 1536) { say("Not enough memory (TPA too small)\r\n$"); return 0; }
    tmp = (u8 *)heap;
    tmpsz = top - heap;
    /* text, clipboard and undo live in the memory mapper */
    r = vm_init(NSEG);
    if ((r & 255) == 1) { say("MICRO requires the memory mapper support of MSX-DOS 2\r\n$"); return 0; }
    if ((r >> 8) < MINSEG) {
        char t[80], *p;
        scpy(t, "MICRO requires a memory mapper of 512 KB or more (found ");
        p = utoa_((r >> 8) * 16, t + slen(t));
        scpy(p, " KB)\r\n$");
        say(t);
        return 0;
    }
    if (r & 255) { say("Not enough free mapper memory (208 KB needed)\r\n$"); return 0; }
    bsize = TEXTSZ;

    syn_reset();
    env_options();
    orig_linl = LINL40;
    if (orig_linl < 1 || orig_linl > 80) orig_linl = 80;
    screen_init();
    new_buffer();
    if (arg[0]) load_file(arg);
    else scpy(msg, "MICRO for MSX2  -  Ctrl-g: help  Ctrl-q: quit");

    R.hl = (u16)abort_entry; R.de = (u16)abort_entry; R.c = 0x63; bdos(&R);  /* _DEFAB */

    if (setjmp(jb)) {
        scpy(msg, "Operation aborted (disk error?)");
        force_redraw = 1;
    }
    while (!quit) {
        if (!key_avail()) render();
        handle_key(key_get());
    }

    R.de = 0; R.c = 0x63; bdos(&R);
    screen_done();
    return 0;
}
