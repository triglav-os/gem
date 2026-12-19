/*
 * Runs NetworkManager's nmcli for the Network settings program. nmcli is
 * executed directly (no shell) with each value as its own argument, in the
 * C locale so its output can be parsed, with descriptors other than the
 * output pipe closed. A Wi-Fi password is written to a pipe that nmcli
 * reads as /dev/fd/3 (passwd-file), so it never appears on a command line.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _POSIX_C_SOURCE 200809L

#include "nm.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum {
    nm_exit_missing = 127,
    nm_quick_ms = 15000,
    /* Joining a network waits for DHCP; --wait bounds nmcli itself. */
    nm_connect_ms = 60000,
    nm_output_max = 32768,
    /* GEM programs open few files; close every descriptor below this. */
    nm_fd_limit = 4096
};

static long now_ms(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long)now.tv_sec * 1000L + now.tv_nsec / 1000000L;
}

static void wipe(char *buffer, size_t size)
{
    volatile char *cursor = buffer;

    while (size-- > 0u)
        *cursor++ = '\0';
}

/* Child side of nm_run: never returns. */
static void run_child(const char *const argv[], int output, int secret)
{
    int null = open("/dev/null", O_RDONLY);
    int fd;

    if (null >= 0)
        (void)dup2(null, STDIN_FILENO);
    (void)dup2(output, STDOUT_FILENO);
    (void)dup2(output, STDERR_FILENO);
    if (secret >= 0)
        (void)dup2(secret, 3);
    /* Do not hand the GEM server connection or other files to nmcli. */
    for (fd = secret >= 0 ? 4 : 3; fd < nm_fd_limit; ++fd)
        (void)close(fd);
    (void)setenv("LC_ALL", "C", 1);
    execvp("nmcli", (char *const *)argv);
    _exit(nm_exit_missing);
}

/*
 * Runs nmcli with argv (argv[0] is "nmcli"). secret, when not NULL, is
 * readable as descriptor 3. Collects output (stdout and stderr) into out.
 * Returns nmcli's exit status, or -1 when it could not run or timed out.
 */
static int nm_run(const char *const argv[], const char *secret, char *out,
                  size_t size, int timeout_ms)
{
    int output[2];
    int secret_pipe[2] = {-1, -1};
    size_t used = 0u;
    long deadline = now_ms() + timeout_ms;
    int status = 0;
    pid_t pid;

    if (size == 0u || pipe(output) != 0)
        return -1;
    out[0] = '\0';
    if (secret != NULL) {
        size_t length = strlen(secret);

        /* A short secret fits the pipe buffer, so write it before fork. */
        if (pipe(secret_pipe) != 0 ||
            write(secret_pipe[1], secret, length) != (ssize_t)length) {
            close(output[0]);
            close(output[1]);
            if (secret_pipe[0] >= 0) {
                close(secret_pipe[0]);
                close(secret_pipe[1]);
            }
            return -1;
        }
        close(secret_pipe[1]);
    }
    pid = fork();
    if (pid == 0)
        run_child(argv, output[1], secret_pipe[0]);
    close(output[1]);
    if (secret_pipe[0] >= 0)
        close(secret_pipe[0]);
    if (pid < 0) {
        close(output[0]);
        return -1;
    }
    for (;;) {
        struct pollfd poll_fd = {output[0], POLLIN, 0};
        long left = deadline - now_ms();
        char chunk[1024];
        ssize_t got;
        int ready = left > 0 ? poll(&poll_fd, 1, (int)left) : 0;

        if (ready < 0 && errno == EINTR)
            continue;
        if (ready <= 0) {
            /* Timed out: nmcli must not keep the program waiting. */
            kill(pid, SIGKILL);
            status = -1;
            break;
        }
        got = read(output[0], chunk, sizeof(chunk));
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        if (used + 1u < size) {
            size_t take =
                (size_t)got < size - 1u - used ? (size_t)got : size - 1u - used;

            memcpy(out + used, chunk, take);
            used += take;
            out[used] = '\0';
        }
    }
    close(output[0]);
    {
        int wait_status = 0;

        while (waitpid(pid, &wait_status, 0) < 0 && errno == EINTR)
            ;
        if (status == 0)
            status = WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : -1;
    }
    return status;
}

/* Describes a failed nmcli run in error. */
static void describe(int status, const char *output, char *error, size_t size)
{
    const char *line = strstr(output, "Error: ");
    size_t length;

    if (status == nm_exit_missing) {
        snprintf(error, size, "NetworkManager (nmcli) is not installed.");
        return;
    }
    if (status < 0) {
        snprintf(error, size, "NetworkManager did not answer in time.");
        return;
    }
    line = line != NULL ? line + 7 : output;
    length = strcspn(line, "\n");
    if (length == 0u) {
        snprintf(error, size, "NetworkManager failed (status %d).", status);
        return;
    }
    snprintf(error, size, "%.*s", (int)length, line);
}

/* Runs a command whose output is not needed. Returns 1 on success. */
static int nm_do(const char *const argv[], const char *secret, int timeout_ms,
                 char *error, size_t size)
{
    char output[2048];
    int status = nm_run(argv, secret, output, sizeof(output), timeout_ms);

    if (status == 0)
        return 1;
    describe(status, output, error, size);
    return 0;
}

int nm_available(void)
{
    const char *argv[] = {"nmcli", "--version", NULL};
    char output[256];

    return nm_run(argv, NULL, output, sizeof(output), nm_quick_ms) == 0;
}

int nm_devices(nm_device_t *devices, int max, char *error, size_t size)
{
    const char *argv[] = {
        "nmcli",  "-t",     "-f", "DEVICE,TYPE,STATE,CONNECTION",
        "device", "status", NULL};
    char output[8192];
    int status = nm_run(argv, NULL, output, sizeof(output), nm_quick_ms);

    if (status != 0) {
        describe(status, output, error, size);
        return -1;
    }
    return nm_parse_devices(output, devices, max);
}

int nm_scan(const char *device, int rescan, nm_network_t *networks, int max,
            char *error, size_t size)
{
    const char *argv[] = {
        "nmcli", "-t",   "-f",       "IN-USE,SSID,SIGNAL,SECURITY", "device",
        "wifi",  "list", "--rescan", rescan ? "yes" : "auto",       "ifname",
        device,  NULL};
    static char output[nm_output_max];
    int status = nm_run(argv, NULL, output, sizeof(output), nm_connect_ms);

    if (status != 0 && rescan) {
        /* NetworkManager refuses scans in quick succession; use its list. */
        argv[8] = "auto";
        status = nm_run(argv, NULL, output, sizeof(output), nm_quick_ms);
    }
    if (status != 0) {
        describe(status, output, error, size);
        return -1;
    }
    return nm_parse_networks(output, networks, max);
}

int nm_wifi_radio(void)
{
    const char *argv[] = {"nmcli", "radio", "wifi", NULL};
    char output[64];

    if (nm_run(argv, NULL, output, sizeof(output), nm_quick_ms) != 0)
        return -1;
    return strncmp(output, "enabled", 7) == 0;
}

int nm_set_wifi_radio(int on, char *error, size_t size)
{
    const char *argv[] = {"nmcli", "radio", "wifi", on ? "on" : "off", NULL};

    return nm_do(argv, NULL, nm_quick_ms, error, size);
}

/* Returns 1 when a Wi-Fi profile named ssid exists, 0 when none does, and
 * -1 (error set) on failure or when the name belongs to another type. */
static int wifi_profile(const char *ssid, char *error, size_t size)
{
    const char *argv[] = {"nmcli",      "-t",   "-f", "NAME,TYPE",
                          "connection", "show", NULL};
    static char output[nm_output_max];
    char *cursor = output;
    int status = nm_run(argv, NULL, output, sizeof(output), nm_quick_ms);

    if (status != 0) {
        describe(status, output, error, size);
        return -1;
    }
    while (*cursor != '\0') {
        char *end = strchr(cursor, '\n');
        char *field[2];

        if (end != NULL)
            *end = '\0';
        if (nm_split_terse(cursor, field, 2) == 2 &&
            strcmp(field[0], ssid) == 0) {
            if (strcmp(field[1], "802-11-wireless") == 0)
                return 1;
            snprintf(error, size, "Another connection is named %s.", ssid);
            return -1;
        }
        if (end == NULL)
            break;
        cursor = end + 1;
    }
    return 0;
}

int nm_connect_wifi(const char *device, const nm_network_t *network,
                    const char *password, char *error, size_t size)
{
    const char *ssid = network != NULL ? network->ssid : NULL;
    char secret[sizeof("802-11-wireless-security.psk:\n") + NM_PASSWORD_MAX];
    int saved;
    int ok;

    if (device == NULL || device[0] == '\0' || !nm_valid_ssid(ssid)) {
        snprintf(error, size, "This network name cannot be used.");
        return 0;
    }
    if (network->security == NM_SECURITY_UNSUPPORTED) {
        snprintf(error, size, "WEP and enterprise networks are not supported.");
        return 0;
    }
    if (network->security == NM_SECURITY_OPEN) {
        const char *argv[] = {"nmcli",   "--wait", "45",     "device", "wifi",
                              "connect", ssid,     "ifname", device,   NULL};

        return nm_do(argv, NULL, nm_connect_ms, error, size);
    }
    if (password == NULL)
        password = "";
    if (password[0] != '\0' && !nm_valid_psk(password)) {
        snprintf(error, size, "The password needs 8 to 63 characters.");
        return 0;
    }
    saved = wifi_profile(ssid, error, size);
    if (saved < 0)
        return 0;
    if (!saved) {
        const char *argv[] = {"nmcli",
                              "connection",
                              "add",
                              "type",
                              "wifi",
                              "con-name",
                              ssid,
                              "ifname",
                              device,
                              "ssid",
                              ssid,
                              "wifi-sec.key-mgmt",
                              network->security == NM_SECURITY_SAE ? "sae"
                                                                   : "wpa-psk",
                              NULL};

        if (password[0] == '\0') {
            snprintf(error, size, "Enter the network password.");
            return 0;
        }
        if (!nm_do(argv, NULL, nm_quick_ms, error, size))
            return 0;
    }
    snprintf(secret, sizeof(secret), "802-11-wireless-security.psk:%s\n",
             password);
    {
        const char *up[] = {"nmcli", "--wait",      "45",        "connection",
                            "up",    "id",          ssid,        "ifname",
                            device,  "passwd-file", "/dev/fd/3", NULL};

        if (password[0] == '\0')
            up[9] = NULL; /* A saved profile has its password already. */
        ok = nm_do(up, password[0] != '\0' ? secret : NULL, nm_connect_ms,
                   error, size);
    }
    wipe(secret, sizeof(secret));
    if (!ok && !saved) {
        /* Do not keep a new profile whose first connection failed. */
        const char *argv[] = {"nmcli", "connection", "delete",
                              "id",    ssid,         NULL};
        char ignored[NM_ERROR_MAX];

        (void)nm_do(argv, NULL, nm_quick_ms, ignored, sizeof(ignored));
    }
    return ok;
}

int nm_disconnect(const char *device, char *error, size_t size)
{
    const char *argv[] = {"nmcli", "device", "disconnect", device, NULL};

    if (device == NULL || device[0] == '\0') {
        snprintf(error, size, "No device selected.");
        return 0;
    }
    return nm_do(argv, NULL, nm_quick_ms, error, size);
}

int nm_get_ipv4(const char *connection, nm_ipv4_t *ipv4, char *error,
                size_t size)
{
    const char *argv[] = {"nmcli",
                          "-g",
                          "ipv4.method,ipv4.addresses,ipv4.gateway,ipv4.dns",
                          "connection",
                          "show",
                          "id",
                          connection,
                          NULL};
    char output[1024];
    int status;

    if (connection == NULL || connection[0] == '\0') {
        memset(ipv4, 0, sizeof(*ipv4));
        return 1;
    }
    status = nm_run(argv, NULL, output, sizeof(output), nm_quick_ms);
    if (status != 0) {
        describe(status, output, error, size);
        return 0;
    }
    if (!nm_parse_ipv4(output, ipv4)) {
        snprintf(error, size, "Unexpected NetworkManager reply.");
        return 0;
    }
    return 1;
}

/* Finds the profile NetworkManager connected device with. */
static int device_connection(const char *device, char *connection,
                             size_t capacity, char *error, size_t size)
{
    nm_device_t devices[NM_DEVICE_MAX];
    int count = nm_devices(devices, NM_DEVICE_MAX, error, size);
    int index;

    for (index = 0; index < count; ++index) {
        if (strcmp(devices[index].name, device) == 0 &&
            devices[index].connection[0] != '\0') {
            snprintf(connection, capacity, "%s", devices[index].connection);
            return 1;
        }
    }
    if (count >= 0)
        snprintf(error, size, "%s has no connection profile.", device);
    return 0;
}

int nm_apply_wired(const nm_device_t *device, const nm_ipv4_t *ipv4,
                   char *error, size_t size)
{
    char connection[NM_NAME_MAX];
    char dns[96];

    if (device == NULL || ipv4 == NULL || device->kind != NM_WIRED) {
        snprintf(error, size, "No wired device selected.");
        return 0;
    }
    if (!nm_normalize_dns(ipv4->dns, dns, sizeof(dns))) {
        snprintf(error, size, "DNS needs up to three IPv4 addresses.");
        return 0;
    }
    if (ipv4->manual &&
        (!nm_valid_cidr(ipv4->address) ||
         (ipv4->gateway[0] != '\0' && !nm_valid_ipv4(ipv4->gateway)))) {
        snprintf(error, size,
                 "Use an address such as 192.168.1.10/24 and a gateway.");
        return 0;
    }
    snprintf(connection, sizeof(connection), "%s", device->connection);
    if (connection[0] == '\0') {
        const char *argv[] = {"nmcli",   "--wait",     "30", "device",
                              "connect", device->name, NULL};

        if (!nm_do(argv, NULL, nm_connect_ms, error, size) ||
            !device_connection(device->name, connection, sizeof(connection),
                               error, size))
            return 0;
    }
    {
        const char *argv[] = {"nmcli",
                              "connection",
                              "modify",
                              "id",
                              connection,
                              "ipv4.method",
                              ipv4->manual ? "manual" : "auto",
                              "ipv4.addresses",
                              ipv4->manual ? ipv4->address : "",
                              "ipv4.gateway",
                              ipv4->manual ? ipv4->gateway : "",
                              "ipv4.dns",
                              dns,
                              NULL};

        if (!nm_do(argv, NULL, nm_quick_ms, error, size))
            return 0;
    }
    {
        const char *argv[] = {"nmcli",      "--wait", "30",       "connection",
                              "up",         "id",     connection, "ifname",
                              device->name, NULL};

        return nm_do(argv, NULL, nm_connect_ms, error, size);
    }
}
