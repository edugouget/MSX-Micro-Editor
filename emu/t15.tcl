set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "SMALL.C"
set ::seq {
  {wait 4} {key l ctrl} {type "14"} {key enter} {key down shift} {key down shift} {key right shift} {key right shift} {wait 2} {vram c.vram}
  {key esc} {key e ctrl} {type "open DEMO.BAS"} {key enter} {wait 2} {vram bas.vram}
  {key e ctrl} {type "open DEMO.ASM"} {key enter} {wait 2} {vram asm.vram}
  {key e ctrl} {type "open DEMO.PAS"} {key enter} {wait 2} {vram pas.vram}
  {key e ctrl} {type "open MSXCHR.TXT"} {key enter} {wait 2} {vram msx.vram}
  {key g ctrl} {wait 2} {vram help.vram} {key esc} {wait 1}
  {key e ctrl} {type "replace 'linha' 'LINE'"} {key enter} {wait 2} {vram repl.vram} {key esc} {wait 1}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
