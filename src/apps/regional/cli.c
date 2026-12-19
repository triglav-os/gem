/*
 * gem-regional: shows and changes the GEM regional settings in
 * regional.cfg from a shell. A running gemd applies a saved change to the
 * keyboard layout and to programs it starts within a fraction of a second.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include <gem/regional.h>

#include <stdio.h>
#include <string.h>
#include <time.h>

static void usage(FILE *stream)
{
    fputs("Usage: gem-regional [--list | --show]\n"
          "       gem-regional [--set ID] [--keyboard ID] [--time ID]\n"
          "                    [--numeric ID] [--currency ID]"
          " [--timezone ZONE]\n"
          "\n"
          "ID is a preset from --list or \"system\". ZONE is an IANA time\n"
          "zone such as Europe/Ljubljana, or \"system\".\n",
          stream);
}

static void list_presets(void)
{
    size_t index;

    printf("%-8s %s\n", GEM_REGIONAL_SYSTEM, "Host system settings");
    for (index = 0u; index < gem_regional_preset_count(); ++index) {
        const gem_regional_preset_t *preset = gem_regional_preset_at(index);

        printf("%-8s %s\n", preset->id, preset->name);
    }
}

static void show_settings(const gem_regional_t *settings)
{
    char preview[160];

    gem_regional_preview(settings, preview, sizeof(preview));
    printf("keyboard = %s (layout %s)\n", settings->keyboard,
           gem_regional_keyboard_layout(settings));
    printf("time     = %s\n", settings->time);
    printf("numeric  = %s\n", settings->numeric);
    printf("currency = %s\n", settings->currency);
    printf("timezone = %s\n", settings->timezone[0] != '\0'
                                  ? settings->timezone
                                  : GEM_REGIONAL_SYSTEM);
    printf("preview  = %s\n", preview);
}

static int choice(const char *value)
{
    return strcmp(value, GEM_REGIONAL_SYSTEM) == 0 ||
           gem_regional_preset(value) != NULL;
}

static int set_field(char *field, const char *value)
{
    if (!choice(value)) {
        fprintf(stderr, "gem-regional: unknown preset '%s'\n", value);
        return 0;
    }
    snprintf(field, GEM_REGIONAL_ID_MAX, "%s", value);
    return 1;
}

static int set_zone(gem_regional_t *settings, const char *zone)
{
    if (strcmp(zone, GEM_REGIONAL_SYSTEM) == 0) {
        settings->timezone[0] = '\0';
        return 1;
    }
    if (!gem_regional_timezone_valid(zone)) {
        fprintf(stderr, "gem-regional: '%s' is not an installed time zone\n",
                zone);
        return 0;
    }
    snprintf(settings->timezone, sizeof(settings->timezone), "%s", zone);
    return 1;
}

int main(int argc, char **argv)
{
    gem_regional_t settings;
    int changed = 0;
    int ok = 1;
    int arg;

    if (!gem_regional_load(&settings)) {
        fputs("gem-regional: cannot read regional.cfg\n", stderr);
        return 1;
    }
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "--show") == 0)) {
        show_settings(&settings);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--list") == 0) {
        list_presets();
        return 0;
    }
    if (argc == 2 &&
        (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        usage(stdout);
        return 0;
    }
    for (arg = 1; ok && arg < argc; arg += 2) {
        const char *option = argv[arg];
        const char *value = arg + 1 < argc ? argv[arg + 1] : NULL;

        if (value == NULL) {
            usage(stderr);
            return 2;
        }
        if (strcmp(option, "--set") == 0) {
            ok = set_field(settings.keyboard, value) &&
                 set_field(settings.time, value) &&
                 set_field(settings.numeric, value) &&
                 set_field(settings.currency, value);
        } else if (strcmp(option, "--keyboard") == 0) {
            ok = set_field(settings.keyboard, value);
        } else if (strcmp(option, "--time") == 0) {
            ok = set_field(settings.time, value);
        } else if (strcmp(option, "--numeric") == 0) {
            ok = set_field(settings.numeric, value);
        } else if (strcmp(option, "--currency") == 0) {
            ok = set_field(settings.currency, value);
        } else if (strcmp(option, "--timezone") == 0) {
            ok = set_zone(&settings, value);
        } else {
            usage(stderr);
            return 2;
        }
        changed = 1;
    }
    if (!ok)
        return 1;
    if (changed && !gem_regional_save(&settings)) {
        fputs("gem-regional: cannot write regional.cfg\n", stderr);
        return 1;
    }
    show_settings(&settings);
    return 0;
}
