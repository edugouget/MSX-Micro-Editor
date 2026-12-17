set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "MAN.TXT"
set ::seq {
  {wait 4}
  {key e ctrl} {type "replaceall ' ;' ''"} {key enter} {wait 2} {dump a.txt}
  {key e ctrl} {type "replace 'bom dia' 'boa tarde' -a"} {key enter} {wait 2} {dump b.txt}
  {key e ctrl} {type "replace \"d'agua\" \"da agua\""} {wait 1} {dump c.txt} {key esc} {wait 1}
  {key t ctrl} {key e ctrl} {type "replace \"d'agua\" \"da agua\" -a"} {key enter} {wait 2} {key t ctrl} {wait 1} {dump d.txt}
  {key e ctrl} {type "set tabsize 99"} {key enter} {wait 1} {dump e.txt}
  {key e ctrl} {type "goto 0"} {key enter} {wait 1} {dump f.txt}
  {key e ctrl} {type "foo"} {key enter} {wait 1} {dump g.txt}
  {key q ctrl} {key n} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
