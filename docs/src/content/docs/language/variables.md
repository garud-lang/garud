---
title: Variables
description: keep and var bindings, no shadowing, and value semantics for arrays and shapes.
---

## `keep` and `var`

A binding created with `keep` is immutable. A binding created with `var` can be assigned again.

```garud
task main() {
    keep limit = 10        // immutable
    var count = 0          // mutable
    count += 1
    write(count)
}
```

Assigning to a `keep` binding is [E0401](/reference/error-codes/#e0401):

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
```

Function parameters and `each` loop variables are immutable too. A parameter can be declared `var` to get a mutable
local copy. The built-ins `append` and `take` change their array, so they also need a `var`.

## Assignment operators

`=`, `+=`, `-=`, `*=`, `/=` and `%=`. The target must be a variable, an array item such as `a[i]`, or a field such as
`p.x` ([E0117](/reference/error-codes/#e0117)).

## No shadowing

A name already declared in a task, including parameters and loop variables, cannot be declared again
([E0205](/reference/error-codes/#e0205)). Pick a new name, or declare the first one with `var` and assign to it.

```garud
keep x = 1
keep x = 2      // error E0205

var y = 1
y = 2           // ok
```

## Scope

A variable is visible after its declaration, inside the block where it was declared. Tasks cannot see each other's
variables ([E0201](/reference/error-codes/#e0201)).

## Value semantics

Arrays and shapes are **values**. Assigning one, or passing it to a task, makes an independent copy. Changing the copy
never changes the original, so there is no hidden aliasing.

```garud title="value_semantics.grd"
task change(var a: [int]) { a[0] = 99 }

shape B { v: [int] }

task main() {
    var x = [1, 2, 3]
    keep y = x            // y is a copy
    x[0] = 5
    change(y)             // the task changes its own copy
    write(x)              // [5, 2, 3]
    write(y)              // [1, 2, 3]

    var b = B { v: [1] }
    keep c = b
    append(b.v, 2)
    write(b)              // B { v: [1, 2] }
    write(c)              // B { v: [1] }
}
```
