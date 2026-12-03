---
title: Built-in functions
description: Reference for show, write, size, append, take, read, root and magnitude.
---

Garud has eight built-in functions. Their names are reserved ([E0207](/reference/error-codes/#e0207)).

| Function | Returns | What it does |
| --- | --- | --- |
| `write(x)` | nothing | Print a value followed by a newline. `write()` prints only a newline. |
| `show(x)` | nothing | Print a value without a newline. |
| `size(x)` | `int` | Number of items in an array, or number of **bytes** in a string. |
| `append(a, x)` | nothing | Add an item to the end of a `var` array. |
| `take(a)` | item type | Remove and return the last item of a `var` array. |
| `read()` | `string` | Read one line from standard input. |
| `root(x)` | `float` | Square root. `x` must be a `float`. |
| `magnitude(x)` | same as `x` | Absolute value of an `int` or a `float`. |

## Printing

`write` and `show` accept any value, including arrays and shapes. Booleans print as `true` and `false`.

```garud
shape Point { x: int, y: int }

task main() {
    show("point: ")
    write(Point { x: 1, y: 2 })     // point: Point { x: 1, y: 2 }
    write([1, 2, 3])                // [1, 2, 3]
    write(yes)                      // true
}
```

## Arrays

```garud
task main() {
    var xs = [5, 2, 9]
    append(xs, 7)          // [5, 2, 9, 7]
    keep top = take(xs)    // 7
    write(size(xs))        // 3
}
```

`append` and `take` change their array, so it must be declared with `var`
([E0401](/reference/error-codes/#e0401)). `take` on an empty array is
[E0504](/reference/error-codes/#e0504).

## Input

```garud
task main() {
    show("Name: ")
    keep name = read()
    write("Hello, " + name)
}
```

`read()` stops the program with [E0508](/reference/error-codes/#e0508) when standard input is exhausted.

## Math

```garud
task main() {
    write(root(16.0))        // 4.0
    write(magnitude(-4))     // 4
    write(magnitude(-2.5))   // 2.5
}
```

`root` of a negative number is [E0506](/reference/error-codes/#e0506). Passing an `int` to `root` is a type error,
so convert it first: `root(n as float)`.
