/*
 * Optional hosted UTF-8 text extension. Applications start in the Atari ST
 * character set and see standard GEM behavior; one that calls
 * gem_text_mode(GEM_TEXT_UTF8) has its strings drawn and measured as
 * UTF-8 and receives typed non-ASCII characters as GEM_MSG_TEXT messages.
 * No standard AES or VDI signature, structure or event encoding changes.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_TEXT_H
#define GEM_TEXT_H

#include "gem/aes.h"

#include <stdint.h>

/* Query the mode without changing it. */
#define GEM_TEXT_QUERY (-1)
/* Atari ST character set: one byte per character (the default). */
#define GEM_TEXT_ATARI 0
/* UTF-8: VDI text, AES objects and edit fields hold UTF-8. */
#define GEM_TEXT_UTF8 1

/*
 * A typed character outside ASCII for a UTF-8 application that requested
 * MU_MESAG. It replaces that key press's MU_KEYBD (or GEM_MU_KEY press)
 * event; ASCII, control keys and Ctrl/Alt shortcuts keep the standard
 * events. msg[3] is the standard key word (scan << 8 | Atari byte, which
 * is 0 when the Atari set lacks the character), msg[4] the K_* modifier
 * state, msg[5] the high and msg[6] the low 16 bits of the Unicode
 * codepoint.
 */
#define GEM_MSG_TEXT 0x7f30

/*
 * Regional settings (keyboard layout, date, time and number formats or the
 * time zone) changed. Sent to UTF-8 applications; reread them with the
 * gem/regional.h functions.
 */
#define GEM_MSG_REGIONAL_CHANGED 0x7f31

/*
 * Selects GEM_TEXT_ATARI or GEM_TEXT_UTF8 for the calling application, or
 * queries with GEM_TEXT_QUERY. Returns the mode now in effect. A display
 * server without the extension leaves the application in GEM_TEXT_ATARI,
 * so callers must check the result. Lengths in AES and VDI calls stay byte
 * counts in both modes.
 */
WORD gem_text_mode(WORD mode);

/* Returns the codepoint carried by a GEM_MSG_TEXT message. */
#define GEM_TEXT_CODEPOINT(msg)                                                \
    (((uint32_t)(UWORD)(msg)[5] << 16) | (uint32_t)(UWORD)(msg)[6])

#endif
