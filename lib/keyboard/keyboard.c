/*
 * Translates USB HID usage transitions into GEM key events through the
 * built-in layouts. Tracks left/right Shift, Control and Alt, treats right
 * Alt as AltGr where the layout has a third level, applies Caps Lock to
 * letter keys only, and composes dead-key accents with the next character.
 * Control and Alt never change the produced character, matching the
 * established hosted GEM key words.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "platform/keyboard.h"

#include "gem/charset.h"
#include "keyboard_layouts.h"

#include <string.h>

enum {
    held_lshift = 0x01,
    held_rshift = 0x02,
    held_lctrl = 0x04,
    held_rctrl = 0x08,
    held_lalt = 0x10,
    held_ralt = 0x20
};

enum {
    usage_caps_lock = 0x39,
    usage_letter_first = 0x04,
    usage_letter_last = 0x1d,
    usage_lctrl = 0xe0,
    usage_lshift = 0xe1,
    usage_lalt = 0xe2,
    usage_rctrl = 0xe4,
    usage_rshift = 0xe5,
    usage_ralt = 0xe6
};

static uint16_t held_bit(uint8_t usage)
{
    switch (usage) {
        case usage_lshift:
            return held_lshift;
        case usage_rshift:
            return held_rshift;
        case usage_lctrl:
            return held_lctrl;
        case usage_rctrl:
            return held_rctrl;
        case usage_lalt:
            return held_lalt;
        case usage_ralt:
            return held_ralt;
        default:
            return 0u;
    }
}

static const kbd_key_t *find_in(const kbd_key_t *keys, size_t count,
                                uint8_t usage)
{
    size_t index;

    for (index = 0u; index < count; ++index) {
        if (keys[index].usage == usage) {
            return &keys[index];
        }
    }
    return NULL;
}

/* Resolves a key through the layout chain, letter row and shared keys. */
static int resolve_key(size_t layout, uint8_t usage, kbd_key_t *out)
{
    const char *letters = NULL;
    int index = (int)layout;

    while (index >= 0 && (size_t)index < g_kbd_layout_count) {
        const kbd_layout_t *entry = &g_kbd_layouts[index];
        const kbd_key_t *key = find_in(entry->keys, entry->key_count, usage);

        if (key != NULL) {
            *out = *key;
            return 1;
        }
        if (letters == NULL) {
            letters = entry->letters;
        }
        index = entry->parent;
    }
    if (letters != NULL && usage >= usage_letter_first &&
        usage <= usage_letter_last) {
        char letter = letters[usage - usage_letter_first];

        memset(out, 0, sizeof(*out));
        out->usage = usage;
        out->caps = 1u;
        out->sym[kbd_level_base] = (uint32_t)(unsigned char)letter;
        out->sym[kbd_level_shift] =
            (letter >= 'a' && letter <= 'z')
                ? (uint32_t)(unsigned char)(letter - 'a' + 'A')
                : (uint32_t)(unsigned char)letter;
        return 1;
    }
    {
        const kbd_key_t *key =
            find_in(g_kbd_common_keys, g_kbd_common_key_count, usage);

        if (key != NULL) {
            *out = *key;
            return 1;
        }
    }
    return 0;
}

static uint32_t key_symbol(const kbd_key_t *key, int shift, int caps_lock,
                           int altgr)
{
    int two_level = key->sym[kbd_level_altgr] == 0u &&
                    key->sym[kbd_level_shift_altgr] == 0u;

    if (altgr && !two_level) {
        uint32_t symbol = shift ? key->sym[kbd_level_shift_altgr] : 0u;

        return symbol != 0u ? symbol : key->sym[kbd_level_altgr];
    }
    if (key->caps != 0u && caps_lock) {
        shift = !shift;
    }
    return key->sym[shift ? kbd_level_shift : kbd_level_base];
}

static int layout_has_altgr(size_t layout)
{
    return layout < g_kbd_layout_count && g_kbd_layouts[layout].altgr != 0;
}

size_t gem_keyboard_layout_count(void)
{
    return g_kbd_layout_count;
}

const char *gem_keyboard_layout_id(size_t index)
{
    return index < g_kbd_layout_count ? g_kbd_layouts[index].id : NULL;
}

const char *gem_keyboard_layout_name(size_t index)
{
    return index < g_kbd_layout_count ? g_kbd_layouts[index].name : NULL;
}

int gem_keyboard_layout_find(const char *id)
{
    size_t index;

    if (id == NULL) {
        return -1;
    }
    for (index = 0u; index < g_kbd_layout_count; ++index) {
        if (strcmp(g_kbd_layouts[index].id, id) == 0) {
            return (int)index;
        }
    }
    return -1;
}

void gem_keyboard_init(gem_keyboard_t *keyboard)
{
    if (keyboard == NULL) {
        return;
    }
    memset(keyboard, 0, sizeof(*keyboard));
    keyboard->layout =
        (size_t)gem_keyboard_layout_find(GEM_KEYBOARD_DEFAULT_LAYOUT);
}

int gem_keyboard_set_layout(gem_keyboard_t *keyboard, const char *id)
{
    int index = gem_keyboard_layout_find(id);

    if (keyboard == NULL || index < 0) {
        return 0;
    }
    keyboard->layout = (size_t)index;
    keyboard->held = 0u;
    keyboard->dead = 0u;
    return 1;
}

const char *gem_keyboard_current_layout(const gem_keyboard_t *keyboard)
{
    return keyboard != NULL ? gem_keyboard_layout_id(keyboard->layout)
                            : GEM_KEYBOARD_DEFAULT_LAYOUT;
}

void gem_keyboard_reset(gem_keyboard_t *keyboard)
{
    if (keyboard != NULL) {
        keyboard->held = 0u;
        keyboard->dead = 0u;
    }
}

uint16_t gem_keyboard_modifiers(const gem_keyboard_t *keyboard)
{
    uint16_t modifiers = 0u;

    if (keyboard == NULL) {
        return 0u;
    }
    if ((keyboard->held & held_rshift) != 0u) {
        modifiers |= gem_keyboard_mod_rshift;
    }
    if ((keyboard->held & held_lshift) != 0u) {
        modifiers |= gem_keyboard_mod_lshift;
    }
    if ((keyboard->held & (held_lctrl | held_rctrl)) != 0u) {
        modifiers |= gem_keyboard_mod_ctrl;
    }
    if ((keyboard->held & held_lalt) != 0u ||
        ((keyboard->held & held_ralt) != 0u &&
         !layout_has_altgr(keyboard->layout))) {
        modifiers |= gem_keyboard_mod_alt;
    }
    return modifiers;
}

static void emit(const gem_keyboard_t *keyboard, gem_keyboard_event_t *event,
                 uint8_t usage, uint32_t text, int pressed)
{
    unsigned char atari = 0u;

    if (text != 0u && (text & GEM_KBD_DEAD) == 0u) {
        atari = gem_charset_unicode_to_atari(text);
    } else {
        text = 0u;
    }
    event->key = (uint16_t)(((uint16_t)usage << 8) | atari);
    event->modifiers = gem_keyboard_modifiers(keyboard);
    event->text = pressed ? text : 0u;
    event->pressed = pressed;
}

static uint32_t compose(uint32_t accent, uint32_t base)
{
    size_t index;

    for (index = 0u; index < g_kbd_compose_count; ++index) {
        if (g_kbd_compose[index].accent == accent &&
            g_kbd_compose[index].base == base) {
            return g_kbd_compose[index].result;
        }
    }
    return 0u;
}

static uint32_t current_symbol(const gem_keyboard_t *keyboard, uint8_t usage)
{
    kbd_key_t key;
    int altgr = layout_has_altgr(keyboard->layout) &&
                (keyboard->held & held_ralt) != 0u;

    if (!resolve_key(keyboard->layout, usage, &key)) {
        return 0u;
    }
    return key_symbol(&key,
                      (keyboard->held & (held_lshift | held_rshift)) != 0u,
                      keyboard->caps_lock, altgr);
}

/* Combines a pending dead key with the next character press. */
static size_t
press_after_dead(gem_keyboard_t *keyboard, uint8_t usage, uint32_t symbol,
                 gem_keyboard_event_t out[GEM_KEYBOARD_EVENTS_MAX])
{
    uint32_t accent = keyboard->dead;
    uint32_t composed;

    if (symbol == 0u) {
        emit(keyboard, &out[0], usage, 0u, 1);
        return 1u;
    }
    keyboard->dead = 0u;
    if (symbol < 0x20u) {
        emit(keyboard, &out[0], usage, symbol, 1);
        return 1u;
    }
    composed = compose(accent, symbol);
    if (composed != 0u) {
        emit(keyboard, &out[0], usage, composed, 1);
        return 1u;
    }
    emit(keyboard, &out[0], usage, accent, 1);
    if (symbol == ' ') {
        return 1u;
    }
    emit(keyboard, &out[1], usage, symbol, 1);
    return 2u;
}

size_t gem_keyboard_translate(gem_keyboard_t *keyboard, uint8_t usage,
                              int pressed,
                              gem_keyboard_event_t out[GEM_KEYBOARD_EVENTS_MAX])
{
    uint16_t modifier;
    uint32_t symbol;

    if (keyboard == NULL || out == NULL) {
        return 0u;
    }
    modifier = held_bit(usage);
    if (modifier != 0u) {
        if (pressed) {
            keyboard->held = (uint16_t)(keyboard->held | modifier);
        } else {
            keyboard->held = (uint16_t)(keyboard->held & (uint16_t)~modifier);
        }
        emit(keyboard, &out[0], usage, 0u, pressed);
        return 1u;
    }
    if (usage == usage_caps_lock) {
        if (pressed) {
            keyboard->caps_lock = !keyboard->caps_lock;
        }
        emit(keyboard, &out[0], usage, 0u, pressed);
        return 1u;
    }

    symbol = current_symbol(keyboard, usage);
    if (!pressed) {
        emit(keyboard, &out[0], usage, symbol, 0);
        return 1u;
    }
    if ((symbol & GEM_KBD_DEAD) != 0u) {
        uint32_t accent = symbol & ~GEM_KBD_DEAD;

        if (keyboard->dead == 0u) {
            keyboard->dead = accent;
            emit(keyboard, &out[0], usage, 0u, 1);
            return 1u;
        }
        emit(keyboard, &out[0], usage, keyboard->dead, 1);
        keyboard->dead = keyboard->dead == accent ? 0u : accent;
        return 1u;
    }
    if (keyboard->dead != 0u) {
        return press_after_dead(keyboard, usage, symbol, out);
    }
    emit(keyboard, &out[0], usage, symbol, 1);
    return 1u;
}

uint32_t gem_keyboard_layout_char(size_t layout, uint8_t usage, int shift,
                                  int caps_lock, int altgr)
{
    kbd_key_t key;
    uint32_t symbol;

    if (layout >= g_kbd_layout_count || !resolve_key(layout, usage, &key)) {
        return 0u;
    }
    symbol = key_symbol(&key, shift != 0, caps_lock != 0,
                        altgr != 0 && layout_has_altgr(layout));
    return symbol & ~GEM_KBD_DEAD;
}
