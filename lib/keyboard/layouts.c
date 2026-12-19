/*
 * Defines the built-in keyboard layouts: US and UK English, German,
 * French, Italian, Spanish and Slovenian on a standard 104/105-key PC
 * keyboard, plus the keys shared by every layout and the dead-key
 * compositions for the Latin accents those layouts produce.
 *
 * Positions follow the corresponding XKB "basic" layouts. ISO keyboards
 * report the key beside Enter as either usage 0x31 or 0x32 depending on the
 * host, so both carry the same symbols.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "keyboard_layouts.h"

#define K(usage, base, shift)                                                  \
    {                                                                          \
        (usage), 0u,                                                           \
        {                                                                      \
            (base), (shift), 0u, 0u                                            \
        }                                                                      \
    }
#define KA(usage, base, shift, altgr)                                          \
    {                                                                          \
        (usage), 0u,                                                           \
        {                                                                      \
            (base), (shift), (altgr), 0u                                       \
        }                                                                      \
    }
#define KA2(usage, base, shift, altgr, shift_altgr)                            \
    {                                                                          \
        (usage), 0u,                                                           \
        {                                                                      \
            (base), (shift), (altgr), (shift_altgr)                            \
        }                                                                      \
    }
#define L(usage, base, shift)                                                  \
    {                                                                          \
        (usage), 1u,                                                           \
        {                                                                      \
            (base), (shift), 0u, 0u                                            \
        }                                                                      \
    }
#define LA(usage, base, shift, altgr)                                          \
    {                                                                          \
        (usage), 1u,                                                           \
        {                                                                      \
            (base), (shift), (altgr), 0u                                       \
        }                                                                      \
    }
#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

/* Spacing accents that identify dead keys. */
enum {
    acc_grave = 0x0060,
    acc_circumflex = 0x005e,
    acc_tilde = 0x007e,
    acc_diaeresis = 0x00a8,
    acc_acute = 0x00b4,
    acc_cedilla = 0x00b8,
    acc_ring = 0x00b0,
    acc_caron = 0x02c7,
    acc_breve = 0x02d8,
    acc_abovedot = 0x02d9,
    acc_ogonek = 0x02db,
    acc_doubleacute = 0x02dd
};

const kbd_key_t g_kbd_common_keys[] = {
    {0x28u, 0u, {'\n', '\n', '\n', '\n'}},
    {0x29u, 0u, {27u, 27u, 27u, 27u}},
    {0x2au, 0u, {'\b', '\b', '\b', '\b'}},
    {0x2bu, 0u, {'\t', '\t', '\t', '\t'}},
    {0x2cu, 0u, {' ', ' ', ' ', ' '}},
    K(0x54u, '/', '/'),
    K(0x55u, '*', '*'),
    K(0x56u, '-', '-'),
    K(0x57u, '+', '+'),
    {0x58u, 0u, {'\n', '\n', '\n', '\n'}},
    K(0x59u, '1', '1'),
    K(0x5au, '2', '2'),
    K(0x5bu, '3', '3'),
    K(0x5cu, '4', '4'),
    K(0x5du, '5', '5'),
    K(0x5eu, '6', '6'),
    K(0x5fu, '7', '7'),
    K(0x60u, '8', '8'),
    K(0x61u, '9', '9'),
    K(0x62u, '0', '0'),
    K(0x63u, '.', '.'),
};
const size_t g_kbd_common_key_count = COUNT(g_kbd_common_keys);

static const kbd_key_t g_us_keys[] = {
    K(0x1eu, '1', '!'),  K(0x1fu, '2', '@'), K(0x20u, '3', '#'),
    K(0x21u, '4', '$'),  K(0x22u, '5', '%'), K(0x23u, '6', '^'),
    K(0x24u, '7', '&'),  K(0x25u, '8', '*'), K(0x26u, '9', '('),
    K(0x27u, '0', ')'),  K(0x2du, '-', '_'), K(0x2eu, '=', '+'),
    K(0x2fu, '[', '{'),  K(0x30u, ']', '}'), K(0x31u, '\\', '|'),
    K(0x32u, '\\', '|'), K(0x33u, ';', ':'), K(0x34u, '\'', '"'),
    K(0x35u, '`', '~'),  K(0x36u, ',', '<'), K(0x37u, '.', '>'),
    K(0x38u, '/', '?'),  K(0x64u, '<', '>'),
};

static const kbd_key_t g_gb_keys[] = {
    K(0x1fu, '2', '"'),
    K(0x20u, '3', 0x00a3u),
    KA(0x21u, '4', '$', 0x20acu),
    K(0x34u, '\'', '@'),
    K(0x31u, '#', '~'),
    K(0x32u, '#', '~'),
    KA(0x35u, '`', 0x00acu, 0x00a6u),
    K(0x64u, '\\', '|'),
};

static const kbd_key_t g_de_keys[] = {
    K(0x1eu, '1', '!'),
    KA(0x1fu, '2', '"', 0x00b2u),
    KA(0x20u, '3', 0x00a7u, 0x00b3u),
    K(0x21u, '4', '$'),
    K(0x22u, '5', '%'),
    K(0x23u, '6', '&'),
    KA(0x24u, '7', '/', '{'),
    KA(0x25u, '8', '(', '['),
    KA(0x26u, '9', ')', ']'),
    KA(0x27u, '0', '=', '}'),
    KA(0x2du, 0x00dfu, '?', '\\'),
    K(0x2eu, GEM_KBD_DK(acc_acute), GEM_KBD_DK(acc_grave)),
    L(0x2fu, 0x00fcu, 0x00dcu),
    KA(0x30u, '+', '*', '~'),
    K(0x31u, '#', '\''),
    K(0x32u, '#', '\''),
    L(0x33u, 0x00f6u, 0x00d6u),
    L(0x34u, 0x00e4u, 0x00c4u),
    K(0x35u, GEM_KBD_DK(acc_circumflex), 0x00b0u),
    K(0x36u, ',', ';'),
    K(0x37u, '.', ':'),
    K(0x38u, '-', '_'),
    KA(0x64u, '<', '>', '|'),
    LA(0x14u, 'q', 'Q', '@'),
    LA(0x08u, 'e', 'E', 0x20acu),
    LA(0x10u, 'm', 'M', 0x00b5u),
};

static const kbd_key_t g_fr_keys[] = {
    K(0x1eu, '&', '1'),
    KA(0x1fu, 0x00e9u, '2', GEM_KBD_DK(acc_tilde)),
    KA(0x20u, '"', '3', '#'),
    KA(0x21u, '\'', '4', '{'),
    KA(0x22u, '(', '5', '['),
    KA(0x23u, '-', '6', '|'),
    KA(0x24u, 0x00e8u, '7', GEM_KBD_DK(acc_grave)),
    KA(0x25u, '_', '8', '\\'),
    KA(0x26u, 0x00e7u, '9', '^'),
    KA(0x27u, 0x00e0u, '0', '@'),
    KA(0x2du, ')', 0x00b0u, ']'),
    KA(0x2eu, '=', '+', '}'),
    K(0x2fu, GEM_KBD_DK(acc_circumflex), GEM_KBD_DK(acc_diaeresis)),
    KA(0x30u, '$', 0x00a3u, 0x00a4u),
    K(0x31u, '*', 0x00b5u),
    K(0x32u, '*', 0x00b5u),
    L(0x33u, 'm', 'M'),
    K(0x34u, 0x00f9u, '%'),
    K(0x35u, 0x00b2u, 0u),
    K(0x10u, ',', '?'),
    K(0x36u, ';', '.'),
    K(0x37u, ':', '/'),
    K(0x38u, '!', 0x00a7u),
    K(0x64u, '<', '>'),
    LA(0x08u, 'e', 'E', 0x20acu),
};

static const kbd_key_t g_it_keys[] = {
    K(0x1eu, '1', '!'),
    K(0x1fu, '2', '"'),
    K(0x20u, '3', 0x00a3u),
    K(0x21u, '4', '$'),
    K(0x22u, '5', '%'),
    K(0x23u, '6', '&'),
    K(0x24u, '7', '/'),
    K(0x25u, '8', '('),
    K(0x26u, '9', ')'),
    K(0x27u, '0', '='),
    KA(0x2du, '\'', '?', '`'),
    KA(0x2eu, 0x00ecu, '^', '~'),
    KA2(0x2fu, 0x00e8u, 0x00e9u, '[', '{'),
    KA2(0x30u, '+', '*', ']', '}'),
    KA(0x33u, 0x00f2u, 0x00e7u, '@'),
    KA(0x34u, 0x00e0u, 0x00b0u, '#'),
    K(0x31u, 0x00f9u, 0x00a7u),
    K(0x32u, 0x00f9u, 0x00a7u),
    K(0x35u, '\\', '|'),
    K(0x36u, ',', ';'),
    K(0x37u, '.', ':'),
    K(0x38u, '-', '_'),
    K(0x64u, '<', '>'),
    LA(0x08u, 'e', 'E', 0x20acu),
};

static const kbd_key_t g_es_keys[] = {
    KA(0x1eu, '1', '!', '|'),
    KA(0x1fu, '2', '"', '@'),
    KA(0x20u, '3', 0x00b7u, '#'),
    KA(0x21u, '4', '$', '~'),
    K(0x22u, '5', '%'),
    KA(0x23u, '6', '&', 0x00acu),
    K(0x24u, '7', '/'),
    K(0x25u, '8', '('),
    K(0x26u, '9', ')'),
    K(0x27u, '0', '='),
    K(0x2du, '\'', '?'),
    K(0x2eu, 0x00a1u, 0x00bfu),
    KA(0x2fu, GEM_KBD_DK(acc_grave), GEM_KBD_DK(acc_circumflex), '['),
    KA(0x30u, '+', '*', ']'),
    L(0x33u, 0x00f1u, 0x00d1u),
    KA(0x34u, GEM_KBD_DK(acc_acute), GEM_KBD_DK(acc_diaeresis), '{'),
    {0x31u, 1u, {0x00e7u, 0x00c7u, '}', 0u}},
    {0x32u, 1u, {0x00e7u, 0x00c7u, '}', 0u}},
    KA(0x35u, 0x00bau, 0x00aau, '\\'),
    K(0x36u, ',', ';'),
    K(0x37u, '.', ':'),
    K(0x38u, '-', '_'),
    K(0x64u, '<', '>'),
    LA(0x08u, 'e', 'E', 0x20acu),
};

static const kbd_key_t g_si_keys[] = {
    KA(0x1eu, '1', '!', '~'),
    KA(0x1fu, '2', '"', GEM_KBD_DK(acc_caron)),
    KA(0x20u, '3', '#', GEM_KBD_DK(acc_circumflex)),
    KA(0x21u, '4', '$', GEM_KBD_DK(acc_breve)),
    KA(0x22u, '5', '%', GEM_KBD_DK(acc_ring)),
    KA(0x23u, '6', '&', GEM_KBD_DK(acc_ogonek)),
    KA(0x24u, '7', '/', '`'),
    KA(0x25u, '8', '(', GEM_KBD_DK(acc_abovedot)),
    KA(0x26u, '9', ')', GEM_KBD_DK(acc_acute)),
    KA(0x27u, '0', '=', GEM_KBD_DK(acc_doubleacute)),
    KA(0x2du, '\'', '?', GEM_KBD_DK(acc_diaeresis)),
    KA(0x2eu, '+', '*', GEM_KBD_DK(acc_cedilla)),
    LA(0x2fu, 0x0161u, 0x0160u, 0x00f7u),
    LA(0x30u, 0x0111u, 0x0110u, 0x00d7u),
    L(0x33u, 0x010du, 0x010cu),
    LA(0x34u, 0x0107u, 0x0106u, 0x00dfu),
    LA(0x31u, 0x017eu, 0x017du, 0x00a4u),
    LA(0x32u, 0x017eu, 0x017du, 0x00a4u),
    K(0x35u, GEM_KBD_DK(acc_cedilla), GEM_KBD_DK(acc_diaeresis)),
    KA(0x36u, ',', ';', '<'),
    KA(0x37u, '.', ':', '>'),
    K(0x38u, '-', '_'),
    KA(0x64u, '<', '>', '|'),
    LA(0x14u, 'q', 'Q', '\\'),
    LA(0x1au, 'w', 'W', '|'),
    LA(0x08u, 'e', 'E', 0x20acu),
    LA(0x09u, 'f', 'F', '['),
    LA(0x0au, 'g', 'G', ']'),
    LA(0x0eu, 'k', 'K', 0x0142u),
    LA(0x0fu, 'l', 'L', 0x0141u),
    LA(0x19u, 'v', 'V', '@'),
    LA(0x05u, 'b', 'B', '{'),
    LA(0x11u, 'n', 'N', '}'),
    LA(0x10u, 'm', 'M', 0x00a7u),
};

static const char g_qwerty[] = "abcdefghijklmnopqrstuvwxyz";
static const char g_qwertz[] = "abcdefghijklmnopqrstuvwxzy";
static const char g_azerty[] = "qbcdefghijklmnoparstuvzxyw";

const kbd_layout_t g_kbd_layouts[] = {
    {"us", "US English", -1, g_qwerty, 0, g_us_keys, COUNT(g_us_keys)},
    {"gb", "UK English", 0, g_qwerty, 1, g_gb_keys, COUNT(g_gb_keys)},
    {"de", "German", -1, g_qwertz, 1, g_de_keys, COUNT(g_de_keys)},
    {"fr", "French", -1, g_azerty, 1, g_fr_keys, COUNT(g_fr_keys)},
    {"it", "Italian", -1, g_qwerty, 1, g_it_keys, COUNT(g_it_keys)},
    {"es", "Spanish", -1, g_qwerty, 1, g_es_keys, COUNT(g_es_keys)},
    {"si", "Slovenian", -1, g_qwertz, 1, g_si_keys, COUNT(g_si_keys)},
};
const size_t g_kbd_layout_count = COUNT(g_kbd_layouts);

const kbd_compose_t g_kbd_compose[] = {
    {acc_acute, 'a', 0x00e1},       {acc_acute, 'A', 0x00c1},
    {acc_acute, 'e', 0x00e9},       {acc_acute, 'E', 0x00c9},
    {acc_acute, 'i', 0x00ed},       {acc_acute, 'I', 0x00cd},
    {acc_acute, 'o', 0x00f3},       {acc_acute, 'O', 0x00d3},
    {acc_acute, 'u', 0x00fa},       {acc_acute, 'U', 0x00da},
    {acc_acute, 'y', 0x00fd},       {acc_acute, 'Y', 0x00dd},
    {acc_acute, 'c', 0x0107},       {acc_acute, 'C', 0x0106},
    {acc_acute, 'n', 0x0144},       {acc_acute, 'N', 0x0143},
    {acc_acute, 's', 0x015b},       {acc_acute, 'S', 0x015a},
    {acc_acute, 'z', 0x017a},       {acc_acute, 'Z', 0x0179},
    {acc_acute, 'l', 0x013a},       {acc_acute, 'L', 0x0139},
    {acc_acute, 'r', 0x0155},       {acc_acute, 'R', 0x0154},
    {acc_grave, 'a', 0x00e0},       {acc_grave, 'A', 0x00c0},
    {acc_grave, 'e', 0x00e8},       {acc_grave, 'E', 0x00c8},
    {acc_grave, 'i', 0x00ec},       {acc_grave, 'I', 0x00cc},
    {acc_grave, 'o', 0x00f2},       {acc_grave, 'O', 0x00d2},
    {acc_grave, 'u', 0x00f9},       {acc_grave, 'U', 0x00d9},
    {acc_circumflex, 'a', 0x00e2},  {acc_circumflex, 'A', 0x00c2},
    {acc_circumflex, 'e', 0x00ea},  {acc_circumflex, 'E', 0x00ca},
    {acc_circumflex, 'i', 0x00ee},  {acc_circumflex, 'I', 0x00ce},
    {acc_circumflex, 'o', 0x00f4},  {acc_circumflex, 'O', 0x00d4},
    {acc_circumflex, 'u', 0x00fb},  {acc_circumflex, 'U', 0x00db},
    {acc_diaeresis, 'a', 0x00e4},   {acc_diaeresis, 'A', 0x00c4},
    {acc_diaeresis, 'e', 0x00eb},   {acc_diaeresis, 'E', 0x00cb},
    {acc_diaeresis, 'i', 0x00ef},   {acc_diaeresis, 'I', 0x00cf},
    {acc_diaeresis, 'o', 0x00f6},   {acc_diaeresis, 'O', 0x00d6},
    {acc_diaeresis, 'u', 0x00fc},   {acc_diaeresis, 'U', 0x00dc},
    {acc_diaeresis, 'y', 0x00ff},   {acc_diaeresis, 'Y', 0x0178},
    {acc_tilde, 'a', 0x00e3},       {acc_tilde, 'A', 0x00c3},
    {acc_tilde, 'n', 0x00f1},       {acc_tilde, 'N', 0x00d1},
    {acc_tilde, 'o', 0x00f5},       {acc_tilde, 'O', 0x00d5},
    {acc_caron, 'c', 0x010d},       {acc_caron, 'C', 0x010c},
    {acc_caron, 's', 0x0161},       {acc_caron, 'S', 0x0160},
    {acc_caron, 'z', 0x017e},       {acc_caron, 'Z', 0x017d},
    {acc_caron, 'e', 0x011b},       {acc_caron, 'E', 0x011a},
    {acc_caron, 'r', 0x0159},       {acc_caron, 'R', 0x0158},
    {acc_caron, 'n', 0x0148},       {acc_caron, 'N', 0x0147},
    {acc_caron, 'd', 0x010f},       {acc_caron, 'D', 0x010e},
    {acc_caron, 't', 0x0165},       {acc_caron, 'T', 0x0164},
    {acc_caron, 'l', 0x013e},       {acc_caron, 'L', 0x013d},
    {acc_breve, 'a', 0x0103},       {acc_breve, 'A', 0x0102},
    {acc_breve, 'g', 0x011f},       {acc_breve, 'G', 0x011e},
    {acc_breve, 'u', 0x016d},       {acc_breve, 'U', 0x016c},
    {acc_ring, 'a', 0x00e5},        {acc_ring, 'A', 0x00c5},
    {acc_ring, 'u', 0x016f},        {acc_ring, 'U', 0x016e},
    {acc_ogonek, 'a', 0x0105},      {acc_ogonek, 'A', 0x0104},
    {acc_ogonek, 'e', 0x0119},      {acc_ogonek, 'E', 0x0118},
    {acc_abovedot, 'z', 0x017c},    {acc_abovedot, 'Z', 0x017b},
    {acc_abovedot, 'e', 0x0117},    {acc_abovedot, 'E', 0x0116},
    {acc_abovedot, 'I', 0x0130},    {acc_doubleacute, 'o', 0x0151},
    {acc_doubleacute, 'O', 0x0150}, {acc_doubleacute, 'u', 0x0171},
    {acc_doubleacute, 'U', 0x0170}, {acc_cedilla, 'c', 0x00e7},
    {acc_cedilla, 'C', 0x00c7},     {acc_cedilla, 's', 0x015f},
    {acc_cedilla, 'S', 0x015e},
};
const size_t g_kbd_compose_count = COUNT(g_kbd_compose);
