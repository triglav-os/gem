/*
 * Network window view: builds the object tree and refreshes its texts and
 * states from the program state. Network rows are buttons padded to fixed
 * character widths so their columns line up.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "network_app.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void set_object(OBJECT *object, WORD next, UWORD type, UWORD flags,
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

/* Adds a "Label:" string and its button on one row of parent. */
static void add_row(OBJECT *tree, WORD label, WORD button, WORD next,
                    const char *text, WORD y)
{
    set_object(&tree[label], button, G_STRING, NONE, text, label_x,
               (WORD)(y + 3), control_x - label_x - 4, 18);
    set_object(&tree[button], next, G_BUTTON, SELECTABLE, "", control_x, y,
               control_w, row_h);
}

void network_build_tree(network_app_t *app)
{
    OBJECT *tree = app->tree;
    WORD row;

    set_object(&tree[obj_root], NIL, G_BOX, NONE, NULL, 0, 0, work_w, work_h);
    tree[obj_root].ob_spec = 0x00001170L;
    tree[obj_root].ob_head = obj_type_label;
    tree[obj_root].ob_tail = obj_close;
    set_object(&tree[obj_type_label], obj_wired, G_STRING, NONE,
               "Connection:", label_x, 15, 128, 18);
    set_object(&tree[obj_wired], obj_wifi, G_BUTTON, SELECTABLE, "Wired",
               control_x, 12, 120, row_h);
    set_object(&tree[obj_wifi], obj_device_label, G_BUTTON, SELECTABLE, "Wi-Fi",
               control_x + 128, 12, 120, row_h);
    add_row(tree, obj_device_label, obj_device, obj_wired_panel, "Device:", 42);

    /* Wired and Wi-Fi panels share the area below; one is hidden. */
    set_object(&tree[obj_wired_panel], obj_wifi_panel, G_IBOX, NONE, NULL, 0,
               panel_y, work_w, 120);
    tree[obj_wired_panel].ob_spec = 0L;
    tree[obj_wired_panel].ob_head = obj_method_label;
    tree[obj_wired_panel].ob_tail = obj_dns;
    add_row(tree, obj_method_label, obj_method, obj_address_label, "IPv4:", 0);
    add_row(tree, obj_address_label, obj_address, obj_gateway_label,
            "Address:", 30);
    add_row(tree, obj_gateway_label, obj_gateway, obj_dns_label,
            "Gateway:", 60);
    add_row(tree, obj_dns_label, obj_dns, obj_wired_panel, "DNS servers:", 90);

    set_object(&tree[obj_wifi_panel], obj_status, G_IBOX, NONE, NULL, 0,
               panel_y, work_w, 30 + visible_rows * row_h + row_h + 4);
    tree[obj_wifi_panel].ob_spec = 0L;
    tree[obj_wifi_panel].ob_head = obj_radio_label;
    tree[obj_wifi_panel].ob_tail = obj_more;
    add_row(tree, obj_radio_label, obj_radio, obj_scan, "Wi-Fi radio:", 0);
    tree[obj_radio].ob_width = 120;
    set_object(&tree[obj_scan], obj_row, G_BUTTON, SELECTABLE, "Scan",
               control_x + 128, 0, 120, row_h);
    /* Rows are buttons, which invert when selected. Every row has the same
     * character count (format_row), so the centred text lines up. */
    for (row = 0; row < visible_rows; ++row)
        set_object(&tree[obj_row + row], (WORD)(obj_row + row + 1), G_BUTTON,
                   SELECTABLE, app->row_text[row], label_x,
                   (WORD)(30 + row * row_h), work_w - 2 * label_x, row_h - 2);
    set_object(&tree[obj_more], obj_wifi_panel, G_BUTTON, SELECTABLE,
               "More networks", label_x, (WORD)(30 + visible_rows * row_h + 2),
               160, row_h);

    set_object(&tree[obj_status], obj_apply, G_STRING, NONE, app->status,
               label_x, work_h - 64, work_w - 2 * label_x, 18);
    set_object(&tree[obj_apply], obj_disconnect, G_BUTTON, SELECTABLE | DEFAULT,
               "", 160, work_h - 38, 112, 26);
    set_object(&tree[obj_disconnect], obj_close, G_BUTTON, SELECTABLE,
               "Disconnect", 280, work_h - 38, 112, 26);
    set_object(&tree[obj_close], obj_root, G_BUTTON, SELECTABLE | EXIT | LASTOB,
               "Close", 400, work_h - 38, 108, 26);
}

nm_device_t *network_current_device(network_app_t *app)
{
    return app->device >= 0 ? &app->devices[app->device] : NULL;
}

static const char *security_name(nm_security_t security)
{
    switch (security) {
        case NM_SECURITY_OPEN:
            return "Open";
        case NM_SECURITY_PSK:
            return "WPA";
        case NM_SECURITY_SAE:
            return "WPA3";
        default:
            return "Not supported";
    }
}

/* Pads text with spaces to width characters (UTF-8 aware). */
static void pad(char *text, size_t size, size_t width)
{
    size_t characters = 0u;
    size_t used = strlen(text);
    size_t index;

    for (index = 0u; index < used; ++index) {
        if (((unsigned char)text[index] & 0xc0u) != 0x80u)
            ++characters;
    }
    while (characters < width && used + 1u < size) {
        text[used++] = ' ';
        text[used] = '\0';
        ++characters;
    }
}

/* Formats a network row as name, signal and security columns of fixed
 * character widths. */
static void format_row(char *text, size_t size, const nm_network_t *network)
{
    char tail[32];

    snprintf(text, size, "%c %s", network->in_use ? '*' : ' ', network->ssid);
    pad(text, size, row_name_chars);
    snprintf(tail, sizeof(tail), "%3d%%  %s", network->signal,
             security_name(network->security));
    if (strlen(text) + strlen(tail) < size)
        strcat(text, tail);
    pad(text, size, row_chars);
}

static void set_flag(OBJECT *object, UWORD flag, int on)
{
    if (on)
        object->ob_flags |= flag;
    else
        object->ob_flags &= (UWORD)~flag;
}

static void set_state(OBJECT *object, UWORD state, int on)
{
    if (on)
        object->ob_state |= state;
    else
        object->ob_state &= (UWORD)~state;
}

void network_refresh(network_app_t *app)
{
    OBJECT *tree = app->tree;
    nm_device_t *device = network_current_device(app);
    int wifi = app->kind == NM_WIFI;
    WORD row;
    int object;

    if (device != NULL)
        snprintf(app->device_text, sizeof(app->device_text), "%s - %s%s%s",
                 device->name, device->state,
                 device->connection[0] != '\0' ? ": " : "", device->connection);
    else
        snprintf(app->device_text, sizeof(app->device_text), "%s",
                 wifi ? "No Wi-Fi device" : "No wired device");
    tree[obj_device].ob_spec = (LONG)(intptr_t)app->device_text;
    set_state(&tree[obj_wired], SELECTED, !wifi);
    set_state(&tree[obj_wifi], SELECTED, wifi);
    set_flag(&tree[obj_wired_panel], HIDETREE, wifi);
    set_flag(&tree[obj_wifi_panel], HIDETREE, !wifi);

    tree[obj_method].ob_spec =
        (LONG)(intptr_t)(app->ipv4.manual ? "Manual" : "Automatic (DHCP)");
    snprintf(app->address_text, sizeof(app->address_text), "%s",
             app->ipv4.manual ? app->ipv4.address : "Assigned by DHCP");
    snprintf(app->gateway_text, sizeof(app->gateway_text), "%s",
             app->ipv4.manual ? app->ipv4.gateway : "Assigned by DHCP");
    snprintf(app->dns_text, sizeof(app->dns_text), "%s",
             app->ipv4.dns[0] != '\0' ? app->ipv4.dns : "Automatic");
    tree[obj_address].ob_spec = (LONG)(intptr_t)app->address_text;
    tree[obj_gateway].ob_spec = (LONG)(intptr_t)app->gateway_text;
    tree[obj_dns].ob_spec = (LONG)(intptr_t)app->dns_text;
    set_state(&tree[obj_address], DISABLED, !app->ipv4.manual);
    set_state(&tree[obj_gateway], DISABLED, !app->ipv4.manual);

    tree[obj_radio].ob_spec = (LONG)(intptr_t)(app->radio ? "On" : "Off");
    for (row = 0; row < visible_rows; ++row) {
        int index = app->first + row;
        OBJECT *button = &tree[obj_row + row];

        app->row_text[row][0] = '\0';
        set_flag(button, HIDETREE, index >= app->network_count);
        set_state(button, SELECTED, index == app->selected);
        if (index < app->network_count)
            format_row(app->row_text[row], sizeof(app->row_text[row]),
                       &app->networks[index]);
    }
    set_flag(&tree[obj_more], HIDETREE, app->network_count <= visible_rows);

    tree[obj_apply].ob_spec = (LONG)(intptr_t)(wifi ? "Connect" : "Apply");
    for (object = obj_wired; object <= obj_disconnect; ++object) {
        if (tree[object].ob_type == G_BUTTON && object != obj_address &&
            object != obj_gateway)
            set_state(&tree[object], DISABLED, !app->available);
    }
}
