---
title: Arrays and strings
description: Working with arrays, strings, indexing, append and take.
---

## Arrays

An array `[T]` holds items of one type. Indexes start at `0`.

```garud
task main() {
    var xs = [5, 2, 9]
    write(xs[0])        // 5
    xs[1] = 4
    append(xs, 7)       // add to the end
    keep last = take(xs)
    write(last)         // 7
    write(size(xs))     // 3
}
```

| Operation | Meaning |
| --- | --- |
| `xs[i]` | read an item |
| `xs[i] = v` | replace an item (needs `var`) |
| `size(xs)` | number of items |
| `append(xs, v)` | add to the end (needs `var`) |
| `take(xs)` | remove and return the last item (needs `var`) |

An index that is negative or not less than the length is [E0503](/reference/error-codes/#e0503). `take` on an empty
array is [E0504](/reference/error-codes/#e0504).

An empty array needs an annotation so its item type is known:

```garud
keep xs: [int] = []
```

### Nested arrays

```garud
task main() {
    var grid = [[1], [2]]
    grid[1][0] = 7
    write(grid)         // [[1], [7]]
}
```

Arrays are values. Assigning one makes a copy; see [Variables](/language/variables/#value-semantics).

## Strings

Strings are immutable text in double quotes.

```garud
task main() {
    keep s = "hello"
    write(size(s))              // 5, counted in bytes
    write(s[1])                 // e
    write(s + ", world")        // hello, world
    write("n = " + 42 as string)
}
```

- `+` joins two strings. Convert other values first with `as string`.
- `size` counts **bytes**, not characters.
- A string cannot be modified in place. `s[0] = "a"` is [E0404](/reference/error-codes/#e0404); build a new string
  instead.
- Strings compare with `==`, `!=`, `<`, `<=`, `>` and `>=`.
- Converting text to a number with `as int` or `as float` stops with [E0505](/reference/error-codes/#e0505) when the
  text is not a valid number.
