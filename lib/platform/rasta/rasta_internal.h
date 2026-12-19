/*
 * Declares the environment-derived settings shared by the Rasta raster
 * and input backends. Key translation uses the shared keyboard layouts.
 * Private to the rasta library.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_PLATFORM_RASTA_INTERNAL_H
#define GEM_PLATFORM_RASTA_INTERNAL_H

#include <stdint.h>

/* Shared framebuffer file path (GEM_RASTA_FRAMEBUFFER, RASTA_FRAMEBUFFER). */
const char *rasta_framebuffer_path(void);
/* Viewer host address, default loopback. */
const char *rasta_host(void);
/* Viewer input port, default 5000. */
uint16_t rasta_port(void);
/* Requested window scale, default 1. */
uint16_t rasta_scale(void);
/* "on" or "off" for the viewer cursor. */
const char *rasta_cursor_mode(void);
/* "on" or "off" for inverse display polarity. */
const char *rasta_inverse_mode(void);

#endif
