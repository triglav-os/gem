/*
 * Implements the optional gem/text.h UTF-8 extension inside the AES: the
 * per-application mode, the resolver that tells the VDI which encoding
 * the drawing client uses, drawing-owner scopes for shared chrome, and
 * GEM_MSG_TEXT delivery of typed non-ASCII characters.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "aes_internal.h"

#include <stddef.h>

WORD aes_text_mode_of(WORD app_id)
{
    aes_app_t *app = app_id > 0 ? aes_find_app_by_id(app_id) : NULL;

    return app != NULL && app->text_mode == GEM_TEXT_UTF8 ? GEM_TEXT_UTF8
                                                          : GEM_TEXT_ATARI;
}

static WORD aes_text_resolver(void)
{
    return aes_text_mode_of(aes_state.current_app_id);
}

void aes_text_install(void)
{
    vdi_set_text_encoding_resolver(aes_text_resolver);
}

WORD aes_text_begin(WORD app_id)
{
    return vdi_push_text_encoding(aes_text_mode_of(app_id));
}

WORD aes_text_begin_utf8(void)
{
    return vdi_push_text_encoding(GEM_TEXT_UTF8);
}

void aes_text_end(WORD previous)
{
    vdi_pop_text_encoding(previous);
}

WORD gem_text_mode(WORD mode)
{
    aes_app_t *app = aes_find_app_by_id(aes_state.current_app_id);

    if (app == NULL)
        return GEM_TEXT_ATARI;
    if (mode == GEM_TEXT_ATARI || mode == GEM_TEXT_UTF8)
        app->text_mode = mode;
    return app->text_mode == GEM_TEXT_UTF8 ? GEM_TEXT_UTF8 : GEM_TEXT_ATARI;
}

int aes_text_message(WORD app_id, const gem_hid_event_t *evt, WORD msg[8])
{
    if (evt == NULL || msg == NULL || evt->type != GEM_HID_KEY ||
        (evt->flags & 1u) == 0u || evt->text < 0x80u ||
        (evt->mod & (K_CTRL | K_ALT)) != 0u ||
        aes_text_mode_of(app_id) != GEM_TEXT_UTF8)
        return 0;
    msg[0] = GEM_MSG_TEXT;
    msg[1] = 0;
    msg[2] = 0;
    msg[3] = (WORD)evt->key;
    msg[4] = (WORD)evt->mod;
    msg[5] = (WORD)(evt->text >> 16);
    msg[6] = (WORD)(evt->text & 0xffffu);
    msg[7] = 0;
    return 1;
}
