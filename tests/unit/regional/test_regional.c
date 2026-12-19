/*
 * Verifies regional settings: defaults, layered loading from regional.cfg,
 * rejection of unknown presets and unsafe time zones, atomic saving, the
 * built-in date/time/number conventions, TOS cookie values, XKB layout
 * discovery and TZ export. Uses private XDG and TZDIR fixtures.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "gem/regional.h"
#include "platform/os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void make_path(char *out, size_t out_size, const char *left,
                      const char *right)
{
    int length = snprintf(out, out_size, "%s/%s", left, right);

    assert(length > 0 && (size_t)length < out_size);
}

static void write_file(const char *path, const char *text, size_t length)
{
    FILE *file = fopen(path, "wb");

    assert(file != NULL);
    assert(fwrite(text, 1u, length, file) == length);
    assert(fclose(file) == 0);
}

static void write_text(const char *path, const char *text)
{
    write_file(path, text, strlen(text));
}

static void make_zone(const char *zoneinfo, const char *name)
{
    char path[GEM_OS_PATH_MAX];
    char directory[GEM_OS_PATH_MAX];
    char *slash;

    make_path(path, sizeof(path), zoneinfo, name);
    memcpy(directory, path, strlen(path) + 1u);
    slash = strrchr(directory, '/');
    assert(slash != NULL);
    *slash = '\0';
    assert(gem_os_mkdir_p(directory));
    write_file(path, "TZif2-fixture", 13u);
}

static void test_presets_and_formats(void)
{
    gem_regional_t settings;
    struct tm value;
    char text[64];

    gem_regional_defaults(&settings);
    assert(strcmp(settings.keyboard, "system") == 0);
    assert(strcmp(settings.timezone, "system") == 0);
    assert(gem_regional_preset_count() == 7u);
    assert(gem_regional_preset("system") == NULL);
    assert(gem_regional_preset("xx") == NULL);

    memset(&value, 0, sizeof(value));
    value.tm_year = 126;
    value.tm_mon = 0;
    value.tm_mday = 2;
    value.tm_hour = 15;
    value.tm_min = 4;

    /* "system" without a configured C library locale keeps ISO dates. */
    (void)unsetenv("LC_ALL");
    (void)unsetenv("LC_TIME");
    (void)unsetenv("LANG");
    (void)unsetenv("LC_NUMERIC");
    assert(gem_regional_format_date(&settings, &value, text, sizeof(text)) >
           0u);
    assert(strcmp(text, "2026-01-02") == 0);
    assert(gem_regional_decimal_point(&settings) == '.');
    assert(gem_regional_month_first(&settings) == -1);

    memcpy(settings.time, "si", 3u);
    memcpy(settings.numeric, "de", 3u);
    (void)gem_regional_format_date(&settings, &value, text, sizeof(text));
    assert(strcmp(text, "02. 01. 2026") == 0);
    (void)gem_regional_format_time(&settings, &value, text, sizeof(text));
    assert(strcmp(text, "15:04") == 0);
    assert(gem_regional_decimal_point(&settings) == ',');
    assert(gem_regional_thousands_separator(&settings) == '.');
    assert(gem_regional_month_first(&settings) == 0);
    assert(gem_regional_atari_idt(&settings) == 0x112eu);

    memcpy(settings.time, "us", 3u);
    (void)gem_regional_format_date(&settings, &value, text, sizeof(text));
    assert(strcmp(text, "01/02/2026") == 0);
    (void)gem_regional_format_time(&settings, &value, text, sizeof(text));
    assert(strcmp(text, "03:04 PM") == 0);
    assert(gem_regional_month_first(&settings) == 1);
    assert(gem_regional_atari_idt(&settings) == 0x002fu);

    memcpy(settings.keyboard, "si", 3u);
    assert(gem_regional_atari_akp(&settings) == 26u);
    assert(strcmp(gem_regional_keyboard_layout(&settings), "si") == 0);

    memcpy(settings.currency, "si", 3u);
    gem_regional_preview(&settings, text, sizeof(text));
    assert(strstr(text, "1.234,56 \xe2\x82\xac") != NULL);
}

static void test_timezones(const char *zoneinfo)
{
    make_zone(zoneinfo, "Europe/Ljubljana");
    make_zone(zoneinfo, "UTC");
    assert(setenv("TZDIR", zoneinfo, 1) == 0);

    assert(gem_regional_timezone_valid("system") == 1);
    assert(gem_regional_timezone_valid("") == 1);
    assert(gem_regional_timezone_valid("Europe/Ljubljana") == 1);
    assert(gem_regional_timezone_valid("UTC") == 1);
    assert(gem_regional_timezone_valid("Europe/Atlantis") == 0);
    assert(gem_regional_timezone_valid("/etc/passwd") == 0);
    assert(gem_regional_timezone_valid("../zoneinfo/UTC") == 0);
    assert(gem_regional_timezone_valid("Europe/../UTC") == 0);
    assert(gem_regional_timezone_valid("Europe//Ljubljana") == 0);
    assert(gem_regional_timezone_valid("CET-1CEST,M3.5.0,M10.5.0/3") == 0);
    assert(gem_regional_timezone_valid("Europe") == 0);
}

static void test_load_save(const char *root)
{
    char system_dir[GEM_OS_PATH_MAX];
    char user_dir[GEM_OS_PATH_MAX];
    char system_gem[GEM_OS_PATH_MAX];
    char system_file[GEM_OS_PATH_MAX];
    const char system_text[] = "[regional]\n"
                               "keyboard = de\n"
                               "time = xx\n"
                               "numeric = si\n"
                               "timezone = /etc/passwd\n";
    gem_regional_t settings;
    gem_regional_t loaded;

    make_path(system_dir, sizeof(system_dir), root, "system");
    make_path(user_dir, sizeof(user_dir), root, "user");
    make_path(system_gem, sizeof(system_gem), system_dir, "gem");
    make_path(system_file, sizeof(system_file), system_gem, "regional.cfg");
    assert(gem_os_mkdir_p(system_gem));
    write_file(system_file, system_text, sizeof(system_text) - 1u);
    assert(setenv("XDG_CONFIG_DIRS", system_dir, 1) == 0);
    assert(setenv("XDG_CONFIG_HOME", user_dir, 1) == 0);

    assert(gem_regional_load(&settings) == 1);
    assert(strcmp(settings.keyboard, "de") == 0);
    assert(strcmp(settings.time, "system") == 0);
    assert(strcmp(settings.numeric, "si") == 0);
    assert(strcmp(settings.timezone, "system") == 0);

    memcpy(settings.keyboard, "fr", 3u);
    memcpy(settings.timezone, "Europe/Ljubljana", 17u);
    assert(gem_regional_save(&settings) == 1);
    assert(gem_regional_load(&loaded) == 1);
    assert(strcmp(loaded.keyboard, "fr") == 0);
    assert(strcmp(loaded.numeric, "si") == 0);
    assert(strcmp(loaded.timezone, "Europe/Ljubljana") == 0);

    memcpy(settings.time, "zz", 3u);
    assert(gem_regional_save(&settings) == 0);
    memcpy(settings.time, "it", 3u);
    memcpy(settings.timezone, "Europe/Atlantis", 16u);
    assert(gem_regional_save(&settings) == 0);
}

static void test_xkb_and_environment(const char *root)
{
    char path[GEM_OS_PATH_MAX];
    char layout[16];
    gem_regional_t settings;

    make_path(path, sizeof(path), root, "keyboard");
    write_text(path, "XKBMODEL=\"pc105\"\nXKBLAYOUT=\"si,us\"\n");
    assert(gem_regional_read_xkb_layout(path, layout, sizeof(layout)) != NULL);
    assert(strcmp(layout, "si") == 0);
    write_text(path, "KEYMAP=slovene\n");
    assert(gem_regional_read_xkb_layout(path, layout, sizeof(layout)) == NULL);

    gem_regional_defaults(&settings);
    memcpy(settings.timezone, "UTC", 4u);
    (void)unsetenv("TZ");
    assert(gem_regional_apply_environment(&settings) >= 1);
    assert(getenv("TZ") != NULL && strcmp(getenv("TZ"), "UTC") == 0);
}

int main(void)
{
    char root[] = "/tmp/regional-test-XXXXXX";
    char zoneinfo[GEM_OS_PATH_MAX];

    assert(mkdtemp(root) != NULL);
    make_path(zoneinfo, sizeof(zoneinfo), root, "zoneinfo");
    test_presets_and_formats();
    test_timezones(zoneinfo);
    test_load_save(root);
    test_xkb_and_environment(root);
    puts("test_regional: ok");
    return 0;
}
