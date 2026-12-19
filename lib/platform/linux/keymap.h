/*
 * Declares the evdev-to-USB key code mapping used by the Linux input
 * backend. GEM reports USB HID usages as scan codes; national characters
 * are produced afterwards by the shared keyboard layouts.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_PLATFORM_LINUX_KEYMAP_H
#define GEM_PLATFORM_LINUX_KEYMAP_H

#include <stdint.h>

/*
 * USB HID usage for an evdev key code. Codes without a standard usage keep
 * their low byte, as earlier releases reported them.
 */
uint8_t usb_scan_for_key(uint16_t code);

#endif
