set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "EXEMPLO.C"
set ::seq {
  {wait 4} {key l ctrl} {type "22"} {key enter} {wait 2} {vram c.vram}
  {key e ctrl} {type "open CARTA.TXT"} {key enter} {wait 3}
  {key l ctrl} {type "21"} {key enter} {key enter} {wait 2}
  {type "Digitado no MSX: "} {wait 2} {type "'a ~a ^e 'c ~o "} {wait 3} {type "\"u 'E ^O 'A"} {wait 4} {vram pt.vram}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
