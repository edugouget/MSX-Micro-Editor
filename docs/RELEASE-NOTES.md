MICRO for MSX2 / MSX-DOS 2: a full-screen text editor inspired by [micro](https://github.com/micro-editor/micro), in C and Z80 assembly.

### Downloads
- **MICRO-1.0-MSX.zip**: the compiled editor, ready to copy to an MSX-DOS 2 disk (`\MICRO\MICRO.COM`, help files, font, `SYNTAX\*.SYN`, `INSTALL.TXT`).
- **MSX-Micro-Editor-1.0-src.zip**: the source code (the same as GitHub's "Source code" archives below).

### Features
- SCREEN 7 (512×212, 16 colours), 85×26 characters, syntax highlighting (C, Z80 asm, MSX-BASIC, Pascal, Python, BAT, JS, Markdown).
- micro-style keys, status line and command bar (`Ctrl-E`); undo/redo, selection, clipboard, find/replace.
- Reads and writes the MSX character set, UTF-8, Windows-1252 (Notepad "ANSI") and UTF-16, detecting the encoding on load.
- International font plus extra accented capitals, so accents display on a Japanese Turbo-R.
- Dead keys for typing accents (`'a` = á, `~a` = ã, `'c` = ç; `Ctrl-T` toggles).
- Uses mapper memory: text up to 65280 bytes, 32000-byte clipboard and undo.
- Command manual in English (`help commands`) and Portuguese (`help comandos`).

### Requirements
MSX2 with V9938 and 128 KB VRAM, MSX-DOS 2 or Nextor, memory mapper of **512 KB or more**.

### Install
Copy the `MICRO` folder to the root of the MSX-DOS 2 disk and add `%1\MICRO` to the PATH in `AUTOEXEC.BAT`. With mtools you can run `tools/mkdisk.sh DISK.DSK` from the source tree instead.

`MICRO.FNT` is the C-BIOS font (BSD-2-Clause, see `MICRO\FONT.TXT`).
