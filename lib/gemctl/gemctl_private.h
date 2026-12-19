/*
 * Declares the character-stepping helpers shared by the gemctl text edit
 * model and its drawing code. Private to libgemctl.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_GEMCTL_PRIVATE_H
#define GEM_GEMCTL_PRIVATE_H

#include <gem/gemctl.h>

#include <stddef.h>

/* Byte offset of the character after index (length at the end). */
size_t gemctl_edit_next(const gemctl_text_edit_t *control, size_t length,
                        size_t index);
/* Byte offset of the character before index (0 at the start). */
size_t gemctl_edit_prev(const gemctl_text_edit_t *control, size_t index);

#endif
