set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/dist/MICRO.COM
set ::cmdargs ""
set ::seq {
  {wait 4} {key e ctrl} {type "help commands"} {key enter} {wait 4} {vram a.vram}
  {key esc} {wait 1}
  {key e ctrl} {type "x \"don't\" o'clock 'cafe' 'caf'e'"} {wait 2} {dump b.txt}
  {key esc} {wait 1} {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
