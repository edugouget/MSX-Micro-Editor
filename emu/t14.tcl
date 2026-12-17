set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "U8.TXT"
set ::seq {
  {wait 3} {dump a.txt} {vram a.vram}
  {key e ctrl} {type "save U8B.TXT"} {key enter} {wait 1}
  {key e ctrl} {type "set encoding msx"} {key enter}
  {key e ctrl} {type "save U8M.TXT"} {key enter} {wait 1} {dump b.txt}
  {key e ctrl} {type "open BOM.TXT"} {key enter} {wait 1}
  {key end} {type "!"} {key s ctrl} {wait 1} {dump c.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
