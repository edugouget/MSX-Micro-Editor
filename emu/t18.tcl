set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "W1252.TXT"
set ::seq {
  {wait 4} {key down} {key down} {key down} {key down} {key down} {key enter}
  {type "MSX: 'a ~a ^e 'c "} {wait 3} {type "~o \"u 'A ^O ~A 'E"} {wait 4} {dump w.txt} {vram w.vram}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
