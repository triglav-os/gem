/*
 * Implements the optional gem/frame.h extension inside the AES: the
 * per-application choice between compact and original GEM frames for
 * windows that have SIZER but no scroll arrows or sliders.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "aes_internal.h"
#include "window_internal.h"

#include <stddef.h>

WORD aes_frame_style_of(WORD app_id)
{
    aes_app_t *app = app_id > 0 ? aes_find_app_by_id(app_id) : NULL;

    return app != NULL && app->frame_style == GEM_FRAME_CLASSIC
               ? GEM_FRAME_CLASSIC
               : GEM_FRAME_COMPACT;
}

WORD gem_frame_style(WORD style)
{
    aes_app_t *app = aes_find_app_by_id(aes_state.current_app_id);
    size_t i;

    if (app == NULL)
        return GEM_FRAME_COMPACT;
    if ((style == GEM_FRAME_COMPACT || style == GEM_FRAME_CLASSIC) &&
        style != app->frame_style) {
        app->frame_style = style;
        /* Keep work areas of already created windows consistent. */
        for (i = 0; i < AES_MAX_WINDOWS; ++i) {
            if (aes_state.windows[i].used != 0 &&
                aes_state.windows[i].owner == app->id)
                aes_compute_work(&aes_state.windows[i]);
        }
    }
    return aes_frame_style_of(app->id);
}
