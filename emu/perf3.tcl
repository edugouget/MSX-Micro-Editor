set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "BIGC.C"
set ::seq {
  {wait 8} {key right} {wait 1} {key down} {wait 1} {key x} {wait 1} {key x} {wait 1} {key bs} {wait 1}
  {key enter} {wait 1} {key down ctrl} {wait 2} {key down ctrl} {wait 2} {key up ctrl} {wait 2}
  {key l ctrl} {type "300"} {key enter} {wait 3} {key down} {wait 1} {key up} {wait 1}
  {type "/*"} {wait 2} {key s ctrl} {wait 3} {key z ctrl} {wait 2} {key g ctrl} {wait 2} {key down ctrl} {wait 2} {key esc} {wait 2}
  {dump a.txt} {vram a.vram}
}
set ::haltbp [apply {{} {set f [open $::comfile rb]; fconfigure $f -translation binary; set d [read $f]; close $f; return [expr {[string first "\xfb\x76" $d] + 0x100}]}}]
source /home/user/msx/emu/harness7.tcl
set ::t0 0
set ::res {}
proc injkey2 {args} { set ::t0 [machine_info time]; lappend ::res "[lindex $args 0]:"; injkey {*}$args }
proc onidle {} { if {$::t0 > 0} { lappend ::res [format "%.1fms" [expr {([machine_info time]-$::t0)*1000}]]; set ::t0 0 } }
debug set_bp $::haltbp {} {onidle}
rename finish finish_o
proc finish {} { set f [open /home/user/msx/emu/out/perf.txt w]; puts $f $::res; close $f; finish_o }
