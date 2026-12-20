#!/usr/bin/env bash
# Expose only NetworkManager to an explicitly opted-in interactive session.
# SPDX-License-Identifier: GPL-2.0-or-later

start_network_proxy() {
    local bus="$1" directory ready
    if [[ ! -S "$bus" ]] || ! command -v xdg-dbus-proxy >/dev/null; then
        echo 'GEM_HOST_NETWORK=1 requires the system bus and xdg-dbus-proxy on the host.' >&2
        return 1
    fi
    directory="$(mktemp -d /tmp/gem-network.XXXXXXXX)"
    # The proxy signals readiness on fd 1 and stops when the last reader
    # (docker wait) exits. Do not retain the launcher's checkout lock.
    exec 7< <(
        # A detached F5 session must also release the task's output stream.
        exec 8>&- 2>/dev/null
        trap 'rmdir "$directory"' EXIT
        xdg-dbus-proxy --fd=1 "unix:path=$bus" "$directory/bus" \
            --filter --talk=org.freedesktop.NetworkManager
    )
    if ! read -r -t 5 -N 1 ready <&7 || [[ ! -S "$directory/bus" ]]; then
        exec 7<&-
        echo 'Could not start the NetworkManager proxy.' >&2
        return 1
    fi
    storage_args+=(--mount "type=bind,source=$directory/bus,target=/run/dbus/system_bus_socket,readonly")
}
