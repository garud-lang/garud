---
title: Control flow
description: when and otherwise, during, repeat, each with to and through, stop and skip.
---

## `when` and `otherwise`

`when` runs a block only if its condition is `yes`. Chain alternatives with `otherwise when`, and finish with `otherwise`. The condition must be a
`bool` ([E0308](/reference/error-codes/#e0308)).

```garud
task sign(n: int) gives int {
    when n > 0 {
        yield 1
    } otherwise when n < 0 {
        yield -1
    } otherwise {
        yield 0
    }
}

task main() {
    write(sign(-9))   // -1
    write(sign(0))    // 0
}
```

## `during`

`during` repeats while its condition is `yes`.

```garud
task main() {
    var k = 0
    during k < 3 {
        k += 1
    }
    write(k)   // 3
}
```

## `repeat`

`repeat` loops forever. Leave it with `stop`.

```garud
task first_multiple(n: int) gives int {
    var i = 0
    repeat {
        i += 1
        when i % n == 0 { stop }
    }
    yield i
}
```

## `each`

`each` walks a range or an array. It declares an immutable loop variable.

```garud
task main() {
    each i in 0 to 3 { show(i as string + " ") }        // 0 1 2
    write()
    each i in 0 through 3 { show(i as string + " ") }   // 0 1 2 3
    write()
}
```

| Form | Meaning |
| --- | --- |
| `a to b` | from `a` up to, but **excluding**, `b` |
| `a through b` | from `a` up to and **including** `b` |

A range whose start is not below its end runs zero times, so `each i in 5 to 2` never executes. Ranges are safe at the
edge of `int`: `each i in 9223372036854775806 through 9223372036854775807` finishes normally.

`each x in array` iterates over a **snapshot** of the array, so changing the array inside the loop does not change
which items are visited.

## `stop` and `skip`

`stop` leaves the innermost loop. `skip` jumps to its next iteration. Using either outside a loop is
[E0402](/reference/error-codes/#e0402).

```garud
task main() {
    var s = 0
    each i in 0 through 5 {
        when i == 3 { skip }
        s += i
    }
    write(s)   // 12
}
```

## Return paths

A task with a return type must `yield` on every path ([E0403](/reference/error-codes/#e0403)). See
[Tasks](/language/tasks/).
