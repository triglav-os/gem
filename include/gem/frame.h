/*
 * Optional hosted window-frame extension. GEM for Linux draws a window that
 * has SIZER but no scroll arrows or sliders with a compact one-pixel
 * right and bottom border, whose corner is the sizing target. An
 * application that calls gem_frame_style(GEM_FRAME_CLASSIC) instead gets
 * the original GEM layout for such windows: a visible size box in its own
 * right and bottom border, outside the work area. Stout selects it for
 * Atari programs, which may fill their whole work area. No standard AES
 * signature, structure or window kind bit changes.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_FRAME_H
#define GEM_FRAME_H

#include "gem/aes.h"

/* Query the style without changing it. */
#define GEM_FRAME_QUERY (-1)
/* Compact one-pixel frame for SIZER-only windows (the default). */
#define GEM_FRAME_COMPACT 0
/* Original GEM frame: SIZER-only windows get a visible size box. */
#define GEM_FRAME_CLASSIC 1

/*
 * Selects GEM_FRAME_COMPACT or GEM_FRAME_CLASSIC for the calling
 * application's windows, including the result of wind_calc, or queries with
 * GEM_FRAME_QUERY. Returns the style now in effect. Select it before
 * creating windows: open windows take the new border sizes but are not
 * redrawn. A display server without the extension keeps
 * GEM_FRAME_COMPACT, so callers must check the result.
 */
WORD gem_frame_style(WORD style);

#endif
