;; low level helpers (all __sdcccall(0): args on stack, 16-bit each)
	.module asm
	.area	_CODE

;; void bdos(regs_t *r)   r: a,b,c,de,hl,ix
_bdos::
	pop	de
	pop	hl
	push	hl
	push	de
	push	ix
	push	iy
	ld	(bd_ptr), hl
	push	hl
	pop	ix
	ld	e, 7(ix)
	ld	d, 8(ix)
	push	de		; struct.ix
	xor	a
	ld	(0xFC9B), a	; clear INTFLG (ignore CTRL-STOP)
	ld	a, 0(ix)
	ld	b, 1(ix)
	ld	c, 2(ix)
	ld	e, 3(ix)
	ld	d, 4(ix)
	ld	l, 5(ix)
	ld	h, 6(ix)
	pop	ix
	call	5
	ld	ix, (bd_ptr)
	ld	0(ix), a
	ld	1(ix), b
	ld	2(ix), c
	ld	3(ix), e
	ld	4(ix), d
	ld	5(ix), l
	ld	6(ix), h
	pop	iy
	pop	ix
	ret
	.area	_DATA
bd_ptr:	.ds	2
	.area	_CODE

;; void bios_call(u16 addr)  -- CALSLT into main ROM
_bios_call::
	pop	de
	pop	hl
	push	hl
	push	de
	push	ix
	push	iy
	push	hl
	pop	ix
	ld	iy, (0xFCC0)	; IYH = EXPTBL slot of main ROM
	call	0x001C
	ei
	pop	iy
	pop	ix
	ret

;; void vdp_reg(u16 reg, u16 val)
_vdp_reg::
	ld	hl, #2
	add	hl, sp
	ld	b, (hl)		; reg
	inc	hl
	inc	hl
	ld	a, (hl)		; val
	di
	out	(0x99), a
	ld	a, b
	or	#0x80
	out	(0x99), a
	ei
	ret

;; void mem_move(u8 *dst, u8 *src, u16 n)  (overlap safe)
_mem_move::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	e, 4(ix)
	ld	d, 5(ix)
	ld	l, 6(ix)
	ld	h, 7(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
	ld	a, b
	or	c
	ret	z
	push	hl
	or	a
	sbc	hl, de		; src - dst
	pop	hl
	jr	c, mm_back	; src < dst -> copy backwards
	ldir
	ret
mm_back:
	add	hl, bc
	dec	hl
	ex	de, hl
	add	hl, bc
	dec	hl
	ex	de, hl
	lddr
	ret

;; u16 count_nl(u8 *p, u16 n)   number of 0x0A bytes
_count_nl::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	pop	ix
	ld	de, #0
	ld	a, b
	or	c
	jr	z, cn_end
	ld	a, #0x0A
cn1:
	cpir
	jr	nz, cn_end	; not found, bc==0
	inc	de
	jp	pe, cn1		; bc != 0 -> continue
cn_end:
	ex	de, hl
	ret

;; abort handler for DOS2 _DEFAB: jumps back into C
	.globl	_abort_hook
_abort_entry::
	ld	l, a
	ld	h, #0
	push	hl
	call	_abort_hook	; never returns (longjmp)
	pop	hl
	ret

;; ---------------------------------------------------------------
;; void mem_fill(u8 *dst, u16 val, u16 n)
_mem_fill::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	a, 6(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
	ld	d, a
	ld	a, b
	or	c
	ret	z
	ld	a, d
	ld	(hl), a
	dec	bc
	ld	a, b
	or	c
	ret	z
	ld	d, h
	ld	e, l
	inc	de
	ldir
	ret

;; u16 mem_diff(u8 *a, u8 *b, u16 n)   0 = equal
_mem_diff::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	e, 6(ix)
	ld	d, 7(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
md1:
	ld	a, (de)
	inc	de
	cpi
	jr	nz, md_diff
	jp	pe, md1
	ld	hl, #0
	ret
md_diff:
	ld	hl, #1
	ret

;; u16 scan_nl(u8 *p, u16 n): index of first '\n' in p[0..n), or n
_scan_nl::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	pop	ix
	ld	a, b
	or	c
	jr	z, sn_none
	push	bc
	ld	a, #0x0A
	cpir
	pop	de		; de = n
	jr	nz, sn_none2
	; found: index = n - bc - 1
	ex	de, hl
	or	a
	sbc	hl, bc
	dec	hl
	ret
sn_none2:
	ex	de, hl
	ret
sn_none:
	ld	h, b
	ld	l, c
	ret

;; u16 rscan_nl(u8 *pend, u16 n): bytes before pend up to (not incl.) a '\n', max n
_rscan_nl::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	pop	ix
	ld	a, b
	or	c
	jr	z, sn_none
	push	bc
	dec	hl
	ld	a, #0x0A
	cpdr
	pop	de
	jr	nz, sn_none2
	ex	de, hl
	or	a
	sbc	hl, bc
	dec	hl
	ret

;; u16 crlf_conv(void): convert at most 512 bytes from cv_src to cv_dst (LF -> CR LF)
;; (cv_dst must have room for 1024 bytes). Updates cv_src/cv_left. Returns bytes written.
	.globl	_cv_src, _cv_left, _cv_dst, _cv_room
_crlf_conv::
	ld	hl, (_cv_left)
	ld	de, #512
	or	a
	sbc	hl, de
	jr	nc, cc_big
	ld	de, (_cv_left)
cc_big:
	ld	b, d
	ld	c, e			; bc = count
	ld	hl, (_cv_left)
	or	a
	sbc	hl, bc
	ld	(_cv_left), hl
	ld	hl, (_cv_src)
	ld	de, (_cv_dst)
	ld	a, b
	or	c
	jr	z, cc_end
cc1:
	ld	a, (hl)
	inc	hl
	cp	#0x0A
	jr	nz, cc_put
	ld	a, #0x0D
	ld	(de), a
	inc	de
	ld	a, #0x0A
cc_put:
	ld	(de), a
	inc	de
	dec	bc
	ld	a, b
	or	c
	jr	nz, cc1
cc_end:
	ld	(_cv_src), hl
	ex	de, hl
	ld	de, (_cv_dst)
	or	a
	sbc	hl, de
	ret

;; u16 strip_cr(u8 *p, u16 n): remove CR, stop at 0x1A; returns new length.
;; sets cv_room to 1 if a CR was seen
_strip_cr::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	pop	ix
	ld	d, h
	ld	e, l			; de = dst, hl = src
	push	hl			; start
sc1:
	ld	a, b
	or	c
	jr	z, sc_end
	ld	a, (hl)
	inc	hl
	dec	bc
	cp	#0x1A
	jr	z, sc_end
	cp	#0x0D
	jr	z, sc_cr
	ld	(de), a
	inc	de
	jr	sc1
sc_cr:
	ld	a, #1
	ld	(_cv_room), a
	jr	sc1
sc_end:
	pop	hl
	ex	de, hl
	or	a
	sbc	hl, de			; new length
	ret

;; u16 mem_search(u8 *hay, u16 hlen, u8 *needle, u16 nlen): index or 0xFFFF
_mem_search::
	push	ix
	ld	ix, #0
	add	ix, sp
	;; candidates = hlen - nlen + 1
	ld	l, 6(ix)
	ld	h, 7(ix)
	ld	e, 10(ix)
	ld	d, 11(ix)
	or	a
	sbc	hl, de
	jr	c, ms_none
	inc	hl
	ld	b, h
	ld	c, l			; bc = candidates
	ld	l, 4(ix)
	ld	h, 5(ix)		; hl = hay
ms1:
	ld	a, b
	or	c
	jr	z, ms_none
	ld	e, 8(ix)
	ld	d, 9(ix)
	ld	a, (de)
	cpir				; find first char
	jr	nz, ms_none
	;; candidate at hl-1: compare rest
	push	hl
	push	bc
	ld	c, 10(ix)
	ld	b, 11(ix)
	dec	bc
ms2:
	ld	a, b
	or	c
	jr	z, ms_found
	inc	de
	ld	a, (de)
	cp	(hl)
	jr	nz, ms_no
	inc	hl
	dec	bc
	jr	ms2
ms_no:
	pop	bc
	pop	hl
	jr	ms1
ms_found:
	pop	bc
	pop	hl
	dec	hl
	ld	e, 4(ix)
	ld	d, 5(ix)
	or	a
	sbc	hl, de
	pop	ix
	ret
ms_none:
	ld	hl, #0xFFFF
	pop	ix
	ret

;; u16 nth_nl(u8 *p, u16 n, u16 *lines): skip up to *lines newlines in p[0..n).
;; Returns offset just after the last newline skipped (0 if none); *lines -= skipped.
_nth_nl::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 8(ix)
	ld	h, 9(ix)
	ld	e, (hl)
	inc	hl
	ld	d, (hl)		; de = lines
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	(nn_last), hl
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	a, d
	or	e
	jr	z, nn_done
nn1:
	ld	a, b
	or	c
	jr	z, nn_done
	ld	a, #0x0A
	cpir
	jr	nz, nn_done
	ld	(nn_last), hl
	dec	de
	ld	a, d
	or	e
	jr	nz, nn1
nn_done:
	ld	l, 8(ix)
	ld	h, 9(ix)
	ld	(hl), e
	inc	hl
	ld	(hl), d
	ld	hl, (nn_last)
	ld	e, 4(ix)
	ld	d, 5(ix)
	or	a
	sbc	hl, de
	pop	ix
	ret
nn_last:	.ds	2		; in _CODE (page 0): used while the mapper window is active

;; u16 ascii_run(const u8 *p, u16 n): number of leading bytes < 0x80
_ascii_run::
	pop	bc
	pop	hl
	pop	de
	push	de
	push	hl
	push	bc
	ld	bc, #0
ar1:
	ld	a, d
	or	e
	jr	z, ar_end
	bit	7, (hl)
	jr	nz, ar_end
	inc	hl
	inc	bc
	dec	de
	jr	ar1
ar_end:
	ld	l, c
	ld	h, b
	ret

;; character-class scanning for the syntax highlighter.
;; _cf points to a 256-byte aligned table of class flags.
	.globl	_cf
;; u16 cf_span(const u8 *p, u16 n, u16 mask): leading bytes with cf[b] & mask != 0
_cf_span::
	ld	a, #0x28		; jr z
	jr	cfs_go
;; u16 cf_cspan(const u8 *p, u16 n, u16 mask): leading bytes with cf[b] & mask == 0
_cf_cspan::
	ld	a, #0x20		; jr nz
cfs_go:
	ld	(cfs_jr), a
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	e, 4(ix)
	ld	d, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	a, 8(ix)
	ld	(cfs_and+1), a
	pop	ix
	push	de
	ld	a, (_cf+1)
	ld	h, a
cfs1:
	ld	a, b
	or	c
	jr	z, cfs_end
	ld	a, (de)
	ld	l, a
	ld	a, (hl)
cfs_and:
	and	#0
cfs_jr:
	jr	z, cfs_end
	inc	de
	dec	bc
	jr	cfs1
cfs_end:
	pop	hl
	ex	de, hl
	or	a
	sbc	hl, de			; end - start
	ret

;; u16 mem_chr(const u8 *p, u16 n, u16 c): index of first c, or n
_mem_chr::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	e, 8(ix)
	pop	ix
	ld	a, b
	or	c
	jr	z, mc_n0
	push	bc
	push	hl
	ld	a, e
	cpir
	pop	de
	jr	nz, mc_nf
	pop	bc
	dec	hl
	or	a
	sbc	hl, de
	ret
mc_nf:
	pop	hl
	ret
mc_n0:
	ld	hl, #0
	ret

;; u16 count_b(const u8 *p, u16 n, u16 c): number of bytes equal to c
_count_b::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	e, 8(ix)
	pop	ix
	ld	a, b
	or	c
	ld	a, e
	ld	de, #0
	jr	z, cb_end
cb1:
	cpir
	jr	nz, cb_end
	inc	de
	jp	pe, cb1
cb_end:
	ex	de, hl
	ret

;; u16 dec8(const u8 *s, u16 n, u8 *o, const u8 *tbl, u16 msx)
;; 8-bit text -> UTF-8. Bytes < 0x80 are copied; byte b >= 0x80 is replaced by
;; tbl[(b-0x80)*4+1 ..] (tbl[..*4] bytes). msx != 0: 01h + 40h..5Fh -> U+F700+k.
;; Returns the output length.
_dec8::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	a, 12(ix)
	or	a
	ld	a, #1
	jr	nz, d8_m
	ld	a, #0x80		; never matches a byte < 80h
d8_m:
	ld	(d8_cp+1), a
	ld	l, 4(ix)
	ld	h, 5(ix)		; hl = s
	ld	c, 6(ix)
	ld	b, 7(ix)		; bc = n
	ld	e, 8(ix)
	ld	d, 9(ix)		; de = o
	push	de
	ld	a, b
	or	c
	jr	z, d8_end
d8_1:
	ld	a, (hl)
	or	a
	jp	m, d8_hi
d8_cp:	cp	#1
	jr	z, d8_01
	ldi
	jp	pe, d8_1
	jr	d8_end
d8_01:
	inc	hl
	dec	bc
	ld	a, b
	or	c
	ld	a, #1
	jr	z, d8_st
	ld	a, (hl)
	sub	#0x40
	cp	#0x20
	ld	a, #1
	jr	nc, d8_st
	ld	a, (hl)
	inc	hl
	dec	bc
	sub	#0x40
	or	#0x80
	push	af
	ld	a, #0xEF
	ld	(de), a
	inc	de
	ld	a, #0x9C
	ld	(de), a
	inc	de
	pop	af
d8_st:
	ld	(de), a
	inc	de
	ld	a, b
	or	c
	jr	nz, d8_1
	jr	d8_end
d8_hi:
	inc	hl
	dec	bc
	push	hl
	push	bc
	and	#0x7F
	ld	l, a
	ld	h, #0
	add	hl, hl
	add	hl, hl
	ld	c, 10(ix)
	ld	b, 11(ix)
	add	hl, bc			; hl = tbl entry
	ld	b, (hl)
d8_c:
	inc	hl
	ld	a, (hl)
	ld	(de), a
	inc	de
	djnz	d8_c
	pop	bc
	pop	hl
	ld	a, b
	or	c
	jr	nz, d8_1
d8_end:
	ex	de, hl
	pop	de
	or	a
	sbc	hl, de
	pop	ix
	ret

;; u16 scan8(const u8 *p, u16 n, u16 *hist): statistics of raw text.
;; hist[b-80h]++ for each byte b >= 80h; checks UTF-8 validity across calls
;; (state in _s8_pend/_s8_bad: clear both before the first call).
;; Returns the number of bytes >= 80h.
	.globl	_s8_pend, _s8_bad
_scan8::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	de, #0
	ld	(s8_cnt), de
	ld	a, (_s8_pend)
	ld	e, a			; e = continuation bytes expected
	ld	a, b
	or	c
	jp	z, s8_end
s8_1:
	ld	a, (hl)
	inc	hl
	or	a
	jp	m, s8_hi
	dec	bc
	inc	e
	dec	e
	jr	nz, s8_badc		; ASCII while a sequence is open
s8_nx:
	ld	a, b
	or	c
	jr	nz, s8_1
	jr	s8_end
s8_badc:
	ld	e, #0
	ld	a, #1
	ld	(_s8_bad), a
	jr	s8_nx
s8_hi:
	dec	bc
	push	hl
	push	bc
	ld	d, a
	ld	hl, (s8_cnt)
	inc	hl
	ld	(s8_cnt), hl
	and	#0x7F
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	c, 8(ix)
	ld	b, 9(ix)
	add	hl, bc
	inc	(hl)
	jr	nz, s8_h1
	inc	hl
	inc	(hl)
s8_h1:
	pop	bc
	pop	hl
	ld	a, d
	cp	#0xC0
	jr	nc, s8_lead
	;; continuation byte
	inc	e
	dec	e
	jr	z, s8_bad1
	dec	e
	jr	s8_nx
s8_lead:
	inc	e
	dec	e
	jr	nz, s8_bad2		; lead while a sequence is open
s8_l2:
	cp	#0xC2
	jr	c, s8_bad1
	ld	e, #1
	cp	#0xE0
	jr	c, s8_nx
	inc	e
	cp	#0xF0
	jr	c, s8_nx
	inc	e
	cp	#0xF5
	jr	c, s8_nx
s8_bad1:
	ld	e, #0
s8_bad2:
	ld	d, a
	ld	a, #1
	ld	(_s8_bad), a
	ld	a, d
	ld	e, #0
	cp	#0xC0
	jr	nc, s8_l2b
	jr	s8_nx
s8_l2b:
	cp	#0xC2
	jr	c, s8_nx
	ld	e, #1
	cp	#0xE0
	jr	c, s8_nx
	inc	e
	cp	#0xF0
	jr	c, s8_nx
	inc	e
	cp	#0xF5
	jr	c, s8_nx
	ld	e, #0
	jr	s8_nx
s8_end:
	ld	a, e
	ld	(_s8_pend), a
	ld	hl, (s8_cnt)
	pop	ix
	ret
s8_cnt:	.dw	0
_s8_pend:	.db	0
_s8_bad:	.db	0

;; u16 enc8(const u8 *s, u16 n, u8 *o, const u8 *tbl, u16 crlf)
;; UTF-8 -> 8-bit for the simple cases: ASCII (LF -> CR LF if crlf) and
;; U+0080..U+00FF (C2/C3 xx) when tbl[cp-80h] != 0. Stops at anything else.
;; Returns the bytes consumed; the output length is left in _e8_out.
	.globl	_e8_out
_enc8::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	a, 12(ix)
	or	a
	ld	a, #0x0A
	jr	nz, e8_m
	ld	a, #0x80		; never matches
e8_m:
	ld	(e8_cp+1), a
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	c, 6(ix)
	ld	b, 7(ix)
	ld	e, 8(ix)
	ld	d, 9(ix)
	ld	a, b
	or	c
	jr	z, e8_end
e8_1:
	ld	a, (hl)
	or	a
	jp	m, e8_hi
e8_cp:	cp	#0x0A
	jr	z, e8_lf
e8_ld:
	ldi
	jp	pe, e8_1
	jr	e8_end
e8_lf:
	ld	a, #0x0D
	ld	(de), a
	inc	de
	jr	e8_ld
e8_hi:
	cp	#0xC4
	jr	nc, e8_end		; not U+0080..U+00FF
	cp	#0xC2
	jr	c, e8_end
	ld	a, b
	or	a
	jr	nz, e8_2
	ld	a, c
	cp	#2
	jr	c, e8_end		; incomplete
e8_2:
	push	hl
	push	de
	ld	a, (hl)
	inc	hl
	rrca
	rrca
	and	#0xC0
	ld	d, a			; high bits of cp & 0xC0
	ld	a, (hl)
	and	#0xC0
	cp	#0x80
	jr	nz, e8_no		; not a continuation
	ld	a, (hl)
	and	#0x3F
	or	d			; a = cp (80h..FFh)
	and	#0x7F
	ld	e, a
	ld	d, #0
	ld	l, 10(ix)
	ld	h, 11(ix)
	add	hl, de
	ld	a, (hl)
	or	a
	jr	z, e8_no
	pop	de
	pop	hl
	ld	(de), a
	inc	de
	inc	hl
	inc	hl
	dec	bc
	dec	bc
	ld	a, b
	or	c
	jr	nz, e8_1
	jr	e8_end
e8_no:
	pop	de
	pop	hl
e8_end:
	ld	(_e8_out), de
	ld	a, 6(ix)
	sub	c
	ld	l, a
	ld	a, 7(ix)
	sbc	a, b
	ld	h, a			; consumed = n - left
	ld	e, 8(ix)
	ld	d, 9(ix)
	push	hl
	ld	hl, (_e8_out)
	or	a
	sbc	hl, de
	ld	(_e8_out), hl		; output length
	pop	hl
	pop	ix
	ret
_e8_out:	.dw	0
