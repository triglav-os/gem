/*
 * Implements the Atari ST character set and UTF-8 helpers declared in
 * gem/charset.h. The upper-half table is the Unicode Consortium mapping
 * VENDORS/MISC/ATARIST.TXT (table version 1.3); the lower half is ASCII.
 * The decoder rejects overlong forms, surrogates and values past U+10FFFF.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "gem/charset.h"

static const uint16_t g_atari_upper[128] = {
    0x00c7u, 0x00fcu, 0x00e9u, 0x00e2u, 0x00e4u, 0x00e0u, 0x00e5u, 0x00e7u,
    0x00eau, 0x00ebu, 0x00e8u, 0x00efu, 0x00eeu, 0x00ecu, 0x00c4u, 0x00c5u,
    0x00c9u, 0x00e6u, 0x00c6u, 0x00f4u, 0x00f6u, 0x00f2u, 0x00fbu, 0x00f9u,
    0x00ffu, 0x00d6u, 0x00dcu, 0x00a2u, 0x00a3u, 0x00a5u, 0x00dfu, 0x0192u,
    0x00e1u, 0x00edu, 0x00f3u, 0x00fau, 0x00f1u, 0x00d1u, 0x00aau, 0x00bau,
    0x00bfu, 0x2310u, 0x00acu, 0x00bdu, 0x00bcu, 0x00a1u, 0x00abu, 0x00bbu,
    0x00e3u, 0x00f5u, 0x00d8u, 0x00f8u, 0x0153u, 0x0152u, 0x00c0u, 0x00c3u,
    0x00d5u, 0x00a8u, 0x00b4u, 0x2020u, 0x00b6u, 0x00a9u, 0x00aeu, 0x2122u,
    0x0133u, 0x0132u, 0x05d0u, 0x05d1u, 0x05d2u, 0x05d3u, 0x05d4u, 0x05d5u,
    0x05d6u, 0x05d7u, 0x05d8u, 0x05d9u, 0x05dbu, 0x05dcu, 0x05deu, 0x05e0u,
    0x05e1u, 0x05e2u, 0x05e4u, 0x05e6u, 0x05e7u, 0x05e8u, 0x05e9u, 0x05eau,
    0x05dfu, 0x05dau, 0x05ddu, 0x05e3u, 0x05e5u, 0x00a7u, 0x2227u, 0x221eu,
    0x03b1u, 0x03b2u, 0x0393u, 0x03c0u, 0x03a3u, 0x03c3u, 0x00b5u, 0x03c4u,
    0x03a6u, 0x0398u, 0x03a9u, 0x03b4u, 0x222eu, 0x03c6u, 0x2208u, 0x2229u,
    0x2261u, 0x00b1u, 0x2265u, 0x2264u, 0x2320u, 0x2321u, 0x00f7u, 0x2248u,
    0x00b0u, 0x2219u, 0x00b7u, 0x221au, 0x207fu, 0x00b2u, 0x00b3u, 0x00afu};

uint32_t gem_charset_atari_to_unicode(unsigned char ch)
{
    return ch < 0x80u ? (uint32_t)ch : (uint32_t)g_atari_upper[ch - 0x80u];
}

unsigned char gem_charset_unicode_to_atari(uint32_t codepoint)
{
    unsigned int index;

    if (codepoint < 0x80u) {
        return (unsigned char)codepoint;
    }
    for (index = 0u; index < 128u; ++index) {
        if (g_atari_upper[index] == codepoint) {
            return (unsigned char)(0x80u + index);
        }
    }
    return 0u;
}

size_t gem_utf8_encode(uint32_t codepoint, char out[GEM_UTF8_MAX])
{
    if (codepoint < 0x80u) {
        out[0] = (char)codepoint;
        return 1u;
    }
    if (codepoint < 0x800u) {
        out[0] = (char)(0xc0u | (codepoint >> 6));
        out[1] = (char)(0x80u | (codepoint & 0x3fu));
        return 2u;
    }
    if (codepoint >= 0xd800u && codepoint <= 0xdfffu) {
        return 0u;
    }
    if (codepoint < 0x10000u) {
        out[0] = (char)(0xe0u | (codepoint >> 12));
        out[1] = (char)(0x80u | ((codepoint >> 6) & 0x3fu));
        out[2] = (char)(0x80u | (codepoint & 0x3fu));
        return 3u;
    }
    if (codepoint <= 0x10ffffu) {
        out[0] = (char)(0xf0u | (codepoint >> 18));
        out[1] = (char)(0x80u | ((codepoint >> 12) & 0x3fu));
        out[2] = (char)(0x80u | ((codepoint >> 6) & 0x3fu));
        out[3] = (char)(0x80u | (codepoint & 0x3fu));
        return 4u;
    }
    return 0u;
}

uint32_t gem_utf8_decode(const char *text, size_t length, size_t *used)
{
    const unsigned char *bytes = (const unsigned char *)text;
    uint32_t codepoint;
    uint32_t minimum;
    size_t count;
    size_t index;

    if (used != NULL) {
        *used = length > 0u ? 1u : 0u;
    }
    if (text == NULL || length == 0u) {
        return GEM_UTF8_INVALID;
    }
    if (bytes[0] < 0x80u) {
        return bytes[0];
    }
    if (bytes[0] >= 0xc2u && bytes[0] <= 0xdfu) {
        count = 2u;
        codepoint = bytes[0] & 0x1fu;
        minimum = 0x80u;
    } else if (bytes[0] >= 0xe0u && bytes[0] <= 0xefu) {
        count = 3u;
        codepoint = bytes[0] & 0x0fu;
        minimum = 0x800u;
    } else if (bytes[0] >= 0xf0u && bytes[0] <= 0xf4u) {
        count = 4u;
        codepoint = bytes[0] & 0x07u;
        minimum = 0x10000u;
    } else {
        return GEM_UTF8_INVALID;
    }
    if (length < count) {
        return GEM_UTF8_INVALID;
    }
    for (index = 1u; index < count; ++index) {
        if ((bytes[index] & 0xc0u) != 0x80u) {
            return GEM_UTF8_INVALID;
        }
        codepoint = (codepoint << 6) | (bytes[index] & 0x3fu);
    }
    if (codepoint < minimum || codepoint > 0x10ffffu ||
        (codepoint >= 0xd800u && codepoint <= 0xdfffu)) {
        return GEM_UTF8_INVALID;
    }
    if (used != NULL) {
        *used = count;
    }
    return codepoint;
}

uint32_t gem_text_decode(const char *text, size_t length, int encoding,
                         size_t *used)
{
    uint32_t codepoint;

    if (used != NULL) {
        *used = length > 0u ? 1u : 0u;
    }
    if (text == NULL || length == 0u) {
        return 0u;
    }
    if (encoding == GEM_CHARSET_UTF8) {
        codepoint = gem_utf8_decode(text, length, used);
        if (codepoint != GEM_UTF8_INVALID) {
            return codepoint;
        }
        if (used != NULL) {
            *used = 1u;
        }
    }
    return gem_charset_atari_to_unicode((unsigned char)text[0]);
}

int gem_utf8_valid(const char *text, size_t length)
{
    size_t offset = 0u;

    if (text == NULL) {
        return length == 0u;
    }
    while (offset < length) {
        size_t used = 0u;

        if (gem_utf8_decode(text + offset, length - offset, &used) ==
            GEM_UTF8_INVALID) {
            return 0;
        }
        offset += used;
    }
    return 1;
}

size_t gem_utf8_prev(const char *text, size_t index)
{
    if (text == NULL || index == 0u) {
        return 0u;
    }
    --index;
    while (index > 0u && ((unsigned char)text[index] & 0xc0u) == 0x80u) {
        --index;
    }
    return index;
}

size_t gem_utf8_next(const char *text, size_t length, size_t index)
{
    size_t used = 0u;

    if (text == NULL || index >= length) {
        return length;
    }
    (void)gem_text_decode(text + index, length - index, GEM_CHARSET_UTF8,
                          &used);
    return index + (used > 0u ? used : 1u);
}

size_t gem_utf8_count(const char *text)
{
    size_t count = 0u;
    size_t index = 0u;
    size_t length;

    if (text == NULL) {
        return 0u;
    }
    length = 0u;
    while (text[length] != '\0') {
        ++length;
    }
    while (index < length) {
        index = gem_utf8_next(text, length, index);
        ++count;
    }
    return count;
}

size_t gem_charset_atari_to_utf8(const char *text, char *out, size_t out_size)
{
    size_t written = 0u;

    if (out == NULL || out_size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (text == NULL) {
        return 0u;
    }
    for (; *text != '\0'; ++text) {
        char encoded[GEM_UTF8_MAX];
        size_t count = gem_utf8_encode(
            gem_charset_atari_to_unicode((unsigned char)*text), encoded);
        size_t index;

        if (count == 0u || written + count >= out_size) {
            break;
        }
        for (index = 0u; index < count; ++index) {
            out[written++] = encoded[index];
        }
    }
    out[written] = '\0';
    return written;
}

size_t gem_charset_utf8_to_atari(const char *text, char *out, size_t out_size,
                                 char replacement)
{
    size_t written = 0u;
    size_t length = 0u;
    size_t offset = 0u;

    if (out == NULL || out_size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (text == NULL) {
        return 0u;
    }
    while (text[length] != '\0') {
        ++length;
    }
    while (offset < length && written + 1u < out_size) {
        size_t used = 0u;
        uint32_t codepoint =
            gem_utf8_decode(text + offset, length - offset, &used);
        unsigned char atari = codepoint == GEM_UTF8_INVALID
                                  ? 0u
                                  : gem_charset_unicode_to_atari(codepoint);

        out[written++] = atari != 0u ? (char)atari : replacement;
        offset += used > 0u ? used : 1u;
    }
    out[written] = '\0';
    return written;
}
