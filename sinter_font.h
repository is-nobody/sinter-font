// sinter_font.h
// Public C API of the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_FONT_H
#define SINTER_FONT_H

#ifdef __cplusplus
extern "C" {
#endif

// builds every glyph and writes a TrueType file to output_path; returns 0 on success
int sinter_font_build(const char *output_path);

// returns the version string of the builder, e.g. "27.03"
const char *sinter_font_version(void);

#ifdef __cplusplus
}
#endif

#endif
