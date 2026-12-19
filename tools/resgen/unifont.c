/*
 * Converts a GNU Unifont .hex file into the compact unifont.ugf fallback
 * read by the VDI: a header, a sorted codepoint/offset index and the raw
 * 8x16 or 16x16 glyph rows. The Atari ST GEM fonts are not touched.
 *
 * Layout (little-endian): "GEMUGF1\0", uint32 glyph count, uint16 height
 * (16), uint16 reserved; count entries of uint32 codepoint and uint32
 * offset from the start of the glyph data; then the glyph data.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "resgen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    unifont_max_glyphs = 65536,
    unifont_line_max = 160,
    unifont_wide_bytes = 32
};

typedef struct unifont_glyph {
    uint32_t codepoint;
    uint8_t size;
    uint8_t bits[unifont_wide_bytes];
} unifont_glyph_t;

static int hex_value(char ch)
{
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    if (ch >= 'A' && ch <= 'F')
        return ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'f')
        return ch - 'a' + 10;
    return -1;
}

static int parse_line(const char *line, unifont_glyph_t *glyph)
{
    const char *colon = strchr(line, ':');
    const char *cursor;
    size_t digits = 0u;
    uint32_t codepoint = 0u;

    if (colon == NULL || colon == line || colon - line > 6)
        return 0;
    for (cursor = line; cursor < colon; ++cursor) {
        int value = hex_value(*cursor);

        if (value < 0)
            return 0;
        codepoint = (codepoint << 4) | (uint32_t)value;
    }
    for (cursor = colon + 1; hex_value(*cursor) >= 0; ++cursor)
        ++digits;
    if ((digits != 32u && digits != 64u) ||
        (*cursor != '\0' && *cursor != '\n' && *cursor != '\r') ||
        codepoint > 0x10ffffu)
        return 0;
    glyph->codepoint = codepoint;
    glyph->size = (uint8_t)(digits / 2u);
    for (digits = 0u; digits < glyph->size; ++digits) {
        glyph->bits[digits] =
            (uint8_t)((hex_value(colon[1 + digits * 2u]) << 4) |
                      hex_value(colon[2 + digits * 2u]));
    }
    return 1;
}

static int compare_glyphs(const void *left, const void *right)
{
    uint32_t a = ((const unifont_glyph_t *)left)->codepoint;
    uint32_t b = ((const unifont_glyph_t *)right)->codepoint;

    return a < b ? -1 : (a > b ? 1 : 0);
}

static void put_le32(FILE *file, uint32_t value)
{
    uint8_t bytes[4] = {(uint8_t)value, (uint8_t)(value >> 8),
                        (uint8_t)(value >> 16), (uint8_t)(value >> 24)};

    (void)fwrite(bytes, 1u, sizeof(bytes), file);
}

static int write_ugf(const char *path, const unifont_glyph_t *glyphs,
                     size_t count)
{
    static const char magic[8] = {'G', 'E', 'M', 'U', 'G', 'F', '1', '\0'};
    static const uint8_t height[4] = {16u, 0u, 0u, 0u};
    FILE *file = fopen(path, "wb");
    uint32_t offset = 0u;
    size_t index;
    int ok;

    if (file == NULL) {
        perror(path);
        return 0;
    }
    (void)fwrite(magic, 1u, sizeof(magic), file);
    put_le32(file, (uint32_t)count);
    (void)fwrite(height, 1u, sizeof(height), file);
    for (index = 0u; index < count; ++index) {
        put_le32(file, glyphs[index].codepoint);
        put_le32(file, offset);
        offset += glyphs[index].size;
    }
    for (index = 0u; index < count; ++index)
        (void)fwrite(glyphs[index].bits, 1u, glyphs[index].size, file);
    ok = ferror(file) == 0;
    if (fclose(file) != 0)
        ok = 0;
    if (!ok)
        fprintf(stderr, "resgen: cannot write %s\n", path);
    return ok;
}

static int read_hex(const char *path, unifont_glyph_t *glyphs, size_t *count)
{
    char line[unifont_line_max];
    FILE *file = fopen(path, "r");
    unsigned long number = 0ul;

    if (file == NULL) {
        perror(path);
        return 0;
    }
    *count = 0u;
    while (fgets(line, sizeof(line), file) != NULL) {
        ++number;
        if (line[0] == '\n' || line[0] == '#')
            continue;
        if (*count >= unifont_max_glyphs ||
            !parse_line(line, &glyphs[*count])) {
            fprintf(stderr, "resgen: %s:%lu: invalid Unifont line\n", path,
                    number);
            fclose(file);
            return 0;
        }
        ++*count;
    }
    fclose(file);
    return *count > 0u;
}

int resgen_unifont(int argc, char **argv)
{
    const char *input = NULL;
    const char *output = NULL;
    unifont_glyph_t *glyphs;
    size_t count = 0u;
    size_t index;
    int arg;
    int ok;

    for (arg = 1; arg < argc; ++arg) {
        if (strcmp(argv[arg], "-o") == 0 && arg + 1 < argc)
            output = argv[++arg];
        else if (input == NULL && argv[arg][0] != '-')
            input = argv[arg];
        else
            return 0;
    }
    if (input == NULL || output == NULL)
        return 0;
    glyphs = calloc(unifont_max_glyphs, sizeof(*glyphs));
    if (glyphs == NULL)
        return 0;
    ok = read_hex(input, glyphs, &count);
    if (ok) {
        qsort(glyphs, count, sizeof(*glyphs), compare_glyphs);
        for (index = 1u; index < count; ++index) {
            if (glyphs[index].codepoint == glyphs[index - 1u].codepoint) {
                fprintf(stderr, "resgen: duplicate U+%04X\n",
                        (unsigned)glyphs[index].codepoint);
                ok = 0;
                break;
            }
        }
    }
    ok = ok && write_ugf(output, glyphs, count);
    free(glyphs);
    return ok;
}
