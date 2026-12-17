set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "U8.TXT"
set ::seq {
  {wait 2.5} {dump a.txt} {wait 0.5} {dump b.txt} {wait 0.5} {dump c.txt} {wait 0.5} {dump d.txt} {wait 1} {dump e.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
