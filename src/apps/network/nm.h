/*
 * Declares the Network settings backend, which drives NetworkManager
 * through its nmcli command: wired and Wi-Fi devices, Wi-Fi scanning and
 * joining, and IPv4 settings of wired connections. Parsing and validation
 * are separate from running nmcli so they can be tested without it.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_APP_NETWORK_NM_H
#define GEM_APP_NETWORK_NM_H

#include <stddef.h>

enum {
    NM_DEVICE_MAX = 16,
    NM_NETWORK_MAX = 64,
    NM_NAME_MAX = 96,
    NM_SSID_MAX = 33, /* 32 bytes and a terminator. */
    NM_PASSWORD_MAX = 65,
    NM_ERROR_MAX = 160
};

typedef enum nm_device_kind { NM_WIRED = 0, NM_WIFI = 1 } nm_device_kind_t;

typedef struct nm_device {
    char name[32];
    nm_device_kind_t kind;
    char state[32];
    /* Active connection profile, or "" when none. */
    char connection[NM_NAME_MAX];
} nm_device_t;

typedef enum nm_security {
    NM_SECURITY_OPEN = 0,
    NM_SECURITY_PSK,        /* WPA or WPA2 personal (also WPA2/WPA3). */
    NM_SECURITY_SAE,        /* WPA3 personal only. */
    NM_SECURITY_UNSUPPORTED /* WEP or enterprise (802.1X). */
} nm_security_t;

typedef struct nm_network {
    char ssid[NM_SSID_MAX];
    int signal;
    nm_security_t security;
    int in_use;
} nm_network_t;

typedef struct nm_ipv4 {
    int manual;
    char address[48]; /* CIDR, manual only. */
    char gateway[24];
    char dns[96]; /* Comma-separated IPv4 addresses. */
} nm_ipv4_t;

/*
 * Splits one line of nmcli terse output into fields in place, removing the
 * backslash escapes of ':' and '\'. Returns the number of fields, at most
 * max.
 */
int nm_split_terse(char *line, char **fields, int max);

/* Parses "nmcli -t -f DEVICE,TYPE,STATE,CONNECTION device status"; keeps
 * wired and Wi-Fi devices. Returns the number stored, at most max. */
int nm_parse_devices(char *text, nm_device_t *devices, int max);

/* Parses "nmcli -t -f IN-USE,SSID,SIGNAL,SECURITY device wifi list". One
 * entry per SSID (its strongest signal), the active one first, then by
 * signal. Hidden networks are skipped. Returns the number stored. */
int nm_parse_networks(char *text, nm_network_t *networks, int max);

/* Parses "nmcli -g ipv4.method,ipv4.addresses,ipv4.gateway,ipv4.dns
 * connection show". Returns 1 on success. */
int nm_parse_ipv4(char *text, nm_ipv4_t *ipv4);

/* Returns 1 for an SSID nmcli can be given: 1-32 bytes, no control
 * characters, not starting with '-'. */
int nm_valid_ssid(const char *ssid);
/* Returns 1 for a WPA passphrase (8-63 printable ASCII) or 64 hex digits. */
int nm_valid_psk(const char *password);
/* Returns 1 for a dotted IPv4 address. */
int nm_valid_ipv4(const char *text);
/* Returns 1 for an IPv4 address with a /1-/32 prefix. */
int nm_valid_cidr(const char *text);
/*
 * Normalizes up to three IPv4 DNS servers separated by spaces or commas to
 * a comma-separated list in out. Returns 1 when valid (empty is valid).
 */
int nm_normalize_dns(const char *text, char *out, size_t size);

/* Returns 1 when the nmcli command can be run. */
int nm_available(void);

/* Lists wired and Wi-Fi devices. Returns the count, or -1 with error set. */
int nm_devices(nm_device_t *devices, int max, char *error, size_t size);

/* Lists Wi-Fi networks seen by device; rescan asks for a fresh scan.
 * Returns the count, or -1 with error set. */
int nm_scan(const char *device, int rescan, nm_network_t *networks, int max,
            char *error, size_t size);

/* Returns 1 when the Wi-Fi radio is on, 0 when off, -1 on error. */
int nm_wifi_radio(void);
/* Turns the Wi-Fi radio on or off. Returns 1 on success. */
int nm_set_wifi_radio(int on, char *error, size_t size);

/*
 * Joins network on device. A secured network uses a saved profile named
 * after the SSID, created when missing; password (may be empty for a saved
 * network) reaches nmcli through a pipe, never its command line.
 * Returns 1 on success, 0 with error set.
 */
int nm_connect_wifi(const char *device, const nm_network_t *network,
                    const char *password, char *error, size_t size);

/* Disconnects device. Returns 1 on success, 0 with error set. */
int nm_disconnect(const char *device, char *error, size_t size);

/* Reads the IPv4 settings of a connection profile. Returns 1 on success. */
int nm_get_ipv4(const char *connection, nm_ipv4_t *ipv4, char *error,
                size_t size);

/*
 * Applies ipv4 to wired device: to its connection profile (created by
 * connecting the device when it has none), which is then activated.
 * Returns 1 on success, 0 with error set.
 */
int nm_apply_wired(const nm_device_t *device, const nm_ipv4_t *ipv4,
                   char *error, size_t size);

#endif
