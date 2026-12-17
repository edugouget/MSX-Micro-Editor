set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs ""
set ::seq {
  {wait 4} {key g ctrl} {wait 4} {key down} {key down} {key down} {key down} {key down} {key down} {key down} {key down} {wait 3} {vram h.vram}
  {key esc} {wait 1} {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
