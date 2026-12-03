# Garud documentation

Documentation site for the Garud programming language, built with
[Astro Starlight](https://starlight.astro.build/) and managed with [Bun](https://bun.sh/).

> Garud is open source and in **beta**. Source: [github.com/garud-lang/garud](https://github.com/garud-lang/garud).

## Getting started

```sh
bun install
bun run dev        # http://localhost:4321
```

## Commands

| Command | Action |
| --- | --- |
| `bun install` | Install dependencies (creates `bun.lock`; commit it) |
| `bun run dev` | Start the local dev server |
| `bun run build` | Build the production site to `./dist/` (also builds the search index) |
| `bun run preview` | Preview the production build locally |
| `bun run astro ...` | Run Astro CLI commands such as `astro add` or `astro check` |

Starlight runs on Node by default. To run the dev server on the Bun runtime instead, use `bun --bun run dev`.

## Project layout

```text
.
├── astro.config.mjs               Starlight config, sidebar, Garud syntax highlighting
├── package.json
├── public/favicon.svg
└── src/
    ├── assets/                    Logo (light and dark)
    ├── content/docs/              All pages (.md and .mdx)
    │   ├── index.mdx              Landing page
    │   ├── getting-started/
    │   ├── language/              Syntax, types, variables, operators, control flow, tasks, shapes, arrays
    │   ├── examples/
    │   ├── projects/
    │   ├── reference/             Keywords, built-ins, rules, CLI, diagnostics, error codes
    │   └── project/beta.md
    ├── grammars/garud.tmLanguage.json   Same grammar as the VS Code extension
    └── styles/custom.css          Theme colors
```

## Writing docs

- Fence Garud code with ` ```garud `. Highlighting uses the grammar in `src/grammars`.
- Add a file title with ` ```garud title="router.grd" `.
- New pages must be added to the `sidebar` in `astro.config.mjs`.
- Use `.mdx` only when you need Starlight components. In MDX, literal `{` and `<` outside code must be escaped.
- `reference/error-codes.md` is generated from the compiler's `explain.cpp`. If error codes change, regenerate it.

## Before launch

- Set `site` in `astro.config.mjs` to the production URL.
- Fonts (Alegreya, Atkinson Hyperlegible, JetBrains Mono) load from Google Fonts; self-host them if you need an offline or privacy-strict build.

## Design

The theme is **Ember & Obsidian**, defined in `src/styles/custom.css` (page, text and aside colors) and
`astro.config.mjs` (code themes).

| Name | Hex | Role |
| --- | --- | --- |
| Obsidian | `#171513` | Dark background |
| Garuda Ember | `#E85D2A` | Logo, links, active states |
| Temple Gold | `#F2B84B` | Inline code, keywords, highlights |
| Manuscript | `#F3EBDD` | Text on dark, background on light |
| Forest Jade | `#477C72` | Types, notes, success |

Light mode uses darker text variants (`#B23E12`, `#8A5A0A`, `#3A6A61`) so every text pair meets WCAG AA.
The emblem lives in `src/assets/` (`garud-emblem.png` for the landing page, `garud-mark.png` for the header);
`public/favicon.svg` is the emblem on an obsidian badge.
