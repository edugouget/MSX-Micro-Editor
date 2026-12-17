CFLAGS=-mz80 --opt-code-size --max-allocs-per-node 200000
# vm, vmc, asm and vdp7 must stay in page 0 (below 0x4000): they run while
# the mapper window occupies pages 1 and 2
OBJS=crt0.rel vm.rel vmc.rel asm.rel vdp7.rel micro.rel
all: MICRO.COM
%.rel: %.s
	sdasz80 -o $@ $<
vmc.rel: vmc.c
	sdcc -mz80 --max-allocs-per-node 200000 -c vmc.c
micro.rel: micro.c extfont.h
	sdcc $(CFLAGS) -c micro.c
MICRO.COM: $(OBJS)
	sdcc $(CFLAGS) --no-std-crt0 --code-loc 0x0140 --data-loc 0 -o micro.ihx $(OBJS)
	makebin -s 65536 -p micro.ihx micro.full
	dd if=micro.full of=MICRO.COM bs=256 skip=1 status=none
	@ls -l MICRO.COM
	@awk '/_layout|_vm_init|_lb |_iob / {print}' micro.map | head
clean:
	rm -f *.rel *.ihx *.lk *.map *.noi *.sym *.lst *.asm *.full MICRO.COM
