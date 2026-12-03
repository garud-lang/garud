---
title: Introduction
description: What Garud is, who it is for, and what the beta includes.
---

Garud is a statically typed language built for the backend. It favors programs that are easy to read, strict about
what they accept, and explicit and specific when something goes wrong.

:::caution[Beta]
Garud is **open source** and in **beta**. Syntax, built-ins and tooling can still change before a stable
release. See [Beta status](/project/beta/) for what that means in practice.
:::

## What you get today

The beta ships the core language and its toolchain:

- **A statically typed language** with `int`, `float`, `bool`, `string`, arrays and user-defined `shape` types.
- **A compiler front end and interpreter** implemented in C++17. Programs are parsed, fully checked, and then run by
  a tree-walking interpreter.
- **Precise diagnostics** with source spans, help text and 49 stable error codes, from `E0101` to `E0509`.
- **A command-line tool**, `garud`, that runs programs, checks them without running, and explains error codes.
- **A VS Code extension** with highlighting, snippets, completion, formatting and live errors.

## Design principles

Garud's rules are deliberately few and uniform. Each one removes a category of mistake.

| Principle | What it means in Garud |
| --- | --- |
| Explicit over implicit | No implicit conversions. Use `as` to convert, for example `n as float`. |
| Immutable by default | `keep` creates a binding that cannot change. Use `var` when you need mutation. |
| No hidden aliasing | Arrays and shapes have value semantics. Assigning or passing one copies it. |
| One way to say it | Conditions must be `bool`. Comparisons do not chain. Shadowing is rejected. |
| Fail explicitly | Overflow, out-of-range indexes and bad conversions stop the program with a coded error. |

## A first look

```garud title="hello.grd"
shape Point { x: int, y: int }

task dist2(a: Point, b: Point) gives int {
    keep dx = a.x - b.x
    keep dy = a.y - b.y
    yield dx * dx + dy * dy
}

task main() {
    var xs: [int] = []
    each i in 0 to 5 { append(xs, i * i) }   // `to` excludes 5, `through` includes it
    write(xs)                                 // [0, 1, 4, 9, 16]
    write(dist2(Point { x: 0, y: 0 }, Point { x: 3, y: 4 }))   // 25
}
```

## About the name

Garuda is the king of birds in Hindu, Buddhist and Jain tradition: the swift, tireless mount of Vishnu, and the
natural enemy of serpents. The language borrows the name for what it aims to be in backend work: fast to read, quick to
act, and unforgiving of the things that creep in unnoticed. The `.grd` extension is short for Garud.

## Next steps

1. [Install Garud](/getting-started/installation/) by building it from source.
2. Write and run [your first program](/getting-started/hello-world/).
3. Set up your [editor](/getting-started/editor-setup/).
4. Read the [language guide](/language/syntax/).
