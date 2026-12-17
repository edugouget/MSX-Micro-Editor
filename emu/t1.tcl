set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "TEST.TXT"
set ::seq {
  {wait 1} {dump t1a.txt} {shot t1a.png}
}
source /home/user/msx/emu/harness.tcl
