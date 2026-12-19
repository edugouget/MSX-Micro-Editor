#!/bin/sh
# Install MICRO on an MSX-DOS 2 disk image (needs mtools).
# usage: tools/mkdisk.sh DISK.DSK
# Copies \MICRO\MICRO.COM, MICRO.HLP, COMANDOS.HLP, COMMANDS.HLP, MICRO.FNT, FONT.TXT,
# \MICRO\SYNTAX\*.SYN and \HELP\MICRO.HLP. Add \MICRO to the PATH in
# AUTOEXEC.BAT yourself (e.g. "path %1\utils;%1\micro").
set -e
I="$1"
[ -f "$I" ] || { echo "usage: $0 DISK.DSK" >&2; exit 1; }
cd "$(dirname "$0")/.."
mmd -i "$I" ::/MICRO 2>/dev/null || true
mmd -i "$I" ::/MICRO/SYNTAX 2>/dev/null || true
mmd -i "$I" ::/HELP 2>/dev/null || true
for f in MICRO.COM MICRO.HLP COMANDOS.HLP COMMANDS.HLP MICRO.FNT FONT.TXT; do
  mcopy -o -i "$I" -m dist/$f ::/MICRO/$f
done
mcopy -o -i "$I" -m dist/MICRO.HLP ::/HELP/MICRO.HLP
for f in syntax/*.SYN; do mcopy -o -i "$I" -m "$f" ::/MICRO/SYNTAX/; done
mdir -i "$I" ::/MICRO
