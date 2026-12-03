---
title: Examples
description: Short, runnable Garud programs that show the language in practice.
---

Every example here runs as written. Save it to a `.grd` file and run it with `garud file.grd`. For longer
walkthroughs see [Projects](/projects/route-handler/).

## Hello, world

```garud title="hello.grd"
task main() {
    write("Hello, Garud!")
}
```

## Sum a range

```garud title="sum.grd"
task main() {
    var sum = 0

    each i in 1 through 5 {
        sum += i
    }

    show("Sum: ")
    write(sum)
}
```

```text
Sum: 15
```

## FizzBuzz

```garud title="fizzbuzz.grd"
task main() {
    each n in 1 through 15 {
        when n % 15 == 0 {
            write("FizzBuzz")
        } otherwise when n % 3 == 0 {
            write("Fizz")
        } otherwise when n % 5 == 0 {
            write("Buzz")
        } otherwise {
            write(n)
        }
    }
}
```

## Fibonacci

```garud title="fib.grd"
task fib(n: int) gives int {
    when n < 2 { yield n }
    yield fib(n - 1) + fib(n - 2)
}

task main() {
    each i in 0 to 10 {
        show(fib(i) as string + " ")
    }
    write()
}
```

```text
0 1 1 2 3 5 8 13 21 34
```

## Reading input

```garud title="echo.grd"
task main() {
    keep a = read()
    keep b = read()
    write(a + "," + b)
}
```

```sh
printf 'x\ny\n' | garud echo.grd
```

## Shapes and arrays together

```garud title="points.grd"
shape Point { x: int, y: int }

task main() {
    var points: [Point] = []
    each i in 0 to 3 {
        append(points, Point { x: i, y: i * i })
    }
    write(points)
    write(size(points))
}
```

## Short-circuit evaluation

`and` and `or` only evaluate the right side when needed, so a guard can protect an unsafe check.

```garud title="guard.grd"
task main() {
    keep xs: [int] = []
    when size(xs) > 0 and xs[0] == 1 {
        write("starts with 1")
    } otherwise {
        write("empty or different")
    }
}
```

## What goes wrong, and how Garud tells you

```garud title="bad.grd"
task main() {
    keep age: int = "five"
}
```

```text
error[E0301]: mismatched types
 --> bad.grd:2:21
  |
2 |     keep age: int = "five"
  |                     ^^^^^^ expected `int`, found `string`
  = explain: run `garud --explain E0301` for details
```
