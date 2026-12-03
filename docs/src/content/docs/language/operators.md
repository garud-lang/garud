---
title: Operators
description: Arithmetic, comparison, logical, assignment and cast operators, with precedence.
---

## Arithmetic

| Operator | Meaning | Operands |
| --- | --- | --- |
| `+` | add, or join two strings | two `int`, two `float`, or two `string` |
| `-` `*` `/` | subtract, multiply, divide | two `int` or two `float` |
| `%` | remainder | two `int` |
| `-x` | negate | `int` or `float` |

Both operands must have the same type. `1 + 2.0` is [E0302](/reference/error-codes/#e0302); convert one side with
`as`.

```garud
task main() {
    write(7 / 2)              // 3  (integer division)
    write(7 % 3)              // 1
    write(7 as float / 2.0)   // 3.5
    write("a" + "b")          // ab
}
```

Integer overflow stops the program with [E0502](/reference/error-codes/#e0502) instead of wrapping. Dividing by zero
is [E0501](/reference/error-codes/#e0501), for `float` as well as `int`. `x % -1` is `0`.

## Comparison

`==` `!=` `<` `<=` `>` `>=` produce a `bool`. `==` and `!=` work on any two values of the same type. The ordering
operators work on `int`, `float` and `string`. Comparisons do not chain
([E0116](/reference/error-codes/#e0116)).

## Logical

`and`, `or` and `not` operate on `bool` only. `and` and `or` **short-circuit**: the right side runs only when it can
change the result.

```garud title="shortcircuit.grd"
task boom() gives bool { write("boom"); yield yes }

task main() {
    when no and boom() { write("x") }      // boom() is never called
    when yes or boom() { write("ok") }     // boom() is never called
}
```

## Assignment

`=`, `+=`, `-=`, `*=`, `/=` and `%=` assign to a `var`, an array item or a shape field.

## Cast

`value as Type` converts a value. See [Types](/language/types/#conversions-with-as).

## Precedence

From loosest to tightest binding:

| Level | Operators |
| --- | --- |
| 1 | `or` |
| 2 | `and` |
| 3 | `==` `!=` `<` `<=` `>` `>=` |
| 4 | `+` `-` |
| 5 | `*` `/` `%` |
| 6 | `as` |
| 7 | unary `-` and `not` |

Because `as` binds tighter than comparison, `choice as int == 5` reads as `(choice as int) == 5`. Use parentheses
whenever the grouping is not obvious.
