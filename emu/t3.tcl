set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "TEST.TXT"
set ::seq {
  {wait 1}
  {key f ctrl} {type "line"} {key enter} {dump 1.txt}
  {key d ctrl} {dump 2.txt}
  {key k ctrl} {dump 3.txt}
}
source /home/user/msx/emu/harness.tcl
