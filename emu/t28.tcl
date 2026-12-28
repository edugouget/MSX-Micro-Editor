set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/dist/MICRO.COM
set ::cmdargs "MENU.TXT"
set ::seq {
  {wait 4} {key l ctrl} {type "36"} {key enter} {wait 3} {vram menu.vram} {dump menu.txt}
  {key e ctrl} {type "open TECNICO.TXT"} {key enter} {wait 4} {vram tec.vram}
  {key e ctrl} {type "open HISTORIA.TXT"} {key enter} {wait 4} {vram his.vram} {dump his.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
