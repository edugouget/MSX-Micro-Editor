set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs ""
set ::seq {
  {wait 1} {dump 1.txt}
  {type "10 PRINT \"MSX\""} {key enter} {type "20 GOTO 10"} {key ins} {key left} {key left} {type "99"} {dump 2.txt}
  {key s ctrl} {type "PROG.BAS"} {key enter} {dump 3.txt}
  {type "!"} {key q ctrl} {dump 4.txt} {key y} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
rename finish finish_o
proc finish {} {
  set f [open /home/user/msx/emu/out/regs.txt w]
  puts $f "R9=[format %02x [debug read {VDP regs} 9]] R13=[format %02x [debug read {VDP regs} 13]] R12=[format %02x [debug read {VDP regs} 12]] R3=[format %02x [debug read {VDP regs} 3]] LINL40=[peek 0xF3AE]"
  close $f; finish_o }
