---
title: "Project: Calculator"
description: An interactive command-line calculator that reads input, converts text to numbers and loops until you exit.
---

A menu-driven calculator. It exercises input, conversion with `as`, `repeat` loops, `stop` and `skip`, and a guard
against dividing by zero.

## What you will use

[`read()`](/reference/builtins/#input), [conversions](/language/types/#conversions-with-as),
[`repeat`, `stop` and `skip`](/language/control-flow/), and chained `when / otherwise when`.

## The program

```garud title="calculator.grd"
task main() {
    write("\n\t---- Calculator ----\n")

    repeat {
        write("\t1) Addition")
        write("\t2) Subtraction")
        write("\t3) Division")
        write("\t4) Multiplication")
        write("\t5) Exit")

        show("\n\tEnter your choice: ")
        var choice = read()

        when choice as int == 5 {
            write("Goodbye!")
            stop;
        } otherwise when choice as int < 1 or choice as int > 5 {
            write("Invalid choice!")
            skip;
        }

        show("\n\tEnter n1: ")
        var n1 = read()

        show("\tEnter n2: ")
        var n2 = read()

        when choice as int == 1 {
            write("Result: ")
            write(n1 as float + n2 as float)

        } otherwise when choice as int == 2 {
            write("Result: ")
            write(n1 as float - n2 as float)

        } otherwise when choice as int == 3 {
            when n2 as float == 0.0 {
                write("Error: Cannot divide by zero!")
            } otherwise {
                write("Result: ")
                write(n1 as float / n2 as float)
            }

        } otherwise when choice as int == 4 {
            write("Result: ")
            write(n1 as float * n2 as float)
        }
    }
}
```

## Run it

```sh
garud calculator.grd
```

You can also feed it input from a pipe. This runs a division of `10` by `0`, which prints the friendly error, and then exits:

```sh
printf '3\n10\n0\n5\n' | garud calculator.grd
```

## How it works

1. **The loop.** `repeat` runs the menu until the user picks `5`, which prints `Goodbye!` and leaves with `stop`.
2. **Validating the choice.** `choice as int < 1 or choice as int > 5` rejects other numbers, and `skip` returns to
   the top of the loop. Because `as` binds tighter than comparison, no parentheses are needed
   ([precedence](/language/operators/#precedence)).
3. **Reading numbers.** `read()` returns a `string`. `n1 as float` converts it, so `1.5` works as well as `2`.
4. **Dividing safely.** Division by zero is a runtime error ([E0501](/reference/error-codes/#e0501)), so the
   program tests `n2 as float == 0.0` first and prints a friendly message instead.

## Things to know

- Entering text that is not a number stops the program with [E0505](/reference/error-codes/#e0505).
- If input ends before the program expects it, `read()` stops with [E0508](/reference/error-codes/#e0508).

## Try changing it

- Add a **remainder** option. `%` only works on `int`, so convert with `as int`.
- Reuse `n1 as float` and `n2 as float` by storing them in `keep` bindings once.
