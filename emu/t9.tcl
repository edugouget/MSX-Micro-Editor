set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "HELLO.C"
set ::seq {
  {wait 3}
  {dump a.txt} {vram a.vram} 
  {key down} {key down} {key down} {key down} {key down} {key down}
  {type "xé"}
  {dump b.txt}
  {key up} {key up} {key up} {key up} {key up} {key up}
  {key home} {type "/*"}
  {dump c.txt} {vram c.vram}
  {key z ctrl}
  {dump d.txt}
  {key q ctrl} {type "n"}
  {wait 1}
}
source /home/user/msx/emu/harness7.tcl
