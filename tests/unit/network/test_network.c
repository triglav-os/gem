/*
 * Tests the Network settings backend: nmcli output parsing, value
 * validation, and the commands run against a recording stand-in for nmcli,
 * including that a Wi-Fi password travels only through descriptor 3 and
 * that unrelated descriptors are not inherited.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "nm.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char g_dir[256];
static char g_log[300];

static void test_terse(void)
{
    char line[] = "Caf\\:e:wifi\\\\x:connected:\n";
    char *field[4];

    assert(nm_split_terse(line, field, 4) == 4);
    assert(strcmp(field[0], "Caf:e") == 0);
    assert(strcmp(field[1], "wifi\\x") == 0);
    assert(strcmp(field[2], "connected") == 0);
    assert(strcmp(field[3], "") == 0);
}

static void test_parse(void)
{
    char devices_text[] = "lo:loopback:connected (externally):lo\n"
                          "wlan0:wifi:disconnected:--\n"
                          "eth0:ethernet:connected:Wired connection 1\n"
                          "p2p-dev-wlan0:wifi-p2p:disconnected:\n";
    char networks_text[] = ":Cafe:40:\n"
                           ":Home:55:WPA2\n"
                           "*:Home:80:WPA2\n"
                           ":Office:90:WPA2 802.1X\n"
                           ":Modern:60:WPA3\n"
                           ":Mixed:30:WPA2 WPA3\n"
                           ":--:70:WPA2\n";
    char ipv4_text[] = "manual\n192.168.1.10/24, 10.0.0.2/8\n192.168.1.1\n"
                       "1.1.1.1, 8.8.8.8\n";
    nm_device_t devices[4];
    nm_network_t networks[8];
    nm_ipv4_t ipv4;

    assert(nm_parse_devices(devices_text, devices, 4) == 2);
    assert(strcmp(devices[0].name, "wlan0") == 0 && devices[0].kind == NM_WIFI);
    assert(devices[0].connection[0] == '\0');
    assert(strcmp(devices[1].name, "eth0") == 0 && devices[1].kind == NM_WIRED);
    assert(strcmp(devices[1].connection, "Wired connection 1") == 0);

    assert(nm_parse_networks(networks_text, networks, 8) == 5);
    /* The network in use comes first, then by signal; duplicates merge. */
    assert(strcmp(networks[0].ssid, "Home") == 0 && networks[0].in_use);
    assert(networks[0].signal == 80);
    assert(networks[0].security == NM_SECURITY_PSK);
    assert(strcmp(networks[1].ssid, "Office") == 0);
    assert(networks[1].security == NM_SECURITY_UNSUPPORTED);
    assert(strcmp(networks[2].ssid, "Modern") == 0);
    assert(networks[2].security == NM_SECURITY_SAE);
    assert(strcmp(networks[3].ssid, "Cafe") == 0);
    assert(networks[3].security == NM_SECURITY_OPEN);
    assert(networks[4].security == NM_SECURITY_PSK);

    assert(nm_parse_ipv4(ipv4_text, &ipv4) == 1);
    assert(ipv4.manual);
    assert(strcmp(ipv4.address, "192.168.1.10/24") == 0);
    assert(strcmp(ipv4.gateway, "192.168.1.1") == 0);
    assert(strcmp(ipv4.dns, "1.1.1.1,8.8.8.8") == 0);
}

static void test_validation(void)
{
    char dns[96];
    char long_hex[65];

    assert(nm_valid_ssid("Home") && nm_valid_ssid("Kavarna Čaj"));
    assert(!nm_valid_ssid("") && !nm_valid_ssid("-rescan"));
    assert(!nm_valid_ssid("bad\nname"));
    assert(!nm_valid_ssid("123456789012345678901234567890123"));
    assert(!nm_valid_psk("short77") && nm_valid_psk("eight888"));
    assert(!nm_valid_psk("tab\tinside"));
    memset(long_hex, 'a', 64);
    long_hex[64] = '\0';
    assert(nm_valid_psk(long_hex));
    long_hex[10] = 'z';
    assert(!nm_valid_psk(long_hex));
    assert(nm_valid_ipv4("192.168.1.1") && !nm_valid_ipv4("192.168.1"));
    assert(!nm_valid_ipv4("256.1.1.1") && !nm_valid_ipv4("1.2.3.4 "));
    assert(nm_valid_cidr("10.0.0.2/8") && !nm_valid_cidr("10.0.0.2"));
    assert(!nm_valid_cidr("10.0.0.2/0") && !nm_valid_cidr("10.0.0.2/33"));
    assert(nm_normalize_dns("1.1.1.1  8.8.8.8", dns, sizeof(dns)));
    assert(strcmp(dns, "1.1.1.1,8.8.8.8") == 0);
    assert(nm_normalize_dns("", dns, sizeof(dns)) && dns[0] == '\0');
    assert(
        !nm_normalize_dns("1.1.1.1,2.2.2.2,3.3.3.3,4.4.4.4", dns, sizeof(dns)));
    assert(!nm_normalize_dns("dns.example", dns, sizeof(dns)));
}

static void write_file(const char *path, const char *text, mode_t mode)
{
    FILE *file = fopen(path, "w");

    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
    assert(chmod(path, mode) == 0);
}

static char *read_file(const char *suffix)
{
    static char text[4096];
    char path[400];
    FILE *file;
    size_t got;

    snprintf(path, sizeof(path), "%s%s", g_log, suffix);
    file = fopen(path, "r");
    if (file == NULL)
        return NULL;
    got = fread(text, 1u, sizeof(text) - 1u, file);
    text[got] = '\0';
    fclose(file);
    return text;
}

static void remove_log(const char *suffix)
{
    char path[400];

    snprintf(path, sizeof(path), "%s%s", g_log, suffix);
    (void)unlink(path);
}

/* A stand-in nmcli: records arguments, descriptor 3 and leaked fds. */
static const char g_fake[] =
    "#!/bin/sh\n"
    "printf '%s\\n' \"$*\" >> \"$NM_TEST_LOG.args\"\n"
    "[ -e /proc/$$/fd/$NM_TEST_LEAK_FD ] && echo leaked >> "
    "\"$NM_TEST_LOG.leak\"\n"
    "for a in \"$@\"; do [ \"$a\" = /dev/fd/3 ] && cat /dev/fd/3 > "
    "\"$NM_TEST_LOG.secret\"; done\n"
    "case \"$*\" in\n"
    "--version) echo 'nmcli tool, version 1.46'; exit 0;;\n"
    "'-t -f DEVICE,TYPE,STATE,CONNECTION device status')\n"
    "  printf 'wlan0:wifi:disconnected:--\\n'\n"
    "  printf 'eth0:ethernet:connected:Wired connection 1\\n'; exit 0;;\n"
    "*'device wifi list'*) printf '*:Home:80:WPA2\\n:Cafe\\\\:Free:40:\\n';"
    " exit 0;;\n"
    "'-t -f NAME,TYPE connection show')\n"
    "  printf 'Wired connection 1:802-3-ethernet\\n'; exit 0;;\n"
    "*'connection add'*|*'connection delete'*|*'connection modify'*) exit 0;;\n"
    "*'connection up'*)\n"
    "  grep -q 'psk:correct horse' \"$NM_TEST_LOG.secret\" 2>/dev/null &&"
    " exit 0\n"
    "  case \"$*\" in *'id Wired'*) exit 0;; esac\n"
    "  echo 'Error: Secrets were required, but not provided.' >&2; exit 4;;\n"
    "*'device wifi connect Cafe:Free'*) exit 0;;\n"
    "*) echo \"Error: unexpected $*\" >&2; exit 2;;\n"
    "esac\n";

static void test_commands(void)
{
    nm_device_t devices[4];
    nm_network_t networks[4];
    nm_network_t home;
    nm_ipv4_t ipv4;
    char path[512];
    char error[NM_ERROR_MAX];
    char leak[16];
    const char *old_path = getenv("PATH");
    char *text;
    int leak_fd;

    snprintf(g_dir, sizeof(g_dir), "%s/gem-network-XXXXXX",
             getenv("TMPDIR") != NULL ? getenv("TMPDIR") : "/tmp");
    assert(mkdtemp(g_dir) != NULL);
    snprintf(path, sizeof(path), "%s/nmcli", g_dir);
    write_file(path, g_fake, 0700);
    snprintf(g_log, sizeof(g_log), "%s/log", g_dir);
    snprintf(path, sizeof(path), "%s:%s", g_dir,
             old_path != NULL ? old_path : "/usr/bin:/bin");
    assert(setenv("PATH", path, 1) == 0);
    assert(setenv("NM_TEST_LOG", g_log, 1) == 0);
    /* An unrelated open descriptor, like the gemd connection. */
    leak_fd = open("/dev/null", O_RDONLY);
    assert(leak_fd > 3);
    snprintf(leak, sizeof(leak), "%d", leak_fd);
    assert(setenv("NM_TEST_LEAK_FD", leak, 1) == 0);

    assert(nm_available());
    assert(nm_devices(devices, 4, error, sizeof(error)) == 2);
    assert(nm_scan("wlan0", 1, networks, 4, error, sizeof(error)) == 2);
    assert(strcmp(networks[1].ssid, "Cafe:Free") == 0);
    assert(nm_connect_wifi("wlan0", &networks[1], "", error, sizeof(error)));

    home = networks[0];
    assert(nm_connect_wifi("wlan0", &home, "correct horse battery", error,
                           sizeof(error)));
    text = read_file(".args");
    assert(text != NULL && strstr(text, "correct horse") == NULL);
    assert(strstr(text, "connection add type wifi con-name Home ifname wlan0 "
                        "ssid Home wifi-sec.key-mgmt wpa-psk") != NULL);
    assert(strstr(text, "passwd-file /dev/fd/3") != NULL);
    text = read_file(".secret");
    assert(text != NULL &&
           strcmp(text,
                  "802-11-wireless-security.psk:correct horse battery\n") == 0);

    /* A failed first connection reports nmcli's error and drops the new
     * profile. */
    remove_log(".secret");
    remove_log(".args");
    assert(!nm_connect_wifi("wlan0", &home, "wrong password", error,
                            sizeof(error)));
    assert(strcmp(error, "Secrets were required, but not provided.") == 0);
    text = read_file(".args");
    assert(text != NULL && strstr(text, "connection delete id Home") != NULL);
    assert(!nm_connect_wifi("wlan0", &home, "short", error, sizeof(error)));

    memset(&ipv4, 0, sizeof(ipv4));
    ipv4.manual = 1;
    snprintf(ipv4.address, sizeof(ipv4.address), "192.168.1.10");
    assert(!nm_apply_wired(&devices[1], &ipv4, error, sizeof(error)));
    snprintf(ipv4.address, sizeof(ipv4.address), "192.168.1.10/24");
    snprintf(ipv4.gateway, sizeof(ipv4.gateway), "192.168.1.1");
    snprintf(ipv4.dns, sizeof(ipv4.dns), "1.1.1.1");
    remove_log(".args");
    assert(nm_apply_wired(&devices[1], &ipv4, error, sizeof(error)));
    text = read_file(".args");
    assert(text != NULL &&
           strstr(text, "connection modify id Wired connection 1 ipv4.method "
                        "manual ipv4.addresses 192.168.1.10/24 ipv4.gateway "
                        "192.168.1.1 ipv4.dns 1.1.1.1") != NULL);
    assert(read_file(".leak") == NULL);

    /* Without nmcli the backend says so instead of failing silently. */
    assert(setenv("PATH", "/nonexistent", 1) == 0);
    assert(!nm_available());
    assert(nm_devices(devices, 4, error, sizeof(error)) == -1);
    assert(strcmp(error, "NetworkManager (nmcli) is not installed.") == 0);
    assert(setenv("PATH", old_path != NULL ? old_path : "/usr/bin:/bin", 1) ==
           0);

    close(leak_fd);
    remove_log(".args");
    remove_log(".secret");
    remove_log(".leak");
    snprintf(path, sizeof(path), "%s/nmcli", g_dir);
    (void)unlink(path);
    (void)rmdir(g_dir);
}

int main(void)
{
    test_terse();
    test_parse();
    test_validation();
    test_commands();
    puts("network backend parses nmcli, validates values and keeps "
         "passwords off command lines");
    return 0;
}
