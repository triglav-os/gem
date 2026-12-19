/*
 * Verifies the built-in keyboard layouts: the US layout reproduces every
 * key word of the previous hard-coded US translation, Shift/Caps Lock
 * select letter case, AltGr reaches third-level symbols, dead keys compose
 * accents, and Atari ST forms are reported in the key word's low byte.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "platform/keyboard.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum {
    u_lshift = 0xe1,
    u_rshift = 0xe5,
    u_lctrl = 0xe0,
    u_lalt = 0xe2,
    u_ralt = 0xe6,
    u_caps = 0x39
};

/* The US translation used before national layouts, kept as a baseline. */
static unsigned char legacy_us_ascii(unsigned usage, int shifted)
{
    static const char digits[] = "123456789";
    static const char shifted_digits[] = "!@#$%^&*(";

    if (usage >= 4u && usage <= 29u)
        return (unsigned char)((shifted ? 'A' : 'a') + (int)(usage - 4u));
    if (usage >= 30u && usage <= 38u)
        return (unsigned char)(shifted ? shifted_digits[usage - 30u]
                                       : digits[usage - 30u]);
    switch (usage) {
        case 39u:
            return (unsigned char)(shifted ? ')' : '0');
        case 40u:
            return '\n';
        case 41u:
            return 27u;
        case 42u:
            return '\b';
        case 43u:
            return '\t';
        case 44u:
            return ' ';
        case 45u:
            return (unsigned char)(shifted ? '_' : '-');
        case 46u:
            return (unsigned char)(shifted ? '+' : '=');
        case 47u:
            return (unsigned char)(shifted ? '{' : '[');
        case 48u:
            return (unsigned char)(shifted ? '}' : ']');
        case 49u:
            return (unsigned char)(shifted ? '|' : '\\');
        case 51u:
            return (unsigned char)(shifted ? ':' : ';');
        case 52u:
            return (unsigned char)(shifted ? '"' : '\'');
        case 53u:
            return (unsigned char)(shifted ? '~' : '`');
        case 54u:
            return (unsigned char)(shifted ? '<' : ',');
        case 55u:
            return (unsigned char)(shifted ? '>' : '.');
        case 56u:
            return (unsigned char)(shifted ? '?' : '/');
        default:
            return 0u;
    }
}

static gem_keyboard_event_t press(gem_keyboard_t *keyboard, unsigned usage)
{
    gem_keyboard_event_t events[GEM_KEYBOARD_EVENTS_MAX];
    size_t count = gem_keyboard_translate(keyboard, (uint8_t)usage, 1, events);

    assert(count == 1u);
    return events[0];
}

static void release(gem_keyboard_t *keyboard, unsigned usage)
{
    gem_keyboard_event_t events[GEM_KEYBOARD_EVENTS_MAX];

    assert(gem_keyboard_translate(keyboard, (uint8_t)usage, 0, events) == 1u);
    assert(events[0].pressed == 0 && events[0].text == 0u);
}

static uint32_t type(gem_keyboard_t *keyboard, unsigned usage)
{
    gem_keyboard_event_t event = press(keyboard, usage);

    release(keyboard, usage);
    return event.text;
}

static void test_us_baseline(void)
{
    gem_keyboard_t keyboard;
    unsigned usage;
    int shifted;

    gem_keyboard_init(&keyboard);
    assert(strcmp(gem_keyboard_current_layout(&keyboard), "us") == 0);
    for (shifted = 0; shifted <= 1; ++shifted) {
        if (shifted)
            (void)press(&keyboard, u_lshift);
        for (usage = 4u; usage <= 0x38u; ++usage) {
            unsigned char legacy = legacy_us_ascii(usage, shifted);
            gem_keyboard_event_t event;

            if (legacy == 0u)
                continue;
            event = press(&keyboard, usage);
            release(&keyboard, usage);
            assert(event.key == (uint16_t)((usage << 8) | legacy));
            assert(event.text == legacy);
            assert(event.modifiers == (shifted ? gem_keyboard_mod_lshift : 0u));
        }
        if (shifted)
            release(&keyboard, u_lshift);
    }
    /* Keys without characters keep their scan code and a zero low byte. */
    assert(press(&keyboard, 0x4cu).key == 0x4c00u);
    release(&keyboard, 0x4cu);
    assert(press(&keyboard, 0x52u).key == 0x5200u);
    release(&keyboard, 0x52u);
}

static void test_modifiers_and_caps(void)
{
    gem_keyboard_t keyboard;
    gem_keyboard_event_t event;

    gem_keyboard_init(&keyboard);
    (void)press(&keyboard, u_lctrl);
    event = press(&keyboard, 0x04u);
    assert(event.key == 0x0461u && event.modifiers == gem_keyboard_mod_ctrl);
    release(&keyboard, 0x04u);
    release(&keyboard, u_lctrl);

    /* US right Alt stays Alt; the character does not change. */
    (void)press(&keyboard, u_ralt);
    event = press(&keyboard, 0x04u);
    assert(event.text == 'a' && event.modifiers == gem_keyboard_mod_alt);
    release(&keyboard, 0x04u);
    release(&keyboard, u_ralt);

    (void)press(&keyboard, u_caps);
    release(&keyboard, u_caps);
    assert(type(&keyboard, 0x04u) == 'A');
    assert(type(&keyboard, 0x1eu) == '1');
    (void)press(&keyboard, u_rshift);
    assert(press(&keyboard, 0x04u).text == 'a');
    release(&keyboard, 0x04u);
    release(&keyboard, u_rshift);
}

static void test_national_layouts(void)
{
    gem_keyboard_t keyboard;
    gem_keyboard_event_t event;

    gem_keyboard_init(&keyboard);
    assert(gem_keyboard_set_layout(&keyboard, "de") == 1);
    assert(type(&keyboard, 0x1cu) == 'z');
    assert(type(&keyboard, 0x1du) == 'y');
    event = press(&keyboard, 0x33u);
    assert(event.text == 0x00f6u && event.key == (uint16_t)(0x3300u | 0x94u));
    release(&keyboard, 0x33u);
    (void)press(&keyboard, u_ralt);
    event = press(&keyboard, 0x14u);
    assert(event.text == '@' && event.modifiers == 0u);
    release(&keyboard, 0x14u);
    assert(type(&keyboard, 0x08u) == 0x20acu);
    release(&keyboard, u_ralt);

    assert(gem_keyboard_set_layout(&keyboard, "fr") == 1);
    assert(type(&keyboard, 0x04u) == 'q');
    assert(type(&keyboard, 0x14u) == 'a');
    assert(type(&keyboard, 0x33u) == 'm');
    assert(type(&keyboard, 0x1fu) == 0x00e9u);
    (void)press(&keyboard, u_lshift);
    assert(type(&keyboard, 0x1fu) == '2');
    release(&keyboard, u_lshift);

    assert(gem_keyboard_set_layout(&keyboard, "gb") == 1);
    (void)press(&keyboard, u_lshift);
    event = press(&keyboard, 0x20u);
    assert(event.text == 0x00a3u && (event.key & 0xffu) == 0x9cu);
    release(&keyboard, 0x20u);
    release(&keyboard, u_lshift);

    assert(gem_keyboard_set_layout(&keyboard, "si") == 1);
    event = press(&keyboard, 0x33u);
    /* No Atari ST form exists for c-caron: the low byte is zero. */
    assert(event.text == 0x010du && (event.key & 0xffu) == 0u);
    release(&keyboard, 0x33u);
    (void)press(&keyboard, u_caps);
    release(&keyboard, u_caps);
    assert(type(&keyboard, 0x2fu) == 0x0160u);
    assert(type(&keyboard, 0x31u) == 0x017du);
    assert(type(&keyboard, 0x32u) == 0x017du);

    assert(gem_keyboard_set_layout(&keyboard, "xx") == 0);
    assert(strcmp(gem_keyboard_current_layout(&keyboard), "si") == 0);
}

static void test_dead_keys(void)
{
    gem_keyboard_t keyboard;
    gem_keyboard_event_t events[GEM_KEYBOARD_EVENTS_MAX];
    gem_keyboard_event_t event;

    gem_keyboard_init(&keyboard);
    assert(gem_keyboard_set_layout(&keyboard, "de") == 1);
    event = press(&keyboard, 0x2eu);
    assert(event.text == 0u && event.key == 0x2e00u);
    release(&keyboard, 0x2eu);
    assert(type(&keyboard, 0x08u) == 0x00e9u);

    /* Dead circumflex then space yields the spacing accent. */
    (void)press(&keyboard, 0x35u);
    release(&keyboard, 0x35u);
    assert(type(&keyboard, 0x2cu) == '^');

    /* A character the accent cannot take produces both characters. */
    (void)press(&keyboard, 0x35u);
    release(&keyboard, 0x35u);
    assert(gem_keyboard_translate(&keyboard, 0x1bu, 1, events) == 2u);
    assert(events[0].text == '^' && events[1].text == 'x');
    release(&keyboard, 0x1bu);

    /* Slovenian AltGr+2 is a dead caron. */
    assert(gem_keyboard_set_layout(&keyboard, "si") == 1);
    (void)press(&keyboard, u_ralt);
    (void)press(&keyboard, 0x1fu);
    release(&keyboard, 0x1fu);
    release(&keyboard, u_ralt);
    assert(type(&keyboard, 0x16u) == 0x0161u);

    /* Escape cancels a pending accent. */
    assert(gem_keyboard_set_layout(&keyboard, "es") == 1);
    (void)press(&keyboard, 0x34u);
    release(&keyboard, 0x34u);
    assert(type(&keyboard, 0x29u) == 27u);
    assert(type(&keyboard, 0x08u) == 'e');
}

static void test_layout_queries(void)
{
    size_t index;

    assert(gem_keyboard_layout_count() == 7u);
    for (index = 0u; index < gem_keyboard_layout_count(); ++index) {
        assert(gem_keyboard_layout_find(gem_keyboard_layout_id(index)) ==
               (int)index);
        assert(gem_keyboard_layout_name(index) != NULL);
    }
    assert(gem_keyboard_layout_id(index) == NULL);
    assert(gem_keyboard_layout_char((size_t)gem_keyboard_layout_find("de"),
                                    0x1cu, 1, 0, 0) == 'Z');
    assert(gem_keyboard_layout_char((size_t)gem_keyboard_layout_find("de"),
                                    0x2eu, 0, 0, 0) == 0x00b4u);
    assert(gem_keyboard_layout_char((size_t)gem_keyboard_layout_find("us"),
                                    0x14u, 0, 0, 1) == 'q');
}

int main(void)
{
    test_us_baseline();
    test_modifiers_and_caps();
    test_national_layouts();
    test_dead_keys();
    test_layout_queries();
    puts("test_keyboard: ok");
    return 0;
}
