/*
 * Declares the hosted AES text-encoding and regional-settings helpers: the
 * per-application UTF-8 and frame-style extensions, the drawing-owner
 * encoding used for chrome, menus and the file selector, typed-text
 * delivery, and the regional.cfg state shared by gemd and direct-mode
 * applications.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_AES_TEXT_H
#define GEM_AES_TEXT_H

#include "gem/frame.h"
#include "gem/regional.h"
#include "gem/text.h"

#include "platform/hid.h"

/* VDI hooks used by the AES (implemented in libvdi). */
WORD vdi_text_encoding(void);
void vdi_set_text_encoding_resolver(WORD (*resolver)(void));
WORD vdi_push_text_encoding(WORD encoding);
void vdi_pop_text_encoding(WORD previous);
WORD vdi_text_char_width(const char *text, size_t length, size_t *used);

/* Installs the resolver that reports the current client's encoding. */
void aes_text_install(void);

/* Returns GEM_TEXT_UTF8 or GEM_TEXT_ATARI for an application id. */
WORD aes_text_mode_of(WORD app_id);

/* Returns GEM_FRAME_CLASSIC or GEM_FRAME_COMPACT for an application id. */
WORD aes_frame_style_of(WORD app_id);

/* Draws in app_id's encoding until aes_text_end(previous). */
WORD aes_text_begin(WORD app_id);
/* Draws UTF-8 until aes_text_end(previous). */
WORD aes_text_begin_utf8(void);
/* Ends an aes_text_begin* scope. */
void aes_text_end(WORD previous);

/*
 * Fills msg with GEM_MSG_TEXT when evt is a press typing a non-ASCII
 * character for a UTF-8 application. Returns 1 when msg is filled.
 */
int aes_text_message(WORD app_id, const gem_hid_event_t *evt, WORD msg[8]);

/*
 * Loads regional.cfg, applies its keyboard layout and environment and
 * notifies UTF-8 applications when notify is non-zero.
 */
void aes_regional_reload(int notify);

/* The regional settings last applied by aes_regional_reload. */
const gem_regional_t *aes_regional_settings(void);

#endif
