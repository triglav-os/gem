/*
 * Applies regional.cfg inside the AES process: the keyboard layout used
 * by the HID backend, the time zone and C library locale environment
 * inherited by started programs, and the regional-changed notification
 * sent to UTF-8 applications. gemd reloads on change; direct-mode
 * applications load once at appl_init.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "aes_internal.h"

#include <string.h>

static gem_regional_t g_regional;
static int g_regional_loaded;

static void aes_regional_notify(void)
{
    WORD message[8] = {GEM_MSG_REGIONAL_CHANGED, 0, 0, 0, 0, 0, 0, 0};
    size_t i;

    for (i = 0; i < AES_MAX_APPS; ++i) {
        if (aes_state.apps[i].used != 0 &&
            aes_state.apps[i].text_mode == GEM_TEXT_UTF8)
            (void)appl_write(aes_state.apps[i].id, 16, message);
    }
}

void aes_regional_reload(int notify)
{
    gem_regional_t settings;

    (void)gem_regional_load(&settings);
    /* An unknown system layout falls back to US rather than keeping the
     * previously selected one. */
    if (!gem_hid_set_keyboard_layout(gem_regional_keyboard_layout(&settings)))
        (void)gem_hid_set_keyboard_layout("us");
    (void)gem_regional_apply_environment(&settings);
    g_regional = settings;
    g_regional_loaded = 1;
    if (notify)
        aes_regional_notify();
}

const gem_regional_t *aes_regional_settings(void)
{
    if (!g_regional_loaded) {
        gem_regional_defaults(&g_regional);
        g_regional_loaded = 1;
    }
    return &g_regional;
}
