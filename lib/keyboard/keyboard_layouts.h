/*
 * Declares the compiled-in layout tables and dead-key compositions used by
 * the keyboard translator. Private to the keyboard library.
 *
 * A layout lists the keys that differ from its parent; lookup falls back
 * to the parent, then to the letter row and the layout-independent keys.
 * Dead keys are stored as their spacing accent with GEM_KBD_DEAD set.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_KEYBOARD_LAYOUTS_H
#define GEM_KEYBOARD_LAYOUTS_H

#include <stddef.h>
#include <stdint.h>

#define GEM_KBD_DEAD 0x80000000u
#define GEM_KBD_DK(accent) (GEM_KBD_DEAD | (uint32_t)(accent))

/* Shift levels stored per key. */
enum {
    kbd_level_base = 0,
    kbd_level_shift = 1,
    kbd_level_altgr = 2,
    kbd_level_shift_altgr = 3,
    kbd_level_count = 4
};

typedef struct kbd_key {
    uint8_t usage;
    uint8_t caps; /* Caps Lock selects the shifted level. */
    uint32_t sym[kbd_level_count];
} kbd_key_t;

typedef struct kbd_layout {
    const char *id;
    const char *name;
    int parent;          /* Index of the parent layout, or -1. */
    const char *letters; /* Letters for usages 0x04..0x1d, or NULL. */
    int altgr;           /* Right Alt acts as AltGr. */
    const kbd_key_t *keys;
    size_t key_count;
} kbd_layout_t;

typedef struct kbd_compose {
    uint16_t accent;
    uint16_t base;
    uint16_t result;
} kbd_compose_t;

extern const kbd_layout_t g_kbd_layouts[];
extern const size_t g_kbd_layout_count;
extern const kbd_key_t g_kbd_common_keys[];
extern const size_t g_kbd_common_key_count;
extern const kbd_compose_t g_kbd_compose[];
extern const size_t g_kbd_compose_count;

#endif
