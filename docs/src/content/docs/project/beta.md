---
title: Beta status
description: What Garud's beta means, what is available now, and what to expect while it is in beta.
---

:::caution[Garud is in beta]
Garud is **open source** and in **beta**. It is being built as a language for the **backend**. This page
explains what that means for you today.
:::

## What is available now

- The core language: tasks, shapes, arrays, strings, control flow and a strict type checker
- The `garud` command-line tool, including `--check`, `--explain` and `--codes`
- 49 stable error codes with long explanations
- A VS Code extension with highlighting, completion, formatting and live errors
- A test suite of 57 cases

## What to expect during the beta

- **Things can change.** This is the first release, so syntax, built-ins and tooling may still change before
  a stable release.
- **Error codes are meant to be stable.** Codes from `E0101` to `E0509` are the reference for every diagnostic.
- **Documentation tracks the language.** These pages describe the current beta as built from source.
- **Install it your way.** Use a one-line installer or a package manager, or build `garud` from source. See
  [Installation](/getting-started/installation/).

## Open source

Garud is open source under the Apache License 2.0. The source lives at
[github.com/garud-lang/garud](https://github.com/garud-lang/garud), together with the license. Releases are published at
[github.com/garud-lang/garud/releases](https://github.com/garud-lang/garud/releases). Issues and pull requests are welcome.

## Project tooling

The documentation site and the VS Code extension use [Bun](https://bun.sh/) as their package manager.
