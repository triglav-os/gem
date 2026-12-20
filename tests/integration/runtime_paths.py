#!/usr/bin/env python3
"""Verify private XDG mounts and non-overwriting legacy settings migration.

SPDX-License-Identifier: GPL-2.0-or-later
Copyright (C) 2026 tomaz stih.
"""
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools/scripts'))
from docker_context import ensure_container
ensure_container()
with tempfile.TemporaryDirectory(prefix='gem-layout-') as directory:
    base = Path(directory)
    legacy = base/'checkout/build/f5/config/gem'
    legacy.mkdir(parents=True)
    (legacy/'desktop.cfg').write_text('old desktop')
    (legacy/'gemread.cfg').write_text('old reader')
    profile = base/'checkout/build/user-data/gemscape/profile'
    profile.mkdir(parents=True)
    (profile/'Cookies').write_bytes(b'old cookies')
    config = base/'home/.config/gem'
    config.mkdir(parents=True)
    (config/'desktop.cfg').write_text('new desktop')
    env = dict(os.environ, HOME=str(base/'home'), XDG_CONFIG_HOME='relative',
               XDG_DATA_HOME=str(base/'data'), XDG_CACHE_HOME=str(base/'cache'),
               XDG_STATE_HOME=str(base/'state'), XDG_CONFIG_DIRS='/missing')
    env.pop('GEMSCAPE_PROFILE', None)
    env.pop('GEM_SESSION_DIRECTORY', None)
    script = 'root="$1"; key=1234567890123456; container_env=(); source "$2"; printf "%s\\n" "${container_env[@]}" "${storage_args[@]}"'
    command = ['bash', '-eu', '-c', script, 'paths', str(base/'checkout'), str(ROOT/'tools/scripts/runtime-paths.sh')]
    result = subprocess.run(command, env=env, text=True, capture_output=True, check=True)
    assert (config/'desktop.cfg').read_text() == 'new desktop'
    assert (config/'gemread.cfg').read_text() == 'old reader'
    assert (base/'data/gem/gemscape/profile/Cookies').read_bytes() == b'old cookies'
    assert 'XDG_RUNTIME_DIR=/run/user/' in result.stdout
    for directory in (base/'data/gem', base/'cache/gem', base/'state/gem', base/'data/Trash'):
        assert directory.stat().st_mode & 0o777 == 0o700
    (legacy/'gemread.cfg').write_text('changed old reader')
    subprocess.run(command, env=env, text=True, capture_output=True, check=True)
    assert (config/'gemread.cfg').read_text() == 'old reader'
    assert profile.is_dir(), 'Migration removed the legacy profile'
    shared = str(base/'shared')
    env.update({key: shared for key in ('XDG_CONFIG_HOME', 'XDG_DATA_HOME',
                                       'XDG_CACHE_HOME', 'XDG_STATE_HOME', 'XDG_CONFIG_DIRS')})
    result = subprocess.run(command, env=env, text=True, capture_output=True, check=True)
    mounts = [line for line in result.stdout.splitlines() if line.startswith('type=bind,')]
    assert len(mounts) == len(set(mounts)) == 2, mounts
print('PASS XDG overrides, private mounts and non-overwriting migration')

# The toolchain supplies the client, but builds and tests have no host bus.
subprocess.run(['nmcli', '--version'], check=True)
assert not Path('/run/dbus/system_bus_socket').exists()
with tempfile.TemporaryDirectory(prefix='gem-test-network-') as directory:
    base = Path(directory)
    proxy = base/'xdg-dbus-proxy'
    proxy.write_text('''#!/usr/bin/env python3
import os, socket, sys
from pathlib import Path
assert sys.argv[1:3] == ['--fd=1', 'unix:path=' + os.environ['TEST_BUS']]
assert sys.argv[4:] == ['--filter', '--talk=org.freedesktop.NetworkManager']
path = Path(sys.argv[3])
assert path.parent.stat().st_mode & 0o777 == 0o700
with socket.socket(socket.AF_UNIX) as listener:
    listener.bind(str(path))
    listener.listen()
    os.write(1, b'1')
    listener.accept()[0].close()
path.unlink()
''')
    proxy.chmod(0o700)
    bus = base/'host-bus'
    env = dict(os.environ, TEST_BUS=str(bus), PATH=directory + ':' + os.environ['PATH'])
    command = ['bash', '-eu', '-c', '''
        source "$1"
        storage_args=()
        start_network_proxy "$TEST_BUS"
        proxy_pid=$!
        printf '%s\\n' "${storage_args[@]}"
        read -r
        exec 7<&-
        wait "$proxy_pid"
    ''', 'network', str(ROOT/'tools/scripts/runtime-network.sh')]
    missing = subprocess.run(command, env=env, capture_output=True, timeout=5)
    assert missing.returncode != 0 and not missing.stdout
    with socket.socket(socket.AF_UNIX) as host:
        host.bind(str(bus))
        with subprocess.Popen(command, env=env, text=True, stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as launcher:
            assert launcher.stdout.readline().strip() == '--mount'
            mount = launcher.stdout.readline().strip().split(',')
            assert mount[0] == 'type=bind'
            assert mount[2:] == ['target=/run/dbus/system_bus_socket', 'readonly']
            source = Path(mount[1].removeprefix('source='))
            assert source != bus and source.is_socket()
            with socket.socket(socket.AF_UNIX) as client:
                client.connect(str(source))
            launcher.communicate('\n', timeout=5)
            assert launcher.returncode == 0
            assert not source.parent.exists()
print('PASS nmcli, isolated test bus and filtered runtime proxy mount')
