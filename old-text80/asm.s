;; low level helpers (all __sdcccall(0): args on stack, 16-bit each)
	.module asm
	.area	_CODE

;; void bdos(regs_t *r)   r: a,b,c,de,hl
_bdos::
	pop	de		; ret
	pop	hl		; ptr
	push	hl
	push	de
	push	ix
	push	iy
	push	hl
	push	hl
	pop	ix
	xor	a
	ld	(0xFC9B), a	; clear INTFLG (ignore CTRL-STOP)
	ld	a, 0(ix)
	ld	b, 1(ix)
	ld	c, 2(ix)
	ld	e, 3(ix)
	ld	d, 4(ix)
	ld	l, 5(ix)
	ld	h, 6(ix)
	call	5
	pop	ix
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

;; internal: set VRAM write address HL (< 0x4000)
setwr:
	di
	ld	a, l
	out	(0x99), a
	ld	a, h
	and	#0x3F
	or	#0x40
	out	(0x99), a
	ei
	ret

;; void vram_write(u16 addr, u8 *src, u16 n)
_vram_write::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	call	setwr
	ld	l, 6(ix)
	ld	h, 7(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
vw1:
	ld	a, b
	or	c
	ret	z
	ld	a, (hl)
	out	(0x98), a
	inc	hl
	dec	bc
	jr	vw1

;; void vram_fill(u16 addr, u16 val, u16 n)
_vram_fill::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	call	setwr
	ld	e, 6(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
vf1:
	ld	a, b
	or	c
	ret	z
	ld	a, e
	out	(0x98), a
	dec	bc
	jr	vf1

;; void vram_read(u16 addr, u8 *dst, u16 n)
_vram_read::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	di
	ld	a, l
	out	(0x99), a
	ld	a, h
	and	#0x3F
	out	(0x99), a
	ei
	ld	l, 6(ix)
	ld	h, 7(ix)
	ld	c, 8(ix)
	ld	b, 9(ix)
	pop	ix
vr1:
	ld	a, b
	or	c
	ret	z
	in	a, (0x98)
	ld	(hl), a
	inc	hl
	dec	bc
	jr	vr1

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

;; u8 *back_lines(u8 *p, u16 n, u8 *start)
;; start of the line n lines above the line that contains position p
;; (memory between start and p must be contiguous)
_back_lines::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	e, 6(ix)
	ld	d, 7(ix)
	inc	de		; newlines to find = n+1
	push	hl
	ld	c, 8(ix)
	ld	b, 9(ix)	; bc = start
	or	a
	sbc	hl, bc		; hl = p - start
	ld	b, h
	ld	c, l		; bc = count
	pop	hl
	pop	ix
	ld	a, b
	or	c
	jr	z, bl_start
	dec	hl
bl1:
	ld	a, #0x0A
	cpdr
	jr	nz, bl_start	; not found
	dec	de
	ld	a, d
	or	e
	jr	z, bl_found
	ld	a, b
	or	c
	jr	z, bl_start
	jr	bl1
bl_found:
	inc	hl
	inc	hl
	ret
bl_start:
	ld	hl, #6
	add	hl, sp
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ret

;; void render_line(void)   -- see globals in micro.c
;; Text must be terminated by a '\n' sentinel at rl_end, and the gap start
;; (rl_gs) must hold a '\n' sentinel when the gap is not empty.
	.globl	_rl_q, _rl_gs, _rl_ge, _rl_end, _rl_out, _rl_w, _rl_tab, _rl_eof, _rl_skip
_render_line::
	ld	hl, (_rl_q)
	ld	de, (_rl_out)
	xor	a
	ld	(_rl_eof), a
	ld	a, (_rl_w)
	ld	b, a
	ld	a, (_rl_skip)
	ld	c, a
	ld	a, (_rl_skip+1)
	or	c
	jr	nz, rl_slow
	ld	a, b
	or	a
	jr	z, rl_scan
rl_fast:
	ld	a, (hl)
	inc	hl
	cp	#0x0A
	jr	z, rl_fnl
	cp	#0x09
	jr	z, rl_ftab
	ld	(de), a
	inc	de
	djnz	rl_fast
	jr	rl_scan
rl_fnl:
	call	rl_chknl
	jr	nz, rl_fast
	ret
rl_ftab:
	push	hl
	ld	a, (_rl_w)
	sub	b			; a = column
	ld	hl, #_rl_tab
rl_ft1:
	cp	(hl)
	jr	c, rl_ft2
	sub	(hl)
	jr	rl_ft1
rl_ft2:
	ld	c, a
	ld	a, (hl)
	sub	c
	ld	c, a			; spaces to emit (>= 1)
	pop	hl
	ld	a, #0x20
rl_ft3:
	ld	(de), a
	inc	de
	dec	c
	jr	z, rl_ft4
	djnz	rl_ft3
	jr	rl_scan
rl_ft4:
	djnz	rl_fast
rl_scan:				; output full: skip to end of line
	ld	a, #0x0A
	ld	bc, #0
	cpir
	call	rl_chknl
	jr	nz, rl_scan
	ret
;; slow path (horizontal scroll active)
rl_slow:
	ld	c, #0
rl_sl:
	ld	a, (hl)
	inc	hl
	cp	#0x0A
	jr	z, rl_snl
	cp	#0x09
	jr	z, rl_stab
	call	rl_emit
	jr	rl_sl
rl_snl:
	call	rl_chknl
	jr	nz, rl_sl
	ret
rl_stab:
	ld	a, #0x20
	call	rl_emit
rl_st2:
	ld	a, c
	or	a
	jr	z, rl_sl
	ld	a, #0x20
	call	rl_emit
	jr	rl_st2
;; HL = one past a '\n'. Gap sentinel: jump over gap, return NZ.
;; Else store q (after newline, or at end with eof=1) and return Z.
rl_chknl:
	dec	hl
	ld	a, (_rl_gs)
	cp	l
	jr	nz, rl_c1
	ld	a, (_rl_gs+1)
	cp	h
	jr	nz, rl_c1
	ld	hl, (_rl_ge)
	ld	a, #1
	or	a
	ret
rl_c1:
	ld	a, (_rl_end)
	cp	l
	jr	nz, rl_c2
	ld	a, (_rl_end+1)
	cp	h
	jr	nz, rl_c2
	ld	a, #1
	ld	(_rl_eof), a
	ld	(_rl_q), hl
	xor	a
	ret
rl_c2:
	inc	hl
	ld	(_rl_q), hl
	xor	a
	ret
;; emit char in A (slow path): C = column mod tab, B = width left
rl_emit:
	push	af
	inc	c
	ld	a, (_rl_tab)
	cp	c
	jr	nz, re1
	ld	c, #0
re1:
	ld	a, (_rl_skip)
	or	a
	jr	nz, re_skip
	ld	a, (_rl_skip+1)
	or	a
	jr	nz, re_skip
	ld	a, b
	or	a
	jr	z, re_ret
	pop	af
	ld	(de), a
	inc	de
	dec	b
	ret
re_ret:
	pop	af
	ret
re_skip:
	pop	af
	push	hl
	ld	hl, (_rl_skip)
	dec	hl
	ld	(_rl_skip), hl
	pop	hl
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
	.area	_DATA
nn_last:	.ds	2
	.area	_CODE
