;; V9938 GRAPHIC 6 (SCREEN 7, 512x212x16) helpers for MICRO
;; All C-callable routines use __sdcccall(0) (arguments on the stack, 16-bit each).
	.module	vdp7
	.globl	_set_y, _set_bgc, _set_ex, _set_ey

	.area	_DATA
cb_sx:	.ds	2		; 15-byte command block for R#32..R#46
cb_sy:	.ds	2
cb_dx:	.ds	2
cb_dy:	.ds	2
cb_nx:	.ds	2
cb_ny:	.ds	2
cb_clr:	.ds	1
cb_arg:	.ds	1
cb_cmd:	.ds	1
cc_s:	.ds	1
cc_i:	.ds	1

	.area	_CODE

;; set VRAM write address: HL = A15..A0, A = A16
vsetw:
	ld	b, a
	ld	a, h
	rlca
	rlca
	and	#3
	ld	c, a
	ld	a, b
	add	a, a
	add	a, a
	or	c
	di
	out	(0x99), a
	ld	a, #0x8E
	out	(0x99), a
	ld	a, l
	out	(0x99), a
	ld	a, h
	and	#0x3F
	or	#0x40
	out	(0x99), a
	ei
	ret

;; set VRAM read address: HL = A15..A0, A = A16
vsetr:
	ld	b, a
	ld	a, h
	rlca
	rlca
	and	#3
	ld	c, a
	ld	a, b
	add	a, a
	add	a, a
	or	c
	di
	out	(0x99), a
	ld	a, #0x8E
	out	(0x99), a
	ld	a, l
	out	(0x99), a
	ld	a, h
	and	#0x3F
	out	(0x99), a
	ei
	ret

;; void vwrite(u16 lo, u16 hi, const u8 *src, u16 n)
_vwrite::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	a, 6(ix)
	call	vsetw
	ld	l, 8(ix)
	ld	h, 9(ix)
	ld	c, 10(ix)
	ld	b, 11(ix)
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

;; void vread(u16 lo, u16 hi, u8 *dst, u16 n)
_vread::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	a, 6(ix)
	call	vsetr
	ld	l, 8(ix)
	ld	h, 9(ix)
	ld	c, 10(ix)
	ld	b, 11(ix)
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

;; void set_palette(const u8 *p32)
_set_palette::
	pop	de
	pop	hl
	push	hl
	push	de
	di
	xor	a
	out	(0x99), a
	ld	a, #0x90
	out	(0x99), a
	ei
	ld	bc, #0x209A
sp1:
	outi
	jr	nz, sp1
	ret

;; u16 rdslt_rom(u16 addr): read a byte of the main ROM via RDSLT
_rdslt_rom::
	pop	de
	pop	hl
	push	hl
	push	de
	push	ix
	push	iy
	ld	a, (0xFCC1)
	call	0x000C
	ei
	pop	iy
	pop	ix
	ld	l, a
	ld	h, #0
	ret

;; void vdp_wait(void): wait until the command engine is idle (S#2 bit 0)
_vdp_wait::
vwt:
	di
	ld	a, #2
	out	(0x99), a
	ld	a, #0x8F
	out	(0x99), a
	in	a, (0x99)
	ld	b, a
	xor	a
	out	(0x99), a
	ld	a, #0x8F
	out	(0x99), a
	ei
	bit	0, b
	jr	nz, vwt
	ret

;; write 15 bytes at HL into R#32..R#46 (starts the command)
cmd_out:
	di
	ld	a, #32
	out	(0x99), a
	ld	a, #0x91		; R#17 = 32, auto increment
	out	(0x99), a
	ei
	ld	bc, #0x0F9B
co1:
	outi
	jr	nz, co1
	ret

;; void vdp_cmd(const u8 *r15)
_vdp_cmd::
	pop	de
	pop	hl
	push	hl
	push	de
	push	hl
	call	_vdp_wait
	pop	hl
	jr	cmd_out

;; constant part of the per-character HMMM
cb_const:
	ld	a, #6
	ld	(cb_nx), a
	ld	a, #8
	ld	(cb_ny), a
	xor	a
	ld	(cb_nx+1), a
	ld	(cb_ny+1), a
	ld	(cb_clr), a
	ld	(cb_arg), a
	ld	a, #0xD0		; HMMM
	ld	(cb_cmd), a
	ret

;; copy glyph A in set E to (cb_dx, cb_dy)
;; glyph g is at x = (g % 85) * 6, y = set_y[set] + (g / 85) * 8  (255 -> '?')
;; set bit 6: extra glyph g (0x0A..) at x = set_ex[set] + (g - 0x0A) * 6, y = set_ey[set]
cell_cmd:
	bit	6, e
	jr	nz, cc_ext
	cp	#255
	jr	nz, cc_ok
	ld	a, #0x3F
cc_ok:
	ld	d, #0			; band y
	cp	#85
	jr	c, cc_b
	sub	#85
	ld	d, #8
	cp	#85
	jr	c, cc_b
	sub	#85
	ld	d, #16
cc_b:
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	c, l
	ld	b, h
	add	hl, hl
	add	hl, bc			; *6
	ld	(cb_sx), hl
	ld	l, e
	ld	h, #0
	add	hl, hl
	ld	bc, #_set_y
	add	hl, bc
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	add	a, d
	ld	l, a
	jr	nc, cc_nc
	inc	h
cc_nc:
	ld	(cb_sy), hl
cc_go:
	call	_vdp_wait
	ld	hl, #cb_sx
	jp	cmd_out
cc_ext:
	sub	#0x0A
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	c, l
	ld	b, h
	add	hl, hl
	add	hl, bc			; *6
	ld	a, e
	and	#0x0F
	add	a, a
	ld	e, a
	ld	d, #0
	push	hl
	ld	hl, #_set_ex
	add	hl, de
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	pop	hl
	add	hl, bc
	ld	(cb_sx), hl
	ld	hl, #_set_ey
	add	hl, de
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ld	(cb_sy), hl
	jr	cc_go

;; void draw_cell(u16 x, u16 y, u16 g, u16 s)
_draw_cell::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	a, 4(ix)
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, de			; x*6
	ld	(cb_dx), hl
	ld	l, 6(ix)
	ld	h, #0
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	(cb_dy), hl
	ld	a, 8(ix)
	ld	e, 10(ix)
	pop	ix
	push	af
	push	de
	call	cb_const
	pop	de
	pop	af
	jp	cell_cmd

;; void draw_row(u16 y, u8 *newcells, u16 oldoff)
;; cells are (glyph, set) pairs, 85 per row; changed cells are drawn and copied
;; to the screen shadow at offset oldoff (in the shadow segment, see vm.s)
	.globl	scr_on, scr_off
_draw_row::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, #0
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	(cb_dy), hl
	ld	l, 6(ix)
	ld	h, 7(ix)
	ld	e, 8(ix)
	ld	a, 9(ix)
	or	#0x40
	ld	d, a
	pop	ix
	call	cb_const
	call	scr_on
	ld	b, #85
dr1:
	ld	a, (de)
	cp	(hl)
	jr	nz, dr_diff
	inc	hl
	inc	de
	ld	a, (de)
	cp	(hl)
	jr	nz, dr_diff2
	inc	hl
	inc	de
	djnz	dr1
	jp	scr_off
dr_diff2:
	dec	hl
	dec	de
dr_diff:
	ld	a, (hl)
	ld	(de), a
	ld	c, a			; glyph
	inc	hl
	inc	de
	ld	a, (hl)
	ld	(de), a
	ld	(cc_s), a		; set
	inc	hl
	inc	de
	ld	a, c
	cp	#0x20
	jr	z, dr_blank
	push	hl
	push	de
	push	bc
	ld	a, #85
	sub	b
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, de
	ld	(cb_dx), hl
	ld	a, (cc_s)
	ld	e, a
	ld	a, c
	call	cell_cmd
	pop	bc
	pop	de
	pop	hl
	djnz	dr1
	jp	scr_off

;; a changed blank cell: extend over the following blank cells of the same
;; set and clear them all with one HMMV
dr_blank:
	ld	a, #85
	sub	b
	ld	(cc_i), a
	ld	c, #1
dr_run:
	ld	a, b
	cp	#1
	jr	z, dr_rend
	ld	a, (hl)
	cp	#0x20
	jr	nz, dr_rend
	inc	hl
	ld	a, (cc_s)
	cp	(hl)
	dec	hl
	jr	nz, dr_rend
	ld	a, (hl)
	ld	(de), a
	inc	hl
	inc	de
	ld	a, (hl)
	ld	(de), a
	inc	hl
	inc	de
	inc	c
	dec	b
	jr	dr_run
dr_rend:
	push	hl
	push	de
	push	bc
	ld	a, (cc_i)
	ld	l, a
	ld	h, #0
	add	hl, hl
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, de
	ld	(cb_dx), hl
	ld	l, c
	ld	h, #0
	add	hl, hl
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, de
	ld	(cb_nx), hl
	ld	a, (cc_s)
	ld	l, a
	ld	h, #0
	ld	de, #_set_bgc
	add	hl, de
	ld	a, (hl)
	ld	(cb_clr), a
	ld	a, #0xC0		; HMMV
	ld	(cb_cmd), a
	call	_vdp_wait
	ld	hl, #cb_sx
	call	cmd_out
	call	cb_const
	pop	bc
	pop	de
	pop	hl
	dec	b
	jp	nz, dr1
	jp	scr_off

;; void fill_cells(u8 *p, u16 g, u16 s, u16 n)
_fill_cells::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	e, 6(ix)
	ld	d, 8(ix)
	ld	c, 10(ix)
	ld	b, 11(ix)
	pop	ix
fc1:
	ld	a, b
	or	c
	ret	z
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	dec	bc
	jr	fc1

;; void font_line(u16 lo, u16 hi, const u8 *fp, const u8 *tbl, u16 n)
;; one pixel line of n glyphs (fp steps 8 bytes per glyph), tbl = 64 x 3 bytes
_font_line::
	push	ix
	ld	ix, #0
	add	ix, sp
	ld	l, 4(ix)
	ld	h, 5(ix)
	ld	a, 6(ix)
	call	vsetw
	ld	l, 8(ix)
	ld	h, 9(ix)
	ld	e, 10(ix)
	ld	d, 11(ix)
	ld	b, 12(ix)
	pop	ix
fl1:
	push	bc
	ld	a, (hl)
	push	hl
	rrca
	rrca
	and	#0x3F
	ld	l, a
	ld	h, #0
	ld	c, l
	ld	b, h
	add	hl, hl
	add	hl, bc
	add	hl, de
	ld	a, (hl)
	out	(0x98), a
	inc	hl
	ld	a, (hl)
	out	(0x98), a
	inc	hl
	ld	a, (hl)
	out	(0x98), a
	pop	hl
	ld	bc, #8
	add	hl, bc
	pop	bc
	djnz	fl1
	ret

;; u16 layout(const u8 *g, const u8 *c, u16 n, u8 *out, u16 left, u16 max, u16 tab)
;; Lays out n glyphs g[] with classes c[] as (glyph,class) cells into out,
;; skipping the first 'left' columns and writing at most 'max' cells.
;; TAB expands to spaces; other glyphs < 0x20 get class 6 (special) unless
;; their class has bit 7 set (literal MSX graphic glyph).
;; Returns the number of cells written, or 0xFFFF if the line ends left of
;; the visible area.
	.area	_DATA
lay_out:	.ds	2
lay_left:	.ds	2
lay_max:	.ds	1
	.area	_CODE
_layout::
	push	ix
	push	iy
	ld	ix, #0
	add	ix, sp
	ld	e, 10(ix)
	ld	d, 11(ix)		; de = n
	ld	l, 12(ix)
	ld	h, 13(ix)
	ld	(lay_out), hl
	ld	l, 14(ix)
	ld	h, 15(ix)
	ld	(lay_left), hl
	ld	a, 16(ix)
	ld	(lay_max), a
	ld	b, a			; b = cells left
	ld	a, 18(ix)
	ld	(ly_t1+1), a
	ld	(ly_t2+1), a
	ld	(ly_t3+1), a
	ld	(ly_t4+1), a
	ld	l, 8(ix)
	ld	h, 9(ix)
	push	hl
	pop	iy			; iy = classes
	ld	l, 6(ix)
	ld	h, 7(ix)
	push	hl
	pop	ix			; ix = glyphs
	ld	c, #0			; column mod tab
	ld	hl, (lay_left)		; columns still to skip
ly_p1:
	ld	a, h
	or	l
	jr	z, ly_p2go
	ld	a, d
	or	e
	jr	z, ly_none
	dec	de
	ld	a, 0(ix)
	inc	ix
	inc	iy
	cp	#9
	jr	z, ly_p1tab
	dec	hl
	inc	c
	ld	a, c
ly_t1:	cp	#0
	jr	nz, ly_p1
	ld	c, #0
	jr	ly_p1
ly_p1tab:
	ld	a, c
	neg
ly_t2:	add	a, #0			; a = tab width
	ld	c, #0
	push	de
	ld	e, a
	ld	d, #0
	or	a
	sbc	hl, de
	pop	de
	jr	z, ly_p2go
	jr	nc, ly_p1
	ld	a, l
	neg				; a = visible part of the tab
	push	de
	ld	e, -1(iy)
	ld	hl, (lay_out)
ly_p1t:
	ld	(hl), #0x20
	inc	hl
	ld	(hl), e
	inc	hl
	dec	b
	jr	z, ly_fullp
	dec	a
	jr	nz, ly_p1t
	pop	de
	jr	ly_p2l
ly_fullp:
	pop	de
	jr	ly_full
ly_none:
	ld	hl, #0xFFFF
	jr	ly_ret
ly_p2go:
	ld	hl, (lay_out)
	ld	a, b
	or	a
	jr	z, ly_full
ly_p2l:
	ld	a, d
	or	e
	jr	z, ly_full
	dec	de
	ld	a, 0(ix)
	inc	ix
	cp	#0x20
	jr	c, ly_ctl
ly_put:
	ld	(hl), a
	inc	hl
	ld	a, 0(iy)
	and	#0x7F
	ld	(hl), a
	inc	hl
	inc	iy
ly_adv:
	inc	c
	ld	a, c
ly_t3:	cp	#0
	jr	nz, ly_n
	ld	c, #0
ly_n:
	djnz	ly_p2l
	jr	ly_full
ly_ctl:
	bit	7, 0(iy)
	jr	nz, ly_put
	bit	6, 0(iy)
	jr	nz, ly_put
	cp	#9
	jr	z, ly_tab
	ld	(hl), a
	inc	hl
	ld	(hl), #6
	inc	hl
	inc	iy
	jr	ly_adv
ly_tab:
	ld	a, c
	neg
ly_t4:	add	a, #0
	ld	c, #0
	push	de
	ld	e, 0(iy)
	inc	iy
	ld	d, a
ly_tl:
	ld	(hl), #0x20
	inc	hl
	ld	(hl), e
	inc	hl
	dec	b
	jr	z, ly_fullp
	dec	d
	jr	nz, ly_tl
	pop	de
	jr	ly_p2l
ly_full:
	ld	a, (lay_max)
	sub	b
	ld	l, a
	ld	h, #0
ly_ret:
	pop	iy
	pop	ix
	ret
