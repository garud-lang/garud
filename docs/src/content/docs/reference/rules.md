---
title: Language rules
description: The complete list of Garud's language rules and limits in one place.
---

A single checklist of the rules the compiler enforces. Each links to the page that explains it.

## Types

- Types are `int` (64-bit, overflow is an error), `float`, `bool`, `string`, arrays `[T]` and shapes.
- There are **no implicit conversions**. Use `as`: int to float, float to int, bool to int, int/float/bool to string,
  and string to int/float. See [Types](/language/types/).
- Conditions must be `bool`. There are no truthy values.
- `==` and `!=` work on any two values of the same type. `<`, `<=`, `>` and `>=` work on `int`, `float` and
  `string`.
- Comparisons do not chain.

## Bindings and values

- Bindings are immutable unless declared `var`.
- **No shadowing**: a name already declared in a task cannot be declared again.
- Arrays and shapes have **value semantics**. Assignment and argument passing copy.
- An empty array literal needs a type annotation.

## Statements

`keep`, `var`, assignment (`=` `+=` `-=` `*=` `/=` `%=`), `when` / `otherwise when` / `otherwise`, `during`,
`repeat`, `each`, `stop`, `skip` and `yield`.

## Semicolons

**Semicolons are optional.** A newline ends a statement. A `;` is still accepted, and is required only to put two
statements on one line ([E0112](/reference/error-codes/#e0112)).

## Programs

- Only `task` and `shape` declarations may appear at the top level.
- A program needs `task main()` with no parameters and no return value.
- Task and shape names are unique across the program.
- Shapes cannot contain themselves.

## Strings and arrays

- `size` of a string counts **bytes**.
- Strings are immutable. Use `+` to build new ones.
- `each x in array` iterates over a snapshot.

## Chosen behaviors

- `show` and `write` accept arrays and shapes.
- Float division by zero is [E0501](/reference/error-codes/#e0501).
- `x % -1` is `0`.

## Limits

| Limit | Value | Error |
| --- | --- | --- |
| Nested calls | 1000 | [E0507](/reference/error-codes/#e0507) |
| Syntactic nesting | 200 levels | [E0120](/reference/error-codes/#e0120) |
| Largest `int` | 9223372036854775807 | [E0105](/reference/error-codes/#e0105), [E0502](/reference/error-codes/#e0502) |
