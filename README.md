# GEM for Linux

GEM brings the classic graphical desktop to Linux. It includes a file
manager, Terminal, [Ted](docs/guides/TED.md), the Gemread document viewer,
the [Gemscape browser](docs/guides/GEMSCAPE.md) and [Stout](docs/notes/STOUT.md)
for running Atari programs. It runs in the Rasta viewer on a
graphical desktop or directly on a Linux console with framebuffer and evdev.

**[What's new in v1.1.0](docs/notes/releases/v1.1.0.md)** ·
[Linux x86-64 downloads](https://github.com/triglav-os/gem/releases/tag/v1.1.0) ·
[Change log](CHANGELOG.md)

Use **Options** on the Desktop to configure [regional settings](docs/guides/REGIONAL.md)
and [wired or Wi-Fi connections](docs/guides/NETWORK.md).

![GEM Desktop running its File Manager and Terminal](docs/images/screenshots/gem_desktop_2026_09_12.png)

For a complete Triglav OS installation, see the [GEMix ISO](http://gemix.io/downloads),
[installation guide](http://gemix.io/get-started) and [QEMU setup](http://gemix.io/installing-vm).

Project-owned code is licensed under [GPL-2.0-or-later](LICENSE).
Gemread retains [AGPL-3.0-or-later](src/apps/gemread/LICENSE); the generated
GNU Unifont fallback keeps its [GPL/OFL terms](docs/licenses/UNIFONT.txt);
third-party dependencies, original manuals and historical sample assets retain
their respective licenses and notices.

## Build

Requires Linux, Docker and GNU Make. All build and test targets use the
Wischner SDL Docker toolchain. The first build downloads the toolchain and
dependencies. Later builds reuse the Docker image and the cache under
`build/container-sdl/`. Each Rasta build needs internet access to check
GitHub for the latest `main` revision.

Run these commands from the repository root.

```sh
make
make tests    # optional; results in docs/tests/LATEST.md
```

Executables and resources are written to `bin/`. Build, test and interactive
launch helpers all use Docker. `make container` remains
an alias for `make tests`. See the [build guide](docs/guides/HOSTED_DEVELOPMENT.md)
for build options and display setup.

## Run with Rasta

From a graphical login, start Rasta, gemd and Desktop in Docker.

```sh
make run
```

Alternatively, press F5 with **GEM — Desktop** in VS Code to
start Desktop under the Docker debugger. Desktop starts empty apart from
Trash; set `show_launchers = true` under `[desktop]` in `desktop.cfg` for
Terminal, Files and Gemscape icons. Use `make stop`
to remove this checkout's interactive container. See the
[hosted development guide](docs/guides/HOSTED_DEVELOPMENT.md) for setup and the
[samples guide](docs/guides/SAMPLES.md) for SDK builds.

For host network controls in Docker, see the [opt-in setup](docs/guides/NETWORK.md#hosted-docker-sessions).
The [configuration guide](docs/guides/CONFIGURATION.md) covers settings and
Desktop locations.

## Run on a Linux framebuffer

For a text-console system with Linux framebuffer and evdev support, build the
native package.

```sh
tools/scripts/container.sh exec cmake -S . -B build/linux \
    -DCMAKE_BUILD_TYPE=Release -DGEM_PLATFORM=linux -DBUILD_TESTING=OFF
tools/scripts/container.sh exec cmake --build build/linux --target gemix_package --parallel 4
```

Run it from a Linux virtual console. The account needs access to `/dev/fb0` and
the keyboard and pointer devices under `/dev/input`.

```sh
export GEM_RESOURCE_DIR="$PWD/bin/gemix/share/gem"
./bin/gemix/bin/gemd &
while [ ! -S "$XDG_RUNTIME_DIR/gem/gemd.sock" ]; do sleep 0.02; done
./bin/gemix/bin/desktop
```

Use `make package` to stage a standard Linux tree, or
`make install PREFIX="$HOME/.local"` for a user installation.
Runtime packages exclude development files; use `make sdk` for those.
See [package contents](docs/guides/PACKAGING.md), [installation and XDG paths](docs/guides/LINUX_PATHS.md) and the
[native Linux guide](docs/guides/GEMIX_LINUX.md) for device selection,
permissions and deployment configuration.
