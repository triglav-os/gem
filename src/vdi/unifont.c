/*
 * Loads the separate Unifont fallback (unifont.ugf) on first use and
 * paints its 8x16 and 16x16 glyphs scaled to the current GEM font cell.
 * The resident Atari fonts are never modified: text output reaches this
 * file only for codepoints the selected GEM font cannot show.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "fonts_private.h"

#include "platform/os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    ugf_header_size = 16,
    ugf_entry_size = 8,
    ugf_glyph_height = 16,
    ugf_narrow_bytes = 16,
    ugf_wide_bytes = 32,
    ugf_max_glyphs = 65536,
    ugf_max_file = 8 * 1024 * 1024
};

static const char ugf_magic[8] = {'G', 'E', 'M', 'U', 'G', 'F', '1', '\0'};

static uint8_t *g_ugf_data;
static size_t g_ugf_size;
static uint32_t g_ugf_count;
static int g_ugf_tried;

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static size_t ugf_data_start(void)
{
    return (size_t)ugf_header_size + (size_t)g_ugf_count * ugf_entry_size;
}

static uint32_t entry_codepoint(uint32_t index)
{
    return read_le32(g_ugf_data + ugf_header_size +
                     (size_t)index * ugf_entry_size);
}

static uint32_t entry_offset(uint32_t index)
{
    if (index >= g_ugf_count)
        return (uint32_t)(g_ugf_size - ugf_data_start());
    return read_le32(g_ugf_data + ugf_header_size +
                     (size_t)index * ugf_entry_size + 4u);
}

/* Every index entry is checked once so lookups never re-validate. */
static int ugf_valid(const uint8_t *data, size_t size)
{
    uint32_t count;
    size_t start;
    uint32_t index;

    if (size < ugf_header_size || memcmp(data, ugf_magic, 8u) != 0 ||
        vdi_font_read_le16(data + 12) != ugf_glyph_height)
        return 0;
    count = read_le32(data + 8);
    if (count == 0u || count > ugf_max_glyphs)
        return 0;
    start = (size_t)ugf_header_size + (size_t)count * ugf_entry_size;
    if (start > size)
        return 0;
    for (index = 0u; index < count; ++index) {
        const uint8_t *entry =
            data + ugf_header_size + (size_t)index * ugf_entry_size;
        uint32_t offset = read_le32(entry + 4);
        size_t end = index + 1u < count
                         ? (size_t)read_le32(entry + ugf_entry_size + 4)
                         : size - start;
        size_t bytes;

        if (read_le32(entry) > 0x10ffffu ||
            (index > 0u && read_le32(entry) <= read_le32(entry - 8)) ||
            (size_t)offset > end || end > size - start)
            return 0;
        bytes = end - (size_t)offset;
        if (bytes != ugf_narrow_bytes && bytes != ugf_wide_bytes)
            return 0;
    }
    return 1;
}

static void ugf_load(void)
{
    char path[4096];
    int fd;
    long file_size;
    uint8_t *data;
    size_t offset = 0u;

    g_ugf_tried = 1;
    if (snprintf(path, sizeof(path), "%s/unifont.ugf", vdi_font_dir()) >=
        (int)sizeof(path))
        return;
    fd = gem_os_open_read(path);
    if (fd < 0)
        return;
    file_size = gem_os_seek(fd, 0, 2);
    if (file_size < ugf_header_size || file_size > ugf_max_file ||
        gem_os_seek(fd, 0, 0) < 0) {
        gem_os_close(fd);
        return;
    }
    data = malloc((size_t)file_size);
    if (data == NULL) {
        gem_os_close(fd);
        return;
    }
    while (offset < (size_t)file_size) {
        int count = gem_os_read(fd, data + offset,
                                (uint32_t)((size_t)file_size - offset));

        if (count <= 0)
            break;
        offset += (size_t)count;
    }
    gem_os_close(fd);
    if (offset != (size_t)file_size || !ugf_valid(data, offset)) {
        free(data);
        return;
    }
    g_ugf_data = data;
    g_ugf_size = offset;
    g_ugf_count = read_le32(data + 8);
}

int vdi_unifont_glyph(uint32_t codepoint, const uint8_t **bits, WORD *width)
{
    uint32_t low = 0u;
    uint32_t high;

    if (!g_ugf_tried)
        ugf_load();
    if (g_ugf_data == NULL)
        return 0;
    high = g_ugf_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        uint32_t found = entry_codepoint(middle);

        if (found == codepoint) {
            uint32_t offset = entry_offset(middle);
            uint32_t bytes = entry_offset(middle + 1u) - offset;

            if (bits != NULL)
                *bits = g_ugf_data + ugf_data_start() + offset;
            if (width != NULL)
                *width = (WORD)(bytes == ugf_wide_bytes ? 16 : 8);
            return 1;
        }
        if (found < codepoint)
            low = middle + 1u;
        else
            high = middle;
    }
    return 0;
}

void vdi_unifont_release(void)
{
    free(g_ugf_data);
    g_ugf_data = NULL;
    g_ugf_size = 0u;
    g_ugf_count = 0u;
    g_ugf_tried = 0;
}

static int bitmap_pixel(const uint8_t *bits, WORD source_width, WORD column,
                        WORD row, WORD width, WORD height)
{
    WORD stride = (WORD)(source_width / 8);
    WORD col0 = (WORD)(((LONG)column * source_width) / width);
    WORD col1 = (WORD)(((LONG)(column + 1) * source_width - 1) / width);
    WORD row0 = (WORD)(((LONG)row * ugf_glyph_height) / height);
    WORD row1 = (WORD)(((LONG)(row + 1) * ugf_glyph_height - 1) / height);
    WORD y;

    for (y = row0; y <= row1; ++y) {
        WORD x;

        for (x = col0; x <= col1; ++x) {
            uint8_t byte = bits[(size_t)y * (size_t)stride + (size_t)(x / 8)];

            if ((byte & (uint8_t)(0x80u >> (x & 7))) != 0u)
                return 1;
        }
    }
    return 0;
}

void vdi_unifont_draw(WORD x, WORD y, const uint8_t *bits, WORD source_width,
                      WORD width, WORD height, WORD color)
{
    vdi_rect_t clip;
    WORD col0;
    WORD col1;
    WORD row;

    if (bits == NULL || width <= 0 || height <= 0)
        return;
    vdi_get_active_clip_rect(&clip);
    if ((LONG)x > clip.x1 || (LONG)x + width - 1 < clip.x0)
        return;
    col0 = clip.x0 > x ? (WORD)(clip.x0 - x) : 0;
    col1 =
        (LONG)x + width - 1 > clip.x1 ? (WORD)(clip.x1 - x) : (WORD)(width - 1);
    if (col0 > col1)
        return;
    vdi_prepare_screen_write();
    vdi_mark_dirty((WORD)(x + col0), y, (WORD)(x + col1),
                   (WORD)(y + height - 1));
    for (row = 0; row < height; ++row) {
        WORD draw_y = (WORD)(y + row);
        WORD col = col0;

        if (draw_y < clip.y0 || draw_y > clip.y1)
            continue;
        if (vdi_text_background_mode() != 0)
            vdi_draw_screen_hline_direct(draw_y, (WORD)(x + col0),
                                         (WORD)(x + col1), 0);
        while (col <= col1) {
            WORD start;

            if (!bitmap_pixel(bits, source_width, col, row, width, height)) {
                ++col;
                continue;
            }
            start = col++;
            while (col <= col1 &&
                   bitmap_pixel(bits, source_width, col, row, width, height))
                ++col;
            vdi_draw_screen_hline_direct(draw_y, (WORD)(x + start),
                                         (WORD)(x + col - 1), color);
        }
    }
}
