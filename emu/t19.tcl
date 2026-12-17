set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "DK.TXT"
set ::envmicro "deadkeys off;encoding cp1252"
set ::seq {
  {wait 4} {type "'a"} {wait 2} {key e ctrl} {type "save DK2.TXT"} {key enter} {wait 2} {dump a.txt}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
