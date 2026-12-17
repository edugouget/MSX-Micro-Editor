#!/bin/bash
# usage: t.sh test.tcl
cd /home/user/msx/emu
find /home/user/msx/emu/out -type f -delete
cp TEST.TXT fs/TEST.TXT
timeout 900 xvfb-run -a openmsx -machine C-BIOS_MSX2 -script "$1" > log.txt 2>&1
cat out/status.txt
for f in $(ls out/*.txt | grep -v status); do echo "== $f"; grep -v '^ *|0*$' $f; done
