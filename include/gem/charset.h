/*
 * Declares GEM's character-set helpers. Classic GEM text is 8-bit and this
 * port defines it as the Atari ST/TT (TOS) character set, the encoding of
 * the bundled AtariSTHigh system font. Applications that opt into the
 * UTF-8 text extension (gem/text.h) use UTF-8 instead. These helpers convert
 * between the two and walk UTF-8 strings by code point without allocating.
 *
 * Lengths and positions are byte counts throughout, as in the AES API.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_CHARSET_H
#define GEM_CHARSET_H

#include <stddef.h>
#include <stdint.h>

/* Text encodings understood by AES and VDI. */
#define GEM_CHARSET_ATARI 0
#define GEM_CHARSET_UTF8 1

/* Returned by the strict decoder for malformed or truncated UTF-8. */
#define GEM_UTF8_INVALID 0xffffffffu

/* Longest UTF-8 encoding of one Unicode scalar value. */
#define GEM_UTF8_MAX 4u

/*
 * Returns the Unicode scalar value of an Atari ST character. Every byte has
 * a mapping; bytes 0x00-0x7f are ASCII/control characters.
 */
uint32_t gem_charset_atari_to_unicode(unsigned char ch);

/*
 * Returns the Atari ST byte for a Unicode scalar value, or 0 when the
 * character set has no such character. U+0000 also returns 0.
 */
unsigned char gem_charset_unicode_to_atari(uint32_t codepoint);

/*
 * Encodes one Unicode scalar value as UTF-8 into out (at least
 * GEM_UTF8_MAX bytes, not terminated). Returns the byte count, or 0 for
 * surrogates and values above U+10FFFF.
 */
size_t gem_utf8_encode(uint32_t codepoint, char out[GEM_UTF8_MAX]);

/*
 * Strictly decodes the code point starting at text (length bytes are
 * readable). Stores the sequence length in used (1 for an invalid byte)
 * and returns GEM_UTF8_INVALID for malformed, overlong or surrogate input.
 */
uint32_t gem_utf8_decode(const char *text, size_t length, size_t *used);

/*
 * Decodes one character of text in the given GEM_CHARSET_* encoding.
 * UTF-8 decoding is lenient: a byte that does not start a valid sequence
 * is read as an Atari ST character, so legacy text stays legible. Stores
 * the consumed byte count (at least 1 when length > 0) in used.
 */
uint32_t gem_text_decode(const char *text, size_t length, int encoding,
                         size_t *used);

/* Returns non-zero when length bytes of text are entirely valid UTF-8. */
int gem_utf8_valid(const char *text, size_t length);

/*
 * Returns the byte index of the character boundary before index in a UTF-8
 * string (0 at the start). Continuation bytes are skipped.
 */
size_t gem_utf8_prev(const char *text, size_t index);

/*
 * Returns the byte index of the character boundary after index in a UTF-8
 * string of length bytes (length at the end).
 */
size_t gem_utf8_next(const char *text, size_t length, size_t index);

/* Returns the number of characters in a NUL-terminated UTF-8 string. */
size_t gem_utf8_count(const char *text);

/*
 * Converts NUL-terminated Atari ST text to UTF-8 in out (out_size bytes,
 * always terminated when out_size > 0). Stops before a character that does
 * not fit. Returns the number of bytes written, excluding the terminator.
 */
size_t gem_charset_atari_to_utf8(const char *text, char *out, size_t out_size);

/*
 * Converts NUL-terminated UTF-8 to Atari ST text in out (always terminated
 * when out_size > 0). Characters missing from the Atari set, and malformed
 * bytes, become replacement (use '?' unless a caller needs another byte).
 * Returns the number of bytes written, excluding the terminator.
 */
size_t gem_charset_utf8_to_atari(const char *text, char *out, size_t out_size,
                                 char replacement);

#endif
