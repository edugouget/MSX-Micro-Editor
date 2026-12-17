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
  {key f ctrl} {type "line"} {key enter} {dump e.txt}
  {key n ctrl} {dump f.txt}
  {key d ctrl} {dump f2.txt} {key k ctrl} {dump f3.txt}
  {key s ctrl} {dump g.txt}
  
  
  
}
source /home/user/msx/emu/harness.tcl
source /home/user/msx/emu/probe3.tcl
