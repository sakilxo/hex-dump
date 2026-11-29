# hex-dump
a small xxd-style hex dump tool written in C that prints any file or stdin as offset, hex bytes and ASCII, and can convert a dump back into binary.

---

## Overview

*hex-dump* is a command-line tool that prints the raw bytes of any file or stdin as an offset, hex values, and an ASCII view, in the same format
as xxd. You can limit the output, skip to an offset, or change the line width, and long runs of identical lines are collapsed into a single *. It
can also work in reverse, turning a dump back into the original binary. The dumping logic lives in a small library separate from the CLI, so it's
easy to reuse.

```
$ ./hex-dump -n 32 hex-dump
00000000: cffa edfe 0c00 0001 0000 0000 0200 0000  ................
00000010: 1200 0000 f006 0000 8500 2000 0000 0000  .......... .....
```

---

## Features

* Dump a file or stdin (- or no file)
* Limit length (-n), skip bytes (-s), set bytes per line (-c) and per group (-g)
* Repeated lines collapse into * (turn off with -v)
* Reverse mode (-r) converts a dump back to binary

---

## Project Structure

```
hex-dump/
├── include/
│   └── hexdump.h
├── src/
│   ├── hexdump.c
│   └── main.c
├── tests/
│   └── run_tests.sh
├── Makefile
└── README.md
```

---

## What Each File Does

* ```include/hexdump.h```: Declares the hd_options struct and the functions hd_default_options, hd_dump and hd_reverse
* ```src/hexdump.c```:	The core logic: dumping, line squeezing, skipping input, and reverse parsing
* ```src/main.c```:	The command-line front end: parses flags with getopt, opens the input, calls the library
* ```tests/run_tests.sh```:	Compares output against xxd, checks round trips, stdin, squeezing and error cases
* ```Makefile```:	Builds the hex-dump binary with clang  

---

## How It Works

**Dumping**: hd_dump reads the input in chunks of one line (cols bytes, 16 by default) using fread. For each chunk it prints the offset, then each
byte as two hex digits with a space after every group. A short final line is padded with blanks so the ASCII column stays aligned. Then it prints
the ASCII view, replacing non-printable bytes with ..

**Skipping**: -s tries fseek first. If the input is a pipe and seeking fails, it reads and throws away the bytes instead.

**Squeezing**: The previous full line is kept in a buffer. If the next full line is identical (memcmp), a single * is printed and further repeats
are suppressed until the data changes.

**Reverse**: hd_reverse reads the dump line by line, finds the : after the offset, and decodes pairs of hex digits until it hits padding or the
ASCII column. Lines without a colon, like *, are ignored, so use -v when you want a dump you can reverse.

---

## Build & Run

Requires clang (or any C11 compiler) on macOS or Linux.
```
make                 # builds ./hex-dump
make clean           # removes the binary
```

### Run it:
```
./hex-dump file.bin
./hex-dump -n 64 file.bin             # first 64 bytes
./hex-dump -s 0x100 -c 8 file.bin     # skip 256 bytes, 8 per line
cat file.bin | ./hex-dump             # from stdin
./hex-dump -v file.bin > file.hex     # full dump, no squeezing
./hex-dump -r file.hex > file.bin     # back to binary
```

### Run the tests (compares against xxd if installed):
```
BIN=./hex-dump sh tests/run_tests.sh
```
