/*
 * Applies regional.cfg when gemd starts and re-applies it, at most every
 * 100 ms, when the user file changes: the keyboard layout used for every
 * client, the time zone and locale environment inherited by programs
 * started through shel_write, and the regional-changed message for UTF-8
 * clients.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#define _GNU_SOURCE
#include "session.h"

#include <string.h>
#include <sys/stat.h>

typedef struct gemd_regional_identity {
    dev_t device;
    ino_t inode;
    off_t size;
    time_t modified_seconds;
    long modified_nanoseconds;
    int exists;
} gemd_regional_identity_t;

static gemd_regional_identity_t g_regional_identity;
static uint32_t g_regional_checked_at;

static gemd_regional_identity_t gemd_regional_identity(void)
{
    gemd_regional_identity_t identity;
    char path[GEM_OS_PATH_MAX];
    struct stat info;

    memset(&identity, 0, sizeof(identity));
    if (gem_regional_user_path(path, sizeof(path)) && stat(path, &info) == 0) {
        identity.device = info.st_dev;
        identity.inode = info.st_ino;
        identity.size = info.st_size;
        identity.modified_seconds = info.st_mtim.tv_sec;
        identity.modified_nanoseconds = info.st_mtim.tv_nsec;
        identity.exists = 1;
    }
    return identity;
}

static int gemd_regional_same(gemd_regional_identity_t left,
                              gemd_regional_identity_t right)
{
    return left.exists == right.exists && left.device == right.device &&
           left.inode == right.inode && left.size == right.size &&
           left.modified_seconds == right.modified_seconds &&
           left.modified_nanoseconds == right.modified_nanoseconds;
}

void gemd_regional_init(void)
{
    g_regional_identity = gemd_regional_identity();
    g_regional_checked_at = gem_os_ticks_ms();
    aes_regional_reload(0);
}

void gemd_regional_watch(void)
{
    uint32_t now = gem_os_ticks_ms();
    gemd_regional_identity_t current;

    if (now - g_regional_checked_at < 100u)
        return;
    g_regional_checked_at = now;
    current = gemd_regional_identity();
    if (gemd_regional_same(current, g_regional_identity))
        return;
    g_regional_identity = current;
    aes_regional_reload(1);
}
