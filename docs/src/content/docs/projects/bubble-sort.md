---
title: "Project: Bubble sort"
description: Sort an array in place with nested loops, then use take, size, magnitude and root.
---

A classic algorithm that shows `var` arrays, nested `each` loops, swapping through a temporary, and a few built-ins.

## What you will use

[Arrays](/language/arrays-and-strings/), [`each ... to`](/language/control-flow/), `keep` and `var`, and the
[built-ins](/reference/builtins/).

## The program

```garud title="sorting.grd"
task main() {
    var numbers = [5, 2, 9, 1, 7]
    keep n = size(numbers)

    each i in 0 to n {
        each j in 0 to n - 1 - i {
            when numbers[j] > numbers[j + 1] {
                keep temp = numbers[j]
                numbers[j] = numbers[j + 1]
                numbers[j + 1] = temp
            }
        }
    }

    write(numbers)
    keep top = take(numbers)
    write(top)
    write(size(numbers))
    write(magnitude(-4))
    write(magnitude(-2.5))
    write(root(16.0))
}
```

```text
[1, 2, 5, 7, 9]
9
4
4
2.5
4.0
```

## How it works

1. `numbers` is a `var` array so its items can be swapped. `n` never changes, so it is a `keep`.
2. The outer `each` makes `n` passes. The inner loop compares neighbors up to `n - 1 - i`, because the largest items
   have already settled at the end.
3. `each j in 0 to n - 1 - i` uses `to`, which **excludes** the end. That keeps `j + 1` inside the array and avoids
   [E0503](/reference/error-codes/#e0503).
4. After sorting, `take` removes and returns the last item, which is the largest.

## Wrap it in a task

Because arrays have [value semantics](/language/variables/#value-semantics), a task that sorts its parameter sorts a
copy. Return the result:

```garud
task sorted(var xs: [int]) gives [int] {
    keep n = size(xs)
    each i in 0 to n {
        each j in 0 to n - 1 - i {
            when xs[j] > xs[j + 1] {
                keep temp = xs[j]
                xs[j] = xs[j + 1]
                xs[j + 1] = temp
            }
        }
    }
    yield xs
}

task main() {
    keep original = [5, 2, 9, 1, 7]
    write(sorted(original))   // [1, 2, 5, 7, 9]
    write(original)           // [5, 2, 9, 1, 7]
}
```
