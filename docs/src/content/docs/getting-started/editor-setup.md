---
title: Editor setup
description: Install the Garud extension for VS Code and get highlighting, completion, formatting and live errors.
---

The `vscode-garud` extension adds first-class support for `.grd` files to Visual Studio Code.

## Features

- **Syntax highlighting** for the whole language, including string escapes.
- **Completion** (`Ctrl+Space`) for keywords, built-ins with argument placeholders, types, your own tasks, shapes and
  variables, fields after `.`, and field names inside `Point { ... }`.
- **Snippets** such as `task`, `taskg`, `main`, `shape`, `keep`, `var`, `when`, `whenelse`, `during`, `repeat`,
  `eachto`, `eachthrough`, `each`, `yield`, `write`, `show` and `bubblesort`.
- **Hover**, **signature help**, **outline** (shapes, fields, tasks) and **go to definition**.
- **Formatting** with Format Document, Format Selection or format on save. It fixes indentation and spacing,
  never joins or splits lines, and never changes what your code means.
- **Live errors** by running `garud --check` while you type. Each squiggle shows the `E0xxx` code and help text.
- Two commands: **Garud: Explain Error Code** and **Garud: Run Current File**.

## Setup

Live errors and the two commands need the compiler. [Install Garud](/getting-started/installation/) and either put
`garud` on your `PATH` or point the extension at it in your settings:

```json title="settings.json"
{
  "garud.executablePath": "/path/to/garud"
}
```

Everything else works without the compiler.

| Setting | Default | Purpose |
| --- | --- | --- |
| `garud.executablePath` | `garud` | Path to the `garud` executable. |
| `garud.diagnostics.enable` | `true` | Run `garud --check` while typing and show errors in the editor. |

Format on save, a tab size of 4 and spaces for indentation are enabled by default for `.grd` files.

## Install from a VSIX

The extension is built with [Bun](https://bun.sh/).

```sh
cd vscode-garud
bun install
bun run package
```

Then in VS Code open **Extensions** (`Ctrl+Shift+X`), choose **...** then **Install from VSIX...**, and pick
`garud-language-0.1.0.vsix`.

For development, open the `vscode-garud` folder in VS Code and press `F5`.

## Run the extension tests

```sh
bun run test
```

When `../garud` has been built, the formatter test also formats every file in `tests/cases` and `examples` and checks
that each formatted file behaves exactly like the original.
