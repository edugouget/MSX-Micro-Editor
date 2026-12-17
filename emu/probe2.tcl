set throttle off
after time 6 {
  keymatrixdown 6 2
  keymatrixdown 3 1
  after time 0.1 {
    set s ""
    for {set i 0xFBE5} {$i < 0xFBF0} {incr i} { append s [format "%02x " [peek $i]] }
    append s "\nputpnt=[format %04x [peek16 0xF3F8]] getpnt=[format %04x [peek16 0xF3FA]]\nbuf: "
    for {set i 0xFBF0} {$i < 0xFC00} {incr i} { append s [format "%02x " [peek $i]] }
    set f [open /home/user/msx/emu/probe2.txt w]; puts $f $s; close $f
    exit
  }
}
