/*
 * Declares GEM regional settings: keyboard layout, date/time, number and
 * currency conventions and time zone, stored in the gemconf component file
 * regional.cfg ([regional] section). Each category is a built-in preset
 * identifier (us, gb, de, fr, it, es, si) or "system".
 *
 * Presets carry their own formats so GEM programs format consistently even
 * where the C library's locale data is not installed. gemd also exports the
 * matching LC_TIME, LC_NUMERIC, LC_MONETARY and TZ values to the programs
 * it starts, when the corresponding locale or zone is installed.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_REGIONAL_H
#define GEM_REGIONAL_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* gemconf component and section holding the settings. */
#define GEM_REGIONAL_COMPONENT "regional"
#define GEM_REGIONAL_SECTION "regional"
/* Value meaning "inherit the system setting". */
#define GEM_REGIONAL_SYSTEM "system"

enum { GEM_REGIONAL_ID_MAX = 16, GEM_REGIONAL_ZONE_MAX = 128 };

typedef struct gem_regional_preset {
    const char *id;           /* Preset and keyboard layout identifier. */
    const char *name;         /* English display name. */
    const char *locale;       /* Matching C library locale. */
    const char *date_format;  /* strftime pattern for a numeric date. */
    const char *time_format;  /* strftime pattern for hours and minutes. */
    char decimal_point;       /* Decimal separator. */
    char thousands_separator; /* Digit grouping separator. */
    const char *currency;     /* UTF-8 currency symbol. */
    int currency_after;       /* Non-zero when the symbol follows. */
    uint8_t atari_country;    /* TOS _AKP country/keyboard code. */
    uint16_t atari_idt;       /* TOS _IDT date/time format word. */
} gem_regional_preset_t;

typedef struct gem_regional {
    char keyboard[GEM_REGIONAL_ID_MAX];
    char time[GEM_REGIONAL_ID_MAX];
    char numeric[GEM_REGIONAL_ID_MAX];
    char currency[GEM_REGIONAL_ID_MAX];
    char timezone[GEM_REGIONAL_ZONE_MAX];
} gem_regional_t;

/* Returns the number of built-in presets. */
size_t gem_regional_preset_count(void);

/* Returns a preset by index, or NULL past the end. */
const gem_regional_preset_t *gem_regional_preset_at(size_t index);

/* Returns a preset by identifier, or NULL for "system" and unknown ids. */
const gem_regional_preset_t *gem_regional_preset(const char *id);

/* Sets every category to "system". */
void gem_regional_defaults(gem_regional_t *settings);

/*
 * Loads regional.cfg through gemconf (system files, then the user file).
 * Missing files leave the defaults. Unknown presets and invalid time zones
 * are ignored and keep "system". Returns 1 on success, 0 on a read error
 * (settings then hold the defaults).
 */
int gem_regional_load(gem_regional_t *settings);

/*
 * Validates and atomically saves settings to the user regional.cfg.
 * Returns 1 on success and 0 for invalid settings or a write error.
 */
int gem_regional_save(const gem_regional_t *settings);

/*
 * Resolves the writable user regional.cfg path without creating it.
 * Returns nonzero when the path fits in size bytes.
 */
int gem_regional_user_path(char *path, size_t size);

/*
 * Returns 1 for "system", "" or the name of an installed IANA time zone
 * (a TZif file under $TZDIR or /usr/share/zoneinfo). Absolute paths,
 * ".." components and POSIX TZ rule strings are rejected.
 */
int gem_regional_timezone_valid(const char *zone);

/*
 * Reads the first layout of an XKBLAYOUT= line from a keyboard settings
 * file such as /etc/default/keyboard into out. Returns out on success or
 * NULL when the file has no usable entry.
 */
const char *gem_regional_read_xkb_layout(const char *path, char *out,
                                         size_t out_size);

/*
 * Returns the keyboard layout to use: the selected preset, or for "system"
 * the first built-in layout named by /etc/default/keyboard or
 * /etc/vconsole.conf, falling back to "us".
 */
const char *gem_regional_keyboard_layout(const gem_regional_t *settings);

/*
 * Formats a date or a time of day with the selected convention. "system"
 * uses the C library locale when one is configured and installed, else
 * ISO 8601 dates and 24-hour times. Returns the length written (0 on
 * failure, with out emptied).
 */
size_t gem_regional_format_date(const gem_regional_t *settings,
                                const struct tm *value, char *out,
                                size_t out_size);
/* Formats a time of day the same way; see gem_regional_format_date. */
size_t gem_regional_format_time(const gem_regional_t *settings,
                                const struct tm *value, char *out,
                                size_t out_size);

/* Returns the decimal separator for the numeric setting. */
char gem_regional_decimal_point(const gem_regional_t *settings);

/* Returns the digit grouping separator for the numeric setting. */
char gem_regional_thousands_separator(const gem_regional_t *settings);

/*
 * Returns 1 when the date convention puts the month first, 0 when the day
 * comes first, and -1 for "system" (no explicit choice).
 */
int gem_regional_month_first(const gem_regional_t *settings);

/* Returns 1 for a 12-hour clock, 0 for 24-hour and -1 for "system". */
int gem_regional_twelve_hour(const gem_regional_t *settings);

/* TOS _AKP cookie value (keyboard country, desktop language). */
uint32_t gem_regional_atari_akp(const gem_regional_t *settings);
/* TOS _IDT cookie value (clock and date order and separator). */
uint32_t gem_regional_atari_idt(const gem_regional_t *settings);

/*
 * Writes a one-line UTF-8 preview of the date/time, number and currency
 * conventions into out.
 */
void gem_regional_preview(const gem_regional_t *settings, char *out,
                          size_t out_size);

/*
 * Exports the settings to this process environment for programs started
 * afterwards: TZ for a selected zone and LC_TIME, LC_NUMERIC and
 * LC_MONETARY for presets whose locale is installed. An inherited LC_ALL
 * is first expanded into the individual categories. Returns the number of
 * variables set.
 */
int gem_regional_apply_environment(const gem_regional_t *settings);

#endif
