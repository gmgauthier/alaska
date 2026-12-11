# Alaska

**Vended by Grok Build**

![Alaska on LCOS](brand/screenshot-startup.png)

A **Windows 3.1 Klondike Solitaire** for The Lunduke Computer Operating System (LCOS).

Binary: `alaska`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

![In play](brand/screenshot-in-play.png)

![Deck](brand/screenshot-deck.png)

## Status

**1.0.0** is the finished Klondike window. See [DEVELOPMENT.md](DEVELOPMENT.md) and [INSTALL.md](INSTALL.md).

| Doc | What |
|---|---|
| [DEVELOPMENT.md](DEVELOPMENT.md) | Rules, scoring, window, and the M0–M4 milestone plan |

## Build

```
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev clang-format cppcheck
meson setup build
meson compile -C build
meson test -C build
./build/alaska
```

PR lint gate: `./scripts/lint.sh` (CI runs this; no `--fix`). Format `src/` locally with `./scripts/lint.sh --fix`.

## License

[The Unlicense](https://unlicense.org). See [UNLICENSE](UNLICENSE).
