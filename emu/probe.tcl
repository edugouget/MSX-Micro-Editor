set throttle off
after time 20 {
  set f [open /home/user/msx/emu/probe.txt w]
  for {set i 0} {$i < 5} {incr i} {
    puts $f "pc=[format %04x [reg pc]] sp=[format %04x [reg sp]] slots=[debug read {ioports} 0xa8]"
    debug step
  }
  puts $f [debug disasm [reg pc]]
  close $f
  exit
}
