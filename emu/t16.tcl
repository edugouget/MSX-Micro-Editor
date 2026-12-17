set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "W1252.TXT"
set ::seq {
  {wait 3} {dump a.txt} {shot a.png}
  {key e ctrl} {type "save W1252B.TXT"} {key enter} {wait 1}
  {key e ctrl} {type "open W16.TXT"} {key enter} {wait 1} {dump b.txt}
  {key e ctrl} {type "save W16B.TXT"} {key enter} {wait 1}
  {key e ctrl} {type "open W16BE.TXT"} {key enter} {wait 1} {dump c.txt}
  {key e ctrl} {type "save W16BEB.TXT"} {key enter} {wait 1}
  {key e ctrl} {type "open HUGE.TXT"} {key enter} {wait 30} {dump d.txt}
  {key e ctrl} {type "goto 9999"} {key enter} {wait 15} {dump e.txt}
  {key e ctrl} {type "save HUGEB.TXT"} {key enter} {wait 15} {dump f.txt}
  {key e ctrl} {type "open TOOBIG.TXT"} {key enter} {wait 30} {dump g.txt}
  {key q ctrl} {wait 1}
}
source /home/user/msx/emu/harness7.tcl
set ::t0 0
set ::res {}
proc injkey2 {args} { set ::t0 [machine_info time]; lappend ::res "[lindex $args 0]:"; injkey {*}$args }
proc onidle {} { if {$::t0 > 0} { lappend ::res [format "%.1fms" [expr {([machine_info time]-$::t0)*1000}]]; set ::t0 0 } }
set ::haltbp [apply {{} {set f [open $::comfile rb]; fconfigure $f -translation binary; set d [read $f]; close $f; return [expr {[string first "\xfb\x76" $d] + 0x100}]}}]
debug set_bp $::haltbp {} {onidle}
rename finish finish_o
proc finish {} { set f [open /home/user/msx/emu/out/perf.txt w]; puts $f $::res; close $f; finish_o }
