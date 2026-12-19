/*
 * Gives Atari programs the host's regional settings the way TOS does: the
 * Keytbl unshifted, shifted and Caps Lock tables built from the active GEM
 * keyboard layout, and a cookie jar with _AKP (keyboard and language) and
 * _IDT (date and time format). Characters the Atari ST set lacks, and dead
 * keys, are left 0 as on real hardware.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "tos.h"

#include "gem/charset.h"
#include "gem/regional.h"
#include "platform/keyboard.h"

#include <string.h>

enum { cookie_slots = 8 };

/* Atari ST scancode to USB HID usage (0: none). */
static const uint8_t g_atari_to_usb[128] = {
    [0x01] = 0x29, [0x02] = 0x1e, [0x03] = 0x1f, [0x04] = 0x20, [0x05] = 0x21,
    [0x06] = 0x22, [0x07] = 0x23, [0x08] = 0x24, [0x09] = 0x25, [0x0a] = 0x26,
    [0x0b] = 0x27, [0x0c] = 0x2d, [0x0d] = 0x2e, [0x0e] = 0x2a, [0x0f] = 0x2b,
    [0x10] = 0x14, [0x11] = 0x1a, [0x12] = 0x08, [0x13] = 0x15, [0x14] = 0x17,
    [0x15] = 0x1c, [0x16] = 0x18, [0x17] = 0x0c, [0x18] = 0x12, [0x19] = 0x13,
    [0x1a] = 0x2f, [0x1b] = 0x30, [0x1c] = 0x28, [0x1e] = 0x04, [0x1f] = 0x16,
    [0x20] = 0x07, [0x21] = 0x09, [0x22] = 0x0a, [0x23] = 0x0b, [0x24] = 0x0d,
    [0x25] = 0x0e, [0x26] = 0x0f, [0x27] = 0x33, [0x28] = 0x34, [0x29] = 0x35,
    [0x2b] = 0x31, [0x2c] = 0x1d, [0x2d] = 0x1b, [0x2e] = 0x06, [0x2f] = 0x19,
    [0x30] = 0x05, [0x31] = 0x11, [0x32] = 0x10, [0x33] = 0x36, [0x34] = 0x37,
    [0x35] = 0x38, [0x39] = 0x2c, [0x4a] = 0x56, [0x4e] = 0x57, [0x60] = 0x64,
    [0x65] = 0x54, [0x66] = 0x55, [0x67] = 0x5f, [0x68] = 0x60, [0x69] = 0x61,
    [0x6a] = 0x5c, [0x6b] = 0x5d, [0x6c] = 0x5e, [0x6d] = 0x59, [0x6e] = 0x5a,
    [0x6f] = 0x5b, [0x70] = 0x62, [0x71] = 0x63, [0x72] = 0x58};

static uint8_t atari_key_byte(size_t layout, uint8_t usage, int shift, int caps)
{
    uint32_t ch = gem_keyboard_layout_char(layout, usage, shift, caps, 0);

    if (ch == '\n')
        return '\r'; /* TOS Return and keypad Enter produce CR. */
    if (ch < 0x80u)
        return (uint8_t)ch;
    return gem_charset_unicode_to_atari(ch);
}

static void build_key_tables(const gem_regional_t *settings)
{
    int found =
        gem_keyboard_layout_find(gem_regional_keyboard_layout(settings));
    size_t layout = found >= 0 ? (size_t)found : 0u;
    uint32_t scancode;

    for (scancode = 0u; scancode < 128u; ++scancode) {
        uint8_t usage = g_atari_to_usb[scancode];

        if (usage == 0u)
            continue;
        g_stout.ram[STOUT_KEYTAB_UNSHIFT + scancode] =
            atari_key_byte(layout, usage, 0, 0);
        g_stout.ram[STOUT_KEYTAB_SHIFT + scancode] =
            atari_key_byte(layout, usage, 1, 0);
        g_stout.ram[STOUT_KEYTAB_CAPS + scancode] =
            atari_key_byte(layout, usage, 0, 1);
    }
}

static void put_cookie(uint32_t *slot, const char id[4], uint32_t value)
{
    uint32_t address = STOUT_COOKIE_JAR + *slot * 8u;

    stout_write_u32(address, ((uint32_t)(uint8_t)id[0] << 24) |
                                 ((uint32_t)(uint8_t)id[1] << 16) |
                                 ((uint32_t)(uint8_t)id[2] << 8) |
                                 (uint32_t)(uint8_t)id[3]);
    stout_write_u32(address + 4u, value);
    ++*slot;
}

void stout_regional_init(void)
{
    gem_regional_t settings;
    uint32_t slot = 0u;

    (void)gem_regional_load(&settings);
    build_key_tables(&settings);
    memset(g_stout.ram + STOUT_COOKIE_JAR, 0, cookie_slots * 8u);
    put_cookie(&slot, "_AKP", gem_regional_atari_akp(&settings));
    put_cookie(&slot, "_IDT", gem_regional_atari_idt(&settings));
    /* The terminating null cookie holds the jar's capacity in slots. */
    stout_write_u32(STOUT_COOKIE_JAR + slot * 8u, 0u);
    stout_write_u32(STOUT_COOKIE_JAR + slot * 8u + 4u, cookie_slots);
    stout_write_u32(STOUT_P_COOKIES, STOUT_COOKIE_JAR);
}
