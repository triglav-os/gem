/*
 * Network: the GEM settings window for wired and Wi-Fi connections. It
 * drives NetworkManager through nm.c. Wired shows the device's IPv4
 * settings (automatic or manual address, gateway, DNS) and applies them;
 * Wi-Fi lists networks, joins one (asking for its password) and switches
 * the radio. Clicking the device steps through devices of that type.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include "network_app.h"

#include <gem/gemctl.h>
#include <gem/text.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_status(network_app_t *app, const char *text)
{
    snprintf(app->status, sizeof(app->status), "%s", text);
}

static void redraw(network_app_t *app)
{
    network_refresh(app);
    gemctl_dialog_draw(app->handle, app->vdi, app->tree, NULL, 0);
}

/* Shows text while a NetworkManager request runs. */
static void busy(network_app_t *app, const char *text)
{
    set_status(app, text);
    redraw(app);
    graf_mouse(HGLASS, NULL);
}

static void idle(void)
{
    graf_mouse(ARROW, NULL);
}

/* Selects the first device of the current kind, keeping name if present. */
static void choose_device(network_app_t *app, const char *name)
{
    int index;

    app->device = -1;
    for (index = 0; index < app->device_count; ++index) {
        if (app->devices[index].kind != app->kind)
            continue;
        if (app->device < 0 ||
            (name != NULL && strcmp(app->devices[index].name, name) == 0))
            app->device = index;
    }
}

/* Reloads devices and the selected device's details. */
static void reload(network_app_t *app, int rescan)
{
    char error[NM_ERROR_MAX] = "";
    char name[32] = "";
    nm_device_t *device = network_current_device(app);
    int count;

    if (!app->available)
        return;
    if (device != NULL)
        snprintf(name, sizeof(name), "%s", device->name);
    count = nm_devices(app->devices, NM_DEVICE_MAX, error, sizeof(error));
    app->device_count = count > 0 ? count : 0;
    choose_device(app, name[0] != '\0' ? name : NULL);
    device = network_current_device(app);
    memset(&app->ipv4, 0, sizeof(app->ipv4));
    app->network_count = 0;
    app->first = 0;
    app->selected = -1;
    if (count >= 0 && device != NULL && app->kind == NM_WIRED)
        (void)nm_get_ipv4(device->connection, &app->ipv4, error, sizeof(error));
    if (count >= 0 && app->kind == NM_WIFI) {
        app->radio = nm_wifi_radio() == 1;
        if (device != NULL && app->radio) {
            count = nm_scan(device->name, rescan, app->networks, NM_NETWORK_MAX,
                            error, sizeof(error));
            app->network_count = count > 0 ? count : 0;
        }
    }
    if (error[0] != '\0')
        set_status(app, error);
    else if (device == NULL)
        set_status(app, "No device of this type was found.");
    else if (app->kind == NM_WIFI && !app->radio)
        set_status(app, "The Wi-Fi radio is off.");
    else
        set_status(app, app->kind == NM_WIFI ? "Select a network to join."
                                             : "Ready.");
}

/* Steps to the next (or previous) device of the current kind. */
static void cycle_device(network_app_t *app, int backwards)
{
    int step = backwards ? app->device_count - 1 : 1;
    int index = app->device;
    int tries;

    for (tries = 0; tries < app->device_count; ++tries) {
        index = (index + step + app->device_count) % app->device_count;
        if (app->devices[index].kind == app->kind) {
            app->device = index;
            return;
        }
    }
}

/* Prompts for a field; check validates it. Returns 1 when changed. */
static int edit_field(network_app_t *app, const char *title, const char *label,
                      char *value, size_t size, int (*check)(const char *))
{
    char draft[96];
    size_t length;

    snprintf(draft, sizeof(draft), "%s", value);
    if (!gemctl_prompt(app->handle, app->vdi, title, label, draft,
                       size < sizeof(draft) ? size : sizeof(draft)))
        return 0;
    length = strlen(draft);
    if (length >= size || (length != 0 && !check(draft))) {
        form_alert(1, "[1][ That is not a valid IPv4 | address. ][ OK ]");
        return 0;
    }
    memcpy(value, draft, length + 1);
    return 1;
}

static int dns_valid(const char *text)
{
    char normalized[96];

    return nm_normalize_dns(text, normalized, sizeof(normalized));
}

static void edit_dns(network_app_t *app)
{
    char draft[96];

    snprintf(draft, sizeof(draft), "%s", app->ipv4.dns);
    if (!edit_field(app, "DNS Servers",
                    "Up to three IPv4 addresses (empty: automatic)", draft,
                    sizeof(draft), dns_valid))
        return;
    (void)nm_normalize_dns(draft, app->ipv4.dns, sizeof(app->ipv4.dns));
}

/* Overwrites a password in a way the compiler may not drop. */
static void wipe(char *buffer, size_t size)
{
    volatile char *cursor = buffer;

    while (size-- > 0u)
        *cursor++ = '\0';
}

static void connect_wifi(network_app_t *app)
{
    char password[NM_PASSWORD_MAX] = "";
    char error[NM_ERROR_MAX] = "";
    char text[NM_ERROR_MAX];
    nm_device_t *device = network_current_device(app);
    const nm_network_t *network;
    int ok;

    if (device == NULL || app->selected < 0) {
        set_status(app, "Select a network first.");
        return;
    }
    network = &app->networks[app->selected];
    if (network->security == NM_SECURITY_PSK ||
        network->security == NM_SECURITY_SAE) {
        if (!gemctl_prompt_secret(app->handle, app->vdi, network->ssid,
                                  "Password (empty: use the saved one)",
                                  password, sizeof(password)))
            return;
    }
    snprintf(text, sizeof(text), "Connecting to %s...", network->ssid);
    busy(app, text);
    ok = nm_connect_wifi(device->name, network, password, error, sizeof(error));
    wipe(password, sizeof(password));
    snprintf(text, sizeof(text), "Connected to %s.", network->ssid);
    reload(app, 0);
    idle();
    set_status(app, ok ? text : error);
}

static void apply(network_app_t *app)
{
    char error[NM_ERROR_MAX] = "";
    nm_device_t *device = network_current_device(app);
    int ok;

    if (app->kind == NM_WIFI) {
        connect_wifi(app);
        return;
    }
    if (device == NULL) {
        set_status(app, "No wired device was found.");
        return;
    }
    busy(app, "Applying wired settings...");
    ok = nm_apply_wired(device, &app->ipv4, error, sizeof(error));
    reload(app, 0);
    idle();
    set_status(app, ok ? "Wired settings applied." : error);
}

static void disconnect(network_app_t *app)
{
    char error[NM_ERROR_MAX] = "";
    nm_device_t *device = network_current_device(app);
    int ok;

    busy(app, "Disconnecting...");
    ok = nm_disconnect(device != NULL ? device->name : NULL, error,
                       sizeof(error));
    reload(app, 0);
    idle();
    set_status(app, ok ? "Disconnected." : error);
}

static void toggle_radio(network_app_t *app)
{
    char error[NM_ERROR_MAX] = "";

    busy(app, app->radio ? "Turning Wi-Fi off..." : "Turning Wi-Fi on...");
    if (!nm_set_wifi_radio(!app->radio, error, sizeof(error))) {
        idle();
        set_status(app, error);
        return;
    }
    reload(app, 1);
    idle();
}

/* Handles a click on object hit; returns 1 to close the window. */
static int click(network_app_t *app, WORD hit, int backwards)
{
    if (hit == obj_close)
        return 1;
    if (!app->available || hit < 0 ||
        (app->tree[hit].ob_state & DISABLED) != 0u)
        return 0;
    if (hit == obj_wired || hit == obj_wifi) {
        app->kind = hit == obj_wifi ? NM_WIFI : NM_WIRED;
        busy(app, "Reading network settings...");
        choose_device(app, NULL);
        reload(app, 0);
        idle();
    } else if (hit == obj_device) {
        cycle_device(app, backwards);
        busy(app, "Reading network settings...");
        reload(app, 0);
        idle();
    } else if (hit == obj_method) {
        app->ipv4.manual = !app->ipv4.manual;
    } else if (hit == obj_address) {
        (void)edit_field(app, "IPv4 Address",
                         "Address with prefix, e.g. "
                         "192.168.1.10/24",
                         app->ipv4.address, sizeof(app->ipv4.address),
                         nm_valid_cidr);
    } else if (hit == obj_gateway) {
        (void)edit_field(app, "Gateway", "Gateway, e.g. 192.168.1.1",
                         app->ipv4.gateway, sizeof(app->ipv4.gateway),
                         nm_valid_ipv4);
    } else if (hit == obj_dns) {
        edit_dns(app);
    } else if (hit == obj_radio) {
        toggle_radio(app);
    } else if (hit == obj_scan) {
        busy(app, "Scanning for networks...");
        reload(app, 1);
        idle();
    } else if (hit >= obj_row && hit < obj_row + visible_rows) {
        app->selected = app->first + (hit - obj_row);
    } else if (hit == obj_more) {
        app->first += visible_rows;
        if (app->first >= app->network_count)
            app->first = 0;
    } else if (hit == obj_apply) {
        apply(app);
    } else if (hit == obj_disconnect) {
        disconnect(app);
    }
    return 0;
}

static int run(network_app_t *app)
{
    const char *host_network = getenv("GEM_HOST_NETWORK");
    GRECT work;

    app->handle = gemctl_dialog_open(0, "Network", work_w, work_h, &work);
    if (app->handle <= 0)
        return 1;
    if (getenv("GEM_IN_CONTAINER") != NULL && host_network != NULL &&
        strcmp(host_network, "0") == 0) {
        set_status(app, "Run make stop, then GEM_HOST_NETWORK=1 make run");
    } else if (nm_available()) {
        app->available = 1;
        busy(app, "Reading network settings...");
        reload(app, 0);
        idle();
    } else {
        set_status(app, "NetworkManager (nmcli) is not installed.");
    }
    for (;;) {
        WORD mx, my, buttons, modifiers, key, clicks, msg[8];
        WORD event;

        redraw(app);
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
            if (((key & 0xff) == '\r' || (key & 0xff) == '\n') &&
                app->available)
                apply(app);
        }
        if ((event & MU_BUTTON) != 0 && wind_find(mx, my) == app->handle &&
            click(app, objc_find(app->tree, ROOT, MAX_DEPTH, mx, my),
                  (modifiers & (K_LSHIFT | K_RSHIFT)) != 0))
            break;
    }
    wind_close(app->handle);
    wind_delete(app->handle);
    return 0;
}

int main(void)
{
    static network_app_t app;
    WORD cw, ch, bw, bh;
    int status;

    if (appl_init() <= 0)
        return 1;
    /* Network names (SSIDs) are UTF-8. */
    (void)gem_text_mode(GEM_TEXT_UTF8);
    app.vdi = graf_handle(&cw, &ch, &bw, &bh);
    app.device = -1;
    app.selected = -1;
    app.kind = NM_WIRED;
    graf_mouse(ARROW, NULL);
    network_build_tree(&app);
    status = run(&app);
    appl_exit();
    return status;
}
