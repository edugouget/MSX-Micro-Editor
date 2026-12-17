set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "BIG.TXT"
set ::seq {
  {wait 3} {dump 1.txt}
  {key down} {key down} {key down} {key down} {key down} {key home shift} {dump 2.txt}
  {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left} {key left}
  {dump 3.txt}
  {key l ctrl} {type "650"} {key enter} {dump 4.txt}
  {key a ctrl} {key c ctrl} {dump 5.txt}
  {key e ctrl} {type "save NEW.TXT"} {key enter} {dump 6.txt}
  {key e ctrl} {type "open TEST.TXT"} {key enter} {dump 7.txt}
  {key e ctrl} {type "open NOPE.TXT"} {key enter} {type "abc"} {key enter} {type "def"} {key s ctrl} {dump 8.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
