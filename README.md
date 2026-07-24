## bobcat — 'cat' clone in C

A custom reimplementation of the Unix `cat` utility in C.

**Stack:** C (C11) · POSIX system calls (`read`/`write`) · clang · Valgrind

### Overview

`bobcat` reads one or more files (or standard input) and writes their
contents to standard output, matching the core behavior of `cat` exactly:
correct handling of multiple file operands, mixing files with standard
input via `-`, graceful per-file error handling that doesn't abort the rest
of the run, and a non-zero exit status whenever any file fails. The twist is
in how it's built — everything goes through raw `read`/`write` system calls
instead of `stdio.h`'s buffered wrappers, with a fixed memory ceiling
regardless of how large the input is.

### Highlights

- **Multi-file, multi-source input handling** — processes any number of
  file operands in command-line order, transparently switching to standard
  input whenever a `-` operand (or no operand at all) appears, matching
  `cat`'s exact interleaving behavior between real files and stdin
- **Resilient per-file error handling** — a missing or unreadable file
  prints a `cat`-style error to standard error and continues processing the
  remaining operands, rather than aborting the whole run; the final exit
  status still reflects that a failure occurred
- **Constant, bounded memory usage** — reads and writes are done through a
  fixed-size internal buffer, so memory usage stays under a hard 1MB cap no
  matter how large the input files are — no loading a whole file into
  memory at once
- **Direct system-call I/O** — all file and stdout access goes through the
  `read`/`write` system calls directly; none of the buffered `stdio.h`
  read/write functions are used, so buffering is implemented by hand rather
  than relying on the C library's internal FILE* buffering
- **Leak-free memory management** — every buffer or resource allocated
  during execution is explicitly freed, verified clean under
  `valgrind --leak-check=full`
- **Strict build hygiene** — compiles warning-free under
  `-Wall -Wextra -Werror -std=c11 -pedantic`, and all source is run through
  `clang-format` for consistent style

### How it works

Command-line operands are processed one at a time, in order. For each
operand, the program determines whether it refers to a real file, standard
input (either an explicit `-` or no operand at all), and opens the
appropriate source accordingly.

Rather than reading a file's entire contents into memory or relying on
`stdio.h`'s internal buffering, `bobcat` allocates a single fixed-size
buffer up front and reuses it across every file and every read/write
cycle. Each iteration reads a chunk from the current source into that
buffer via the `read` system call, then writes exactly what was read back
out via `write` — looping until the source is exhausted. This keeps peak
memory usage constant and well under the required 1MB ceiling regardless
of whether the input is a few bytes or several gigabytes.

If opening or reading a given operand fails — for example, because the
file doesn't exist — the program reports the failure to standard error in
the same format `cat` uses, records that an error occurred, and moves on to
the next operand rather than terminating early. Only after every operand
has been processed does the program exit, returning a non-zero status if
any operand along the way failed.

All dynamically allocated resources are tracked and released before exit,
and the whole implementation is validated against Valgrind's leak checker
to confirm there are no leaks under normal operation or error paths.
