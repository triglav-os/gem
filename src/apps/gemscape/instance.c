/*
 * Keeps one Gemscape per GEM session. Gemscape owns a single browser
 * profile, which only one process may use, so a second launch finds the
 * running Gemscape by its AES name, asks it to top its window and exits.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "instance.h"

/* Application-private messages; msg[1] carries the sender's id. */
enum {
    gemscape_msg_raise = 0x6a10,
    gemscape_msg_raised = 0x6a11,
    /* The running Gemscape answers from its event loop, which it reaches
     * once the browser engine has started. */
    gemscape_raise_wait_ms = 5000,
    gemscape_raise_poll_ms = 100
};

static char gemscape_app_name[] = "GEMSCAPE";

int gemscape_instance_forward(WORD appl_id)
{
    WORD other = appl_find(gemscape_app_name);
    WORD request[8] = {gemscape_msg_raise, appl_id, 0, 0, 0, 0, 0, 0};
    WORD waited;

    if (other <= 0 || other == appl_id || !appl_write(other, 16, request))
        return 0;
    for (waited = 0; waited < gemscape_raise_wait_ms;
         waited = (WORD)(waited + gemscape_raise_poll_ms)) {
        WORD reply[8] = {0};
        WORD dummy;
        WORD event =
            evnt_multi((UWORD)(MU_MESAG | MU_TIMER), 0, 0, 0, 0, 0, 0, 0, 0, 0,
                       0, 0, 0, 0, reply, gemscape_raise_poll_ms, 0, &dummy,
                       &dummy, &dummy, &dummy, &dummy, &dummy);

        if ((event & MU_MESAG) != 0 && reply[0] == gemscape_msg_raised &&
            reply[1] == other)
            return 1;
    }
    return 0;
}

void gemscape_instance_register(WORD appl_id)
{
    /* menu_register names the application; the menu entry is not wanted. */
    WORD menu_id = menu_register(appl_id, gemscape_app_name);

    if (menu_id >= 0)
        (void)menu_unregister(menu_id);
}

int gemscape_instance_message(const WORD msg[8], WORD appl_id, WORD window)
{
    WORD reply[8] = {gemscape_msg_raised, appl_id, 0, 0, 0, 0, 0, 0};

    if (msg == NULL || msg[0] != gemscape_msg_raise)
        return 0;
    if (window > 0)
        (void)wind_set(window, WF_TOP, 0, 0, 0, 0);
    if (msg[1] > 0)
        (void)appl_write(msg[1], 16, reply);
    return 1;
}
