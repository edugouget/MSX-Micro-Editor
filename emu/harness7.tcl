# Minimal MSX-DOS2 environment on top of C-BIOS MSX2 for testing .COM programs.
# BDOS (0x0005) is implemented with a Tcl breakpoint; files come from $fsdir.
set throttle off
set maxframeskip 0
set minframeskip 0
set ::handles [dict create]
proc mapsym {name} {
  if {![info exists ::mapfile]} { set ::mapfile /home/user/msx/src/micro.map }; set f [open $::mapfile]; set t [read $f]; close $f
  regexp "(\[0-9A-F\]+)  $name " $t -> a
  return [expr 0x$a]
}
# the screen shadow lives in mapper segment vm_seg[13] (see src/vm.s)
proc scrpeek {off} {
  if {![info exists ::vmseg]} { set ::vmseg [mapsym _vm_seg] }
  if {![info exists ::scrseg]} {
    set seg [peek [expr {$::vmseg + 13}]]
    if {$seg < 4 || $seg >= 64} { return 255 }
    set ::scrseg $seg
  }
  set seg $::scrseg
  return [debug read "Main RAM" [expr {$seg * 16384 + $off}]]
}
set ::nexth 1
set ::finished 0

proc rdstr {addr} {
  set s ""
  while {1} { set c [peek $addr]; if {$c == 0} break; append s [format %c $c]; incr addr }
  return $s
}
proc hostpath {name} {
  set name [string toupper [string map {\\ /} $name]]
  if {[string index $name 1] eq ":"} { set name [string range $name 2 end] }
  set name [string trimleft $name /]
  return [file join $::fsdir {*}[split $name /]]
}
set ::fnlist {}
proc fnext {} {
  if {[llength $::fnlist] == 0} { reg a 0xD7; return }
  set n [lindex $::fnlist 0]; set ::fnlist [lrange $::fnlist 1 end]
  set fib [reg ix]
  poke $fib 0xFF
  debug write_block memory [expr {$fib+1}] "$n\0"
  reg a 0
}

proc bdos {} {
  set c [reg c]
  set de [reg de]
  switch -- [format %02x $c] {
    6f { reg b 2; reg a 0 }
    09 { set s ""; set a $de; while {[peek $a] != 36} { append s [format %c [peek $a]]; incr a }; set f [open [file join $::outdir con.txt] a]; puts -nonewline $f $s; close $f }
    63 { reg a 0 }
    64 { reg a 0 }
    43 {
      set p [hostpath [rdstr $de]]
      if {![file exists $p]} { reg a 0xD7; return }
      set ch [open $p rb]; fconfigure $ch -translation binary
      set h $::nexth; incr ::nexth; dict set ::handles $h $ch
      reg b $h; reg a 0
    }
    44 {
      set p [hostpath [rdstr $de]]
      set ch [open $p wb]; fconfigure $ch -translation binary
      set h $::nexth; incr ::nexth; dict set ::handles $h $ch
      reg b $h; reg a 0
    }
    45 { set h [reg b]; catch {close [dict get $::handles $h]}; dict unset ::handles $h; reg a 0 }
    48 {
      set ch [dict get $::handles [reg b]]
      set data [read $ch [reg hl]]
      set n [string length $data]
      if {$n == 0} { reg a 0xC7; reg hl 0; return }
      debug write_block memory $de $data
      reg hl $n; reg a 0
    }
    49 {
      set ch [dict get $::handles [reg b]]
      puts -nonewline $ch [debug read_block memory $de [reg hl]]
      reg a 0
    }
    66 { debug write_block memory $de "Some error\0"; reg b 0; reg a 0 }
    40 {
      set p [hostpath [rdstr $de]]
      set ::fnlist {}
      foreach f [lsort [glob -nocomplain -directory [file dirname $p] -tails [file tail $p]]] { lappend ::fnlist $f }
      fnext
    }
    41 { fnext }
    6b {
      set nm [rdstr [reg hl]]
      if {$nm eq "PROGRAM"} { debug write_block memory $de "A:\\MICRO\\MICRO.COM\0"; reg a 0 } elseif {$nm eq "MICRO" && [info exists ::envmicro]} { debug write_block memory $de "$::envmicro\0"; reg a 0 } else { poke $de 0; reg a 0 }
    }
    62 - 00 { set ::finished 1 }
    default { puts stderr "BDOS fn $c not emulated"; reg a 0xDC }
  }
}

proc dumptext {fn} {
  set f [open $fn w]
  for {set y 0} {$y < 26} {incr y} {
    set s ""; set a ""
    for {set x 0} {$x < 85} {incr x} {
      set c [scrpeek [expr {$y*170 + $x*2}]]
      set k [scrpeek [expr {$y*170 + $x*2 + 1}]]
      if {$c < 32 || $c > 126} {set c 46}
      append s [format %c $c]; append a [format %X $k]
    }
    puts $f "$s|$a"
  }
  close $f
}
proc dumptext_old {fn} {
  set f [open $fn w]
  for {set y 0} {$y < 26} {incr y} {
    set s ""
    for {set x 0} {$x < 80} {incr x} {
      set c [vpeek [expr {$y*80+$x}]]
      if {$c < 32 || $c > 126} {set c 46}
      append s [format %c $c]
    }
    set a ""
    for {set x 0} {$x < 10} {incr x} { append a [format %02x [vpeek [expr {0xA00+$y*10+$x}]]] }
    puts $f "$s|$a"
  }
  close $f
}

# ---- program loader ----
proc setup {} {
  # loader in page 3 at 0xD100: switch all pages to RAM (slot 3-2), then halt loop
  set loader [binary format c* {0xF3 0x3E 0xFF 0xD3 0xA8 0x3E 0xAA 0x32 0xFF 0xFF 0x31 0xFE 0xCF 0xFB 0x18 0xFE}]
  debug write_block memory 0xD100 $loader
  reg pc 0xD100
  after time 0.2 setup2
}
proc w16 {a v} { poke $a [expr {$v & 255}]; poke [expr {$a+1}] [expr {$v >> 8}] }
proc setup2 {} {
  # page 0 system area
  for {set i 0} {$i < 0x100} {incr i} { poke $i 0 }
  poke 0x0000 0xC3; w16 0x0001 0xD010          ;# warm boot -> exit
  poke 0x0005 0xC3; w16 0x0006 0xD000          ;# BDOS, TPA top = 0xD000
  poke 0x001C 0xC3; w16 0x001D 0xD240          ;# CALSLT
  poke 0x000C 0xC3; w16 0x000D 0xD290          ;# RDSLT (main ROM only)
  debug write_block memory 0xD290 [binary format c* {0xF3 0xDB 0xA8 0x47 0xE6 0xF0 0xD3 0xA8 0x7E 0x4F 0x78 0xD3 0xA8 0x79 0xC9}]
  poke 0x0038 0xC3; w16 0x0039 0xD200          ;# interrupt
  poke 0xD000 0xC9
  poke 0xD010 0x18; poke 0xD011 0xFE
  # ISR wrapper: push af; in a,(a8); push af; and fc; out (a8),a; call 0038; di; pop af; out (a8),a; pop af; ei; ret
  debug write_block memory 0xD200 [binary format c* {0xF5 0xDB 0xA8 0xF5 0xE6 0xFC 0xD3 0xA8 0xCD 0x38 0x00 0xF3 0xF1 0xD3 0xA8 0xF1 0xFB 0xC9}]
  # CALSLT wrapper (main ROM in pages 0-1)
  debug write_block memory 0xD240 [binary format c* {0xF3 0xF5 0xDB 0xA8 0x32 0x80 0xD2 0xE6 0xF0 0xD3 0xA8 0xF1 0xCD 0x60 0xD2 0xF3 0xF5 0x3A 0x80 0xD2 0xD3 0xA8 0xF1 0xFB 0xC9}]
  debug write_block memory 0xD260 [binary format c* {0xDD 0xE9}]
  # MSX-DOS2 mapper support: EXTBIO (D=4,E=2) and the mapper jump table
  if {![info exists ::mapsegs]} { set ::mapsegs 32 }
  poke 0xFB20 [expr {[peek 0xFB20] | 1}]
  poke 0xFFCA 0xC3; w16 0xFFCB 0xD300
  debug write_block memory 0xD300 [binary format c* [list 0x7A 0xFE 0x04 0xC0 0x7B 0xFE 0x02 0xC0 0x3E $::mapsegs 0x06 0x8B 0x0E [expr {$::mapsegs-4}] 0x21 0x80 0xD3 0xC9]]
  set jt {}
  foreach t {0xD3C0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3D0 0xD3E0 0xD3E8 0xD3F0 0xD3F8} { lappend jt 0xC3 [expr {$t & 255}] [expr {$t >> 8}] }
  debug write_block memory 0xD380 [binary format c* $jt]
  debug write_block memory 0xD3C0 [binary format c* [list 0xE5 0x21 0xB0 0xD3 0x7E 0xFE $::mapsegs 0x30 0x06 0x34 0x06 0x8B 0xE1 0xB7 0xC9 0xE1 0x37 0xC9]]
  debug write_block memory 0xD3D0 [binary format c* {0xAF 0xC9}]
  debug write_block memory 0xD3E0 [binary format c* {0xD3 0xFD 0x32 0xB1 0xD3 0xC9}]
  debug write_block memory 0xD3E8 [binary format c* {0x3A 0xB1 0xD3 0xC9}]
  debug write_block memory 0xD3F0 [binary format c* {0xD3 0xFE 0x32 0xB2 0xD3 0xC9}]
  debug write_block memory 0xD3F8 [binary format c* {0x3A 0xB2 0xD3 0xC9}]
  set ::mapinit {}
  foreach p {0xFC 0xFD 0xFE 0xFF} { lappend ::mapinit [expr {[debug read ioports $p] & 31}] }
  poke 0xD3B0 4
  poke 0xD3B1 [lindex $::mapinit 1]
  poke 0xD3B2 [lindex $::mapinit 2]
  # command line
  set tail " $::cmdargs"
  poke 0x80 [string length $tail]
  debug write_block memory 0x81 "$tail\r\0"
  # program
  set f [open $::comfile rb]; fconfigure $f -translation binary; set prog [read $f]; close $f
  debug write_block memory 0x100 $prog
  w16 0xCFFE 0x0000
  reg sp 0xCFFE
  debug set_bp 0xD000 {} {bdos}
  reg pc 0x100
  after time 1.0 runseq
}

# ---- input sequence ----
array set ::km {
  a {2 6} b {2 7} c {3 0} d {3 1} e {3 2} f {3 3} g {3 4} h {3 5} i {3 6} j {3 7}
  k {4 0} l {4 1} m {4 2} n {4 3} o {4 4} p {4 5} q {4 6} r {4 7} s {5 0} t {5 1}
  u {5 2} v {5 3} w {5 4} x {5 5} y {5 6} z {5 7}
  space {8 0} home {8 1} ins {8 2} del {8 3} left {8 4} up {8 5} down {8 6} right {8 7}
  esc {7 2} tab {7 3} bs {7 5} select {7 6} enter {7 7}
  shift {6 0} ctrl {6 1} graph {6 2}
}
proc kdown {k} { lassign $::km($k) r b; keymatrixdown $r [expr {1<<$b}] }
proc kup {k} { lassign $::km($k) r b; keymatrixup $r [expr {1<<$b}] }
proc runseq {} {
  if {$::finished} { finish; return }
  if {[llength $::seq] == 0} { finish; return }
  set a [lindex $::seq 0]; set ::seq [lrange $::seq 1 end]
  set cmd [lindex $a 0]
  set delay 0.15
  if {($cmd eq "dump" || $cmd eq "mem") && [info exists ::mapinit] &&
      (([debug read ioports 0xFE] & 31) != [lindex $::mapinit 2] || ([debug read ioports 0xFD] & 31) != [lindex $::mapinit 1])} {
    # a mapper window is open: retry when the program has given pages 1-2 back
    set ::seq [linsert $::seq 0 $a]; after time 0.002 runseq; return
  }
  switch -- $cmd {
    type  { foreach ch [split [lindex $a 1] {}] { scan $ch %c c; inject $c }; set delay 0.5 }
    key   {
      set mods [lrange $a 2 end]
      foreach m $mods { kdown $m }
      after time 0.05 [list injkey2 [lindex $a 1] $mods]
      after time 0.4 [list keyrel {} $mods]
      set delay 0.6
    }
    wait  { set delay [lindex $a 1] }
    regs  { set f [open [file join $::outdir [lindex $a 1]] w]; puts $f "pc=[format %04x [reg pc]] sp=[format %04x [reg sp]]"; set sp [reg sp]; for {set i 0} {$i < 24} {incr i} { puts -nonewline $f "[format %04x [peek16 [expr {$sp+2*$i}]]] " }; close $f }
    mem   { set f [open [file join $::outdir [lindex $a 3]] wb]; fconfigure $f -translation binary; puts -nonewline $f [debug read_block memory [lindex $a 1] [lindex $a 2]]; close $f }
    shot  { screenshot -raw -doublesize [file join $::outdir [lindex $a 1]] }
    dump  { dumptext [file join $::outdir [lindex $a 1]] }
    vram  {
      set f [open [file join $::outdir [lindex $a 1]] wb]; fconfigure $f -translation binary
      puts -nonewline $f [debug read_block VRAM 0 0x20000]
      puts -nonewline $f [debug read_block {VDP palette} 0 32]
      close $f
    }
  }
  after time $delay runseq
}
array set ::kc {
  space 0x20 home 0x0B ins 0x12 del 0x7F left 0x1D up 0x1E down 0x1F right 0x1C
  esc 0x1B tab 0x09 bs 0x08 select 0x18 enter 0x0D
}
proc injkey {k mods} {
  if {[info exists ::kc($k)]} { set c $::kc($k); if {$k eq "home" && "shift" in $mods} { set c 0x0C } } else {
    scan $k %c c
    if {"ctrl" in $mods} { set c [expr {$c & 0x1F}] } elseif {"shift" in $mods} { set c [expr {$c - 32}] }
  }
  inject $c
}

if {[info procs injkey2] eq ""} { proc injkey2 {args} { injkey {*}$args } }
proc inject {c} {
  set p [peek16 0xF3F8]; poke $p $c; incr p; if {$p == 0xFC18} { set p 0xFBF0 }; w16 0xF3F8 $p
}
proc keyrel {k mods} { foreach m $mods { kup $m } }
proc finish {} {
  set f [open [file join $::outdir status.txt] w]; puts $f "finished=$::finished"; close $f
  exit
}
after time 4 setup
