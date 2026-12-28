// source/common/buf.h
// Grow-only byte buffer and big-endian writers for the Sinter font library
// https://github.com/is-nobody/sinter-font
// MIT license

#ifndef SINTER_BUF_H
#define SINTER_BUF_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// grow-only byte buffer; appended tables are written big-endian
typedef struct { unsigned char *d; size_t n, cap; } Buf;

// appends n raw bytes to the buffer, growing it as needed
static inline void buf_bytes(Buf *b, const void *p, size_t n) {
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2 + 256;
        b->d = realloc(b->d, b->cap);
    }
    memcpy(b->d + b->n, p, n);
    b->n += n;
}
static inline void u8(Buf *b, unsigned v) { unsigned char c = v & 0xFF; buf_bytes(b, &c, 1); }   // one byte
static inline void u16(Buf *b, unsigned v) { u8(b, v >> 8); u8(b, v); }                          // two bytes, big-endian
static inline void u32(Buf *b, uint32_t v) { u16(b, v >> 16); u16(b, v & 0xFFFF); }               // four bytes, big-endian
static inline void pad4(Buf *b) { while (b->n % 4) u8(b, 0); }                                   // zero-pad to a 4-byte boundary
static inline void buf_free(Buf *b) { free(b->d); b->d = NULL; b->n = b->cap = 0; }              // releases the storage

#endif
