---
title: Tasks
description: Declaring tasks (functions), parameters, return types with gives, and yield.
---

A **task** is Garud's function. Tasks are declared at the top level of a file.

## Declaring a task

```garud
task add(a: int, b: int) gives int {
    yield a + b
}

task greet(name: string) {
    write("Hello, " + name)
}

task main() {
    write(add(2, 3))     // 5
    greet("Garud")        // Hello, Garud
}
```

- Parameters are written `name: Type`, separated by commas.
- `gives Type` declares the return type. Without it, the task returns nothing.
- `yield value` returns a value. Plain `yield` leaves a task that returns nothing.

## The `main` task

Execution starts at `task main()`. It must exist, take no parameters and return nothing
([E0208](/reference/error-codes/#e0208)).

## Returning on every path

A task with a return type must return a value on every path.

```garud
task sign(n: int) gives int {
    when n > 0 { yield 1 }
    when n < 0 { yield -1 }
}                               // error E0403: what if n == 0?
```

Add a final `yield`, or an `otherwise` branch that yields.

## Tasks that return nothing

The result of a task without a return type cannot be stored, printed or passed on
([E0306](/reference/error-codes/#e0306)). A `yield` must match the declared type
([E0310](/reference/error-codes/#e0310)).

## Calling tasks

Calls must pass exactly the declared number of arguments ([E0303](/reference/error-codes/#e0303)), and each argument
must have the declared type. Only task names can be called. There are no function values
([E0119](/reference/error-codes/#e0119)).

## Parameters are values

Parameters are immutable. Declare one `var` to get a mutable local copy. Because arrays and shapes have
[value semantics](/language/variables/#value-semantics), the caller's value is never changed.

```garud
task bump(var xs: [int]) gives [int] {
    xs[0] += 100
    yield xs
}
```

## Recursion

Tasks can call themselves. The call depth is limited to **1000**; going deeper stops the program with
[E0507](/reference/error-codes/#e0507), which usually means a base case is missing.

```garud
task fib(n: int) gives int {
    when n < 2 { yield n }
    yield fib(n - 1) + fib(n - 2)
}
```

## Names

Task names must be unique, and cannot match a shape name ([E0204](/reference/error-codes/#e0204)) or a built-in
([E0207](/reference/error-codes/#e0207)).
