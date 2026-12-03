---
title: Types
description: Garud's built-in types, annotations, inference and explicit conversions with as.
---

Garud is statically typed. Every expression has a type that is known before the program runs, and the checker rejects
mismatches with [E0301](/reference/error-codes/#e0301).

## Built-in types

| Type | Description |
| --- | --- |
| `int` | 64-bit signed integer. Overflow is an error ([E0502](/reference/error-codes/#e0502)). |
| `float` | Floating-point number. |
| `bool` | `yes` or `no`. |
| `string` | Immutable text. `size` counts bytes. |
| `[T]` | An array of `T`, such as `[int]` or `[Point]`. |
| `shape` | A user-defined record. See [Shapes](/language/shapes/). |

## Annotations and inference

A type is usually inferred from the value. Add an annotation when you want to state it, or when it cannot be worked
out, as with an empty array ([E0305](/reference/error-codes/#e0305)).

```garud
task main() {
    keep count = 3               // inferred: int
    keep ratio: float = 0.5      // annotated
    keep names: [string] = []    // annotation required for an empty array
    write(count); write(ratio); write(names)
}
```

## No implicit conversions

Garud never converts between types for you. Mixing types is an error, so the intent is always visible.

```garud
keep a: float = 1            // error E0301: expected `float`, found `int`
keep b = 1 + 2.0             // error E0302: `int` + `float`
keep c = "n = " + 5          // error E0302: `string` + `int`
```

## Conversions with `as`

```garud
keep a = 1 as float          // 1.0
keep b = "n = " + 5 as string
keep c = "42" as int + 1     // 43
```

| From | To | Notes |
| --- | --- | --- |
| `int` | `float` | |
| `float` | `int` | A NaN, infinite or too-large value is [E0509](/reference/error-codes/#e0509). |
| `bool` | `int` | |
| `int`, `float`, `bool` | `string` | |
| `string` | `int`, `float` | Invalid text is [E0505](/reference/error-codes/#e0505). Spaces are not accepted. |

Any other conversion is [E0304](/reference/error-codes/#e0304). To turn an `int` into a `bool`, compare instead:
`n != 0`. Converting a value to its own type is also an error.

## Equality and ordering

- `==` and `!=` work on any two values of the **same type**, including arrays and shapes.
- `<`, `<=`, `>` and `>=` work on `int`, `float` and `string`.
- Comparisons do not chain. Write `1 < x and x < 10`, not `1 < x < 10`
  ([E0116](/reference/error-codes/#e0116)).

## No truthy values

Conditions must be `bool`. A number or string is never treated as true or false
([E0308](/reference/error-codes/#e0308)).

```garud
when count != 0 { write("not empty") }   // ok
when count { }                            // error E0308
```
