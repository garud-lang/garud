<p align="center">
  <img src="assets/garud-emblem.png" alt="Garud" width="360">
</p>

# Garud

An experimental programming language exploring a modern approach to backend development.

Garud is statically typed, strict about what it accepts, and specific when something goes wrong. Source files use the
`.grd` extension.

```text
task main() {
    keep name = "Garud"
    write(name)
}
```


## Install

macOS / Linux:

```sh
curl -fsSL https://raw.githubusercontent.com/garud-lang/garud/main/scripts/install.sh | sh
```

Windows (PowerShell):

```powershell
irm https://raw.githubusercontent.com/garud-lang/garud/main/scripts/install.ps1 | iex
```

Or build from source (C++17 compiler and `make`):

```sh
git clone https://github.com/garud-lang/garud.git
cd garud
make && make test
./garud examples/sample.grd
```

Full documentation: see the `docs/` folder (Astro Starlight site). Garud is in beta.

## License

Apache License 2.0. See [LICENSE](LICENSE).
