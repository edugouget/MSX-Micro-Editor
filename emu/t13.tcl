set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "SMALL.C"
set ::seq {
  {wait 4}
  {key down} {key down} {key down} {key enter} {key enter} {type "int x = 1; /* open"} {wait 4}
  {dump a1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump a2.txt}
  {key down} {key down} {type "*/"} {wait 4}
  {dump b1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump b2.txt}
  {key k ctrl} {key k ctrl} {key k ctrl} {wait 4}
  {dump c1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump c2.txt}
  {key down shift} {key down shift} {key right shift} {wait 4}
  {dump d1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump d2.txt}
  {key x ctrl} {key up} {key v ctrl} {wait 4}
  {dump e1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump e2.txt}
  {key z ctrl} {key z ctrl} {key z ctrl} {wait 4}
  {dump f1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump f2.txt}
  {key home} {key bs} {key bs} {key bs} {wait 4}
  {dump g1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump g2.txt}
  {key d ctrl} {key d ctrl} {key y ctrl} {key enter} {type "x"} {wait 4}
  {dump h1.txt} {key g ctrl} {wait 1} {key esc} {wait 2} {dump h2.txt}
  {key q ctrl} {key n} {wait 4}
}
source /home/user/msx/emu/harness7.tcl
