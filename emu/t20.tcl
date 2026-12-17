set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "DK.TXT"
set ::mapsegs 20
set ::seq {
  {wait 4}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
