/*
 * Parses nmcli terse output into Network settings records and validates
 * values before they are handed to nmcli. Nothing here runs nmcli.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "nm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int nm_split_terse(char *line, char **fields, int max)
{
    char *read = line;
    char *write = line;
    int count = 0;

    if (line == NULL || fields == NULL || max <= 0)
        return 0;
    fields[count++] = write;
    while (*read != '\0' && *read != '\n' && *read != '\r') {
        if (*read == '\\' && read[1] != '\0') {
            *write++ = read[1];
            read += 2;
        } else if (*read == ':') {
            *write++ = '\0';
            ++read;
            if (count == max)
                return count;
            fields[count++] = write;
        } else {
            *write++ = *read++;
        }
    }
    *write = '\0';
    return count;
}

/* Returns the next line of text and advances *cursor past it, or NULL. */
static char *next_line(char **cursor)
{
    char *line = *cursor;
    char *end;

    if (line == NULL || *line == '\0')
        return NULL;
    end = strchr(line, '\n');
    if (end != NULL) {
        *end = '\0';
        *cursor = end + 1;
    } else {
        *cursor = line + strlen(line);
    }
    return line;
}

static void copy(char *out, size_t size, const char *text)
{
    /* nmcli prints "--" for an empty value in some versions. */
    if (text == NULL || strcmp(text, "--") == 0)
        text = "";
    snprintf(out, size, "%s", text);
}

int nm_parse_devices(char *text, nm_device_t *devices, int max)
{
    char *cursor = text;
    char *line;
    int count = 0;

    while (count < max && (line = next_line(&cursor)) != NULL) {
        char *field[4];
        nm_device_t *device = &devices[count];

        if (nm_split_terse(line, field, 4) != 4)
            continue;
        if (strcmp(field[1], "ethernet") == 0)
            device->kind = NM_WIRED;
        else if (strcmp(field[1], "wifi") == 0)
            device->kind = NM_WIFI;
        else
            continue;
        if (field[0][0] == '\0' || strlen(field[0]) >= sizeof(device->name))
            continue;
        copy(device->name, sizeof(device->name), field[0]);
        copy(device->state, sizeof(device->state), field[2]);
        copy(device->connection, sizeof(device->connection), field[3]);
        ++count;
    }
    return count;
}

static nm_security_t security_of(const char *text)
{
    if (text[0] == '\0' || strcmp(text, "--") == 0 || strcmp(text, "OWE") == 0)
        return NM_SECURITY_OPEN;
    if (strstr(text, "802.1X") != NULL || strstr(text, "WEP") != NULL)
        return NM_SECURITY_UNSUPPORTED;
    if (strstr(text, "WPA1") != NULL || strstr(text, "WPA2") != NULL)
        return NM_SECURITY_PSK;
    if (strstr(text, "WPA3") != NULL)
        return NM_SECURITY_SAE;
    return NM_SECURITY_UNSUPPORTED;
}

/* True when a belongs before b: the network in use, then stronger. */
static int network_before(const nm_network_t *a, const nm_network_t *b)
{
    if (a->in_use != b->in_use)
        return a->in_use > b->in_use;
    return a->signal > b->signal;
}

int nm_parse_networks(char *text, nm_network_t *networks, int max)
{
    char *cursor = text;
    char *line;
    int count = 0;
    int index;

    while ((line = next_line(&cursor)) != NULL) {
        char *field[4];
        nm_network_t entry;
        int existing = -1;

        if (nm_split_terse(line, field, 4) != 4 || field[1][0] == '\0' ||
            strcmp(field[1], "--") == 0 || strlen(field[1]) >= NM_SSID_MAX)
            continue;
        memset(&entry, 0, sizeof(entry));
        copy(entry.ssid, sizeof(entry.ssid), field[1]);
        entry.signal = atoi(field[2]);
        entry.security = security_of(field[3]);
        entry.in_use = field[0][0] == '*';
        for (index = 0; index < count; ++index) {
            if (strcmp(networks[index].ssid, entry.ssid) == 0)
                existing = index;
        }
        if (existing >= 0) {
            /* Several access points share an SSID; keep the strongest. */
            if (entry.signal > networks[existing].signal)
                networks[existing].signal = entry.signal;
            networks[existing].in_use |= entry.in_use;
            continue;
        }
        if (count < max)
            networks[count++] = entry;
    }
    for (index = 1; index < count; ++index) {
        nm_network_t entry = networks[index];
        int at = index;

        while (at > 0 && network_before(&entry, &networks[at - 1])) {
            networks[at] = networks[at - 1];
            --at;
        }
        networks[at] = entry;
    }
    return count;
}

int nm_parse_ipv4(char *text, nm_ipv4_t *ipv4)
{
    char *cursor = text;
    char *values[4] = {"", "", "", ""};
    char *line;
    char *comma;
    int count = 0;

    if (ipv4 == NULL)
        return 0;
    memset(ipv4, 0, sizeof(*ipv4));
    while (count < 4 && (line = next_line(&cursor)) != NULL) {
        char *field[1];

        (void)nm_split_terse(line, field, 1);
        values[count++] = field[0];
    }
    if (count < 4)
        return 0;
    ipv4->manual = strcmp(values[0], "manual") == 0;
    /* Only the first address is edited; keep it alone. */
    comma = strchr(values[1], ',');
    if (comma != NULL)
        *comma = '\0';
    copy(ipv4->address, sizeof(ipv4->address), values[1]);
    copy(ipv4->gateway, sizeof(ipv4->gateway), values[2]);
    if (!nm_normalize_dns(values[3], ipv4->dns, sizeof(ipv4->dns)))
        ipv4->dns[0] = '\0';
    return 1;
}

int nm_valid_ssid(const char *ssid)
{
    size_t length = ssid != NULL ? strlen(ssid) : 0u;
    size_t index;

    if (length == 0u || length >= NM_SSID_MAX || ssid[0] == '-')
        return 0;
    for (index = 0u; index < length; ++index) {
        unsigned char ch = (unsigned char)ssid[index];

        if (ch < 0x20u || ch == 0x7fu)
            return 0;
    }
    return 1;
}

int nm_valid_psk(const char *password)
{
    size_t length = password != NULL ? strlen(password) : 0u;
    size_t index;
    int hex = length == 64u;

    if (length < 8u || length > 64u)
        return 0;
    for (index = 0u; index < length; ++index) {
        unsigned char ch = (unsigned char)password[index];

        if (ch < 0x20u || ch > 0x7eu)
            return 0;
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F')))
            hex = 0;
    }
    return length < 64u || hex;
}

/* Parses a decimal number of at most three digits up to limit. */
static const char *parse_number(const char *text, unsigned limit,
                                unsigned *value)
{
    unsigned number = 0u;
    int digits = 0;

    while (*text >= '0' && *text <= '9' && digits < 3) {
        number = number * 10u + (unsigned)(*text - '0');
        ++text;
        ++digits;
    }
    if (digits == 0 || (*text >= '0' && *text <= '9') || number > limit)
        return NULL;
    *value = number;
    return text;
}

/* Parses a dotted IPv4 address; returns the end, or NULL. */
static const char *parse_ipv4(const char *text)
{
    unsigned octet;
    int part;

    for (part = 0; part < 4 && text != NULL; ++part) {
        text = parse_number(text, 255u, &octet);
        if (text != NULL && part < 3)
            text = *text == '.' ? text + 1 : NULL;
    }
    return text;
}

int nm_valid_ipv4(const char *text)
{
    const char *end = text != NULL ? parse_ipv4(text) : NULL;

    return end != NULL && *end == '\0';
}

int nm_valid_cidr(const char *text)
{
    const char *end = text != NULL ? parse_ipv4(text) : NULL;
    unsigned prefix;

    if (end == NULL || *end != '/')
        return 0;
    end = parse_number(end + 1, 32u, &prefix);
    return end != NULL && *end == '\0' && prefix > 0u;
}

int nm_normalize_dns(const char *text, char *out, size_t size)
{
    char work[96];
    char *token;
    char *save = NULL;
    size_t used = 0u;
    int servers = 0;

    if (text == NULL || out == NULL || size == 0u ||
        strlen(text) >= sizeof(work))
        return 0;
    snprintf(work, sizeof(work), "%s", text);
    out[0] = '\0';
    for (token = strtok_r(work, " ,", &save); token != NULL;
         token = strtok_r(NULL, " ,", &save)) {
        int written;

        if (!nm_valid_ipv4(token) || ++servers > 3)
            return 0;
        written = snprintf(out + used, size - used, "%s%s",
                           used > 0u ? "," : "", token);
        if (written < 0 || (size_t)written >= size - used)
            return 0;
        used += (size_t)written;
    }
    return 1;
}
