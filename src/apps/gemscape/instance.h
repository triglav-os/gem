/*
 * Declares Gemscape's single-instance handoff: a second launch asks the
 * running Gemscape to bring its window to the front and then exits.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_APP_GEMSCAPE_INSTANCE_H
#define GEM_APP_GEMSCAPE_INSTANCE_H

#include "gem.h"

/*
 * Asks a running Gemscape to top its window. Returns nonzero when it
 * confirmed, in which case this launch should exit; zero when no Gemscape
 * answered, for example because none is running or the last one is closing.
 *
 * Parameters:
 *      appl_id - This launch's application id.
 */
int gemscape_instance_forward(WORD appl_id);

/*
 * Makes this Gemscape findable by later launches.
 *
 * Parameters:
 *      appl_id - This launch's application id.
 */
void gemscape_instance_register(WORD appl_id);

/*
 * Handles a raise request from a later launch: tops window and confirms.
 * Returns nonzero when msg was such a request.
 *
 * Parameters:
 *      msg     - Message from evnt_multi.
 *      appl_id - This Gemscape's application id.
 *      window  - The browser window handle, or a value <= 0 if none.
 */
int gemscape_instance_message(const WORD msg[8], WORD appl_id, WORD window);

#endif
