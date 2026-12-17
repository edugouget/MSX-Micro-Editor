;; vm.s - memory mapper support for MICRO (MSX-DOS 2 mapper support routines).
;; This module (and vmc.c, asm.s, vdp7.s) must be linked first so that it lies
;; in page 0: while a "window" is open, pages 1 and 2 (0x4000-0xBFFF) hold
;; segments of a store and only page 0 and page 3 are usable.
;;
;; A store is a list of consecutive entries of vm_seg (its base index); store
;; address a lives in segment vm_seg[base + a/16384]. Each store has one extra
;; segment at its end so that a window always gives 16 KB of contiguous bytes.
	.module	vm
	.area	_CODE

	.globl	_vm_seg, _vm_bb, _vm_nd, _lb, _chc, _iob, _vm_st

HOKVLD	= 0xFB20
EXTBIO	= 0xFFCA

;; u16 vm_init(u16 nseg): allocate nseg user segments of the primary mapper.
;; returns (total segments << 8) | err   err: 0 ok, 1 no mapper support, 2 alloc failed
_vm_init::
	push	ix
	push	iy
	ld	hl, #6
	add	hl, sp
	ld	a, (hl)
	ld	(vi_n), a
	ld	a, (HOKVLD)
	and	#1
	jr	z, vi_none
	xor	a
	ld	de, #0x0402
	call	EXTBIO
	or	a
	jr	z, vi_none
	ld	(vi_tot), a
	ld	(vm_jt), hl
	;; patch the jumps: ALL_SEG +0, PUT_P1 +1Eh, GET_P1 +21h, PUT_P2 +24h, GET_P2 +27h
	ld	(vm_all+1), hl
	ld	de, #0x1E
	add	hl, de
	ld	(vm_put1+1), hl
	inc	hl
	inc	hl
	inc	hl
	ld	(vm_get1+1), hl
	inc	hl
	inc	hl
	inc	hl
	ld	(vm_put2+1), hl
	inc	hl
	inc	hl
	inc	hl
	ld	(vm_get2+1), hl
	call	vm_get1
	ld	(vm_p1), a
	call	vm_get2
	ld	(vm_p2), a
	ld	hl, #_vm_seg
vi_loop:
	ld	a, (vi_n)
	or	a
	jr	z, vi_ok
	dec	a
	ld	(vi_n), a
	push	hl
	xor	a			; user segment
	ld	b, a			; primary mapper
	call	vm_all
	pop	hl
	jr	c, vi_fail
	ld	(hl), a
	inc	hl
	jr	vi_loop
vi_ok:
	ld	a, (vi_tot)
	ld	h, a
	ld	l, #0
	jr	vi_ret
vi_fail:
	ld	a, (vi_tot)
	ld	h, a
	ld	l, #2
	jr	vi_ret
vi_none:
	ld	hl, #1
vi_ret:
	pop	iy
	pop	ix
	ret

vm_all:	jp	0
vm_put1:	jp	0
vm_get1:	jp	0
vm_put2:	jp	0
vm_get2:	jp	0

;; u8 *vm_map(u16 st, u16 a): open a window on store st at address a.
;; returns a pointer into 0x4000..0x7FFF; at least 16 KB from it are valid.
_vm_map::
	ld	hl, #2
	add	hl, sp
	ld	c, (hl)
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	a, d
	rlca
	rlca
	and	#3
	add	a, c
	ld	c, a
	ld	b, #0
	ld	hl, #_vm_seg
	add	hl, bc
	ld	a, (hl)
	call	vm_put1
	inc	hl
	ld	a, (hl)
	call	vm_put2
	ld	a, d
	and	#0x3F
	or	#0x40
	ld	h, a
	ld	l, e
	ret

;; void vm_unmap(void): give pages 1 and 2 back to the program
_vm_unmap::
	ld	a, (vm_p1)
	call	vm_put1
	ld	a, (vm_p2)
	jp	vm_put2

;; void vm_poke(u16 st, u16 a, u16 v)
_vm_poke::
	ld	hl, #6
	add	hl, sp
	ld	a, (hl)
	ld	(vp_v+1), a
	call	vp_addr
	ld	a, (hl)
	call	vm_put1
	ld	a, d
	and	#0x3F
	or	#0x40
	ld	h, a
	ld	l, e
vp_v:	ld	(hl), #0
	ld	a, (vm_p1)
	jp	vm_put1
;; (st, a) on the stack above two return addresses -> HL = &vm_seg[st + a/16K], DE = a
vp_addr:
	ld	hl, #4
	add	hl, sp
	ld	c, (hl)
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	a, d
	rlca
	rlca
	and	#3
	add	a, c
	ld	c, a
	ld	b, #0
	ld	hl, #_vm_seg
	add	hl, bc
	ret

;; ---- screen shadow: a segment (vm_seg[SCRSEG]) mapped in page 1 at 4000h
SCRSEG	= 13
	.globl	scr_on, scr_off, _mem_move
scr_on:
	push	af
	ld	a, (_vm_seg + SCRSEG)
	call	vm_put1
	pop	af
	ret
scr_off:
	push	af
	ld	a, (vm_p1)
	call	vm_put1
	pop	af
	ret
;; args (u16 a, u16 b, u16 c) -> DE = a, BC = b, HL = c
sc_args:
	ld	hl, #4
	add	hl, sp
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	inc	hl
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	ret
;; void scr_rd(u8 *dst, u16 off, u16 n)   (dst not in page 1)
_scr_rd::
	call	sc_args
	ld	a, h
	or	l
	ret	z
	push	hl
	ld	hl, #0x4000
	add	hl, bc
	pop	bc
	call	scr_on
	ldir
	jp	scr_off
;; void scr_wr(u16 off, const u8 *src, u16 n)   (src not in page 1)
_scr_wr::
	call	sc_args
	ld	a, h
	or	l
	ret	z
	push	hl
	ld	hl, #0x4000
	add	hl, de
	ex	de, hl
	ld	h, b
	ld	l, c
	pop	bc
	call	scr_on
	ldir
	jp	scr_off
;; void scr_move(u16 doff, u16 soff, u16 n)
_scr_move::
	call	sc_args
	push	hl
	ld	hl, #0x4000
	add	hl, bc
	push	hl
	ld	hl, #0x4000
	add	hl, de
	push	hl
	call	scr_on
	call	_mem_move
	pop	hl
	pop	hl
	pop	hl
	jp	scr_off
;; void scr_fill(u16 v, u16 pairs): fill with (v & 255, v >> 8) pairs
_scr_fill::
	call	sc_args
	ld	hl, #0x4000
	call	scr_on
sf1:
	ld	a, b
	or	c
	jp	z, scr_off
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	dec	bc
	jr	sf1
;; u16 scr_peek2(u16 off)
_scr_peek2::
	pop	bc
	pop	hl
	push	hl
	push	bc
	ld	a, h
	or	#0x40
	ld	h, a
	call	scr_on
	ld	a, (hl)
	inc	hl
	ld	h, (hl)
	ld	l, a
	jp	scr_off
;; void scr_poke(u16 off, u16 v)
_scr_poke::
	call	sc_args
	ld	a, d
	or	#0x40
	ld	d, a
	call	scr_on
	ld	a, c
	ld	(de), a
	jp	scr_off

;; u8 vm_peek(u16 st, u16 a)
_vm_peek::
	ld	hl, #2
	add	hl, sp
	ld	c, (hl)
	inc	hl
	inc	hl
	ld	e, (hl)
	inc	hl
	ld	d, (hl)
	ld	a, d
	rlca
	rlca
	and	#3
	add	a, c
	ld	c, a
	ld	b, #0
	ld	hl, #_vm_seg
	add	hl, bc
	ld	a, (hl)
	call	vm_put1
	ld	a, d
	and	#0x3F
	or	#0x40
	ld	h, a
	ld	l, e
	ld	l, (hl)
	ld	a, (vm_p1)
	jp	vm_put1			; preserves HL

vi_n:	.db	0
vi_tot:	.db	0
vm_jt:	.dw	0
vm_p1:	.db	0
vm_p2:	.db	0
_vm_seg:	.ds	16
_vm_st:	.db	0		; store used by the vmc.c scanners

;; buffers that must stay usable while a window is open (page 0)
_vm_bb:	.ds	512		; bounce buffer
_vm_nd:	.ds	256		; search needle
_lb:	.ds	320		; current line (LMAX)
_chc:	.ds	64		; byte cache of ch()
_iob:	.ds	1024		; file I/O
