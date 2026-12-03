---
title: Syntax
description: Source files, comments, literals, statements and program structure in Garud.
---

## Source files

Garud programs live in files with the `.grd` extension. A leading UTF-8 byte order mark is ignored. Outside string literals, only ASCII letters, digits, `_`, whitespace and the operators and delimiters of the
language are allowed ([E0101](/reference/error-codes/#e0101)).

## Program structure

Only `task` and `shape` declarations may appear at the top level of a file. Statements must be inside a task
([E0114](/reference/error-codes/#e0114)), and declarations cannot be nested inside other blocks
([E0115](/reference/error-codes/#e0115)).

```garud
shape Point { x: int, y: int }

task main() {
    write(Point { x: 1, y: 2 })
}
```

Every program needs a `task main()` with no parameters and no return value.

## Comments

```garud
// A line comment

/* A block comment.
   Block comments do not nest. */

task main() { }
```

An unterminated block comment is [E0106](/reference/error-codes/#e0106).

## Statements and semicolons

A newline ends a statement, so **semicolons are optional**. A semicolon is only required to put two statements on one
line ([E0112](/reference/error-codes/#e0112)). Blocks do not need one after their closing brace.

```garud
task main() {
    keep a = 1
    keep b = 2; keep c = 3     // `;` separates two statements on one line
    write(a + b + c)
}
```

Only calls can be used as a statement on their own. An expression such as `x + 1` has no effect and is rejected
([E0118](/reference/error-codes/#e0118)).

## Literals

| Kind | Examples | Notes |
| --- | --- | --- |
| Integer | `0`, `42`, `1_000_000` | 64-bit signed. Underscores may group digits. |
| Float | `3.14`, `0.5` | Double-precision floating point. |
| Boolean | `yes`, `no` | Spelled as words. |
| String | `"hello"`, `"line\n"` | Single line, with escapes. |
| Array | `[1, 2, 3]`, `[]` | An empty array needs a type annotation. |
| Shape | `Point { x: 1, y: 2 }` | Every field exactly once. |

### String escapes

| Escape | Meaning |
| --- | --- |
| `\n` | newline |
| `\t` | tab |
| `\r` | carriage return |
| `\0` | null character |
| `\\` | backslash |
| `\"` | double quote |

Any other escape is [E0103](/reference/error-codes/#e0103). A string cannot span lines
([E0102](/reference/error-codes/#e0102)); use `\n` instead.

### Integer limits

The largest `int` is `9223372036854775807`. A larger literal is [E0105](/reference/error-codes/#e0105). The smallest
`int` cannot be written as a literal; write `-9223372036854775807 - 1`.

## Identifiers

Names use ASCII letters, digits and `_`, and cannot begin with a digit. A name may not be a keyword, a built-in type
or a built-in function ([E0207](/reference/error-codes/#e0207)). See [Keywords](/reference/keywords/).

## Nesting

Expressions and blocks may be nested up to **200** levels deep ([E0120](/reference/error-codes/#e0120)).
