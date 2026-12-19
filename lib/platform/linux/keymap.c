/*
 * Maps Linux evdev key codes to the USB HID usages GEM applications receive
 * as scan codes. The table covers the main block, function keys, editing
 * and cursor keys, the numeric keypad, the ISO 102nd key and modifiers.
 * Linux reports both the US backslash key and the ISO key beside Enter as
 * KEY_BACKSLASH; the layouts give usages 0x31 and 0x32 the same symbols.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "keymap.h"

#include <linux/input-event-codes.h>
#include <stddef.h>

typedef struct keymap_entry {
    uint16_t code;
    uint8_t usage;
} keymap_entry_t;

static const keymap_entry_t g_keymap[] = {
    {KEY_ESC, 0x29u},        {KEY_1, 0x1eu},         {KEY_2, 0x1fu},
    {KEY_3, 0x20u},          {KEY_4, 0x21u},         {KEY_5, 0x22u},
    {KEY_6, 0x23u},          {KEY_7, 0x24u},         {KEY_8, 0x25u},
    {KEY_9, 0x26u},          {KEY_0, 0x27u},         {KEY_MINUS, 0x2du},
    {KEY_EQUAL, 0x2eu},      {KEY_BACKSPACE, 0x2au}, {KEY_TAB, 0x2bu},
    {KEY_Q, 0x14u},          {KEY_W, 0x1au},         {KEY_E, 0x08u},
    {KEY_R, 0x15u},          {KEY_T, 0x17u},         {KEY_Y, 0x1cu},
    {KEY_U, 0x18u},          {KEY_I, 0x0cu},         {KEY_O, 0x12u},
    {KEY_P, 0x13u},          {KEY_LEFTBRACE, 0x2fu}, {KEY_RIGHTBRACE, 0x30u},
    {KEY_ENTER, 0x28u},      {KEY_LEFTCTRL, 0xe0u},  {KEY_A, 0x04u},
    {KEY_S, 0x16u},          {KEY_D, 0x07u},         {KEY_F, 0x09u},
    {KEY_G, 0x0au},          {KEY_H, 0x0bu},         {KEY_J, 0x0du},
    {KEY_K, 0x0eu},          {KEY_L, 0x0fu},         {KEY_SEMICOLON, 0x33u},
    {KEY_APOSTROPHE, 0x34u}, {KEY_GRAVE, 0x35u},     {KEY_LEFTSHIFT, 0xe1u},
    {KEY_BACKSLASH, 0x31u},  {KEY_Z, 0x1du},         {KEY_X, 0x1bu},
    {KEY_C, 0x06u},          {KEY_V, 0x19u},         {KEY_B, 0x05u},
    {KEY_N, 0x11u},          {KEY_M, 0x10u},         {KEY_COMMA, 0x36u},
    {KEY_DOT, 0x37u},        {KEY_SLASH, 0x38u},     {KEY_RIGHTSHIFT, 0xe5u},
    {KEY_KPASTERISK, 0x55u}, {KEY_LEFTALT, 0xe2u},   {KEY_SPACE, 0x2cu},
    {KEY_CAPSLOCK, 0x39u},   {KEY_F1, 0x3au},        {KEY_F2, 0x3bu},
    {KEY_F3, 0x3cu},         {KEY_F4, 0x3du},        {KEY_F5, 0x3eu},
    {KEY_F6, 0x3fu},         {KEY_F7, 0x40u},        {KEY_F8, 0x41u},
    {KEY_F9, 0x42u},         {KEY_F10, 0x43u},       {KEY_NUMLOCK, 0x53u},
    {KEY_SCROLLLOCK, 0x47u}, {KEY_KP7, 0x5fu},       {KEY_KP8, 0x60u},
    {KEY_KP9, 0x61u},        {KEY_KPMINUS, 0x56u},   {KEY_KP4, 0x5cu},
    {KEY_KP5, 0x5du},        {KEY_KP6, 0x5eu},       {KEY_KPPLUS, 0x57u},
    {KEY_KP1, 0x59u},        {KEY_KP2, 0x5au},       {KEY_KP3, 0x5bu},
    {KEY_KP0, 0x62u},        {KEY_KPDOT, 0x63u},     {KEY_102ND, 0x64u},
    {KEY_F11, 0x44u},        {KEY_F12, 0x45u},       {KEY_KPENTER, 0x58u},
    {KEY_RIGHTCTRL, 0xe4u},  {KEY_KPSLASH, 0x54u},   {KEY_SYSRQ, 0x46u},
    {KEY_RIGHTALT, 0xe6u},   {KEY_HOME, 0x4au},      {KEY_UP, 0x52u},
    {KEY_PAGEUP, 0x4bu},     {KEY_LEFT, 0x50u},      {KEY_RIGHT, 0x4fu},
    {KEY_END, 0x4du},        {KEY_DOWN, 0x51u},      {KEY_PAGEDOWN, 0x4eu},
    {KEY_INSERT, 0x49u},     {KEY_DELETE, 0x4cu},    {KEY_PAUSE, 0x48u},
    {KEY_LEFTMETA, 0xe3u},   {KEY_RIGHTMETA, 0xe7u}, {KEY_COMPOSE, 0x65u},
};

uint8_t usb_scan_for_key(uint16_t code)
{
    size_t index;

    for (index = 0u; index < sizeof(g_keymap) / sizeof(g_keymap[0]); ++index) {
        if (g_keymap[index].code == code) {
            return g_keymap[index].usage;
        }
    }
    return (uint8_t)code;
}
