/*
 * Shared controls for the Regional settings window and time zone picker.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_REGIONAL_APP_H
#define GEM_REGIONAL_APP_H

#include <gem.h>
#include <gem/regional.h>

/* Initialize one leaf of a Regional dialog tree. */
void regional_set_object(OBJECT *object, WORD next, UWORD type, UWORD flags,
                         const char *text, WORD x, WORD y, WORD w, WORD h);

/* Maps the system setting to its display label, leaving IANA names intact. */
const char *regional_zone_label(const char *zone);

/* Choose an installed zone over parent. Changes zone only on OK. Returns
 * 1 for OK, 0 for cancellation and -1 when the application must close. */
int regional_pick_zone(WORD parent, VDI_HANDLE vdi,
                       char zone[GEM_REGIONAL_ZONE_MAX]);

#endif
