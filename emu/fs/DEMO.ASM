; Demo Z80 assembler
	org	0100h
start:	ld	hl,msg		; texto
	ld	c,9
	ld	de,msg
	call	5
	ld	a,(ix+2)
	ex	af,af'
	jr	nz,start
	ret
msg:	db	"Ola MSX!$"
	defw	$1234, 0FFh, %1010
