;; crt0 for MSX-DOS .COM programs (loaded at 0x0100)
	.module crt0
	.globl	_main
	.globl	_heap_start
	.globl	l__INITIALIZER
	.globl	s__INITIALIZER
	.globl	s__INITIALIZED
	.globl	s__DATA
	.globl	l__DATA

	.area	_HEADER (ABS)
	.org	0x0100
init:
	;; zero uninitialized data
	ld	hl, #s__DATA
	ld	bc, #l__DATA
	ld	a, b
	or	a, c
	jr	z, 2$
	ld	(hl), #0
	dec	bc
	ld	a, b
	or	a, c
	jr	z, 2$
	ld	d, h
	ld	e, l
	inc	de
	ldir
2$:
	;; copy initialized data
	ld	bc, #l__INITIALIZER
	ld	a, b
	or	a, c
	jr	z, 1$
	ld	de, #s__INITIALIZED
	ld	hl, #s__INITIALIZER
	ldir
1$:
	call	_main
	ld	b, #0
	ld	c, #0x62		; _TERM
	jp	5

	.area	_HOME
	.area	_CODE
	.area	_INITIALIZER
	.area	_GSINIT
	.area	_GSFINAL
	.area	_DATA
	.area	_INITIALIZED
	.area	_BSEG
	.area	_BSS
	.area	_HEAP
_heap_start::
	.ds	1
