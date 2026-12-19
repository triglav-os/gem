/*
 * Declares helpers shared by the regional settings storage and formatting
 * sources. Private to the regional library.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_REGIONAL_INTERNAL_H
#define GEM_REGIONAL_INTERNAL_H

#include "gem/regional.h"

/* Returns the keyboard (0), time (1), numeric (2) or currency (3) field. */
char *gem_regional_field(gem_regional_t *settings, size_t field);

#endif
