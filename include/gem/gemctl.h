/*
 * Declares reusable GEM controls that are not part of the historical AES
 * object/form API. Controls keep their model and input behavior independent
 * of any particular dialog or renderer.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_GEMCTL_H
#define GEM_GEMCTL_H

#include <gem/aes.h>
#include <gem/vdi.h>

#include <stddef.h>
#include <stdint.h>

typedef struct gemctl_text_edit {
    char *text;
    size_t capacity;
    uint8_t active;
    uint8_t replace_pending;
    /* Nonzero for UTF-8 text (gemctl_text_edit_set_utf8); 0 is Atari ST. */
    uint8_t utf8;
    /* Nonzero to draw every character as '*' (gemctl_text_edit_set_secret). */
    uint8_t secret;
    size_t cursor;
    size_t anchor;
    size_t offset;
} gemctl_text_edit_t;

typedef enum gemctl_text_edit_result {
    GEMCTL_TEXT_EDIT_IGNORED = 0,
    GEMCTL_TEXT_EDIT_CHANGED,
    GEMCTL_TEXT_EDIT_ACCEPT,
    GEMCTL_TEXT_EDIT_CANCEL
} gemctl_text_edit_result_t;

/* Initializes a text edit over caller-owned storage. */
void gemctl_text_edit_init(gemctl_text_edit_t *control, char *text,
                           size_t capacity);
/* Gives a text edit focus; replace selects all existing text logically. */
void gemctl_text_edit_focus(gemctl_text_edit_t *control, int replace);
/* Removes keyboard focus and any pending replacement from a text edit. */
void gemctl_text_edit_blur(gemctl_text_edit_t *control);
/* Returns nonzero while the text edit owns keyboard focus. */
int gemctl_text_edit_active(const gemctl_text_edit_t *control);
/* Selects UTF-8 (nonzero) or Atari ST (0, the default) text. */
void gemctl_text_edit_set_utf8(gemctl_text_edit_t *control, int enabled);
/* Draws each character as '*' when enabled, for passwords. */
void gemctl_text_edit_set_secret(gemctl_text_edit_t *control, int enabled);
/* Inserts one typed Unicode character, e.g. from GEM_MSG_TEXT. An Atari
 * edit stores its Atari ST byte and ignores characters the set lacks. */
gemctl_text_edit_result_t
gemctl_text_edit_codepoint(gemctl_text_edit_t *control, uint32_t codepoint);
/* Applies one GEM key and reports whether text or edit state changed. */
gemctl_text_edit_result_t gemctl_text_edit_key(gemctl_text_edit_t *control,
                                               uint16_t key);

/* Applies a key with GEM shift/control modifiers, including range selection. */
gemctl_text_edit_result_t gemctl_text_edit_key_mod(gemctl_text_edit_t *control,
                                                   uint16_t key,
                                                   uint16_t modifiers);
/* Places or extends the caret at a byte position in the edit buffer. */
void gemctl_text_edit_position(gemctl_text_edit_t *control, size_t position,
                               int extend);
/* Replaces the selection with printable single-line text if it fits entirely.
 */
gemctl_text_edit_result_t gemctl_text_edit_insert(gemctl_text_edit_t *control,
                                                  const char *text);
/* Maps a pointer position to the visible text and updates its selection. */
void gemctl_text_edit_click(gemctl_text_edit_t *control, VDI_HANDLE handle,
                            const GRECT *rect, WORD x, int extend);
/* Draws clipped text, selection and caret; scrolls long edits into view. */
void gemctl_text_edit_draw(gemctl_text_edit_t *control, VDI_HANDLE handle,
                           const GRECT *rect, const GRECT *clip);

typedef struct gemctl_chrome {
    GRECT toolbar;
    GRECT content;
    GRECT status;
    WORD band_height;
} gemctl_chrome_t;

/* Calculates standard toolbar, content and status rectangles within work. */
void gemctl_chrome_layout(const GRECT *work, WORD char_height, WORD box_height,
                          gemctl_chrome_t *chrome);
/* Draws a standard empty application toolbar band. */
void gemctl_toolbar_draw(VDI_HANDLE handle, const GRECT *rect);
/* Draws a standard status band and optional left-aligned text. */
void gemctl_status_draw(VDI_HANDLE handle, const GRECT *rect, const char *text);
/* Draws one vertical separator between toolbar slots. */
void gemctl_toolbar_separator(VDI_HANDLE handle, WORD x, WORD y0, WORD y1);
/* Centers and draws a monochrome BITBLK in a toolbar slot. */
void gemctl_toolbar_bitmap(VDI_HANDLE handle, const BITBLK *bitmap,
                           const GRECT *slot);
/* Draws a magnifying-glass toolbar icon with a plus or minus sign. */
void gemctl_toolbar_zoom_icon(VDI_HANDLE handle, const GRECT *slot,
                              int zoom_in);

/* Open a titled dialog centered over parent (0: desktop), clamped to screen.
 * Width/height are the work size. Return a window handle, or 0 on failure;
 * the caller closes/deletes it. On success, fill work with its content area. */
WORD gemctl_dialog_open(WORD parent, const char *title, WORD width, WORD height,
                        GRECT *work);
/* Apply dialog move/top messages and refresh work; return -1 for
 * close/termination. */
int gemctl_dialog_message(WORD handle, const WORD *message, GRECT *work);
/* Draw a classic enclosure for untitled forms inside the current VDI clip.
 * Titled dialogs use their window border and do not call this helper. */
void gemctl_dialog_frame(VDI_HANDLE vdi, const GRECT *work);
/* Draw visible dialog regions, optionally including one single-line editor. */
void gemctl_dialog_draw(WORD handle, VDI_HANDLE vdi, OBJECT *tree,
                        gemctl_text_edit_t *edit, WORD edit_object);
/* Edit a bounded string in a parent-centered modal window; Cancel preserves it.
 */
int gemctl_prompt(WORD parent, VDI_HANDLE vdi, const char *title,
                  const char *label, char *text, size_t capacity);
/* Like gemctl_prompt, but draws the text as '*' and clears its working
 * copy afterwards; for passwords. */
int gemctl_prompt_secret(WORD parent, VDI_HANDLE vdi, const char *title,
                         const char *label, char *text, size_t capacity);

#endif
