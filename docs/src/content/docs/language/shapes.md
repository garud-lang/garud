---
title: Shapes
description: Defining and using shapes, Garud's record types, including nesting, equality and value semantics.
---

A **shape** groups named fields into one type. Shapes are declared at the top level.

## Declaring and creating

```garud
shape Point { x: int, y: int }

task main() {
    keep p = Point { x: 3, y: 4 }
    write(p.x)     // 3
    write(p)       // Point { x: 3, y: 4 }
}
```

A shape literal must give **every field exactly once**, in any order
([E0309](/reference/error-codes/#e0309)). Reading a field that does not exist is
[E0209](/reference/error-codes/#e0209).

## Updating fields

Fields are updated through a `var`, including nested fields.

```garud title="structs.grd"
shape Point { x: int, y: int }
shape Line { a: Point, b: Point }

task len2(l: Line) gives int {
    keep dx = l.b.x - l.a.x
    keep dy = l.b.y - l.a.y
    yield dx * dx + dy * dy
}

task main() {
    var l = Line { a: Point { y: 0, x: 0 }, b: Point { x: 3, y: 4 } }
    write(len2(l))                          // 25
    l.b.x += 3
    write(l)                                // Line { a: Point { x: 0, y: 0 }, b: Point { x: 6, y: 4 } }
    write(l.a == Point { x: 0, y: 0 })      // true
    keep empty: [Point] = []
    write(empty)                            // []
    write(size(empty))                      // 0
}
```

## Equality

`==` and `!=` compare two shapes of the same type field by field.

## Value semantics

Shapes are copied on assignment and when passed to tasks. See
[Variables](/language/variables/#value-semantics).

## Shapes cannot contain themselves

A shape that contains itself, directly or through other shapes, would need infinite memory
([E0210](/reference/error-codes/#e0210)). Break the cycle with an array.

```garud
shape Node { children: [Node] }     // ok
```

## Rules

- Shape names must be unique and cannot match a task name ([E0204](/reference/error-codes/#e0204)).
- Field names within a shape must be unique ([E0206](/reference/error-codes/#e0206)).
- A type name must be built in or declared with `shape` ([E0203](/reference/error-codes/#e0203)).
