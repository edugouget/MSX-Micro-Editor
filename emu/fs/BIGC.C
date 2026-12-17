/*
 x
 x
 x
 x
 x
 x
 x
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
#define CLIPBASE 0xD800u      /* clipboard in VRAM, page 0 lines 216..255 */
#define CLIPSZ 10240u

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

u16 set_y[NSETS];
u8  set_bgc[NSETS];

u8 scr[SH * ROWB];            /* what is on screen */
static u8 rowc[ROWB];         /* row being built */
static u8 lb[LMAX], lc[LMAX]; /* line bytes and their colour classes */
static u8 force_redraw;
static u8 cur_vis, cur_x, cur_y, cur_g, cur_s, cur_set;

/* ------------------------------------------------------- text buffer */
static u8 *buf;
static u16 bsize, gs, ge;          /* gap [gs,ge) */
#define GAPL (ge - gs)
#define TLEN (bsize - GAPL)

#define UNDOSZ 4096
static u16 cliplen;
static u16 upos, uend;   /* undo log lives in VRAM 0x1F000..0x1FFFF */
#define UBASE 0xF000u
static u8 ugroup, ufirst, ucoalesce;

static u16 cur, cline, topline, leftcol, wantcol, nlines;
static u16 sel;  /* anchor, NONE when no selection */
#define NONE 0xFFFF
static u8 modified, crlf = 1, ruler = 1, autoindent = 1, overwrite, tabsize = 4;
#define ENC_MSX 0
#define ENC_UTF8 1
static u8 enc = ENC_MSX, bom;
static u8 lastcut, sticky;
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
static u8 ch(u16 p) { return p < gs ? buf[p] : buf[p + GAPL]; }

static void move_gap(u16 p)
{
    if (p < gs) {
        u16 n = gs - p;
        mem_move(buf + ge - n, buf + p, n);
        gs = p; ge -= n;
    } else if (p > gs) {
        u16 n = p - gs;
        mem_move(buf + gs, buf + ge, n);
        gs = p; ge += n;
    }
}

static u16 nl_between(u16 a, u16 b)  /* newlines in [a,b) */
{
    u16 n = 0;
    if (a >= b) return 0;
    if (a < gs) { u16 e = b < gs ? b : gs; n += count_nl(buf + a, e - a); a = e; }
    if (a < b) n += count_nl(buf + a + GAPL, b - a);
    return n;
}

static u16 line_start(u16 p)
{
    u16 n;
    if (p > gs) {
        n = p - gs;
        n -= rscan_nl(buf + ge + n, n);
        if (n) return gs + n;
        p = gs;
    }
    return p - rscan_nl(buf + p, p);
/*}
/*static u16 line_end(u16 p)
/*{
/*    u16 l = TLEN, n;
/*    if (p < gs) {
/*        n = scan_nl(buf + p, gs - p);
/*        if (p + n < gs) return p + n;
        p = gs;
    }
    return p + scan_nl(buf + p + GAPL, l - p);
}
/* copy [a,b) (at most LMAX bytes) into lb */
static u16 get_line(u16 a, u16 b)
{
    u16 n = b - a, k;
    if (n > LMAX) n = LMAX;
    b = a + n;
    if (a < gs) {
        k = (b < gs ? b : gs) - a;
        mem_move(lb, buf + a, k);
        if (k < n) mem_move(lb + k, buf + ge, n - k);
    } else mem_move(lb, buf + a + GAPL, n);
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
