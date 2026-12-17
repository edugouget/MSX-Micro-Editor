set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "MSXCHR.TXT"
set ::seq {
  {wait 3}
  {dump a.txt} {vram a.vram}
  {key e ctrl} {type "save MSX2.TXT"} {key enter}
  {key e ctrl} {type "set encoding utf-8"} {key enter}
  {key e ctrl} {type "save UTF.TXT"} {key enter}
  {dump b.txt}
  {key e ctrl} {type "open HELLO.C"} {key enter}
  {key e ctrl} {type "set filetype pas"} {key enter}
  {dump c.txt}
  {key e ctrl} {type "set filetype off"} {key enter}
  {dump d.txt}
  {key g ctrl} {wait 1} {dump e.txt} {vram e.vram}
  {key down ctrl} {dump f.txt}
  {key esc}
  {key e ctrl} {type "open UTF.TXT"} {key enter}
  {dump g.txt}
  {key end} {type "\x80\x87"} {key e ctrl} {type "set encoding msx"} {key enter}
  {key s ctrl} {dump h.txt}
  {key e ctrl} {type "open BIG.TXT"} {key enter} {wait 2} {dump i.txt} {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
