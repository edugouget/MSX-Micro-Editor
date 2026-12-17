CFLAGS=-mz80 --opt-code-size --max-allocs-per-node 20000
all: MICRO.COM
crt0.rel: crt0.s
	sdasz80 -o crt0.rel crt0.s
asm.rel: asm.s
	sdasz80 -o asm.rel asm.s
micro.rel: micro.c
	sdcc $(CFLAGS) -c micro.c
MICRO.COM: crt0.rel asm.rel micro.rel
	sdcc $(CFLAGS) --no-std-crt0 --code-loc 0x0140 --data-loc 0 -o micro.ihx crt0.rel asm.rel micro.rel
	makebin -p micro.ihx micro.full
	dd if=micro.full of=MICRO.COM bs=256 skip=1 status=none
	@ls -l MICRO.COM
clean:
	rm -f *.rel *.ihx *.lk *.map *.noi *.sym *.lst *.asm *.full MICRO.COM
