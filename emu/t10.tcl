set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "TEST.TXT"
set ::seq {
  {wait 3} {regs r.txt} {dump a.txt}
}
source /home/user/msx/emu/harness7.tcl
