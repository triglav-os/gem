/*
 * Private interface of the Network program: its window objects, its state
 * and the view functions network_app.c calls. See network_app.c.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef NETWORK_APP_H
#define NETWORK_APP_H

#include "nm.h"

#include <gem.h>

enum {
    visible_rows = 6,
    row_name_chars = 36, /* Marker, space and up to 32 SSID characters. */
    row_chars = 58,
    work_w = 520,
    work_h = 340,
    label_x = 12,
    control_x = 144,
    control_w = 364,
    row_h = 24,
    panel_y = 72
};

enum {
    obj_root,
    obj_type_label,
    obj_wired,
    obj_wifi,
    obj_device_label,
    obj_device,
    obj_wired_panel,
    obj_method_label,
    obj_method,
    obj_address_label,
    obj_address,
    obj_gateway_label,
    obj_gateway,
    obj_dns_label,
    obj_dns,
    obj_wifi_panel,
    obj_radio_label,
    obj_radio,
    obj_scan,
    obj_row,
    obj_more = obj_row + visible_rows,
    obj_status,
    obj_apply,
    obj_disconnect,
    obj_close,
    obj_count
};

typedef struct network_app {
    OBJECT tree[obj_count];
    nm_device_t devices[NM_DEVICE_MAX];
    int device_count;
    int device; /* Index into devices, or -1. */
    nm_device_kind_t kind;
    nm_network_t networks[NM_NETWORK_MAX];
    int network_count;
    int first;    /* First listed network. */
    int selected; /* Selected network, or -1. */
    nm_ipv4_t ipv4;
    int radio;
    int available;
    char device_text[128];
    char address_text[64];
    char gateway_text[48];
    char dns_text[112];
    char row_text[visible_rows][112];
    char status[NM_ERROR_MAX];
    VDI_HANDLE vdi;
    WORD handle;
} network_app_t;

/* Fills app->tree with the window objects; texts point into app. */
void network_build_tree(network_app_t *app);

/* Rebuilds every label, state and panel from the application state. */
void network_refresh(network_app_t *app);

/* Returns the selected device, or NULL when there is none. */
nm_device_t *network_current_device(network_app_t *app);

#endif
