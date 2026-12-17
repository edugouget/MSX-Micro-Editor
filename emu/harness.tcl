# Minimal MSX-DOS2 environment on top of C-BIOS MSX2 for testing .COM programs.
# BDOS (0x0005) is implemented with a Tcl breakpoint; files come from $fsdir.
set throttle off
set maxframeskip 0
set minframeskip 0
set ::handles [dict create]
set ::nexth 1
set ::finished 0

proc rdstr {addr} {
  set s ""
  while {1} { set c [peek $addr]; if {$c == 0} break; append s [format %c $c]; incr addr }
  return $s
}
proc hostpath {name} { return [file join $::fsdir [string toupper [file tail [string map {\\ /} $name]]]] }

proc bdos {} {
  set c [reg c]
  set de [reg de]
  switch -- [format %02x $c] {
    6f { reg b 2; reg a 0 }
    09 { }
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
    62 - 00 { set ::finished 1 }
    default { puts stderr "BDOS fn $c not emulated"; reg a 0xDC }
  }
}

proc dumptext {fn} {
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
  poke 0x0038 0xC3; w16 0x0039 0xD200          ;# interrupt
  poke 0xD000 0xC9
  poke 0xD010 0x18; poke 0xD011 0xFE
  # ISR wrapper: push af; in a,(a8); push af; and fc; out (a8),a; call 0038; di; pop af; out (a8),a; pop af; ei; ret
  debug write_block memory 0xD200 [binary format c* {0xF5 0xDB 0xA8 0xF5 0xE6 0xFC 0xD3 0xA8 0xCD 0x38 0x00 0xF3 0xF1 0xD3 0xA8 0xF1 0xFB 0xC9}]
  # CALSLT wrapper (main ROM in pages 0-1)
  debug write_block memory 0xD240 [binary format c* {0xF3 0xF5 0xDB 0xA8 0x32 0x80 0xD2 0xE6 0xF0 0xD3 0xA8 0xF1 0xCD 0x60 0xD2 0xF3 0xF5 0x3A 0x80 0xD2 0xD3 0xA8 0xF1 0xFB 0xC9}]
  debug write_block memory 0xD260 [binary format c* {0xDD 0xE9}]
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
    shot  { screenshot -raw -doublesize [file join $::outdir [lindex $a 1]] }
    dump  { dumptext [file join $::outdir [lindex $a 1]] }
    vram  {
      set f [open [file join $::outdir [lindex $a 1]] wb]; fconfigure $f -translation binary
      puts -nonewline $f [debug read_block VRAM 0 0x1800]
      puts -nonewline $f [binary format cc [debug read {VDP regs} 7] [debug read {VDP regs} 12]]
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
