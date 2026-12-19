/*
 * Declares the built-in national keyboard layouts shared by the platform
 * input backends. Keys are identified by USB HID usage codes, which GEM
 * reports as scan codes; the translator tracks Shift, Control, Alt, AltGr,
 * Caps Lock and pending dead keys and produces one or two GEM key events
 * per physical key: the classic key word (scan code in the high byte and
 * the Atari ST character in the low byte) plus the Unicode character for
 * applications that opted into UTF-8 text.
 *
 * Layout identifiers match the conventional XKB names (us, gb, de, fr, it,
 * es, si); the tables are compiled in and need no system keymap data.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_PLATFORM_KEYBOARD_H
#define GEM_PLATFORM_KEYBOARD_H

#include <stddef.h>
#include <stdint.h>

/* GEM modifier bits, identical to the AES K_* constants. */
enum {
    gem_keyboard_mod_rshift = 0x0001,
    gem_keyboard_mod_lshift = 0x0002,
    gem_keyboard_mod_ctrl = 0x0004,
    gem_keyboard_mod_alt = 0x0008
};

/* Default layout used when none, or an unknown one, is selected. */
#define GEM_KEYBOARD_DEFAULT_LAYOUT "us"

/* Upper bound on events produced by one physical key transition. */
#define GEM_KEYBOARD_EVENTS_MAX 2u

typedef struct gem_keyboard {
    size_t layout;
    uint16_t held;
    int caps_lock;
    uint32_t dead;
} gem_keyboard_t;

typedef struct gem_keyboard_event {
    uint16_t key;       /* USB usage << 8 | Atari ST character or 0. */
    uint16_t modifiers; /* GEM K_* modifier bits after the transition. */
    uint32_t text;      /* Unicode character produced, or 0. */
    int pressed;        /* Non-zero for a press or synthesized character. */
} gem_keyboard_event_t;

/* Returns the number of built-in layouts. */
size_t gem_keyboard_layout_count(void);

/* Returns the identifier (e.g. "si") of a layout index, or NULL. */
const char *gem_keyboard_layout_id(size_t index);

/* Returns the English display name of a layout index, or NULL. */
const char *gem_keyboard_layout_name(size_t index);

/* Returns the index of a layout identifier, or -1 when unknown. */
int gem_keyboard_layout_find(const char *id);

/* Initializes translator state with the default layout and no modifiers. */
void gem_keyboard_init(gem_keyboard_t *keyboard);

/*
 * Selects a layout by identifier. Clears held modifiers and any pending
 * dead key. Returns 1 on success; an unknown identifier returns 0 and keeps
 * the current layout.
 */
int gem_keyboard_set_layout(gem_keyboard_t *keyboard, const char *id);

/* Returns the identifier of the selected layout. */
const char *gem_keyboard_current_layout(const gem_keyboard_t *keyboard);

/* Releases all modifiers and cancels a pending dead key (input loss). */
void gem_keyboard_reset(gem_keyboard_t *keyboard);

/* Returns the GEM K_* bits for the currently held modifiers. */
uint16_t gem_keyboard_modifiers(const gem_keyboard_t *keyboard);

/*
 * Translates one key transition identified by its USB usage. Writes up to
 * GEM_KEYBOARD_EVENTS_MAX events and returns how many were written: a dead
 * key followed by a character it cannot accent produces the spacing accent
 * and then the character.
 */
size_t
gem_keyboard_translate(gem_keyboard_t *keyboard, uint8_t usage, int pressed,
                       gem_keyboard_event_t out[GEM_KEYBOARD_EVENTS_MAX]);

/*
 * Returns the character a key produces in a layout at the given level,
 * without changing any state. Dead keys return their spacing accent. Used
 * to build Atari key tables. Returns 0 when the key produces nothing.
 */
uint32_t gem_keyboard_layout_char(size_t layout, uint8_t usage, int shift,
                                  int caps_lock, int altgr);

#endif
