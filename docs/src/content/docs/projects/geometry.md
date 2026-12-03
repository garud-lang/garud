---
title: "Project: Geometry with shapes"
description: Model points and lines with shapes, compute squared distances, and compare values.
---

This project uses shapes to model geometry: a `Point`, a `Line` made of two points, and tasks that compute with them.

## What you will use

[Shapes](/language/shapes/), nested field access and update, [tasks](/language/tasks/), and the `and` / `not`
operators.

## The program

```garud title="geometry.grd"
shape Point {
    x: int,
    y: int,
}

shape Line {
    a: Point,
    b: Point,
}

task distance2(a: Point, b: Point) gives int {
    keep dx = a.x - b.x
    keep dy = a.y - b.y
    yield dx * dx + dy * dy
}

task length2(l: Line) gives int {
    yield distance2(l.a, l.b)
}

task main() {
    var l = Line { a: Point { x: 0, y: 0 }, b: Point { x: 3, y: 4 } }
    write(length2(l))                       // 25

    l.b.x += 3                              // update a nested field
    write(l)                                // Line { a: Point { x: 0, y: 0 }, b: Point { x: 6, y: 4 } }

    write(l.a == Point { x: 0, y: 0 })      // true
    write(length2(l) > 40 and not (l.a == l.b))
}
```

## How it works

1. `distance2` returns the **squared** distance. That keeps everything in `int` and avoids a square root, which
   would need `float`.
2. `Line` nests two `Point` values. Nested fields are read with `l.b.x` and updated the same way, through a `var`.
3. `==` compares two shapes of the same type field by field, so `l.a == Point { x: 0, y: 0 }` is a value comparison.
4. Passing `l` to `length2` passes a copy. Tasks cannot change the caller's shape by accident.

## Need the real distance?

`root` takes a `float`, so convert first:

```garud
task distance(a: Point, b: Point) gives float {
    yield root(distance2(a, b) as float)
}
```
