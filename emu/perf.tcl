set ::fsdir /home/user/msx/emu/fs
set ::outdir /home/user/msx/emu/out
set ::comfile /home/user/msx/src/MICRO.COM
set ::cmdargs "README.TXT"
set ::seq {
  {wait 2} {mark start} {key down} {wait 1.5} {key down ctrl} {wait 1.5} {key x} {wait 1.5} {key right} {wait 1.5} {key up ctrl} {wait 1.5}
}
source /home/user/msx/emu/harness.tcl
set ::t0 0
set ::res {}
proc injkey2 {args} { set ::t0 [machine_info time]; injkey {*}$args }
proc onidle {} { if {$::t0 > 0} { lappend ::res [format "%.1fms" [expr {([machine_info time]-$::t0)*1000}]]; set ::t0 0 } }
debug set_bp 0x801 {} {onidle}
rename finish finish_o
proc finish {} { set f [open /home/user/msx/emu/out/perf.txt w]; puts $f $::res; close $f; finish_o }
