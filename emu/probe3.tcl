set ::log {}
proc logkeys {} {
  # log every char put into KEYBUF by watching PUTPNT
  set p [peek16 0xF3F8]
  if {$p != $::lastp} {
    set q $::lastp
    while {$q != $p} { lappend ::log [format "%.2f:%02x" [machine_info time] [peek $q]]; incr q; if {$q == 0xFC18} {set q 0xFBF0} }
    set ::lastp $p
  }
  after time 0.005 logkeys
}
set ::lastp 0
after time 5.5 { set ::lastp [peek16 0xF3F8]; logkeys }
rename finish finish_orig
proc finish {} { set f [open /home/user/msx/emu/out/keys.txt w]; puts $f $::log; close $f; finish_orig }
