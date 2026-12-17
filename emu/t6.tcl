set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "README.TXT"
set ::seq {
  {wait 2} {vram open.bin} {dump open.txt}
  {key down} {key down} {key down} {key right ctrl} {key right ctrl}
  {key right shift} {key right shift} {key right shift} {key right shift} {key down shift}
  {wait 1.5} {vram select.bin} {dump select.txt}
  {key esc}
  {key down ctrl} {key down ctrl} {key down ctrl} {wait 1} {vram pagedown.bin} {dump pagedown.txt}
  {key g ctrl} {wait 1.5} {vram help.bin} {key space} {wait 1}
  {key e ctrl} {type "replace 'the' 'THE'"} {key enter} {wait 1} {vram ask.bin} {key y} {key n} {key esc} {wait 1} {dump rep.txt}
  {key e ctrl} {type "set ruler off"} {key enter} {key l ctrl} {type "40"} {key enter} {wait 1} {vram noruler.bin} {dump noruler.txt}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness.tcl

