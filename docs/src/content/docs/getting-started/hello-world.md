---
title: Hello, world
description: Write, check and run your first Garud program, and learn the core of the language in five minutes.
---

## Your first program

Create a file named `hello.grd`:

```garud title="hello.grd"
task main() {
    write("Hello, Garud!")
}
```

Run it:

```sh
garud hello.grd
```

```text
Hello, Garud!
```

Every program starts at `task main()`. It must exist, take no parameters and return nothing
([E0208](/reference/error-codes/#e0208)).

## Check without running

`--check` parses and type-checks a file and stops before running it. It exits with status `0` when the program is
valid. Editors use this for live errors.

```sh
garud --check hello.grd
```

## A five-minute tour

```garud title="tour.grd"
shape Point { x: int, y: int }                  // a user-defined type

task dist2(a: Point, b: Point) gives int {      // `gives` declares the return type
    keep dx = a.x - b.x                         // `keep` is immutable
    keep dy = a.y - b.y
    yield dx * dx + dy * dy                     // `yield` returns a value
}

task main() {
    var total = 0                               // `var` is mutable
    each i in 1 through 5 {                     // `through` includes 5
        total += i
    }
    show("Sum: ")                               // `show` prints without a newline
    write(total)                                // `write` prints with a newline

    when total > 10 and not (total == 99) {     // `when` branches; `and`, `or`, `not` are words
        write("big")
    } otherwise {
        write("small")
    }

    write(dist2(Point { x: 0, y: 0 }, Point { x: 3, y: 4 }))
}
```

```text
Sum: 15
big
25
```

## Reading input

`read()` returns one line from standard input as a `string`. Convert it with `as`.

```garud title="double.grd"
task main() {
    show("Number: ")
    keep n = read() as int
    write(n * 2)
}
```

```sh
echo 21 | garud double.grd
```

If there is no more input, `read()` stops the program with [E0508](/reference/error-codes/#e0508). Converting text
that is not a number stops it with [E0505](/reference/error-codes/#e0505).

## Where to next

- Learn each part in the [language guide](/language/syntax/).
- Build something real in [Projects](/projects/route-handler/).
