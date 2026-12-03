---
title: Command line
description: The garud command, its options, and exit statuses.
---

```text
usage: garud [options] <file.grd>
```

## Options

| Option | Description |
| --- | --- |
| `--check` | Check the program without running it. |
| `--explain <CODE>` | Show the long explanation of an error code, for example `E0401`. |
| `--codes` | List all error codes. |
| `--color <when>` | Color diagnostics: `auto` (the default), `always` or `never`. `--color=<when>` is also accepted. |
| `-h`, `--help` | Show help. |
| `-V`, `--version` | Show the version. |

Use `-` as the file name to read the program from standard input.

## Color

Diagnostics and the heading of `--explain` are colored with the Garud palette: ember for errors and primary markers,
gold for secondary markers and notes, jade for suggested fixes, and stone for gutters and locations.

| Mode | Behavior |
| --- | --- |
| `auto` | Color only when the output is a terminal, `NO_COLOR` is unset or empty, and `TERM` is not `dumb`. |
| `always` | Always color, for example when piping into a pager that understands escape sequences. |
| `never` | Never color. |

Terminals that advertise 24-bit color through `COLORTERM` get the exact palette. Others get the nearest colors from the
256-color table. Color never changes the layout: with the escape sequences removed, the text is identical.

## Examples

```sh
garud examples/sorting.grd          # run a program
garud --check service.grd           # type-check only
garud --explain E0401                # understand an error
garud --codes                        # list every code
garud --color always bad.grd 2>&1 | less -R   # keep color in a pager
echo 'task main() { write("hi") }' | garud -
```

Standard input is shared with the program, so pipe data into `garud` to feed `read()`:

```sh
printf '1\n2\n3\n3\n10\n0\n5\n' | garud calculator.grd
```

## Exit status

| Status | Meaning |
| --- | --- |
| `0` | Success |
| `1` | Compile error: a syntax, name, type or mutability error |
| `2` | Runtime error |
| `64` | Usage error, such as a missing argument or an unknown error code |
| `66` | The file could not be read |

Diagnostics are written to standard error, and program output to standard output.
