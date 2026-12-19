/*
 * Declares the loaded-font record and the accessors shared by the hosted
 * VDI font loader and its glyph renderer. Private to libvdi.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_PRIVATE_FONTS_H
#define GEM_PRIVATE_FONTS_H

#include "vdi_internal.h"

#include "vdi_state.h"

enum {
    vdi_max_fonts = 16,
    vdi_font_id_system = 1,
    vdi_font_id_small_internal = 2,
    vdi_font_id_ibm = 3,
    vdi_font_id_small = 5,
    /* Private selectors used by Stout's translated Atari TEDINFOs. */
    vdi_font_id_ibm_compat = -3,
    vdi_font_id_small_compat = -5
};

typedef struct vdi_font {
    WORD font_id;
    char name[33];
    char file_name[64];
    WORD first_ade;
    WORD last_ade;
    WORD top;
    WORD ascent;
    WORD half;
    WORD descent;
    WORD bottom;
    WORD max_char_width;
    WORD max_cell_width;
    WORD form_width;
    WORD form_height;
    uint32_t data_offset;
    uint32_t off_offset;
    uint8_t *data;
    size_t data_size;
    WORD uniform_width;
    int present;
    int resident;
} vdi_font_t;

/* Read a little-endian 16-bit value from a font file image. */
uint16_t vdi_font_read_le16(const uint8_t *bytes);
/* The font selected for text output, or NULL before any font loads. */
vdi_font_t *vdi_current_font(void);
/* Non-zero while Stout's compact compatibility selector is active. */
int vdi_small_font_metrics_active(void);
/* Directory holding the runtime fonts, including unifont.ugf. */
const char *vdi_font_dir(void);
/* Non-zero when the current font has a glyph for the Atari byte ch. */
int vdi_font_has_glyph(unsigned char ch);
/*
 * Looks up a Unifont glyph: rows of 1 (8 wide) or 2 (16 wide) bytes, 16
 * rows. Loads unifont.ugf on first use. Returns 0 when the codepoint or
 * the file is missing.
 */
int vdi_unifont_glyph(uint32_t codepoint, const uint8_t **bits, WORD *width);
/* Paints a Unifont bitmap scaled to width x height at the clip. */
void vdi_unifont_draw(WORD x, WORD y, const uint8_t *bits, WORD source_width,
                      WORD width, WORD height, WORD color);
/* Frees the loaded Unifont image; the next lookup reloads it. */
void vdi_unifont_release(void);

#endif
