# Source, security and build audit

First reviewed 2026-09-06. This report distinguishes confirmed fixes, executable
verification and remaining diagnostics. It does not certify the absence of
vulnerabilities or complete Atari semantic compatibility.

## v1.1.0 release builds (2026-12-20)

The optimized builds exposed two buffer size warnings. The Network dialog
now limits IPv4 edits to the destination capacity and checks the length
before copying. The [Musashi patch](../notes/MUSASHI_PATCHES.md) reserves
space for the disassembler's immediate prefix.

Both Rasta and native Linux Release builds compiled and staged successfully.
Checks covered required programs, shared library resolution, Unifont and its
license, backend-specific files, archive structure and SHA-256 checksums.
The native check did not exercise physical framebuffer or input devices.
All 124 [hosted tests](20261220T003751Z.md) passed. The standards check
reported zero violations across 333 project-owned C files and headers.

## Regional time zone picker (2026-12-20)

Regional enumerates the installed zone database and checks candidates with
`gem_regional_timezone_valid`. It skips directory symlinks during traversal
and permits file aliases that pass the existing TZif check. Filter text
only changes which names appear. The selected name goes through the same
validation again when Regional saves the settings.

`uat_regional_proxy` supplies an invalid file, a directory symlink loop and
valid aliases in a private database. It checks the empty result, cancellation
and the exact zone written after confirmation.

## Hosted NetworkManager access (2026-12-20)

The interactive launcher accepts `GEM_HOST_NETWORK=1` to start a filtered
proxy for `org.freedesktop.NetworkManager`. All programs in that container
can make requests as the host user. The proxy grants access to the service,
including operations that can change connectivity. The host system bus
socket stays outside the container.

`test_runtime_paths` verifies the client is installed, the test container
has no host bus, a missing bus prevents proxy startup, and a stand-in
receives the expected filter and private socket path. A separate headless
check used the real host proxy and Network window in disposable containers.
It verified the default isolation message, connected Ethernet, Wi-Fi radio
off, rejection of a session mode change without a stop, and proxy cleanup
on container removal. It did not apply or disconnect any connections.

The [December 20 full run](20261220T000633Z.md) passed all 123 tests after
[reviewing the compact frame images](UAT.md#reference-maintenance).
`make standards` found no violations in 331 owned C and header files.

## Desktop options, Network settings and window frames (2026-12-19)

This change adds the Desktop Options menu, the Network program, an opt-in
classic window frame for Stout programs and a single-instance handoff for
Gemscape. See [Network settings](../guides/NETWORK.md). The new inputs and the
checks applied to each:

- **nmcli execution (`src/apps/network/nm.c`):**
  - `nmcli` runs through `fork` and `execvp` with an argument vector, never a
    shell, with `LC_ALL=C` and `/dev/null` as standard input;
  - every descriptor from 3 (or 4 when a password is passed) up to 4096 is
    closed in the child; `test_network` checks that a leaked descriptor is not
    inherited;
  - output is read with `poll` against a deadline (15 s for queries, 60 s for
    connections), truncated to the caller's buffer, and the child is killed with `SIGKILL` on
    timeout.
- **Wi-Fi passwords:**
  - passed only through a pipe read as `passwd-file /dev/fd/3`, never on the
    command line; `test_network` checks the fake nmcli's arguments and fd 3;
  - the prompt (`gemctl_prompt_secret`) shows `*` for each character and wipes
    its draft; the program and `nm.c` wipe their copies with volatile stores;
  - lengths are checked (`nm_valid_psk`: 8–63 printable characters or 64 hex
    digits) before any command runs.
- **Other values sent to nmcli:** SSIDs (1–32 bytes, no control characters, no
  leading `-`),
  IPv4 addresses, prefixes, gateways and DNS lists are validated before use.
  nmcli terse output is parsed with its `\:` and `\\` escapes and bounded
  copies; 802.1X and WEP networks are refused as unsupported.
- **Frame style (`GEM_RPC_FRAME_STYLE`):** a new opcode appended after
  `GEM_RPC_TEXT_MODE`; `GEM_RPC_VERSION` is unchanged. It affects only the
  calling application's windows. Values other than compact and classic are
  ignored, and older daemons answer the unknown opcode with -1, which the
  client reports as the compact frame.
- **Gemscape handoff:** the second instance finds the first with `appl_find`
  and sends an application-private message. The running instance only tops its
  own window and replies to the sender; it takes no other action on the
  message. The forwarder gives up after 5 s and starts normally.
- **Alert text:** `form_alert` line and button buffers are now sized for every
  line or button rather than 79 characters in all; the parser still bounds each
  line and button.

Regression evidence:

- the `test_network` unit test (parsing, validation, a fake nmcli for
  password transport, descriptor inheritance, profile clean-up and a missing
  nmcli);
- the frame-style cases in `test_aes_rpc`;
- the Options-menu checks in the Desktop UATs and the second-launch checks in
  the Gemscape UATs.

The full run recorded 111 passes and the same 12 demo reference-image failures
(demos 20–23, 25 and 26, direct and proxy) as the previous report. See
[the December 19 report](20261219T233401Z.md). A clean hosted rebuild emitted no compiler
warnings, and `make standards` reported no violations. No Clang
static-analyzer run was performed: clang is not installed on the build host or
in the development container.

## Regional settings and UTF-8 text (2026-12-19)

This change adds the following:

- built-in keyboard layouts and `regional.cfg`;
- a GNU Unifont fallback, downloaded at build time;
- an opt-in UTF-8 text mode;
- Stout `Keytbl` tables and cookies.

See [Regional settings](../guides/REGIONAL.md). The new inputs and the checks
applied to each:

- **Unifont download:** pinned to Unifont 17.0.03. The build stops unless the
  archive's SHA-256 is
  `a331625847ecbb88e1d0e54dcb4871f53ff85c1046b6706b758f3bf6cc4ac7cf`.
- **`resgen unifont`:** rejects malformed `.hex` lines, glyph widths other than
  8 and 16, codepoints above U+10FFFF, and duplicate codepoints.
- **`unifont.ugf` loading (VDI):**
  - files larger than 8 MiB are refused;
  - the magic, count, height, ascending index and every glyph offset and size
    are checked against the file length before any glyph is used;
  - an invalid file disables the fallback, and the program draws `?`.
- **UTF-8 decoding (`gemtext`):**
  - overlong forms, surrogates, values above U+10FFFF and truncated sequences
    are rejected;
  - VDI drawing treats a rejected byte as an Atari character;
  - editors never insert invalid sequences or split a character at a field
    limit.
- **`regional.cfg`:** values go through gemconf's existing size and syntax
  limits. A preset must match a built-in id. A time zone must be a relative
  IANA name without `..`, and must exist under `$TZDIR` or
  `/usr/share/zoneinfo` as a regular file starting with `TZif` before it is
  exported as `TZ`. `gem-regional` rejects
  `../etc/passwd` and unknown presets with status 1.
- **RPC:** the new `GEM_RPC_TEXT_MODE` request accepts only the documented
  modes. Older daemons reject it as an unknown opcode and keep the session.
  `GEM_RPC_VERSION` is unchanged.
- **Stout:** the cookie jar (eight slots) and key tables (128 entries each)
  are written at fixed constant offsets inside emulated RAM; no guest value
  selects an address.

Regression evidence:

- the `test_charset`, `test_keyboard`, `test_regional` and `test_text_edit`
  unit tests;
- the UTF-8 and Unifont cases in `test_vdi` (the Unifont load is mandatory when
  `GEM_UNIFONT` is on);
- the UTF-8 and DEC graphics cases in `test_terminal_vt100`;
- the `install_layout` checks for the new programs, `unifont.ugf` and the
  Unifont licence.

The full run recorded 110 passes and the same 12 demo reference-image failures
(demos 20–23, 25 and 26, direct and proxy) as the previous report; see
[the latest report](LATEST.md). A clean hosted rebuild emitted no compiler
warnings, and `make standards` reported no violations. No Clang static-analyzer run was performed: clang is not installed
on the build host or in the development container.

## Rasta update policy (2026-11-14)

Every viewer build now fetches upstream `main` over verified HTTPS and compiles
it inside Docker. Fetch failures stop the build. The local framebuffer patch
was removed after confirming upstream contains the fix and its core tests.
This intentionally replaces the pinned archive with a moving trusted input.
The build logs the exact compiled commit; this run used
`9ef662dd1c28718f23a9d0a7461f6b836029b316`.

`test_rasta_update` passed against a local Git remote, covering incremental
updates without parent reconfiguration, unchanged output reuse, restoration of
a missing binary, rewritten history and failed fetches. Rasta core/polarity
and delayed/repeated startup tests also passed. The full Docker run recorded
106 passes and the same 12 pre-existing demo reference-image failures as the
preceding run. See [the execution report](20261114T101707Z.md) and
[Rasta build log](../../build/rasta-latest-build.log). No new static-analyzer
run was performed for this build integration change.

## Package review (2026-11-06)

Runtime/SDK boundaries now use explicit payloads. Regressions reject unexpected
runtime programs/libraries/resources, missing ELF dependencies, checkout RPATHs,
debug sections, duplicate CEF resources and stale exports. SDK checks build
independent samples after relocation. Required dependency notices are retained;
CEF's existing sandbox limitations are unchanged. Native file/dependency checks
do not establish framebuffer/input behavior on physical hardware.
The native Release build passed with upstream Musashi disassembler
`-Wformat-overflow` diagnostics; these are not suppressed or represented as a
new analyzer pass. Evidence: [native package build](../../build/package-native/build.log).
The restored hosted RelWithDebInfo build emitted no compiler warnings.

## Linux paths and installation review (2026-11-06)

- Default socket/framebuffer paths now use an owned, mode-0700 runtime directory.
  A symlink or incorrectly owned/permitted existing directory is rejected.
- Docker shares only GEM's XDG config/data/cache/state directories and home
  Trash. System GEM configuration is read-only; runtime objects use a private
  tmpfs. Legacy settings migration copies missing files without overwriting
  existing settings or removing source profiles.
- `test_paths` and `test_runtime_paths` cover overrides, resource precedence,
  unsafe runtime symlinks, private permissions and migration idempotence.
  `test_install_layout` relocates a staged package, checks ELF dependencies,
  starts installed GUI applications without build-resource overrides and
  verifies separate browser data/cache/state storage.
- These are local-user storage boundaries, not isolation from hostile files or
  browser content in the writable checkout. Existing CEF sandbox limits apply.

## File Manager operations review (2026-11-06)

- Creation publishes through the OS abstraction with no-replace semantics.
  Unit regressions preserve existing files and both live and dangling symlinks.
  Mounted-image file extraction uses exclusive creation as well.
- Clipboard operations retain unfinished cut entries and preflight collisions.
  Top-level Trash exports validate payload and metadata paths against the owning
  store; successful moves remove metadata, while copies retain it. Restore also
  uses the no-replace, cross-filesystem-capable move helper.
- Direct/proxy acceptance covers right-click creation, rename traversal and
  collision rejection, clipboard transfers, destructive-action cancellation and
  removal of Trash metadata after cut/paste. The latest full-run evidence is in
  [LATEST.md](LATEST.md). This is targeted regression coverage; no new broad
  static-analyzer review or hostile-filesystem race certification is claimed.

## Gemscape interaction and profile review (2026-11-06)

- CEF reference ownership is now explicit for browser hosts, frames, command
  dictionaries, clients and observers. Real scrolling and normal shutdown
  regressions cover the crashes found during this work.
- Scroll metrics use browser DevTools results instead of trusting page console
  text. Site-data removal validates the current HTTP/HTTPS origin, confirms the
  operation in GEM and waits for CEF's completion result.
- A profile lock prevents concurrent Gemscape writers; only owned stale
  Chromium singleton symlinks are removed after acquiring it. Tests isolate
  profiles and configuration from the interactive runtime.
- HTTP acceptance checks verify persistence, explicit memory contexts, cookie
  blocking, session-cookie opt-in and cookie/cache/site-data clearing. Native
  page dialogs bound their text and treat Escape as cancellation.
- CEF's existing unsandboxed hosted mode remains a deployment limitation.
  Docker's writable checkout mount does not isolate hostile web content. No
  full security certification or new static-analyzer disposition is implied;
  see [browser limits](../guides/GEMSCAPE.md) and the latest execution report.

## Docker entry-point update (2026-11-05)

Build/test dispatch now includes nested Makefiles and direct Python tools.
Commands serialize on a checkout-wide `flock`; the integration regression
checks exclusion, waiting and release after a failed command. Two overlapping
full-suite invocations were used to check the actual Docker entry point.
The latest generated outcomes are in [LATEST.md](LATEST.md).
The account regression additionally checks passwd/group resolution for the
unprivileged UID/GID, an owned writable home, and login-shell startup without
missing-account diagnostics. Account metadata is created in a cached image
layer; host account databases and home directories are not mounted.

The interactive launcher uses a separate checkout-specific Docker container
for Rasta, gemd, applications and GDB. A headless F5 startup check verified
that GDB launches gemd and Desktop/Terminal reach `applications-ready`, and
that stopping the session removes the container. Graphical display forwarding
requires an authorized X11 or Wayland connection from the user's login and
was not visually verified in this headless check. Build/test containers drop
all capabilities; the interactive container adds only `SYS_PTRACE` for GDB
and retains `no-new-privileges` and separate PID/network namespaces.

## Coverage and tools

- GCC Debug with `-Wall -Wextra -pedantic`, AddressSanitizer and
  UndefinedBehaviorSanitizer; native Linux and Rasta builds.
- Clang 18 static analysis: **152 Rasta compilation variants across 129 source
  files**, and **90 native Linux variants across 83 source files**. Both scans
  completed without analysis failures. Distinct preprocessor configurations are
  retained. Changed framebuffer variants were reanalyzed after the final fix.
- All **124 owned C implementation files** occur in these build databases.
  Headers are analyzed through their consumers. **153 owned C/header files**
  pass the file/naming/documentation checks and Clang Format 18 verification.
  After the 2026-09-11 reorganization the Rasta scan covers 208 variants
  across 179 files and 220 owned files pass the same checks (see below).
- The 2026-09-12 shell review covers 215 Rasta compilation variants with no
  analyzer diagnostics; all 229 current owned C/header files pass standards.
- All 16 project Python files parse; shell scripts pass Bash syntax checks.
  RPC regeneration produces the same formatted output as the checked-in code.
- The compiled Musashi core, SoftFloat, disassembler, generator and generated
  opcode tables are included. Original upstream examples/test harnesses retain
  their provenance and are outside GEM's build. Downloaded Rasta C++ and system
  package advisory scanning are separate dependency work, not covered by this
  C analyzer run.

Local analyzer results are written to `build/audit/scan/results.json` for
Rasta and `build/linux-audit/audit/scan/results.json` for Linux.
Individual diagnostic logs and plists are beside those files. Rerun with
`make audit`; use `--build build/linux-audit` with `tools/scripts/audit.py` for
an already configured Linux build. Audit returns nonzero while diagnostics
remain; it does not silently suppress reviewed warnings.

## Confirmed fixes

| Area | Finding and resulting behavior | Verification |
| --- | --- | --- |
| FAT12 | Sector multiplication could wrap; invalid geometry and oversized file sizes reached reads/allocations. Bounds now precede arithmetic, reads and allocation. | `test_security_bounds`, `security_disk` |
| FAT traversal | Unsafe names could escape the destination; cyclic directories could recurse indefinitely. Names, path lengths, depth, entry counts and visited clusters are bounded. | `security_disk`: traversal, cycle and oversized-file cases |
| MSA extraction | Destination symlinks/hardlinks could overwrite unrelated files. Extraction uses directory descriptors and refuses unsafe inode types, owners and link counts before truncation. | `security_disk`: normal/repeated extraction, symlink and hardlink refusal |
| Stout | Guest VDI counts could overrun fixed stack arrays. Counts and guest spans are checked before copying; local argument arrays are initialized. System-vector dispatch and TOS trap stack ownership could regress while individual handlers still compiled. Writable FAT paths must remain inside the selected raw image, while host output must remain beneath the program's source directory without following symlinks. | `security_guest`: excessive and negative word/point counts, successful GEMDOS/BIOS/XBIOS vectors, caller-side stack cleanup, and nested relative `Fcreate` persisted into generated A: and host C: roots |
| AES object drawing | A NULL clipping rectangle could reach `memcpy`. Missing clips now resolve to screen bounds. | Existing object/tree UAT and integration suite |
| Sample bitmaps | Clock's resource lookup failure path did not free earlier cloned blocks. Partial-load cleanup now releases each prior allocation. Unused icon-loading paths were removed. | Sanitized builds and full sample session; residual analyzer notes below |
| SoftFloat | A 64-bit shift boundary could invoke C undefined behavior. The 128-bit helper handles boundary counts explicitly. | `test_security_bounds`: counts 0–128 against repeated single-bit shifts |
| Musashi generator | Unsigned EOF checks, body-limit indexing and unchecked argv copies were unsafe. EOF is signed; limits are checked before access; fatal exits are explicit. | Generated opcode build; empty/10,000-character path rejection under sanitizers |
| Framebuffer | Rectangle end arithmetic could overflow; a replacement/truncated viewer framebuffer lost pixels outside a partial update. Widened arithmetic and full restoration on remapping/resize fix both. | `test_gemd_host`: extreme coordinates, replacement and truncation followed by a one-pixel update |
| Desktop | Workspace suppressed the root-disk fallback on filtered container mounts; desktop/AES checker phases differed after dialog repaint. Disk fallback and background phase now agree. | Direct/proxy desktop UAT and prolonged system-alert all-samples regression |
| Launch scripts | Old startup helpers killed unrelated processes. Helpers now execute only their selected viewer/server; session cleanup retains ownership checks. | Combined session startup/cleanup |
| Reporting | Docker/custom-build reports linked to default-build artifacts. Evidence links now derive from the actual build directory. | `test_report` checks a nondefault build directory and a deliberately failing fixture |
| AES shell | A single last-command slot would let concurrent applications observe another launch, while direct process/environment calls tied AES to Linux. Launch state is keyed by reserved application id/PID. The historical global data area is an on-demand, bounded DESKTOP.INF projection of atomically saved `desktop.cfg`; its complete translation is mutex-protected and gemd reloads direct `libgemconf` replacements. Executable search, child-only environment construction, spawning, inspection and reaping use the platform OS layer. | `test_aes_shell`, `test_aes_rpc` |
| Desktop Trash | A rename-only move failed when the per-volume Trash was unavailable or the home fallback crossed filesystems. The OS wrapper now stages the source name, performs a no-follow copy of supported entry types, restores on copy failure and retains the complete destination if staging cleanup fails. | `test_gem_trash`: cross-device nested `tools/scripts/tool.sh`; direct/proxy failed-drop UAT followed by immediate folder activation |
| File Manager copy | Cross-window drops previously had no filesystem operation and a recursive implementation could follow links, recurse into its own destination or destroy a colliding path during cleanup. Normal-window drops now use a no-follow OS copy primitive, reject descendants and existing destinations, and bound cleanup to the destination parent. | `test_gem_trash`: regular file, nested directory, collision preservation and self-descendant rejection |

Local vendor changes are recorded in [Musashi patch notes](../notes/MUSASHI_PATCHES.md).
Public GEM APIs and legacy types retain their spelling and layout; private
reserved-prefix helpers were renamed. Source compatibility is preserved rather
than renaming Atari contracts to satisfy a mechanical style rule.

## Remaining analyzer diagnostics

The 2026-09-06 scans reported two possible leaks, in `gemscape_free_bitblk()`
and `maestro_free_bitblk()`, whose partial-load cleanup was inspected and
found to release every earlier plane. Those three per-sample copies were
replaced on 2026-09-11 by the single `sample_load_bitblks()` in
`samples/lib/resources`, and the Rasta scan of 208 compilation variants
across 179 files (`build/audit/scan/results.json`) reports **no diagnostics**.
The clean result reflects the analyzer's view of the consolidated ownership
path; it is not a proof, so allocation-failure injection remains a useful
follow-up for that helper.

The standards command checks a finite set of rules. Module size and comment
quality still require judgment; large legacy modules are listed for splitting
in [TODO](../notes/TODO.md). Vendor formatting and mandated GEM/POSIX names are
explicit compatibility exceptions. Sanitizers run only exercised paths; some
existing graphics tests disable leak detection for process-lifetime runtime
state. These checks are not exhaustive fuzzing or a sandbox assessment.

## September 2026 build and execution results

The log names below refer to local files under `build/audit/`.

| Configuration | Outcome | Evidence |
| --- | --- | --- |
| Host GCC/Rasta | 84 tests passed, 0 failed | `host-verified.log` |
| Docker Ubuntu 24.04/GCC/Rasta | 84 tests passed, 0 failed | `container-verified.log` |
| Native Linux Debug | Build passed without compiler warnings. Physical display/input UAT was not run. | `linux-verified.log` |
| Exported GEM SDK and standalone samples | Build passed and sample assets were generated from `samples/data/` | `sdk-final.log`, `standalone-final.log` |
| Standards and formatting | 153 files passed at review time; 220 after the 2026-09-11 reorganization; no owned formatting violations | `make standards`, Clang Format 18 |
| Incremental resources | Unchanged inputs do not rerun resource generators | `incremental.log` |

The September suite included 33 demos in direct/proxy modes, calculator and
desktop UAT in both modes, and the all-samples session with mouse/keyboard
interaction and window-lifetime checks. These tests are automated and require
no AI to run. See [the latest test report](LATEST.md) for each case's result.

Rasta now follows upstream `main` over verified HTTPS on every viewer build;
its compiled commit is printed and a failed fetch fails the build. This
intentionally trusts moving upstream code instead of a SHA-256-pinned archive.
CEF retains its TLS-verified, SHA-256-pinned archive. Both use ignored `build/`
storage; the default viewer is `bin/tools/rasta`, and Gemscape loads CEF from
the ignored build cache. A sibling checkout is never required. The normal
compiler toolchain is local. `make container` supplies it through Docker and
was tested with isolated container outputs. See the [development
guide](../guides/HOSTED_DEVELOPMENT.md) for dependencies and commands.

All sample-only disks, historical sample files and artwork live under
`samples/data/`; generated sample assets live beside sample executables in
`data/`. The SDK exports core resources and `resgen`, not sample artwork.
Current documentation links were audited; original manuals, vendor documents
and dated test outcomes retain their historical content. Incorrect container
artifact links in earlier reports were corrected without changing outcomes.

## Subsequent code review (2026-09-11)

A source review of the VDI, gemd transport, libgem wrappers and platform
backends found the following. Each fix has a regression that fails against
the previous code; the whole suite was rerun afterwards.

| Area | Finding and resulting behavior | Verification |
| --- | --- | --- |
| VDI raster copy | Inclusive corner widths were computed in `WORD`, so corners 65535 apart wrapped a copy width to zero and divided by zero; reachable through `BITMAP_COPY`. The screen-to-screen byte path also read source bytes at the destination's column, never clipped the source rows to the screen, copied overlapping rows top-down and rewrote whole edge bytes. Widths and offsets are `LONG`; the byte path checks the source lies on screen, walks rows away from the overlap and merges edge bytes through masks. | `test_vdi`: WORD-limit corners, byte-multiple shift, overlapping downward scroll, unaligned edges |
| VDI text | Glyph column clipping wrapped for `x` near 32767 and passed the clip test, then wrote far outside the row buffer; reachable through `V_GTEXT`. Edges are compared in `LONG`; `vdi_draw_screen_hline_direct` additionally clamps to the row. | `test_vdi`: text at 32760, 32767 and -32768 under sanitizers |
| gemd sessions | A closed exclusive VDI-only session kept its `standalone` flag until its slot was reused, refusing every later `appl_init`. The flag is cleared on close and the admission scan skips closed slots. | `test_gemd_security`: exclusive session, refused peer, release, admission |
| libgem menus | `menu_bar()` compared the full `ob_type`, so titles/entries with extended type bits sent no string while gemd requires one for the low byte, and the menu was rejected. The wrapper now masks the type like the server. | `test_aes_rpc`: extended-type title and entry accepted |
| Linux backend | `gem_raster_init()` rejected the documented width/height `0` before the code that resolves it to the framebuffer size, so a native session without `GEM_VDI_WIDTH`/`HEIGHT` could not open. Only the format is checked early. | Build; native display UAT still requires hardware |
| Terminal PTY | Closing a PTY waited unboundedly for a shell that ignores `SIGHUP`. A bounded wait now escalates to `SIGKILL`. | Sample session |
| Rasta subscription | Updated the pinned Rasta viewer to native `--inverse off --bpp 32` support; GEM publishes display-ready BGRA pixels, so inversion must remain disabled during subscriber reconfiguration. | Rebuild the verified Rasta dependency and run `test_rasta_polarity`; manual startup uses the documented options |
| UAT runner | Parallel sessions could pick the same probed UDP port and one viewer exited with "Address already in use". The runner restarts the viewer on a fresh port. | `make tests` |
| Window exposure | When an application closed a window and exited, `gemd_cleanup_app` purged every queued message carrying its id as *sender*, including the `WM_REDRAW` hints the AES had just queued to the applications its window uncovered; their work areas kept showing the closed window (observed with the calculator closed over the terminal). Only messages addressed to the leaving application are dropped now. | `test_gemd_security`: a fresh peer covers another window, closes and exits; the covered application must still receive a `WM_REDRAW` spanning the exposed area |
| gemd startup | An over-long `GEMD_SOCKET` path, or a failing `lstat`/`chmod`/`fcntl` on the new socket, made gemd exit silently. Each now reports the reason on stderr. | Manual: 108-byte socket path |
| Menu bar | Activating a window whose application has no menu kept showing the desktop owner's titles (`Desk File Arrange` over the terminal or a Stout guest), so the bar did not reflect the top window. The bar now shows an empty strip for such applications and follows the top window when the active application exits; the strip stays reserved while any menu exists so nothing moves. | `test_gemd_security`: wind_open and WF_TOP of a menu-less window give an empty bar distinct from both installed menus, topping a menu application restores its titles, the desktop still starts below the strip; headless matrix over calc, terminal, Stout and the desktop |
| Standards | `VDI_APPLY_MODE`, `VDI_CF_ROW` and `VDI_CF_PIX` replace three macros spelled with a reserved underscore-uppercase prefix. `make standards` now rejects that form outside C keywords and feature macros. | `make standards` |

Two further follow-ups from that review. `wind_set(WF_CXYWH)` positioned
the outer frame although `wind_get(WF_CXYWH)` reports the work area; it now
derives the frame from the work area through `wind_calc`, and `test_aes_rpc`
round-trips it. Stout's trap layer passed Atari window field numbers through
unchanged, so guests read swapped rectangles and only set the frame by
accident; it now translates `WF_WORKXYWH`/`WF_CURRXYWH` (4/5) onto the hosted
selectors, exercised by the guest drag in the all-samples session. The
per-present framebuffer identity check costs 1.7 µs per `stat`/`fstat` pair
on this host (under 0.2 % CPU at 1000 presents per second) and stays.

Cheaper hot paths: AES, draw and HID tracing resolve their environment
variable once instead of on every call, `evnt_multi` no longer resolves an
event's owner twice, `vdi_mfdb_draw_hline` rejects spans entirely outside a
bitmap instead of clamping them onto its edge pixel, and arc point counts are
computed without a `WORD` overflow for radii above 4095. Module sizes noted in
[TODO](../notes/TODO.md) are unchanged.

## Module reorganization (2026-09-11)

Every owned C file that exceeded the standard's 500-line guidance by more
than a few lines was split along ownership boundaries, without changing
behavior: AES windows (geometry, redraw, chrome, visible regions, tracking
and drags), object drawing, menus (model, layout, tracking), forms, alerts,
the file selector, AES core/files/geometry, VDI fonts/glyphs and
surface/lines/fill, cursor forms, gemd (main loop, sessions, VDI and AES
dispatch), libgem (transport, drawing, windows, menus), the Rasta and Linux
backends (options, keys, PTY, volumes, keymap), resgen, the desktop, calc,
terminal, Maestro, msa, Stout, FAT12 and the VDI unit tests. Helpers that
became shared lost `static`, kept their prefixes and are declared in a
private header beside their module. The 480-line window tracker became a
dispatcher over per-part handlers. Clock, Gemscape and Maestro's identical
bit-block cloning moved into `samples/lib/resources`, the duplicate Rasta
framebuffer-path lookup into `options.c`, and the file layout notes were
updated. Verification: `make standards`, Clang Format 18 on every owned file,
both platform builds without warnings, the analyzer on changed files, and
the complete suite; see [LATEST.md](LATEST.md). Remaining oversize files are
the two public API headers and `tests/uat/demo31/main.c` (see TODO).

## System menu (2026-09-11)

An always-present system menu was added to the shared desktop: a fixed
Triglav title at the far left of the bar with "About GEM" (an alert) and
"Shutdown" (a confirmed alert that stops gemd through an installed hook).
It is drawn and tracked by gemd through the AES from its HID dispatch, and
application menu titles lay out to its right. It appears only when a desktop
owner exists, so standalone single-application demos are unaffected. A
direct-mode regression was fixed in the same change: the system title left
the shared VDI fill color at ink, and an application that cleared its work
area relying on the default paper fill (demo 22/23/26) then painted a black
window in direct mode, where — unlike the proxy path — there is no
per-session VDI state to isolate it; the bar drawing now restores the paper
fill. gemd also now reports, instead of exiting silently, an over-long
`GEMD_SOCKET` path or a failed `lstat`/`chmod`/`fcntl` on its socket.
Verification: all 70 UAT demos (menu-bearing scenes 18/22/23/26/30 and the
desktop re-recorded, their menu-click coordinates shifted by the system
title width), unit, integration and the all-samples session; `make
standards` (222 files); the menu was exercised live across calc, terminal,
Stout and the desktop.

## Subsequent display-polarity correction

The original audit runs above checked raw PBMs and missed the upstream viewer's
opposite RGB mapping. The launchers now pass `--inverse off`; the pinned latest
Rasta source supplies the option natively. The new `test_rasta_polarity`
checks decoded colors as well as flag parsing/reconfiguration; current run
counts are recorded in [LATEST.md](LATEST.md). Earlier 84-test results retain
their original scope.

## Subsequent Musashi download migration

The embedded Musashi Git checkout was replaced by a pinned, SHA-256-verified
archive in ignored build storage. The checked-in patch reproduces the four
locally modified upstream files byte-for-byte. The old checkout was preserved
locally under `build/audit/musashi/previous-checkout/`; it is not a build input.
The source recipe uses Git only to apply the patch, outside the parent Git
repository's worktree/index context. See the
[dependency guide](../guides/SAMPLES.md#cached-musashi-dependency).

Verification includes an unchanged offline rebuild with blocked HTTP proxies
and unchanged archive/source timestamps, standalone SDK builds, Docker builds
and the complete acceptance suite. Latest per-test outcomes remain in
[LATEST.md](LATEST.md); migration logs are in `build/audit/musashi/`.

## Titled modal dialogs and bounded text editing

The modal RPC regression now inspects the live alert work rectangle and checks
all four standard window borders and blank inner padding while a separate
client remains responsive.
Alerts are real movable windows; parent placement and title dragging are also
covered by the File Manager and Gemread acceptance cases. Browser acceptance
keeps a canvas repainting beneath moved settings and compares the dialog pixels.

Ted rejects files containing NUL or exceeding 1 MiB, preserves existing data on
rejected edits and uses the existing atomic-write platform helper for saves.
Its model tests cover capacity, UTF-8 movement and undo; UI tests verify file
contents and cancellation of an unsaved close. These checks do not add a new
analyzer claim or change the previously recorded remaining diagnostics.

## Complete menu transport (2026-11-10)

`test_menu_limits` passes under GCC ASan/UBSan with 32, 33 and 49 strings,
64, 65 and 256 objects, oversized object graphs and labels, and replacement
failure followed by mutation of the retained menu. `test_gemd_security`
adds missing/duplicate/unterminated strings, object-count overflow and short
payloads to its malformed-link and multi-application menu lifetime checks.
The private wire format is version 3; matching SDK clients/server are required.

The full `make tests` run in the GEMix SDK (RelWithDebInfo) passed 116 of
117 checks, including all menu, security, direct/proxy UAT and browser tests.
`test_container_identity` failed because that image was invoked with numeric
UID 1000 without GEM's account layer; it passes when rerun in the supplied
`tools/container/Dockerfile.user` layer. The generated full-run report retains
that environmental failure. The earlier full Debug build exposed the existing
`test_paths` sanitizer-link omission; targeted Debug menu/security tests passed.
