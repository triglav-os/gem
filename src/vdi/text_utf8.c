/*
 * Resolves the text encoding of the drawing application and renders UTF-8
 * strings. A character the current GEM font holds in the Atari ST set is
 * drawn from that font; others come from the separate Unifont fallback,
 * and only characters neither font has become '?'. Atari-encoded text
 * never reaches this file, so legacy output stays byte-identical.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "fonts_private.h"

#include "gem/charset.h"

#include <string.h>

static WORD (*g_encoding_resolver)(void);
static WORD g_encoding_override = -1;

void vdi_set_text_encoding_resolver(WORD (*resolver)(void))
{
    g_encoding_resolver = resolver;
}

WORD vdi_push_text_encoding(WORD encoding)
{
    WORD previous = g_encoding_override;

    g_encoding_override = encoding;
    return previous;
}

void vdi_pop_text_encoding(WORD previous)
{
    g_encoding_override = previous;
}

WORD vdi_text_encoding(void)
{
    if (g_encoding_override >= 0)
        return g_encoding_override;
    if (g_encoding_resolver != NULL &&
        g_encoding_resolver() == GEM_CHARSET_UTF8)
        return GEM_CHARSET_UTF8;
    return GEM_CHARSET_ATARI;
}

/* Returns 1 for a GEM font byte, 2 for a Unifont bitmap, 0 for neither. */
static int resolve_codepoint(uint32_t codepoint, unsigned char *byte,
                             const uint8_t **bits, WORD *source_width)
{
    unsigned char atari = codepoint < 0x80u
                              ? (unsigned char)codepoint
                              : gem_charset_unicode_to_atari(codepoint);

    if (atari != 0u && vdi_font_has_glyph(atari)) {
        *byte = atari;
        return 1;
    }
    if (vdi_unifont_glyph(codepoint, bits, source_width))
        return 2;
    return 0;
}

WORD vdi_codepoint_width(uint32_t codepoint)
{
    unsigned char byte = '?';
    const uint8_t *bits = NULL;
    WORD source_width = 8;
    WORD cell = vdi_font_cell_width();

    switch (resolve_codepoint(codepoint, &byte, &bits, &source_width)) {
        case 1:
            return vdi_char_cell_width((char)byte);
        case 2:
            return source_width == 16 ? (WORD)(cell * 2) : cell;
        default:
            return vdi_char_cell_width('?');
    }
}

void vdi_draw_codepoint(WORD x, WORD y, uint32_t codepoint, WORD color)
{
    unsigned char byte = '?';
    const uint8_t *bits = NULL;
    WORD source_width = 8;

    if (resolve_codepoint(codepoint, &byte, &bits, &source_width) == 2) {
        vdi_unifont_draw(x, y, bits, source_width,
                         vdi_codepoint_width(codepoint), vdi_font_text_height(),
                         color);
        return;
    }
    vdi_draw_glyph(x, y, (char)byte, color);
}

WORD vdi_utf8_string_width(const char *string)
{
    size_t length;
    size_t index = 0u;
    LONG width = 0;

    if (string == NULL)
        return 0;
    length = strlen(string);
    while (index < length) {
        size_t used = 1u;
        uint32_t codepoint = gem_text_decode(string + index, length - index,
                                             GEM_CHARSET_UTF8, &used);

        width += vdi_codepoint_width(codepoint);
        index += used;
    }
    return (WORD)(width > 32767 ? 32767 : width);
}

WORD vdi_text_char_width(const char *text, size_t length, size_t *used)
{
    uint32_t codepoint;

    if (text == NULL || length == 0u) {
        if (used != NULL)
            *used = 0u;
        return 0;
    }
    if (vdi_text_encoding() != GEM_CHARSET_UTF8) {
        if (used != NULL)
            *used = 1u;
        return vdi_char_cell_width(text[0]);
    }
    codepoint = gem_text_decode(text, length, GEM_CHARSET_UTF8, used);
    return vdi_codepoint_width(codepoint);
}

void vdi_draw_utf8_text(WORD x, WORD y, const char *text, WORD color,
                        int thicken)
{
    size_t length = strlen(text);
    size_t index = 0u;
    WORD pen_x = x;

    while (index < length) {
        size_t used = 1u;
        uint32_t codepoint = gem_text_decode(text + index, length - index,
                                             GEM_CHARSET_UTF8, &used);

        vdi_draw_codepoint(pen_x, y, codepoint, color);
        if (thicken)
            vdi_draw_codepoint((WORD)(pen_x + 1), y, codepoint, color);
        pen_x = (WORD)(pen_x + vdi_codepoint_width(codepoint));
        index += used;
    }
}
