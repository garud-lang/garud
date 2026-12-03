---
title: Reading diagnostics
description: How to read a Garud error message, from the code and span to the help text.
---

Every Garud diagnostic has the same structure: a coded headline, the exact source location, the offending line with
markers, and concrete help.

## Anatomy of an error

```text
error[E0401]: cannot assign to `x`, as it is not declared as mutable
 --> err1.grd:3:5
  |
2 |     keep x = 1
  |          - declared here without `var`
3 |     x = 2
  |     ^ not mutable
  |
  = help: declare it with `var x`
  = explain: run `garud --explain E0401` for details
```

| Part | Meaning |
| --- | --- |
| `error[E0401]` | Severity and the stable error code. |
| `--> err1.grd:3:5` | File, line and column of the problem. |
| `^` | The primary location: what is wrong. |
| `-` | A secondary location that gives context. |
| `= help` | A suggested fix. |
| `= explain` | The command that prints the long explanation. |

## Color

In a terminal, each part of a diagnostic has its own color: the headline and `^` markers are ember, `-` markers and
notes are gold, `help` lines are jade, and gutters and locations are muted. Set `NO_COLOR` to turn color off, or use
`--color never`. See [Command line](/reference/cli/#color) for every mode.

## Compile errors and runtime errors

Errors found before the program runs are headed `error[...]` and exit with status `1`. Errors found while the
program runs are headed `runtime error[...]` and exit with status `2`.

```text
runtime error[E0503]: index out of bounds
 --> rt.grd:3:14
  |
3 |     write(xs[3])
  |              ^ the index is 3 but the length is 3
  = explain: run `garud --explain E0503` for details
```

The whole program is checked before it runs, so a program that starts running has already passed every compile-time
check.

## Suggestions

When a name is close to one that exists, the help line suggests it. The matcher counts swapped neighboring letters
as a single edit.

```text
error[E0202]: cannot find function `sizee`
 --> sug2.grd:3:11
  |
3 |     write(sizee(xs))
  |           ^^^^^ not found
  |
  = help: a function with a similar name exists: `size`
```

## Getting more detail

```sh
garud --explain E0401
```

prints the long explanation with examples. Every code is also listed in [Error codes](/reference/error-codes/).

## One error at a time

The compiler stops at the first error it finds. Fix it, then run again.
