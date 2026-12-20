/*
 * Regional: the GEM settings window for regional.cfg. Each convention
 * (keyboard layout, date and time, numbers, currency) cycles through the
 * host default and the built-in presets on a click (Shift goes back); the
 * time zone opens a list of installed zones. Save writes regional.cfg.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "regional_app.h"

#include <gem/gemctl.h>
#include <gem/text.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    row_count = 5,
    row_timezone = 4,
    obj_root = 0,
    obj_label = 1,
    obj_choice = obj_label + row_count,
    obj_zone_arrow = obj_choice + row_count,
    obj_preview,
    obj_save,
    obj_cancel,
    obj_count,
    work_w = 448,
    work_h = 236,
    row_y = 12,
    row_step = 30,
    choice_x = 144,
    choice_w = 292
};

static const char *const g_row_labels[row_count] = {
    "Keyboard:", "Date & time:", "Numbers:", "Currency:", "Time zone:"};

typedef struct regional_app {
    gem_regional_t settings;
    OBJECT tree[obj_count];
    char choice_text[row_count][GEM_REGIONAL_ZONE_MAX];
    char preview[160];
    VDI_HANDLE vdi;
    WORD handle;
} regional_app_t;

static char *row_value(gem_regional_t *settings, int row)
{
    char *const fields[row_count - 1] = {settings->keyboard, settings->time,
                                         settings->numeric, settings->currency};

    return fields[row];
}

static const char *choice_name(const char *id)
{
    const gem_regional_preset_t *preset = gem_regional_preset(id);

    return preset != NULL ? preset->name : "Host system default";
}

static void refresh_text(regional_app_t *app)
{
    const char *zone = regional_zone_label(app->settings.timezone);
    size_t length = strlen(zone);
    int row;

    for (row = 0; row < row_timezone; ++row)
        snprintf(app->choice_text[row], sizeof(app->choice_text[row]), "%s",
                 choice_name(row_value(&app->settings, row)));
    snprintf(app->choice_text[row_timezone],
             sizeof(app->choice_text[row_timezone]), "%s%s",
             length > 32 ? "..." : "", length > 32 ? zone + length - 29 : zone);
    gem_regional_preview(&app->settings, app->preview, sizeof(app->preview));
}

void regional_set_object(OBJECT *object, WORD next, UWORD type, UWORD flags,
                         const char *text, WORD x, WORD y, WORD w, WORD h)
{
    object->ob_next = next;
    object->ob_head = NIL;
    object->ob_tail = NIL;
    object->ob_type = type;
    object->ob_flags = flags;
    object->ob_state = NORMAL;
    object->ob_spec = (LONG)(intptr_t)text;
    object->ob_x = x;
    object->ob_y = y;
    object->ob_width = w;
    object->ob_height = h;
}

static void build_tree(regional_app_t *app)
{
    OBJECT *tree = app->tree;
    int row;

    regional_set_object(&tree[obj_root], NIL, G_BOX, NONE, NULL, 0, 0, work_w,
                        work_h);
    tree[obj_root].ob_spec = 0x00001170L;
    tree[obj_root].ob_head = obj_label;
    tree[obj_root].ob_tail = obj_cancel;
    for (row = 0; row < row_count; ++row) {
        WORD y = (WORD)(row_y + row * row_step);

        regional_set_object(&tree[obj_label + row], (WORD)(obj_label + row + 1),
                            G_STRING, NONE, g_row_labels[row], 12,
                            (WORD)(y + 3), 128, 18);
        regional_set_object(&tree[obj_choice + row],
                            (WORD)(obj_choice + row + 1), G_BUTTON, SELECTABLE,
                            app->choice_text[row], choice_x, y, choice_w, 24);
    }
    tree[obj_label + row_count - 1].ob_next = obj_choice;
    tree[obj_choice + row_timezone].ob_width = choice_w - 26;
    regional_set_object(&tree[obj_zone_arrow], obj_preview, G_BUTTON,
                        SELECTABLE, "\002", choice_x + choice_w - 24,
                        row_y + row_timezone * row_step, 24, 24);
    regional_set_object(
        &tree[obj_preview], obj_save, G_STRING, NONE, app->preview, 12,
        (WORD)(row_y + row_count * row_step + 6), work_w - 24, 18);
    regional_set_object(&tree[obj_save], obj_cancel, G_BUTTON,
                        SELECTABLE | DEFAULT | EXIT, "Save", 210, work_h - 38,
                        104, 26);
    regional_set_object(&tree[obj_cancel], obj_root, G_BUTTON,
                        SELECTABLE | EXIT | LASTOB, "Cancel", 326, work_h - 38,
                        104, 26);
}

/* Moves a convention to the next (or previous) of system + presets. */
static void cycle(regional_app_t *app, int row, int backwards)
{
    char *value = row_value(&app->settings, row);
    size_t count = gem_regional_preset_count() + 1u;
    size_t position = 0u;
    size_t index;

    for (index = 0u; index + 1u < count; ++index) {
        if (strcmp(gem_regional_preset_at(index)->id, value) == 0)
            position = index + 1u;
    }
    position =
        backwards ? (position + count - 1u) % count : (position + 1u) % count;
    snprintf(value, GEM_REGIONAL_ID_MAX, "%s",
             position == 0u ? GEM_REGIONAL_SYSTEM
                            : gem_regional_preset_at(position - 1u)->id);
}

static int save(regional_app_t *app)
{
    if (gem_regional_save(&app->settings))
        return 1;
    form_alert(1, "[3][ Cannot write regional.cfg. ][ OK ]");
    return 0;
}

static int run(regional_app_t *app)
{
    GRECT work;
    int done = 0;

    app->handle =
        gemctl_dialog_open(0, "Regional Settings", work_w, work_h, &work);
    if (app->handle <= 0)
        return 1;
    while (!done) {
        WORD mx, my, buttons, modifiers, key, clicks, msg[8];
        WORD event;

        refresh_text(app);
        gemctl_dialog_draw(app->handle, app->vdi, app->tree, NULL, 0);
        event = evnt_multi(MU_MESAG | MU_BUTTON | MU_KEYBD, 1, 1, 1, 0, 0, 0, 0,
                           0, 0, 0, 0, 0, 0, msg, 0, 0, &mx, &my, &buttons,
                           &modifiers, &key, &clicks);
        if (event == 0)
            break;
        if ((event & MU_MESAG) != 0 && msg[0] != GEM_MSG_TEXT &&
            msg[0] != GEM_MSG_REGIONAL_CHANGED &&
            gemctl_dialog_message(app->handle, msg, &work) < 0)
            break;
        if ((event & MU_KEYBD) != 0) {
            if ((key & 0xff) == 27)
                break;
            if ((key & 0xff) == '\r' || (key & 0xff) == '\n')
                done = save(app);
        }
        if ((event & MU_BUTTON) != 0 && wind_find(mx, my) == app->handle) {
            WORD hit = objc_find(app->tree, ROOT, MAX_DEPTH, mx, my);

            if (hit == obj_cancel)
                break;
            if (hit == obj_save)
                done = save(app);
            else if (hit == obj_choice + row_timezone || hit == obj_zone_arrow)
                done = regional_pick_zone(app->handle, app->vdi,
                                          app->settings.timezone) < 0;
            else if (hit >= obj_choice && hit < obj_choice + row_timezone)
                cycle(app, hit - obj_choice,
                      (modifiers & (K_LSHIFT | K_RSHIFT)) != 0);
        }
    }
    wind_close(app->handle);
    wind_delete(app->handle);
    return 0;
}

int main(void)
{
    static regional_app_t app;
    WORD cw, ch, bw, bh;
    int status;

    if (appl_init() <= 0)
        return 1;
    /* Presets name currencies such as the euro sign: draw UTF-8. */
    (void)gem_text_mode(GEM_TEXT_UTF8);
    (void)gem_regional_load(&app.settings);
    app.vdi = graf_handle(&cw, &ch, &bw, &bh);
    graf_mouse(ARROW, NULL);
    refresh_text(&app);
    build_tree(&app);
    status = run(&app);
    appl_exit();
    return status;
}
