---
title: Keywords
description: Every Garud keyword and what it does.
---

Keywords are reserved and cannot be used as names ([E0207](/reference/error-codes/#e0207)).

| Garud | Meaning |
| --- | --- |
| `task` | declares a task (a function) |
| `shape` | declares a shape (a record type) |
| `keep` | creates an immutable binding |
| `var` | creates a mutable binding |
| `when` / `otherwise` | conditional branches (`otherwise when` chains another condition) |
| `during` | loop while a condition holds |
| `repeat` | loop until `stop` |
| `each x in ...` | loop over a range or an array |
| `yield` | return a value from a task |
| `stop` / `skip` | leave the loop / go to the next iteration |
| `yes` / `no` | the two `bool` values |
| `and` / `or` / `not` | logical operators |
| `gives` | declares a task's return type |
| `to` / `through` | exclusive / inclusive range |
| `as` | explicit conversion |

## Built-in type names

`int`, `float`, `bool` and `string` are reserved type names.

## Learn more

- [Control flow](/language/control-flow/) for `when`, `otherwise`, `during`, `repeat`, `each`, `stop` and `skip`
- [Tasks](/language/tasks/) for `task`, `gives` and `yield`
- [Variables](/language/variables/) for `keep` and `var`
- [Shapes](/language/shapes/) for `shape`
