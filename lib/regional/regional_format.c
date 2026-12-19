/*
 * Implements regional formatting and environment export: dates, times,
 * separators and currency from the built-in presets or, for "system", from
 * the C library locale named by LC_ALL, the category variable or LANG. The
 * process-wide locale is never changed; system lookups use temporary
 * locale objects so machine-readable output elsewhere stays in the C locale.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "regional_internal.h"

#include <langinfo.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const g_lc_categories[] = {
    "LC_CTYPE",    "LC_NUMERIC",   "LC_TIME",        "LC_COLLATE",
    "LC_MONETARY", "LC_MESSAGES",  "LC_PAPER",       "LC_NAME",
    "LC_ADDRESS",  "LC_TELEPHONE", "LC_MEASUREMENT", "LC_IDENTIFICATION"};

/* Opens the configured C library locale for a category, or returns 0 when
 * the environment names none, only the C/POSIX locale, or one that is not
 * installed. The caller frees a returned object with freelocale(). */
static locale_t system_locale(int mask, const char *variable)
{
    const char *name = getenv("LC_ALL");

    if (name == NULL || name[0] == '\0') {
        name = getenv(variable);
    }
    if (name == NULL || name[0] == '\0') {
        name = getenv("LANG");
    }
    if (name == NULL || name[0] == '\0' || strcmp(name, "POSIX") == 0 ||
        strcmp(name, "C") == 0 || strncmp(name, "C.", 2u) == 0) {
        return (locale_t)0;
    }
    return newlocale(mask, name, (locale_t)0);
}

static size_t format_with(const char *pattern, const struct tm *value,
                          char *out, size_t out_size)
{
    size_t length;

    if (out == NULL || out_size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (value == NULL) {
        return 0u;
    }
    length = strftime(out, out_size, pattern, value);
    if (length == 0u) {
        out[0] = '\0';
    }
    return length;
}

static size_t format_system(int mask, const char *variable,
                            const char *locale_pattern, const char *fallback,
                            const struct tm *value, char *out, size_t out_size)
{
    locale_t locale = system_locale(mask, variable);
    size_t length;

    if (locale == (locale_t)0) {
        return format_with(fallback, value, out, out_size);
    }
    if (out == NULL || out_size == 0u || value == NULL) {
        freelocale(locale);
        return format_with(fallback, value, out, out_size);
    }
    length = strftime_l(out, out_size, locale_pattern, value, locale);
    freelocale(locale);
    if (length == 0u) {
        out[0] = '\0';
    }
    return length;
}

size_t gem_regional_format_date(const gem_regional_t *settings,
                                const struct tm *value, char *out,
                                size_t out_size)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->time) : NULL;

    if (preset != NULL) {
        return format_with(preset->date_format, value, out, out_size);
    }
    return format_system(LC_TIME_MASK, "LC_TIME", "%x", "%Y-%m-%d", value, out,
                         out_size);
}

size_t gem_regional_format_time(const gem_regional_t *settings,
                                const struct tm *value, char *out,
                                size_t out_size)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->time) : NULL;

    if (preset != NULL) {
        return format_with(preset->time_format, value, out, out_size);
    }
    return format_system(LC_TIME_MASK, "LC_TIME", "%X", "%H:%M", value, out,
                         out_size);
}

/* Returns a single-byte separator from the system locale, or fallback. */
static char system_separator(int mask, const char *variable, nl_item item,
                             char fallback, char multibyte)
{
    locale_t locale = system_locale(mask, variable);
    const char *value;
    char result = fallback;

    if (locale == (locale_t)0) {
        return fallback;
    }
    value = nl_langinfo_l(item, locale);
    if (value != NULL && value[0] != '\0') {
        result = ((unsigned char)value[0] < 0x80u && value[1] == '\0')
                     ? value[0]
                     : multibyte;
    }
    freelocale(locale);
    return result;
}

char gem_regional_decimal_point(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->numeric) : NULL;

    if (preset != NULL) {
        return preset->decimal_point;
    }
    return system_separator(LC_NUMERIC_MASK, "LC_NUMERIC", RADIXCHAR, '.', '.');
}

char gem_regional_thousands_separator(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->numeric) : NULL;

    if (preset != NULL) {
        return preset->thousands_separator;
    }
    return system_separator(LC_NUMERIC_MASK, "LC_NUMERIC", THOUSEP, ',', ' ');
}

int gem_regional_month_first(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->time) : NULL;

    if (preset == NULL) {
        return -1;
    }
    return strncmp(preset->date_format, "%m", 2u) == 0;
}

int gem_regional_twelve_hour(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->time) : NULL;

    if (preset == NULL) {
        return -1;
    }
    return strstr(preset->time_format, "%I") != NULL;
}

uint32_t gem_regional_atari_akp(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        gem_regional_preset(gem_regional_keyboard_layout(settings));

    /* High byte: desktop language. The GEM interface is US English. */
    return preset != NULL ? (uint32_t)preset->atari_country : 0u;
}

/* Derives _IDT from a system date pattern such as "%d.%m.%Y". */
static uint32_t system_idt(void)
{
    locale_t locale = system_locale(LC_TIME_MASK, "LC_TIME");
    const char *date;
    const char *time_pattern;
    uint32_t idt = (uint32_t)'/';

    if (locale == (locale_t)0) {
        return idt;
    }
    date = nl_langinfo_l(D_FMT, locale);
    time_pattern = nl_langinfo_l(T_FMT, locale);
    if (date != NULL) {
        const char *day = strstr(date, "%d");
        const char *month = strstr(date, "%m");
        const char *year = strpbrk(date, "yY");
        const char *separator = strpbrk(date, "./-");

        if (separator != NULL) {
            idt = (uint32_t)(unsigned char)*separator;
        }
        if (year != NULL && month != NULL && year < month) {
            idt |= 0x0200u;
        } else if (day != NULL && month != NULL && day < month) {
            idt |= 0x0100u;
        }
    }
    if (time_pattern != NULL && strstr(time_pattern, "%I") == NULL &&
        strstr(time_pattern, "%r") == NULL) {
        idt |= 0x1000u;
    }
    freelocale(locale);
    return idt;
}

uint32_t gem_regional_atari_idt(const gem_regional_t *settings)
{
    const gem_regional_preset_t *preset =
        settings != NULL ? gem_regional_preset(settings->time) : NULL;

    return preset != NULL ? preset->atari_idt : system_idt();
}

/* Formats 1234.56 with the given separators into out. */
static void format_sample_number(char decimal, char thousands, char *out,
                                 size_t out_size)
{
    (void)snprintf(out, out_size, "1%c234%c56", thousands, decimal);
}

void gem_regional_preview(const gem_regional_t *settings, char *out,
                          size_t out_size)
{
    struct tm sample;
    char date[48];
    char clock[32];
    char number[32];
    char money[48];
    const gem_regional_preset_t *currency =
        settings != NULL ? gem_regional_preset(settings->currency) : NULL;

    if (out == NULL || out_size == 0u) {
        return;
    }
    memset(&sample, 0, sizeof(sample));
    sample.tm_year = 126;
    sample.tm_mon = 11;
    sample.tm_mday = 31;
    sample.tm_hour = 21;
    sample.tm_min = 30;
    sample.tm_isdst = -1;
    (void)gem_regional_format_date(settings, &sample, date, sizeof(date));
    (void)gem_regional_format_time(settings, &sample, clock, sizeof(clock));
    format_sample_number(gem_regional_decimal_point(settings),
                         gem_regional_thousands_separator(settings), number,
                         sizeof(number));
    if (currency != NULL) {
        char amount[32];

        format_sample_number(currency->decimal_point,
                             currency->thousands_separator, amount,
                             sizeof(amount));
        if (currency->currency_after) {
            (void)snprintf(money, sizeof(money), "%s %s", amount,
                           currency->currency);
        } else {
            (void)snprintf(money, sizeof(money), "%s%s", currency->currency,
                           amount);
        }
    } else {
        format_sample_number('.', ',', money, sizeof(money));
    }
    (void)snprintf(out, out_size, "%s %s  |  %s  |  %s", date, clock, number,
                   money);
}

/* Moves an inherited LC_ALL into the individual categories so that one of
 * them can be overridden. Returns 0 if the environment could not change. */
static int expand_lc_all(void)
{
    const char *all = getenv("LC_ALL");
    char saved[128];
    size_t index;

    if (all == NULL || all[0] == '\0') {
        return 1;
    }
    if (strlen(all) >= sizeof(saved)) {
        return 0;
    }
    memcpy(saved, all, strlen(all) + 1u);
    for (index = 0u;
         index < sizeof(g_lc_categories) / sizeof(g_lc_categories[0]);
         ++index) {
        if (setenv(g_lc_categories[index], saved, 1) != 0) {
            return 0;
        }
    }
    return unsetenv("LC_ALL") == 0;
}

int gem_regional_apply_environment(const gem_regional_t *settings)
{
    static const struct {
        int mask;
        const char *variable;
        size_t field;
    } categories[] = {{LC_TIME_MASK, "LC_TIME", 1u},
                      {LC_NUMERIC_MASK, "LC_NUMERIC", 2u},
                      {LC_MONETARY_MASK, "LC_MONETARY", 3u}};
    int applied = 0;
    size_t index;

    if (settings == NULL) {
        return 0;
    }
    if (settings->timezone[0] != '\0' &&
        strcmp(settings->timezone, GEM_REGIONAL_SYSTEM) != 0 &&
        gem_regional_timezone_valid(settings->timezone) &&
        setenv("TZ", settings->timezone, 1) == 0) {
        tzset();
        ++applied;
    }
    for (index = 0u; index < sizeof(categories) / sizeof(categories[0]);
         ++index) {
        const gem_regional_preset_t *preset =
            gem_regional_preset(gem_regional_field((gem_regional_t *)settings,
                                                   categories[index].field));
        locale_t probe;

        if (preset == NULL) {
            continue;
        }
        probe = newlocale(categories[index].mask, preset->locale, (locale_t)0);
        if (probe == (locale_t)0) {
            continue; /* Not installed: GEM programs still use the preset. */
        }
        freelocale(probe);
        if (expand_lc_all() &&
            setenv(categories[index].variable, preset->locale, 1) == 0) {
            ++applied;
        }
    }
    return applied;
}
