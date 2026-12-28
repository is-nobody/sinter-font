// source/table/cyr_table.h
// Cyrillic compose table for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

// one cyrillic entry: target codepoint, base letter and single combining mark
typedef struct { int cp; int base; int mark; } CyrEntry;

static const CyrEntry CYRC[] = {
    {0x0419, 0x0418, 0x0306},
    {0x0439, 0x0438, 0x0306},
    {0x0401, 0x0415, 0x0308},
    {0x0451, 0x0435, 0x0308},
    {0x0407, 0x0406, 0x0308},
    {0x0457, 0x0456, 0x0308},
};
#define N_CYRC ((int)(sizeof CYRC / sizeof CYRC[0]))
