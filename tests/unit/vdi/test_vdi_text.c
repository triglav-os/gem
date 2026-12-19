/*
 * Verifies the UTF-8 text path: Atari-encoded text is unchanged, UTF-8
 * characters present in the Atari ST font draw from that font, others come
 * from the separate Unifont fallback (double width for wide glyphs), and
 * the encoding override and resolver select the path per client.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "vdi_test.h"

#include "fonts_private.h"

#include <string.h>

static WORD g_resolved_encoding;

static WORD test_resolver(void)
{
    return g_resolved_encoding;
}

static int draw_and_snapshot(VDI_HANDLE handle, const char *text,
                             test_bitmap_t *out)
{
    clear_screen_and_counter(handle);
    v_gtext(handle, 4, 20, (BYTE *)text);
    snapshot_surface_bitmap(out);
    return memchr(out->pixels, 1, (size_t)out->pitch * out->height) != NULL;
}

int test_utf8_text(void)
{
    VDI_HANDLE handle = open_handle();
    test_bitmap_t atari;
    test_bitmap_t utf8;
    WORD previous;
    WORD cell;
    const uint8_t *bits = NULL;
    WORD width = 0;

    ASSERT_TRUE(handle == 1);
    memset(&atari, 0, sizeof(atari));
    memset(&utf8, 0, sizeof(utf8));
    vst_color(handle, 0);
    cell = vdi_font_cell_width();

    /* Default: no resolver, Atari bytes; 0x82 is e-acute in the ST set. */
    ASSERT_TRUE(vdi_text_encoding() == GEM_CHARSET_ATARI);
    ASSERT_TRUE(vdi_string_width("\x82") == cell);
    ASSERT_TRUE(vdi_string_width("\xc3\xa9") == 2 * cell);
    ASSERT_TRUE(draw_and_snapshot(handle, "\x82", &atari));

    /* UTF-8 e-acute draws the identical Atari glyph. */
    previous = vdi_push_text_encoding(GEM_CHARSET_UTF8);
    ASSERT_TRUE(vdi_string_width("\xc3\xa9") == cell);
    ASSERT_TRUE(draw_and_snapshot(handle, "\xc3\xa9", &utf8));
    ASSERT_TRUE(test_bitmap_equal(&atari, &utf8));

    /* Invalid UTF-8 stays legible as Atari text. */
    ASSERT_TRUE(vdi_string_width("\x82") == cell);

    /* c-caron is not in the ST set: Unifont when installed, else '?'. */
    ASSERT_TRUE(vdi_string_width("\xc4\x8d") == cell);
#ifdef GEM_TEST_UNIFONT
    /* Builds with GEM_UNIFONT must find the generated fallback. */
    ASSERT_TRUE(vdi_unifont_glyph(0x4e2du, NULL, NULL));
#endif
    if (vdi_unifont_glyph(0x4e2du, &bits, &width)) {
        ASSERT_TRUE(width == 16 && bits != NULL);
        ASSERT_TRUE(vdi_string_width("\xe4\xb8\xad") == 2 * cell);
        ASSERT_TRUE(vdi_codepoint_width(0x010du) == cell);
        ASSERT_TRUE(draw_and_snapshot(handle, "\xc4\x8d", &utf8));
        ASSERT_TRUE(!test_bitmap_equal(&atari, &utf8));
    } else {
        ASSERT_TRUE(vdi_string_width("\xe4\xb8\xad") == cell);
    }
    vdi_pop_text_encoding(previous);

    /* The resolver selects UTF-8 only while it reports UTF-8. */
    vdi_set_text_encoding_resolver(test_resolver);
    g_resolved_encoding = GEM_CHARSET_ATARI;
    ASSERT_TRUE(vdi_text_encoding() == GEM_CHARSET_ATARI);
    g_resolved_encoding = GEM_CHARSET_UTF8;
    ASSERT_TRUE(vdi_text_encoding() == GEM_CHARSET_UTF8);
    previous = vdi_push_text_encoding(GEM_CHARSET_ATARI);
    ASSERT_TRUE(vdi_text_encoding() == GEM_CHARSET_ATARI);
    vdi_pop_text_encoding(previous);
    vdi_set_text_encoding_resolver(NULL);

    test_bitmap_free(&atari);
    test_bitmap_free(&utf8);
    v_clsvwk(handle);
    return 1;
}
