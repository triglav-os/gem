/*
 * Verifies the Atari ST character set table and the UTF-8 helpers: round
 * trips for every Atari byte, strict rejection of malformed UTF-8, lenient
 * decoding of legacy bytes, boundary walking and bounded conversions.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "gem/charset.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_atari_table(void)
{
    unsigned value;

    for (value = 1u; value < 256u; ++value) {
        uint32_t codepoint = gem_charset_atari_to_unicode((unsigned char)value);

        assert(gem_charset_unicode_to_atari(codepoint) == value);
    }
    assert(gem_charset_atari_to_unicode(0x81u) == 0x00fcu);
    assert(gem_charset_atari_to_unicode(0x9eu) == 0x00dfu);
    assert(gem_charset_atari_to_unicode(0xe1u) == 0x03b2u);
    assert(gem_charset_unicode_to_atari(0x010du) == 0u);
    assert(gem_charset_unicode_to_atari(0x20acu) == 0u);
}

static void test_utf8_codec(void)
{
    char out[GEM_UTF8_MAX];
    size_t used = 0u;

    assert(gem_utf8_encode('A', out) == 1u && out[0] == 'A');
    assert(gem_utf8_encode(0x010du, out) == 2u &&
           memcmp(out, "\xc4\x8d", 2u) == 0);
    assert(gem_utf8_encode(0x20acu, out) == 3u &&
           memcmp(out, "\xe2\x82\xac", 3u) == 0);
    assert(gem_utf8_encode(0x1f600u, out) == 4u);
    assert(gem_utf8_encode(0xd800u, out) == 0u);
    assert(gem_utf8_encode(0x110000u, out) == 0u);

    assert(gem_utf8_decode("\xc4\x8d", 2u, &used) == 0x010du && used == 2u);
    assert(gem_utf8_decode("\xc0\x80", 2u, &used) == GEM_UTF8_INVALID);
    assert(used == 1u);
    assert(gem_utf8_decode("\xed\xa0\x80", 3u, &used) == GEM_UTF8_INVALID);
    assert(gem_utf8_decode("\xe2\x82", 2u, &used) == GEM_UTF8_INVALID);
    assert(gem_utf8_decode("\xf4\x90\x80\x80", 4u, &used) == GEM_UTF8_INVALID);

    /* Lenient decoding reads stray bytes as Atari ST characters. */
    assert(gem_text_decode("\x81", 1u, GEM_CHARSET_UTF8, &used) == 0x00fcu);
    assert(used == 1u);
    assert(gem_text_decode("\xc4\x8d", 2u, GEM_CHARSET_ATARI, &used) ==
           gem_charset_atari_to_unicode(0xc4u));
    assert(used == 1u);
    assert(gem_utf8_valid("\xc4\x8d"
                          "a",
                          3u) == 1);
    assert(gem_utf8_valid("\x81", 1u) == 0);
}

static void test_boundaries(void)
{
    const char *text = "a\xc4\x8d\xe2\x82\xac"
                       "b";
    size_t length = strlen(text);

    assert(gem_utf8_next(text, length, 0u) == 1u);
    assert(gem_utf8_next(text, length, 1u) == 3u);
    assert(gem_utf8_next(text, length, 3u) == 6u);
    assert(gem_utf8_next(text, length, 6u) == 7u);
    assert(gem_utf8_next(text, length, 7u) == 7u);
    assert(gem_utf8_prev(text, 7u) == 6u);
    assert(gem_utf8_prev(text, 6u) == 3u);
    assert(gem_utf8_prev(text, 3u) == 1u);
    assert(gem_utf8_prev(text, 1u) == 0u);
    assert(gem_utf8_count(text) == 4u);
}

static void test_conversions(void)
{
    char buffer[16];

    assert(gem_charset_atari_to_utf8("\x99"
                                     "l",
                                     buffer, sizeof(buffer)) == 3u);
    assert(strcmp(buffer, "\xc3\x96"
                          "l") == 0);
    /* A character that does not fit is dropped whole. */
    assert(gem_charset_atari_to_utf8("a\x99", buffer, 3u) == 1u);
    assert(strcmp(buffer, "a") == 0);
    assert(gem_charset_utf8_to_atari("\xc3\x96\xc4\x8d", buffer, sizeof(buffer),
                                     '?') == 2u);
    assert(strcmp(buffer, "\x99?") == 0);
}

int main(void)
{
    test_atari_table();
    test_utf8_codec();
    test_boundaries();
    test_conversions();
    puts("test_charset: ok");
    return 0;
}
