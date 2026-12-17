set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs ""
set ::seq {
  {wait 4} {key e ctrl} {type "help comandos"} {key enter} {wait 4} {vram a.vram}
  {key down ctrl} {key down ctrl} {key down ctrl} {key down ctrl} {key down ctrl} {wait 4} {vram b.vram}
  {key esc} {wait 1} {key e ctrl} {type "help nada"} {key enter} {wait 2} {dump c.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
