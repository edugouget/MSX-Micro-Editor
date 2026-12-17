set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "DK.TXT"
set ::seq {
  {wait 4}
  {type "'a`a^a~a\"u'c 'e ''x~o"} {wait 3} {key enter}
  {type "~n ^E 'I ~ "} {wait 3} {dump a.txt}
  {key t ctrl} {type "'a~o"} {wait 2} {key t ctrl} {wait 1} {dump b.txt}
  {key e ctrl} {type "replace 'ola' 'ol'a'"} {key enter} {wait 3} {type "!"} {wait 3}
  {key s ctrl} {wait 2} {dump c.txt} {shot dk.png}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
