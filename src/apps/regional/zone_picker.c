/*
 * Lists installed TZif files in a searchable GEM dialog. The filter only
 * narrows the list. The caller receives the selected zone's original name.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _GNU_SOURCE

#include "regional_app.h"

#include <gem/gemctl.h>
#include <gem/text.h>

#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum {
    width = 448,
    height = 312,
    rows = 10,
    row_height = 20,
    obj_label = 1,
    obj_filter,
    obj_list,
    obj_row,
    obj_range = obj_row + rows,
    obj_previous,
    obj_next,
    obj_ok,
    obj_cancel,
    obj_count
};

typedef char zone_name_t[GEM_REGIONAL_ZONE_MAX];

typedef struct zone_picker {
    zone_name_t *names;
    size_t count;
    size_t capacity;
    const char **matches;
    size_t found;
    size_t selected;
    zone_name_t query;
    gemctl_text_edit_t edit;
    OBJECT tree[obj_count];
    char labels[rows][52];
    char range[64];
} zone_picker_t;

const char *regional_zone_label(const char *zone)
{
    return !*zone || strcmp(zone, GEM_REGIONAL_SYSTEM) == 0
               ? "Host system default"
               : zone;
}

static int add_zone(zone_picker_t *picker, const char *zone)
{
    if (picker->count == picker->capacity) {
        size_t capacity = picker->capacity ? picker->capacity * 2 : 64;
        zone_name_t *names =
            reallocarray(picker->names, capacity, sizeof(*names));

        if (!names)
            return 0;
        picker->names = names;
        picker->capacity = capacity;
    }
    snprintf(picker->names[picker->count++], GEM_REGIONAL_ZONE_MAX, "%s", zone);
    return 1;
}

/* Walk real directories only. TZif aliases such as UTC may be symlinks.
 * Skip duplicate trees and host-specific files at the database root. */
static int scan_zones(zone_picker_t *picker, const char *base,
                      const char *prefix)
{
    char path[512];
    struct dirent *entry;
    DIR *dir;
    int ok = 1;

    if (snprintf(path, sizeof(path), "%s/%s", base, prefix) >=
        (int)sizeof(path))
        return 1;
    dir = opendir(path);
    if (!dir)
        return 1;
    while (ok && (entry = readdir(dir)) != NULL) {
        const char *name = entry->d_name;
        zone_name_t zone;
        struct stat info;

        if (name[0] == '.' ||
            (!*prefix &&
             (!strcmp(name, "posix") || !strcmp(name, "right") ||
              !strcmp(name, "localtime") || !strcmp(name, "posixrules") ||
              !strcmp(name, "Factory") || !strcmp(name, GEM_REGIONAL_SYSTEM))))
            continue;
        if (snprintf(zone, sizeof(zone), "%s%s%s", prefix, *prefix ? "/" : "",
                     name) >= (int)sizeof(zone) ||
            snprintf(path, sizeof(path), "%s/%s", base, zone) >=
                (int)sizeof(path) ||
            lstat(path, &info) != 0)
            continue;
        if (S_ISDIR(info.st_mode))
            ok = scan_zones(picker, base, zone);
        else if (gem_regional_timezone_valid(zone))
            ok = add_zone(picker, zone);
    }
    closedir(dir);
    return ok;
}

static int compare_zones(const void *a, const void *b)
{
    return strcmp(a, b);
}

static int load_zones(zone_picker_t *picker, const char *current)
{
    const char *base = getenv("TZDIR");

    if (!base || *base != '/')
        base = "/usr/share/zoneinfo";
    if (!add_zone(picker, GEM_REGIONAL_SYSTEM) || !scan_zones(picker, base, ""))
        return 0;
    /* Keep an explicitly configured alias even in a skipped subtree. */
    if (*current && gem_regional_timezone_valid(current)) {
        size_t i = 0;

        while (i < picker->count && strcmp(picker->names[i], current))
            ++i;
        if (i == picker->count && !add_zone(picker, current))
            return 0;
    }
    qsort(picker->names + 1, picker->count - 1, sizeof(zone_name_t),
          compare_zones);
    picker->matches = calloc(picker->count, sizeof(*picker->matches));
    return picker->matches != NULL;
}

static void filter_zones(zone_picker_t *picker, const char *current)
{
    zone_name_t query;

    snprintf(query, sizeof(query), "%s", picker->query);
    for (char *p = query; *p; ++p)
        if (*p == ' ')
            *p = '_';
    picker->found = picker->selected = 0;
    for (size_t i = 0; i < picker->count; ++i) {
        const char *zone = picker->names[i];

        if (!strcasestr(regional_zone_label(zone), i ? query : picker->query))
            continue;
        if (current && !strcmp(zone, current))
            picker->selected = picker->found;
        picker->matches[picker->found++] = zone;
    }
}

static void build_tree(zone_picker_t *picker)
{
    OBJECT *tree = picker->tree;

    regional_set_object(&tree[ROOT], NIL, G_BOX, NONE, NULL, 0, 0, width,
                        height);
    tree[ROOT].ob_spec = 0x00001170L;
    tree[ROOT].ob_head = obj_label;
    tree[ROOT].ob_tail = obj_cancel;
    regional_set_object(&tree[obj_label], obj_filter, G_STRING, NONE,
                        "Filter:", 12, 12, 64, 24);
    regional_set_object(&tree[obj_filter], obj_list, G_BOX, NONE, NULL, 80, 12,
                        356, 24);
    regional_set_object(&tree[obj_list], obj_row, G_BOX, NONE, NULL, 12, 46,
                        424, rows * row_height + 2);
    tree[obj_filter].ob_spec = tree[obj_list].ob_spec = 0x00011170L;
    for (int i = 0; i < rows; ++i)
        regional_set_object(&tree[obj_row + i], obj_row + i + 1, G_STRING,
                            SELECTABLE, picker->labels[i], 13,
                            47 + i * row_height, 422, row_height);
    regional_set_object(&tree[obj_range], obj_previous, G_STRING, NONE,
                        picker->range, 12, 250, 424, 18);
    regional_set_object(&tree[obj_previous], obj_next, G_BUTTON, SELECTABLE,
                        "Previous", 12, 274, 94, 26);
    regional_set_object(&tree[obj_next], obj_ok, G_BUTTON, SELECTABLE, "Next",
                        116, 274, 84, 26);
    regional_set_object(&tree[obj_ok], obj_cancel, G_BUTTON,
                        SELECTABLE | DEFAULT, "OK", 240, 274, 92, 26);
    regional_set_object(&tree[obj_cancel], ROOT, G_BUTTON, SELECTABLE | LASTOB,
                        "Cancel", 344, 274, 92, 26);
    gemctl_text_edit_init(&picker->edit, picker->query, sizeof(picker->query));
    gemctl_text_edit_set_utf8(&picker->edit, 1);
    gemctl_text_edit_focus(&picker->edit, 0);
}

static void refresh(zone_picker_t *picker)
{
    size_t first = picker->selected / rows * rows;
    size_t end = first + rows < picker->found ? first + rows : picker->found;
    OBJECT *tree = picker->tree;

    for (int i = 0; i < rows; ++i) {
        size_t index = first + i;
        OBJECT *row = &tree[obj_row + i];

        row->ob_flags = index < end ? SELECTABLE : HIDETREE;
        row->ob_state = index == picker->selected ? SELECTED : NORMAL;
        if (index < end) {
            const char *label = regional_zone_label(picker->matches[index]);

            snprintf(picker->labels[i], sizeof(picker->labels[i]), " %.50s",
                     label);
        }
    }
    if (picker->found)
        snprintf(picker->range, sizeof(picker->range), "%zu-%zu of %zu",
                 first + 1, end, picker->found);
    else
        snprintf(picker->range, sizeof(picker->range),
                 "No matching time zones");
    tree[obj_previous].ob_state = first ? NORMAL : DISABLED;
    tree[obj_next].ob_state = end < picker->found ? NORMAL : DISABLED;
    tree[obj_ok].ob_state = picker->found ? NORMAL : DISABLED;
}

static WORD handle_key(zone_picker_t *picker, UWORD key, UWORD modifiers)
{
    unsigned scan = key >> 8;
    zone_name_t old;

    if (scan == 82 || scan == 81) {
        if (scan == 82 && picker->selected)
            --picker->selected;
        if (scan == 81 && picker->selected + 1 < picker->found)
            ++picker->selected;
        return NIL;
    }
    if (scan == 75 || scan == 78)
        return scan == 75 ? obj_previous : obj_next;
    snprintf(old, sizeof(old), "%s", picker->query);
    switch (gemctl_text_edit_key_mod(&picker->edit, key, modifiers)) {
        case GEMCTL_TEXT_EDIT_ACCEPT:
            return obj_ok;
        case GEMCTL_TEXT_EDIT_CANCEL:
            return obj_cancel;
        default:
            if (strcmp(old, picker->query))
                filter_zones(picker, NULL);
            return NIL;
    }
}

int regional_pick_zone(WORD parent, VDI_HANDLE vdi,
                       char zone[GEM_REGIONAL_ZONE_MAX])
{
    zone_picker_t picker = {0};
    GRECT work;
    WORD handle;
    int result = 0;

    if (!load_zones(&picker, zone)) {
        free(picker.names);
        form_alert(1, "[1][ Cannot load time zones. ][ OK ]");
        return 0;
    }
    build_tree(&picker);
    filter_zones(&picker, zone);
    handle = gemctl_dialog_open(parent, "Time Zone", width, height, &work);
    while (handle > 0) {
        WORD mx, my, buttons, modifiers, key, clicks, msg[8], hit = NIL;
        WORD event;

        refresh(&picker);
        gemctl_dialog_draw(handle, vdi, picker.tree, &picker.edit, obj_filter);
        event = evnt_multi(MU_BUTTON | MU_KEYBD | MU_MESAG, 1, 1, 1, 0, 0, 0, 0,
                           0, 0, 0, 0, 0, 0, msg, 0, 0, &mx, &my, &buttons,
                           &modifiers, &key, &clicks);
        if ((event & MU_MESAG) && msg[0] == GEM_MSG_TEXT) {
            if (gemctl_text_edit_codepoint(&picker.edit,
                                           GEM_TEXT_CODEPOINT(msg)) ==
                GEMCTL_TEXT_EDIT_CHANGED)
                filter_zones(&picker, NULL);
            continue;
        }
        if (!event || ((event & MU_MESAG) &&
                       gemctl_dialog_message(handle, msg, &work) < 0)) {
            if (event && msg[0] == AP_TERM)
                result = -1;
            break;
        }
        if (event & MU_KEYBD)
            hit = handle_key(&picker, key, modifiers);
        if ((event & MU_BUTTON) && wind_find(mx, my) == handle)
            hit = objc_find(picker.tree, ROOT, MAX_DEPTH, mx, my);
        if (hit < 0 || hit >= obj_count ||
            (picker.tree[hit].ob_state & DISABLED))
            continue;
        if (hit == obj_cancel)
            break;
        if (hit == obj_ok && picker.found) {
            snprintf(zone, GEM_REGIONAL_ZONE_MAX, "%s",
                     picker.matches[picker.selected]);
            result = 1;
            break;
        }
        if (hit == obj_previous)
            picker.selected = picker.selected / rows * rows - rows;
        if (hit == obj_next)
            picker.selected = picker.selected / rows * rows + rows;
        if (hit >= obj_row && hit < obj_range) {
            size_t index = picker.selected / rows * rows + hit - obj_row;
            if (index < picker.found)
                picker.selected = index;
        }
        if (hit == obj_filter) {
            const OBJECT *box = &picker.tree[obj_filter];
            GRECT field = {work.g_x + box->ob_x + 1, work.g_y + box->ob_y + 1,
                           box->ob_width - 2, box->ob_height - 2};
            gemctl_text_edit_click(&picker.edit, vdi, &field, mx,
                                   modifiers & (K_LSHIFT | K_RSHIFT));
        }
    }
    if (handle > 0) {
        wind_close(handle);
        wind_delete(handle);
    }
    free(picker.matches);
    free(picker.names);
    return result;
}
