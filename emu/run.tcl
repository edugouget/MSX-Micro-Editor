set throttle off
set renderer SDLGL-PP
proc dumptext {fn} {
  set f [open $fn w]
  for {set y 0} {$y < 26} {incr y} {
    set s ""
    for {set x 0} {$x < 80} {incr x} {
      set c [vpeek [expr {$y*80+$x}]]
      if {$c < 32 || $c > 126} {set c 46}
      append s [format %c $c]
    }
    puts $f $s
  }
  close $f
}
after time 25 {
  type "MICRO TEST.TXT\r"
  after time 6 {
    dumptext /home/user/msx/emu/out1.txt
    screenshot -raw /home/user/msx/emu/shot1.png
    exit
  }
}
