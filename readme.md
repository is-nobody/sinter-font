<div align="center">
  <picture>
    <img alt="Sinter Font" src="resources/logo-sinter-font.svg" width="50%">
  </picture>
</div>

---

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Sinter Version](https://img.shields.io/badge/Sinter_Font-27.03-blue)](https://github.com/is-nobody/sinter-language)
![Available](https://img.shields.io/badge/Available-C99%20compiler-red)

This is the official repository for [Sinter Font](https://github.com/is-nobody/sinter-font):
the font that ships with [Sinter UI](https://github.com/is-nobody/sinter-ui).

## Why Sinter Font?
- **Pure C99:** the builder needs a C99 compiler and the C math library, and nothing else.

- **Built from geometry, not traced:** every glyph is defined as a few centre-lines, stroked, united and softened in code. Nothing is read from another font.

- **Full TrueType output:** quadratic outlines, composite accented letters, a GPOS kerning table and a GSUB `ccmp` table for decomposed (NFD) text.

- **Fast:** the full font builds in about two seconds on one core.

## Quick Start
### Build
```bash
cmake -S . -B build/ -DCMAKE_BUILD_TYPE=Release
cmake --build build/ --parallel
```

### Write the font
```bash
./build/sinter-font sinter-font.ttf
```

The path is optional; the default is `sinter-font.ttf` in the current directory.

### Install
```bash
cmake --install build/ --prefix /usr/local
```

Installs the `sinter-font` executable into `bin/`, `libsinter-font.a` into `lib/` and
`sinter_font.h` into `include/`.

### Using the API
```c
#include "sinter_font.h"

int main(void) {
    return sinter_font_build("sinter-font.ttf") == 0 ? 0 : 1;
}
```

Link against `libsinter-font.a` and the math library:

```bash
cc app.c -I/usr/local/include -L/usr/local/lib -lsinter-font -lm
```

`sinter_font_build()` writes the whole font in one call and returns `0` on success.

### Native architecture
```bash
cmake -S . -B build/ -DCMAKE_BUILD_TYPE=Release -DSINTERFONT_NATIVE_ARCH=ON
```

Faster on the machine it is built on, not portable to other CPUs.

## Documentation
The outline pipeline, from primitive to TrueType curve:

1. **Primitives.** Every stroke, disc, rounded dot and box becomes a set of convex pieces.
   Strokes use flat caps and round or mitre joins (mitre limit 6). Closed rings, such as
   the bowls of `b`, `d`, `o` and `p`, are joined at every vertex, including the seam where
   the ring closes.
2. **Union.** The pieces are united into one set of polygons (`source/poly/union.c`).
3. **Softening.** The union is simplified (tolerance 0.1), opened by 17 units and closed
   by 10 units (`source/poly/morph.c`). Each step is simplified again, so no sliver survives.
4. **Curves.** The outline is simplified (tolerance 3, or 4 for the strong glyphs), fitted
   with quadratic curves (`source/geometry/outline.c`) and written as TrueType
   (`source/ttf/ttf.c`).

The per-glyph definitions are in `source/glyph/`, the kerning and ccmp rules are in
`source/layout/`, and the dispatcher that assembles the font is `sinter_font.c`. The engine is
compiled once and linked into both the library and the `sinter-font` command-line tool.

## Getting Help
See [Issues](https://github.com/is-nobody/sinter-font/issues) for bug reports and feature requests.

## Contributing
Sinter Font is created and maintained by one person, but contributions are welcome!

Please see [contributing](contributing.md) and remember about [Code of Conduct](code_of_conduct.md).

## License
Sinter Font is distributed under the terms of the **MIT license**.

See [license](license) for details.
