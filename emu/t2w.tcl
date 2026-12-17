set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "TEST.TXT"
set ::seq {
  {wait 1}
  {key down}  {key home} {key home}
  {key right} {key right} {type "Ola "}
  {key enter} {type "nova linha"}
  {dump a.txt}
  {key right shift} {key right shift} {key right shift}
  {key down shift}
  {dump b.txt} {shot b.png}
  {key c ctrl}
  {key down ctrl}
  {key v ctrl}
  {dump c.txt}
  {key z ctrl} {dump d.txt}
  {key y ctrl}
  {key f ctrl} {type "line"} {key enter} {wait 1} {dump e.txt}
  {key n ctrl} {dump f.txt}
  {key d ctrl} {key k ctrl}
  {key s ctrl} {dump g.txt}
  {key g ctrl} {wait 2} {shot help.png} {key space} {wait 2}
  {key e ctrl} {type "replace 'line' 'LINHA' -a"} {key enter} {dump h.txt} {shot h.png}
  {key q ctrl} {dump i.txt} {key n} {wait 0.5}
}
source /home/user/msx/emu/harness7.tcl
