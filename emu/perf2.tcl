set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "BIG.TXT"
set ::seq {
  {wait 3} {key l ctrl} {type "650"} {key enter} {wait 3} {key s ctrl} {wait 4} {key down ctrl} {wait 2} {key up ctrl} {wait 2} {key x} {wait 2}
}
source /home/user/msx/emu/harness.tcl
set ::t0 0
set ::res {}
proc injkey2 {args} { set ::t0 [machine_info time]; injkey {*}$args }
proc onidle {} { if {$::t0 > 0} { lappend ::res [format "%.1fms" [expr {([machine_info time]-$::t0)*1000}]]; set ::t0 0 } }
debug set_bp 0x801 {} {onidle}
rename finish finish_o
proc finish {} { set f [open /home/user/msx/emu/out/perf.txt w]; puts $f $::res; close $f; finish_o }
