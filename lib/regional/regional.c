/*
 * Implements regional settings storage: the built-in presets, loading and
 * saving regional.cfg through gemconf, time-zone validation against the
 * installed TZif database and discovery of the system keyboard layout from
 * Debian's /etc/default/keyboard or systemd's /etc/vconsole.conf. Values
 * are data only; nothing read from the files is executed or expanded.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "regional_internal.h"

#include "gem/gemconf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* _IDT: bit 12 selects 24 hours, bits 8-9 the date order, low byte the
 * separator (TOS and EmuTOS layout). */
#define IDT_24H 0x1000u
#define IDT_DMY 0x0100u
#define IDT(order, separator) ((uint16_t)(IDT_24H | (order) | (separator)))

static const gem_regional_preset_t g_presets[] = {
    {"us", "US English", "en_US.UTF-8", "%m/%d/%Y", "%I:%M %p", '.', ',', "$",
     0, 0u, (uint16_t)'/'},
    {"gb", "UK English", "en_GB.UTF-8", "%d/%m/%Y", "%H:%M", '.', ',',
     "\xc2\xa3", 0, 3u, IDT(IDT_DMY, '/')},
    {"de", "German", "de_DE.UTF-8", "%d.%m.%Y", "%H:%M", ',', '.',
     "\xe2\x82\xac", 1, 1u, IDT(IDT_DMY, '.')},
    {"fr", "French", "fr_FR.UTF-8", "%d/%m/%Y", "%H:%M", ',', ' ',
     "\xe2\x82\xac", 1, 2u, IDT(IDT_DMY, '/')},
    {"it", "Italian", "it_IT.UTF-8", "%d/%m/%Y", "%H:%M", ',', '.',
     "\xe2\x82\xac", 0, 5u, IDT(IDT_DMY, '/')},
    {"es", "Spanish", "es_ES.UTF-8", "%d/%m/%Y", "%H:%M", ',', '.',
     "\xe2\x82\xac", 1, 4u, IDT(IDT_DMY, '/')},
    {"si", "Slovenian", "sl_SI.UTF-8", "%d. %m. %Y", "%H:%M", ',', '.',
     "\xe2\x82\xac", 1, 26u, IDT(IDT_DMY, '.')},
};

static const char *const g_keys[] = {"keyboard", "time", "numeric", "currency"};

size_t gem_regional_preset_count(void)
{
    return sizeof(g_presets) / sizeof(g_presets[0]);
}

const gem_regional_preset_t *gem_regional_preset_at(size_t index)
{
    return index < gem_regional_preset_count() ? &g_presets[index] : NULL;
}

const gem_regional_preset_t *gem_regional_preset(const char *id)
{
    size_t index;

    if (id == NULL) {
        return NULL;
    }
    for (index = 0u; index < gem_regional_preset_count(); ++index) {
        if (strcmp(g_presets[index].id, id) == 0) {
            return &g_presets[index];
        }
    }
    return NULL;
}

char *gem_regional_field(gem_regional_t *settings, size_t field)
{
    switch (field) {
        case 0u:
            return settings->keyboard;
        case 1u:
            return settings->time;
        case 2u:
            return settings->numeric;
        default:
            return settings->currency;
    }
}

static int copy_text(char *target, size_t size, const char *source)
{
    size_t length = source != NULL ? strlen(source) : 0u;

    if (length >= size) {
        return 0;
    }
    memcpy(target, source != NULL ? source : "", length + 1u);
    return 1;
}

void gem_regional_defaults(gem_regional_t *settings)
{
    size_t field;

    if (settings == NULL) {
        return;
    }
    memset(settings, 0, sizeof(*settings));
    for (field = 0u; field < 4u; ++field) {
        (void)copy_text(gem_regional_field(settings, field),
                        GEM_REGIONAL_ID_MAX, GEM_REGIONAL_SYSTEM);
    }
    (void)copy_text(settings->timezone, sizeof(settings->timezone),
                    GEM_REGIONAL_SYSTEM);
}

static int choice_valid(const char *value)
{
    return value != NULL && (strcmp(value, GEM_REGIONAL_SYSTEM) == 0 ||
                             gem_regional_preset(value) != NULL);
}

int gem_regional_load(gem_regional_t *settings)
{
    gemconf_t config;
    const char *zone;
    size_t field;

    if (settings == NULL) {
        return 0;
    }
    gem_regional_defaults(settings);
    gemconf_init(&config);
    if (!gemconf_load(&config, GEM_REGIONAL_COMPONENT)) {
        gemconf_clear(&config);
        return 0;
    }
    for (field = 0u; field < 4u; ++field) {
        const char *value =
            gemconf_get(&config, GEM_REGIONAL_SECTION, g_keys[field], NULL);

        if (choice_valid(value)) {
            (void)copy_text(gem_regional_field(settings, field),
                            GEM_REGIONAL_ID_MAX, value);
        }
    }
    zone = gemconf_get(&config, GEM_REGIONAL_SECTION, "timezone", NULL);
    if (zone != NULL && zone[0] != '\0' && gem_regional_timezone_valid(zone)) {
        (void)copy_text(settings->timezone, sizeof(settings->timezone), zone);
    }
    gemconf_clear(&config);
    return 1;
}

int gem_regional_save(const gem_regional_t *settings)
{
    gemconf_t config;
    size_t field;
    int ok;

    if (settings == NULL || !gem_regional_timezone_valid(settings->timezone)) {
        return 0;
    }
    for (field = 0u; field < 4u; ++field) {
        if (!choice_valid(
                gem_regional_field((gem_regional_t *)settings, field))) {
            return 0;
        }
    }
    gemconf_init(&config);
    ok = gemconf_load(&config, GEM_REGIONAL_COMPONENT);
    for (field = 0u; ok && field < 4u; ++field) {
        ok = gemconf_set(&config, GEM_REGIONAL_SECTION, g_keys[field],
                         gem_regional_field((gem_regional_t *)settings, field));
    }
    if (ok) {
        ok = gemconf_set(&config, GEM_REGIONAL_SECTION, "timezone",
                         settings->timezone[0] != '\0' ? settings->timezone
                                                       : GEM_REGIONAL_SYSTEM);
    }
    ok = ok && gemconf_save(&config);
    gemconf_clear(&config);
    return ok;
}

int gem_regional_user_path(char *path, size_t size)
{
    gemconf_t config;
    int ok;

    if (path == NULL || size == 0u) {
        return 0;
    }
    gemconf_init(&config);
    ok = gemconf_load(&config, GEM_REGIONAL_COMPONENT) &&
         gemconf_user_path(&config, path, size);
    gemconf_clear(&config);
    if (!ok) {
        path[0] = '\0';
    }
    return ok;
}

static int zone_name_valid(const char *zone)
{
    const char *component = zone;
    size_t length = strlen(zone);
    size_t index;

    if (length == 0u || length >= GEM_REGIONAL_ZONE_MAX || zone[0] == '/' ||
        zone[length - 1u] == '/') {
        return 0;
    }
    for (index = 0u; index < length; ++index) {
        char ch = zone[index];

        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '+' ||
              ch == '/' || ch == '.')) {
            return 0;
        }
        if (ch == '/') {
            if (zone + index == component || zone[index + 1u] == '/') {
                return 0;
            }
            component = zone + index + 1u;
        }
        if (ch == '.' && zone + index == component) {
            return 0; /* Rejects "." and ".." components and dot files. */
        }
    }
    return 1;
}

int gem_regional_timezone_valid(const char *zone)
{
    const char *base = getenv("TZDIR");
    char path[512];
    char magic[4];
    struct stat info;
    FILE *file;
    int valid;

    if (zone == NULL || zone[0] == '\0' ||
        strcmp(zone, GEM_REGIONAL_SYSTEM) == 0) {
        return 1;
    }
    if (!zone_name_valid(zone)) {
        return 0;
    }
    if (base == NULL || base[0] != '/') {
        base = "/usr/share/zoneinfo";
    }
    if (snprintf(path, sizeof(path), "%s/%s", base, zone) >=
            (int)sizeof(path) ||
        stat(path, &info) != 0 || !S_ISREG(info.st_mode)) {
        return 0;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    valid = fread(magic, 1u, sizeof(magic), file) == sizeof(magic) &&
            memcmp(magic, "TZif", sizeof(magic)) == 0;
    fclose(file);
    return valid;
}

const char *gem_regional_read_xkb_layout(const char *path, char *out,
                                         size_t out_size)
{
    char line[256];
    FILE *file;
    const char *result = NULL;

    if (path == NULL || out == NULL || out_size == 0u) {
        return NULL;
    }
    file = fopen(path, "r");
    if (file == NULL) {
        return NULL;
    }
    while (result == NULL && fgets(line, sizeof(line), file) != NULL) {
        const char *value = line;
        size_t length = 0u;

        while (*value == ' ' || *value == '\t') {
            ++value;
        }
        if (strncmp(value, "XKBLAYOUT=", 10u) != 0) {
            continue;
        }
        value += 10u;
        if (*value == '"' || *value == '\'') {
            ++value;
        }
        while (length + 1u < out_size &&
               ((value[length] >= 'a' && value[length] <= 'z') ||
                (value[length] >= 'A' && value[length] <= 'Z'))) {
            out[length] = value[length];
            ++length;
        }
        out[length] = '\0';
        if (length > 0u) {
            result = out;
        }
    }
    fclose(file);
    return result;
}

const char *gem_regional_keyboard_layout(const gem_regional_t *settings)
{
    static const char *const files[] = {"/etc/default/keyboard",
                                        "/etc/vconsole.conf"};
    static char system_layout[GEM_REGIONAL_ID_MAX];
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->keyboard) : NULL;
    size_t index;

    if (preset != NULL) {
        return preset->id;
    }
    for (index = 0u; index < sizeof(files) / sizeof(files[0]); ++index) {
        if (gem_regional_read_xkb_layout(files[index], system_layout,
                                         sizeof(system_layout)) != NULL &&
            gem_regional_preset(system_layout) != NULL) {
            return gem_regional_preset(system_layout)->id;
        }
    }
    return "us";
}
