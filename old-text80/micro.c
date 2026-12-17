/*
 * MICRO for MSX2 / MSX-DOS2
 * A small terminal-style text editor inspired by micro (https://micro-editor.github.io)
 * with micro's keybindings, status line and command bar.
 *
 * Target: MSX2 (V9938 TEXT2 mode, 80x26), MSX-DOS 2.x / Nextor.
 * Build : SDCC (z80).
 */
#include <stdint.h>
#include <setjmp.h>

typedef uint8_t u8;
typedef uint16_t u16;

/* ---------------------------------------------------------------- asm */
typedef struct { u8 a, b, c; u16 de, hl; } regs_t;
void bdos(regs_t *r) __sdcccall(0);
void bios_call(u16 addr) __sdcccall(0);
void vdp_reg(u16 reg, u16 val) __sdcccall(0);
void vram_write(u16 addr, const u8 *src, u16 n) __sdcccall(0);
void vram_fill(u16 addr, u16 val, u16 n) __sdcccall(0);
void vram_read(u16 addr, u8 *dst, u16 n) __sdcccall(0);
void mem_move(u8 *dst, const u8 *src, u16 n) __sdcccall(0);
u16  count_nl(const u8 *p, u16 n) __sdcccall(0);
void abort_entry(void);
void mem_fill(u8 *dst, u16 val, u16 n) __sdcccall(0);
u16  mem_diff(const u8 *a, const u8 *b, u16 n) __sdcccall(0);
u8  *back_lines(u8 *p, u16 n, u8 *start) __sdcccall(0);
void render_line(void) __sdcccall(0);
u16  scan_nl(const u8 *p, u16 n) __sdcccall(0);
u16  rscan_nl(const u8 *pend, u16 n) __sdcccall(0);
u16  crlf_conv(void) __sdcccall(0);
u16  nth_nl(const u8 *p, u16 n, u16 *lines) __sdcccall(0);
u16  strip_cr(u8 *p, u16 n) __sdcccall(0);
u16  mem_search(const u8 *hay, u16 hlen, const u8 *needle, u16 nlen) __sdcccall(0);
u8 *cv_src, *cv_dst;
u16 cv_left, cv_room;
u8 *rl_q, *rl_gs, *rl_ge, *rl_end, *rl_out;
u8 rl_w, rl_tab, rl_eof;
u16 rl_skip;
extern u8 heap_start;

/* ------------------------------------------------------- system vars */
#define LINL40  (*(volatile u8 *)0xF3AE)
#define LINLEN  (*(volatile u8 *)0xF3B0)
#define RG7SAV  (*(volatile u8 *)0xF3E6)
#define RG9SAV  (*(volatile u8 *)0xFFE8)
#define FORCLR  (*(volatile u8 *)0xF3E9)
#define BAKCLR  (*(volatile u8 *)0xF3EA)
#define PUTPNT  (*(u8 *volatile *)0xF3F8)
#define GETPNT  (*(u8 *volatile *)0xF3FA)
#define NEWKEY6 (*(volatile u8 *)0xFBEB)
#define KEYBUF  ((u8 *)0xFBF0)
#define KEYEND  ((u8 *)0xFC18)
#define TPATOP  (*(u16 *)0x0006)
#define INITXT  0x006C

/* -------------------------------------------------------------- screen */
#define SW 80
#define SH 26
#define TROWS 24
#define STATROW 24
#define MSGROW 25
#define NAMTBL 0x0000
#define BLKTBL 0x0A00
#define PATTBL 0x1000
#define CURCH  0xFF

static u8 shadow[SW * SH];
static u8 shatt[10 * SH];
static u8 lbuf[SW];
static u8 latt[10];
static u8 force_redraw;
static u8 orig_ff[8];
static u8 curpat[8];
static u8 cur_under;      /* char under cursor last drawn */
static u16 cur_addr;      /* VRAM addr of cursor cell, 0xFFFF none */
static u8 cur_shape;

/* ------------------------------------------------------- text buffer */
static u8 *buf;
static u16 bsize, gs, ge;          /* gap [gs,ge) */
#define GAPL (ge - gs)
#define TLEN (bsize - GAPL)

#define CLIPSZ 4096
#define UNDOSZ 4096
static u8 *clip;  static u16 cliplen;
static u8 *ubuf;  static u16 upos, uend;
static u8 ugroup, ufirst, ucoalesce;

static u16 cur, cline, topline, leftcol, wantcol, nlines;
static u16 sel;  /* anchor, NONE when no selection */
#define NONE 0xFFFF
static u8 modified, crlf = 1, ruler = 1, autoindent = 1, overwrite, tabsize = 4;
static u8 lastcut, sticky;
static u8 dirty;          /* 0 = text unchanged, 1 = only line dirty_line, 2 = all */
static u16 dirty_line;
static u16 last_top = NONE, last_left, last_sa, last_sb;
static u8 last_gutter, last_tab;
static u8 gutter, textw;
static char fname[80];
static char msg[SW + 1];
static char findstr[64];
static char cmdline[80];
static regs_t R;
static jmp_buf jb;
static u8 quit;
static u8 fh = 0xFF;   /* open file handle */

/* --------------------------------------------------------- utilities */
static u16 slen(const char *s) { u16 n = 0; while (s[n]) n++; return n; }
static void scpy(char *d, const char *s) { while ((*d++ = *s++)); }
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

/* --------------------------------------------------------------- VDP */
static void screen_init(void)
{
    LINL40 = 80;
    bios_call(INITXT);
    vdp_reg(9, RG9SAV | 0x80);          /* 212 lines -> 26.5 text rows */
    vdp_reg(3, (BLKTBL >> 6) | 7);      /* blink table @ 0x0A00 */
    vdp_reg(10, 0);
    vdp_reg(7, (FORCLR << 4) | (BAKCLR & 15));
    vdp_reg(12, ((BAKCLR & 15) << 4) | (FORCLR & 15));  /* inverse colours */
    vdp_reg(13, 0xF0);                  /* always alternate colour */
    vram_fill(NAMTBL, ' ', 2160);
    vram_fill(BLKTBL, 0, 270);
    vram_read(PATTBL + CURCH * 8, orig_ff, 8);
    force_redraw = 1;
    cur_addr = 0xFFFF;
}

static u8 orig_linl;
static void screen_done(void)
{
    vram_fill(BLKTBL, 0, 270);
    vram_fill(0x0800, 0, 270);
    vdp_reg(13, 0);
    vdp_reg(12, 0);
    vdp_reg(9, RG9SAV);
    LINL40 = orig_linl;
    bios_call(INITXT);
    vdp_reg(7, RG7SAV);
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
    if (p > gs) {                       /* part after the gap */
        n = p - gs;
        n -= rscan_nl(buf + ge + n, n);
        if (n) return gs + n;
        p = gs;
    }
    return p - rscan_nl(buf + p, p);
}
static u16 line_end(u16 p)
{
    u16 l = TLEN, n;
    if (p < gs) {
        n = scan_nl(buf + p, gs - p);
        if (p + n < gs) return p + n;
        p = gs;
    }
    return p + scan_nl(buf + p + GAPL, l - p);
}

static u16 col_of(u16 p)
{
    u16 s = line_start(p), c = 0;
    while (s < p) {
        if (ch(s) == '\t') c += tabsize - c % tabsize; else c++;
        s++;
    }
    return c;
}
static u16 pos_at_col(u16 s, u16 col)
{
    u16 c = 0, l = TLEN; u8 x;
    while (s < l && (x = ch(s)) != '\n') {
        u16 w = (x == '\t') ? tabsize - c % tabsize : 1;
        if (c + w > col) break;
        c += w; s++;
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
    p = nth_nl(buf, gs, &ln);
    if (!ln) return p;
    p = gs + nth_nl(buf + ge, l - gs, &ln);
    if (ln) return line_start(l);
    return p;
}

/* -------------------------------------------------------------- undo */
static void undo_clear(void) { upos = uend = 0; }
static u16 rd16(u16 i) { return ubuf[i] | (ubuf[i + 1] << 8); }
static void wr16(u16 i, u16 v) { ubuf[i] = v & 255; ubuf[i + 1] = v >> 8; }

static void undo_push(u8 type, u16 pos, u16 len, u16 srcpos)  /* data from text at srcpos */
{
    u16 need = 7 + len, i;
    uend = upos;
    if (need > UNDOSZ) { undo_clear(); return; }
    while (uend + need > UNDOSZ) {
        u16 t = 7 + rd16(3);
        mem_move(ubuf, ubuf + t, uend - t);
        uend -= t; upos -= t;
        if (uend) ubuf[0] &= 0x7F;
    }
    if (ugroup && !ufirst) type |= 0x80;
    ufirst = 0;
    ubuf[uend] = type; wr16(uend + 1, pos); wr16(uend + 3, len);
    for (i = 0; i < len; i++) ubuf[uend + 5 + i] = ch(srcpos + i);
    wr16(uend + 5 + len, need);
    uend += need; upos = uend;
}
static void group_begin(void) { ugroup = 1; ufirst = 1; ucoalesce = 0; }
static void group_end(void) { ugroup = 0; }

/* ------------------------------------------------------ edit primitives */
static void mark_dirty(u8 oneline)
{
    if (oneline && (dirty == 0 || (dirty == 1 && dirty_line == cline))) { dirty = 1; dirty_line = cline; }
    else dirty = 2;
}
/* insert n bytes at cursor, cursor moves after the inserted text */
static u8 ins_raw(const u8 *s, u16 n)
{
    u16 k;
    if (n > GAPL) { scpy(msg, "Out of memory: buffer full"); return 0; }
    move_gap(cur);
    mem_move(buf + gs, s, n);
    gs += n;
    k = count_nl(buf + cur, n);
    mark_dirty(n == 1 && !k);
    cur += n; cline += k; nlines += k;
    modified = 1; sel = NONE;
    return 1;
}
static void del_raw(u16 n)   /* delete n bytes at cursor */
{
    u16 k;
    if (cur + n > TLEN) n = TLEN - cur;
    move_gap(cur);
    k = count_nl(buf + ge, n);
    mark_dirty(n == 1 && !k);
    ge += n; nlines -= k;
    modified = 1; sel = NONE;
}

static void ed_insert(const u8 *s, u16 n)
{
    u16 p = cur;
    /* coalesce typing into the previous record */
    if (ucoalesce && !ugroup && upos == uend && upos >= 7) {
        u16 t = rd16(upos - 2), r = upos - t;
        if (ubuf[r] == 'I' && rd16(r + 1) + rd16(r + 3) == p && n == 1 &&
            rd16(r + 3) < 64 && upos + 1 <= UNDOSZ && *s != '\n') {
            if (!ins_raw(s, n)) return;
            ubuf[upos - 2] = *s;
            wr16(r + 3, rd16(r + 3) + 1);
            upos++; uend = upos;
            wr16(upos - 2, t + 1);
            return;
        }
    }
    if (!ins_raw(s, n)) return;
    undo_push('I', p, n, p);
    ucoalesce = (n == 1 && *s != '\n');
}
static void ed_delete(u16 n)  /* at cursor */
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

static void do_undo(void)
{
    u8 more;
    if (!upos) { scpy(msg, "Nothing to undo"); return; }
    do {
        u16 t = rd16(upos - 2), r = upos - t, pos = rd16(r + 1), len = rd16(r + 3);
        u8 type = ubuf[r];
        goto_pos(pos);
        if ((type & 0x7F) == 'I') del_raw(len);
        else { if (!ins_raw(ubuf + r + 5, len)) break; }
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
        if ((ubuf[r] & 0x7F) == 'I') { if (!ins_raw(ubuf + r + 5, len)) break; }
        else del_raw(len);
        upos += 7 + len;
    } while (upos < uend && (ubuf[upos] & 0x80));
    scpy(msg, "Redid action");
    ucoalesce = 0;
}

/* ------------------------------------------------------------ render */
static u8 digits(u16 v) { u8 d = 1; while (v >= 10) { v /= 10; d++; } return d; }

static void put_row(u8 y)
{
    u8 *s = shadow + y * SW, *a = shatt + y * 10;
    if (force_redraw || mem_diff(s, lbuf, SW)) {
        mem_move(s, lbuf, SW);
        vram_write(NAMTBL + y * SW, lbuf, SW);
    }
    if (force_redraw || mem_diff(a, latt, 10)) {
        mem_move(a, latt, 10);
        vram_write(BLKTBL + y * 10, latt, 10);
    }
}
static void clr_line(void)
{
    mem_fill(lbuf, ' ', SW);
    mem_fill(latt, 0, 10);
}
static void inv_range(u8 x0, u8 x1)
{
    for (; x0 < x1; x0++) latt[x0 >> 3] |= 0x80 >> (x0 & 7);
}
static void put_str(u8 x, const char *s)
{
    while (*s && x < SW) lbuf[x++] = *s++;
}

static u16 ccol;   /* visual column of the cursor, computed by ensure_visible */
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

static void draw_status(void)
{
    char t[SW + 1], *p;
    clr_line();
    lbuf[0] = ' ';
    p = t;
    scpy(p, fname[0] ? fname : "No name"); p += slen(p);
    if (modified) { scpy(p, " +"); p += 2; }
    scpy(p, " ("); p += 2;
    p = utoa_(cline + 1, p); *p++ = ',';
    p = utoa_(ccol + 1, p);
    scpy(p, ") | ft:"); p += slen(p);
    {
        const char *e = 0, *f = fname;
        while (*f) { if (*f == '.') e = f + 1; else if (*f == '\\' || *f == ':') e = 0; f++; }
        if (e && *e) { while (*e) *p++ = lower(*e++); }
        else { scpy(p, "unknown"); p += 7; }
    }
    scpy(p, " | "); p += 3;
    scpy(p, crlf ? "dos" : "unix"); p += slen(p);
    scpy(p, overwrite ? " | OVR" : " | INS");
    put_str(1, t);
    scpy(t, "Ctrl-g: help  Ctrl-e: cmd ");
    put_str(SW - slen(t), t);
    mem_fill(latt, 0xFF, 10);
    put_row(STATROW);
}
static void draw_msg(void)
{
    clr_line();
    put_str(0, msg);
    put_row(MSGROW);
}

static void draw_cursor(u8 x, u8 y, u8 c)
{
    u16 addr = NAMTBL + y * SW + x;
    u8 i, pat[8];
    if (cur_addr != 0xFFFF && cur_addr != addr && shadow[cur_addr] == CURCH) {
        shadow[cur_addr] = cur_under;
        vram_write(cur_addr, &cur_under, 1);
    }
    if (c == CURCH) for (i = 0; i < 8; i++) pat[i] = orig_ff[i];
    else vram_read(PATTBL + c * 8, pat, 8);
    for (i = 0; i < 8; i++) pat[i] = (cur_shape && i < 5) ? pat[i] : (pat[i] ^ 0xFC);
    vram_write(PATTBL + CURCH * 8, pat, 8);
    vram_write(addr, (u8 *)"\xFF", 1);
    shadow[y * SW + x] = CURCH;
    cur_addr = addr; cur_under = c;
    (void)curpat;
}

static u16 logical(u8 *q) { return q <= buf + gs ? q - buf : q - buf - GAPL; }
static u16 vcol(u16 s, u16 p)   /* visual columns from s to p ('\n' counts 1) */
{
    u16 c = 0;
    while (s < p) {
        if (ch(s) == '\t') c += tabsize - c % tabsize; else c++;
        s++;
    }
    return c;
}
static void mark_sel(u16 ls, u16 le, u16 sa, u16 sb)
{
    u16 a = sa > ls ? sa : ls, b = sb < le ? sb : le;
    int x0, x1;
    if (a >= b) return;
    x0 = (int)gutter + (int)vcol(ls, a) - (int)leftcol;
    x1 = (int)gutter + (int)vcol(ls, b) - (int)leftcol;
    if (x0 < gutter) x0 = gutter;
    if (x1 > SW) x1 = SW;
    if (x0 < x1) inv_range(x0, x1);
}

static void render(void)
{
    u16 ln, sa = NONE, sb = NONE, ls;
    u8 y, cy, curx = 0xFF, eof = 0, i, nd, first, last;
    char num[7];

    ensure_visible();
    if (has_sel()) { sa = sel_a(); sb = sel_b(); }
    cy = cline - topline;
    if (ccol >= leftcol && ccol - leftcol < textw) curx = gutter + ccol - leftcol;

    rl_end = buf + bsize; rl_tab = tabsize;
    if (GAPL) { buf[gs] = '\n'; rl_gs = buf + gs; } else rl_gs = (u8 *)0xFFFF;
    rl_ge = buf + ge;

    /* what must be redrawn? */
    first = 0; last = TROWS;
    if (!force_redraw && topline == last_top && leftcol == last_left && gutter == last_gutter &&
        sa == last_sa && sb == last_sb && tabsize == last_tab && dirty < 2) {
        if (dirty == 1 && dirty_line == cline) { first = cy; last = cy + 1; }
        else last = 0;
    }
    last_top = topline; last_left = leftcol; last_gutter = gutter;
    last_sa = sa; last_sb = sb; last_tab = tabsize; dirty = 0;

    {
        u16 p = line_start(cur), k = cline - topline - first;
        while (k--) p = line_start(p - 1);
        rl_q = p <= gs ? buf + p : buf + p + GAPL;
    }
    /* decimal line number kept as a string and incremented per row */
    utoa_(topline + first + 1, num);
    nd = slen(num);

    for (y = first, ln = topline + first; y < last; y++, ln++) {
        clr_line();
        if (!eof) {
            if (ruler) {
                for (i = 0; i < nd; i++) lbuf[gutter - 1 - nd + i] = num[i];
                /* increment */
                i = nd;
                while (i) { i--; if (num[i] == '9') num[i] = '0'; else { num[i]++; break; } }
                if (num[0] == '0') { mem_move((u8 *)num + 1, (u8 *)num, nd + 1); num[0] = '1'; nd++; }
            }
            ls = logical(rl_q);
            rl_out = lbuf + gutter; rl_w = textw; rl_skip = leftcol;
            render_line();
            if (rl_eof) eof = 1;
            if (sa != NONE) mark_sel(ls, eof ? TLEN : logical(rl_q), sa, sb);
        }
        put_row(y);
    }
    draw_status();
    draw_msg();
    force_redraw = 0;
    cur_shape = overwrite;
    if (curx != 0xFF) draw_cursor(curx, cy, shadow[cy * SW + curx]);
}

/* ------------------------------------------------------------- prompt */
/* edit a string on the message line. returns 1 on enter, 0 on esc */
static u8 prompt(const char *label, char *s, u8 max)
{
    u8 n = slen(s), pl = slen(label), c, i, x;
    for (;;) {
        clr_line();
        put_str(0, label);
        x = pl;
        i = 0;
        if (pl + n >= SW - 1) i = pl + n - (SW - 2);
        for (; i < n && x < SW; i++) lbuf[x++] = s[i];
        put_row(MSGROW);
        cur_shape = 0;
        if (x < SW) draw_cursor(x, MSGROW, ' ');
        c = key_get();
        if (c == 0x0D) { msg[0] = 0; return 1; }
        if (c == 0x1B) { msg[0] = 0; return 0; }
        if (c == 0x08 || c == 0x1D) { if (n) s[--n] = 0; continue; }
        if (c == 0x18 && CTRL_DOWN) { n = 0; s[0] = 0; continue; }
        if ((c >= 0x20 && c != 0x7F) && n < max - 1) { s[n++] = c; s[n] = 0; }
    }
}
static u8 ask(const char *q, const char *keys)  /* returns index in keys, 0xFF = esc */
{
    u8 c, i;
    for (;;) {
        scpy(msg, q);
        draw_msg();
        draw_cursor(slen(q) < SW ? slen(q) : SW - 1, MSGROW, ' ');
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
    scpy(msg, what); scpy(msg + slen(msg), e);
}
static void close_fh(void)
{
    if (fh != 0xFF) { R.b = fh; R.c = 0x45; bdos(&R); fh = 0xFF; }
}

static void new_buffer(void)
{
    gs = 0; ge = bsize; cur = cline = topline = leftcol = wantcol = 0;
    nlines = 0; sel = NONE; modified = 0; undo_clear();
    dirty = 2;
}

static u8 load_file(const char *name)
{
    u16 n = 0, i, j;
    u8 c, hascr = 0;
    new_buffer();
    scpy(fname, name);
    R.de = (u16)name; R.a = 1; R.c = 0x43; bdos(&R);    /* _OPEN read-only */
    if (R.a) {
        if (R.a == 0xD7) { scpy(msg, "New file"); crlf = 1; return 1; }
        dos_err("Open: ", R.a); return 0;
    }
    fh = R.b;
    R.b = fh; R.de = (u16)buf; R.hl = bsize; R.c = 0x48; bdos(&R);  /* _READ */
    if (R.a && R.a != 0xC7) { dos_err("Read: ", R.a); close_fh(); return 0; }
    n = (R.a == 0xC7) ? 0 : R.hl;
    if (n == bsize) {
        static u8 one;
        R.b = fh; R.de = (u16)&one; R.hl = 1; R.c = 0x48; bdos(&R);
        if (R.a == 0) { close_fh(); new_buffer(); fname[0] = 0; scpy(msg, "File too large"); return 0; }
    }
    close_fh();
    cv_room = 0;
    j = strip_cr(buf, n);
    hascr = cv_room;
    crlf = hascr || j == 0;
    (void)i; (void)c;
    /* text now at buf[0..j): put gap after it */
    gs = j; ge = bsize;
    nlines = count_nl(buf, j);
    move_gap(0);
    cur = cline = 0;
    {
        char *p = msg;
        scpy(p, "Opened "); p += 7;
        scpy(p, name); p += slen(p);
        scpy(p, " ("); p += 2;
        p = utoa_(nlines + 1, p);
        scpy(p, " lines)");
    }
    return 1;
}

static u8 save_file(const char *name)
{
    static u8 ob[1024];
    u16 l = TLEN, o;
    R.de = (u16)name; R.a = 0; R.b = 0; R.c = 0x44; bdos(&R);   /* _CREATE */
    if (R.a) { dos_err("Save: ", R.a); return 0; }
    fh = R.b;
    move_gap(l);
    cv_src = buf; cv_left = l;
    while (cv_left) {
        if (crlf) { cv_dst = ob; cv_room = sizeof(ob); o = crlf_conv(); R.de = (u16)ob; }
        else { o = cv_left > 8192 ? 8192 : cv_left; R.de = (u16)cv_src; cv_src += o; cv_left -= o; }
        R.b = fh; R.hl = o; R.c = 0x49; bdos(&R);
        if (R.a) { dos_err("Write: ", R.a); close_fh(); return 0; }
    }
    close_fh();
    scpy(fname, name);
    modified = 0;
    {
        char *p = msg;
        scpy(p, "Saved "); p += 6;
        scpy(p, name);
    }
    return 1;
}

static u8 do_save(void)
{
    if (!fname[0]) {
        char t[64]; t[0] = 0;
        if (!prompt("Filename: ", t, 63) || !t[0]) { scpy(msg, "Save cancelled"); return 0; }
        return save_file(t);
    }
    return save_file(fname);
}

/* returns 1 if ok to discard buffer */
static u8 confirm_close(void)
{
    u8 r;
    char q[SW];
    if (!modified) return 1;
    scpy(q, "Save changes to ");
    scpy(q + slen(q), fname[0] ? fname : "No name");
    scpy(q + slen(q), " before closing? (y,n,esc) ");
    r = ask(q, "yn");
    if (r == 0) return do_save();
    return r == 1;
}

/* -------------------------------------------------------------- search */
static u16 find(u16 from, const char *s, u8 back)
{
    u16 n = slen(s), l = TLEN, p, i, tries;
    if (!n || n > l) return NONE;
    move_gap(l);
    if (from > l) from = l;
    if (!back) {
        p = mem_search(buf + from, l - from, (const u8 *)s, n);
        if (p != NONE) return from + p;
        return mem_search(buf, l, (const u8 *)s, n);
    }
    /* backwards: last match starting before 'from', then wrap */
    for (tries = 0; tries < 2; tries++) {
        u16 best = NONE, q = 0, lim = tries ? l : from;
        for (;;) {
            p = mem_search(buf + q, l - q, (const u8 *)s, n);
            if (p == NONE || q + p >= lim) break;
            best = q + p; q = best + 1;
        }
        if (best != NONE) return best;
    }
    (void)i;
    return NONE;
}
static void find_next(u8 back)
{
    u16 p, from;
    if (!findstr[0]) { scpy(msg, "No search term"); return; }
    if (back) from = has_sel() ? sel_a() : cur;
    else from = has_sel() ? sel_a() + 1 : cur;
    if (from > TLEN) from = 0;
    p = find(from, findstr, back);
    if (p == NONE) { scpy(msg, "No matches found"); return; }
    sel = NONE;
    goto_pos(p);
    sel = p;
    goto_pos(p + slen(findstr));
    msg[0] = 0;
}

/* forward search without wrap, gap moved to 'from' (cheap during replace) */
static u16 find_nowrap(u16 from, const char *s)
{
    u16 n = slen(s), l, q, i, m;
    u8 *base;
    l = TLEN;
    if (from > l || !n || n > l - from) return NONE;
    move_gap(from);
    base = buf + ge;
    q = mem_search(base, l - from, (const u8 *)s, n);
    (void)m; (void)i;
    return q == NONE ? NONE : from + q;
}

static void replace(const char *a, const char *b, u8 all)
{
    u16 p, la = slen(a), lb = slen(b), cnt = 0;
    u8 r = 0;
    char *q;
    if (!la) return;
    sel = NONE;
    group_begin();
    p = find_nowrap(0, a);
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
            if (lb) ed_insert((const u8 *)b, lb);
            cnt++;
            p = cur;
        } else p++;
        p = find_nowrap(p, a);
    }
    group_end();
    q = utoa_(cnt, msg);
    scpy(q, cnt == 1 ? " replacement made" : " replacements made");
}

/* ------------------------------------------------------------ clipboard */
static void copy_range(u16 a, u16 b, u8 append)
{
    u16 n = b - a, i;
    if (!append) cliplen = 0;
    if (cliplen + n > CLIPSZ) { scpy(msg, "Selection too large for clipboard"); return; }
    for (i = 0; i < n; i++) clip[cliplen++] = ch(a + i);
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

/* --------------------------------------------------------------- help */
static const char *const helptext[] = {
    "  MICRO for MSX2 / MSX-DOS2                         (inspired by micro-editor)",
    "",
    "  Ctrl-Q  quit                    Ctrl-S  save          Ctrl-O  open file",
    "  Ctrl-E  command bar             Ctrl-G  this help     Ctrl-R  line numbers",
    "  Ctrl-F  find                    Ctrl-N  find next     Ctrl-P  find previous",
    "  Ctrl-Z  undo                    Ctrl-Y  redo          Ctrl-L  go to line",
    "  Ctrl-C  copy (line if no sel)   Ctrl-X  cut           Ctrl-V  paste",
    "  Ctrl-K  cut line                Ctrl-D  duplicate     Ctrl-A  select all",
    "",
    "  Arrows          move            SHIFT+arrows   select text",
    "  CTRL+Left/Right word            CTRL+Up/Down   page up / page down",
    "  HOME            start of line   SHIFT+HOME     end of line",
    "  SELECT          start/stop selection mark (then move with arrows)",
    "  INS             insert / overwrite      BS / DEL   delete      ESC  clear",
    "",
    "  Commands (Ctrl-E):",
    "    save [file]   open file    quit    goto N    help",
    "    replace 'search' 'value' [-a]      replaceall 'search' 'value'",
    "    set tabsize N | set ruler on|off | set autoindent on|off",
    "    set fileformat dos|unix",
    "",
    "  Usage from MSX-DOS:  MICRO [file]",
    "",
    "                           Press any key to return",
    0
};
static void show_help(void)
{
    u8 y;
    for (y = 0; y < TROWS; y++) {
        clr_line();
        if (helptext[y]) {
            put_str(0, helptext[y]);
            if (y == 0) inv_range(0, SW);
        }
        put_row(y);
        if (!helptext[y]) { y++; for (; y < TROWS; y++) { clr_line(); put_row(y); } break; }
    }
    scpy(msg, "");
    draw_msg();
    key_get();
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
    else if (streqi(c, "help")) show_help();
    else if (streqi(c, "replace")) {
        if (n < 3) scpy(msg, "Usage: replace 'search' 'value' [-a]");
        else replace(args[1], args[2], n > 3 && streqi(args[3], "-a"));
    }
    else if (streqi(c, "replaceall")) {
        if (n < 3) scpy(msg, "Usage: replaceall 'search' 'value'");
        else replace(args[1], args[2], 1);
    }
    else if (streqi(c, "set")) {
        if (n < 3) { scpy(msg, "Usage: set option value"); return; }
        if (streqi(args[1], "tabsize")) {
            u16 v = atou(args[2], &ok);
            if (ok && v > 0 && v <= 16) tabsize = v; else scpy(msg, "Invalid tabsize");
        } else if (streqi(args[1], "ruler")) ruler = streqi(args[2], "on") || streqi(args[2], "true");
        else if (streqi(args[1], "autoindent")) autoindent = streqi(args[2], "on") || streqi(args[2], "true");
        else if (streqi(args[1], "fileformat")) { crlf = streqi(args[2], "dos"); modified = 1; }
        else scpy(msg, "Unknown option");
    }
    else {
        atou(c, &ok);
        if (ok) goto_line(c);
        else { scpy(msg, "Unknown command: "); scpy(msg + slen(msg), c); }
    }
}

/* -------------------------------------------------------------- moves */
static u8 isword(u8 c) { return (c >= '0' && c <= '9') || (lower(c) >= 'a' && lower(c) <= 'z') || c == '_' || c >= 0x80; }

static void mv_left(void) { if (cur) goto_pos(cur - 1); }
static void mv_right(void) { if (cur < TLEN) goto_pos(cur + 1); }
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

static void paste(void)
{
    if (!cliplen) { scpy(msg, "Clipboard is empty"); return; }
    group_begin();
    if (has_sel()) del_sel();
    ed_insert(clip, cliplen);
    group_end();
    scpy(msg, "Pasted clipboard");
}

/* ------------------------------------------------------------- abort */
void abort_hook(u16 code) __sdcccall(0)
{
    close_fh();
    longjmp(jb, code ? code : 1);
}

/* --------------------------------------------------------------- main */
static void handle_key(u8 c)
{
    u8 ctrl = CTRL_DOWN, shift = SHIFT_DOWN, move = 0, keepcol = 0, wascut = 0;
    u16 oldcur = cur;

    msg[0] = 0;
    /* some BIOSes (e.g. C-BIOS) do not translate CTRL+letter: do it here */
    if (ctrl && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) c &= 0x1F;
    if (c == 0x01) {
        if (ctrl) { sel = 0; goto_pos(TLEN); sticky = 0; return; }   /* Ctrl-A select all */
        c = key_get() - 0x40; goto typed;                              /* graphic char prefix */
    }

    switch (c) {
    case 0x1C: move = 1; if (ctrl) word_right(); else mv_right(); break;
    case 0x1D: move = 1; if (ctrl) word_left(); else mv_left(); break;
    case 0x1E: move = 1; keepcol = 1; mv_up(ctrl ? TROWS - 1 : 1); break;
    case 0x1F: move = 1; keepcol = 1; mv_down(ctrl ? TROWS - 1 : 1); break;
    case 0x0B:
        if (ctrl) { cut_line(); wascut = 1; }        /* Ctrl-K */
        else { move = 1; home(); }                   /* HOME */
        break;
    case 0x0C:
        if (ctrl) {                                  /* Ctrl-L: go to line */
            char t[8]; t[0] = 0;
            if (prompt("> goto ", t, 7)) goto_line(t);
        } else if (shift) {                          /* SHIFT+HOME (CLS): end of line */
            move = 1; shift = 0; goto_pos(line_end(cur));
        } else { move = 1; home(); }                 /* HOME on BIOSes that send 0x0C */
        break;
    case 0x12:
        if (ctrl) { ruler = !ruler; scpy(msg, ruler ? "Enabled ruler" : "Disabled ruler"); }
        else overwrite = !overwrite;                 /* INS */
        break;
    case 0x18:
        if (ctrl) {                                  /* Ctrl-X cut */
            if (has_sel()) { u16 a = sel_a(), b = sel_b(); copy_range(a, b, 0); if (msg[0] != 'S') { group_begin(); del_sel(); group_end(); scpy(msg, "Cut selection"); } }
            else { cut_line(); wascut = 1; }
        } else {                                     /* SELECT */
            if (sticky || has_sel()) { sticky = 0; sel = NONE; }
            else { sticky = 1; sel = cur; scpy(msg, "Mark set"); }
        }
        break;
    case 0x1B: sel = NONE; sticky = 0; break;
    case 0x11: if (confirm_close()) quit = 1; break;  /* Ctrl-Q */
    case 0x13: do_save(); break;                      /* Ctrl-S */
    case 0x0F: {                                      /* Ctrl-O */
        char t[64]; t[0] = 0;
        if (prompt("> open ", t, 63) && t[0]) open_cmd(t);
        break; }
    case 0x05:                                        /* Ctrl-E */
        cmdline[0] = 0;
        if (prompt("> ", cmdline, 79)) run_command(cmdline);
        break;
    case 0x07: show_help(); break;                    /* Ctrl-G */
    case 0x06:                                        /* Ctrl-F */
        if (prompt("Find: ", findstr, 63)) find_next(0);
        break;
    case 0x0E: find_next(0); break;                   /* Ctrl-N */
    case 0x10: find_next(1); break;                   /* Ctrl-P */
    case 0x1A: sel = NONE; do_undo(); break;          /* Ctrl-Z */
    case 0x19: sel = NONE; do_redo(); break;          /* Ctrl-Y */
    case 0x03:                                        /* Ctrl-C */
        if (has_sel()) { copy_range(sel_a(), sel_b(), 0); if (msg[0] != 'S') scpy(msg, "Copied selection"); }
        else { u16 a, b; line_range(&a, &b); copy_range(a, b, 0); if (msg[0] != 'S') scpy(msg, "Copied line"); }
        break;
    case 0x16: paste(); break;                        /* Ctrl-V */
    case 0x04: {                                      /* Ctrl-D duplicate line */
        u16 a = line_start(cur), b = line_end(cur), n = b - a, c0 = col_of(cur), i;
        if (n + 1 > GAPL) { scpy(msg, "Out of memory"); break; }
        sel = NONE;
        goto_pos(b);
        group_begin();
        ed_insert((const u8 *)"\n", 1);
        move_gap(cur);                 /* line text is now contiguous at buf[a..b) */
        if (n) ed_insert(buf + a, n);
        group_end();
        (void)i;
        wantcol = c0;
        goto_pos(pos_at_col(line_start(cur), c0));
        scpy(msg, "Duplicated line");
        break; }
    case 0x0D: insert_newline(); break;
    case 0x08:                                        /* BS */
        if (has_sel()) { group_begin(); del_sel(); group_end(); }
        else if (cur) {
            /* coalesce backspaces */
            u16 p = cur - 1;
            if (ucoalesce == 2 && upos == uend && upos >= 7 && ch(p) != '\n') {
                u16 t = rd16(upos - 2), r = upos - t;
                if (ubuf[r] == 'D' && rd16(r + 1) == cur && rd16(r + 3) < 64 && upos < UNDOSZ) {
                    u16 len = rd16(r + 3);
                    u8 x = ch(p);
                    goto_pos(p);
                    mem_move(ubuf + r + 6, ubuf + r + 5, len);
                    ubuf[r + 5] = x;
                    wr16(r + 1, p); wr16(r + 3, len + 1);
                    upos++; uend = upos; wr16(upos - 2, t + 1);
                    del_raw(1);
                    ucoalesce = 2;
                    break;
                }
            }
            goto_pos(p); ed_delete(1); ucoalesce = 2;
        }
        break;
    case 0x7F:                                        /* DEL */
        if (has_sel()) { group_begin(); del_sel(); group_end(); }
        else ed_delete(1);
        break;
    case 0x09: goto typed;                            /* TAB */
    default:
        if (c < 0x20) break;
    typed:
        if (has_sel()) {
            group_begin(); del_sel();
            ed_insert(&c, 1);
            group_end();
        } else {
            if (overwrite && cur < TLEN && ch(cur) != '\n') {
                group_begin(); ed_delete(1); ed_insert(&c, 1); group_end();
            } else {
                if (ucoalesce == 2) ucoalesce = 0;
                ed_insert(&c, 1);
            }
        }
        sticky = 0;
        break;
    }

    if (move) {
        if (shift || sticky) { if (sel == NONE) sel = oldcur; }
        else sel = NONE;
        ucoalesce = 0;
    }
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

int main(void)
{
    u16 top, heap;
    char arg[80];

    R.b = 0; R.c = 0x6F; bdos(&R);        /* _DOSVER */
    if (R.b < 2) {
        R.de = (u16)"MICRO requires MSX-DOS 2\r\n$"; R.c = 9; bdos(&R);
        return 0;
    }
    parse_args(arg);

    /* memory: [heap .. top-stack) -> clip | undo | text */
    heap = (u16)&heap_start;
    top = TPATOP - 1024;
    if (top < heap + CLIPSZ + UNDOSZ + 2048) {
        R.de = (u16)"Not enough memory (TPA too small)\r\n$"; R.c = 9; bdos(&R);
        return 0;
    }
    clip = (u8 *)heap;
    ubuf = clip + CLIPSZ;
    buf = ubuf + UNDOSZ;
    bsize = top - (u16)buf - 1;
    buf[bsize] = '\n';                  /* sentinel for render_line */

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
