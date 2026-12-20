# Change log

## v1.1.0 · 20 December 2026

See the [illustrated release notes](docs/notes/releases/v1.1.0.md) for
setup instructions or [download the Linux packages](https://github.com/triglav-os/gem/releases/tag/v1.1.0).

- The Regional window now lists installed time zones. Click **Time zone** to
  browse the list or filter it by city or region. Choose **Host system
  default** to follow the system again.

- Hosted sessions can use the host's NetworkManager with
  `GEM_HOST_NETWORK=1 make run`. The Network window shows how to enable
  access when the session is isolated. See [network settings](docs/guides/NETWORK.md).

- Desktop has an Options menu, always on the bar, with **Network…** and
  **Regional settings…**. The File menu groups its commands with separators,
  like the File Manager context menu, and shows the same shortcuts.

- Network settings. The new Network program sets up wired connections (DHCP
  or a manual IPv4 address, gateway and DNS) and joins open and WPA/WPA3
  personal Wi-Fi networks, with a masked password prompt. It uses
  NetworkManager through `nmcli`; passwords reach `nmcli` through a pipe,
  never its command line. See [network settings](docs/guides/NETWORK.md).

- Atari programs under Stout get the original GEM window frame: a window
  with a size box but no scroll bars has a visible size box in its own
  border, instead of the compact frame whose corner the program could paint
  over. Native programs keep compact frames unless they call the new
  `gem_frame_style()` (`<gem/frame.h>`).

- Starting Gemscape while it is already running brings the open browser to
  the front instead of waiting for its profile and reporting a startup
  failure.

- Alerts no longer cut off text after 79 characters; each of the five lines
  can hold 79. Hidden (empty) menu titles no longer leave a gap before the
  next title.

- Regional settings. A new `regional.cfg` (gemconf, under `~/.config/gem/`)
  selects the keyboard layout, the date/time, number and currency conventions
  and the time zone. The time zone uses `system` or an installed IANA name.
  Each other setting accepts `system` or one of the presets `us`,
  `gb`, `de`, `fr`, `it`, `es` and `si`. You can change it with the new
  Regional program, the `gem-regional` command or a text editor. gemd applies
  a change within 100 ms. Desktop list dates and the Calculator decimal
  separator follow the setting, as do DESKTOP.INF `#E` and the Stout TOS
  `_IDT` cookie unless `desktop.cfg` sets its own date format. See
  [regional settings](docs/guides/REGIONAL.md).

- Built-in keyboard layouts for both the evdev and Rasta backends: US, UK,
  German, French, Italian, Spanish and Slovenian. They support AltGr, Caps
  Lock and dead keys. US input produces the same key codes as before. Stout
  now fills `Keytbl` from the active layout, provides a cookie jar with
  `_AKP` and `_IDT`, and reports the real modifier state through `Kbshift`.

- Characters outside the Atari ST set. GNU Unifont 17.0.03 is downloaded once
  with a pinned checksum and converted to a separate `unifont.ugf` fallback.
  The Atari ST fonts are unchanged and still draw every character they
  contain.

- Optional UTF-8 text for applications (`<gem/text.h>`). Standard GEM
  programs keep the Atari ST character set and behave exactly as before.
  Desktop, Ted, Terminal, Network and Regional use UTF-8:
  - Ted inserts and shows typed Unicode text;
  - the Terminal shows UTF-8 output and sends UTF-8 input;
  - the file selector shows and accepts UTF-8 file names.

  Editable AES fields of Atari programs now also accept Atari characters
  128–255 typed through a layout.

## Earlier releases through v1.0.8

- Application popup menu separators now use the same seven-pixel height as
  the desktop system menu, including their layout and hit-test regions.

- File selectors keep symlinked folders visible and navigable with any file
  filter and in folder/location selection. The classic `*.*` all-files filter
  now includes Linux filenames without an extension.

- Native colour overlays no longer draw over open menus. gemd now treats the
  menu bar, an open drop-down and the system popup as occluding every
  overlay, and updates overlays as soon as a menu opens or closes.

- Redrew Home directly on its native 32x32 pixel grid: a flat house with a
  bold roof, clean window and door, and a one-pixel white outer contour.

- Application artwork can be placed under `share/<app>/` when assembling a
  distribution. Gemscape, Clock and Maestro search XDG and installed application
  directories, then retain the shared-resource and development fallbacks.
  The current build/package output is unchanged.

- Open and Save dialogs now have an editable Filter field supporting patterns
  such as `*.txt;*.md`. Folder selection has no filter. All selectors omit the
  window scrollbar; file-pane arrows appear only for lists that do not fit.

- Rasta now follows the latest upstream `main` on every build and compiles
  locally inside Docker. Builds require GitHub access to check for updates.
  Removed GEM's framebuffer patch because upstream includes the fix and tests.

- Fixed a Rasta startup race that could leave the screen black until pointer
  movement revealed small patches of the desktop. Viewer configuration now
  preserves existing framebuffer pixels and skips identical requests. GEM
  uses the upstream fix and tests delayed/repeated configuration.

- Removed offset shadows from the shaded application and location icons,
  retaining their outlines. Home has an opaque black roof with a white
  outline. Terminal and Disk retain their original artwork. Generated
  resources and Desktop's built-in folder/program icons match the artwork.
  All 21 approved icons now build and install as individual `.rsc` files,
  including the generic Desktop icons and Blaise, Fyodor and Isaac artwork.

- Added matching 32x32 monochrome artwork for Home, Programs, Documents and
  Library in `samples/data/artwork/icons/`. The normal build generates their
  icon resources in `bin/resources/icons/` and installs them in
  `share/gem/icons/` alongside the program icons.
  Desktop shortcuts and File Manager select them by folder name, regardless
  of ASCII case, while preserving exact-name custom icon overrides.

- Desktop icons can be dragged. They snap to the icon grid and keep their
  position across restarts (`desktop-icons.cfg`). Moving one leaves its cell
  empty; the other icons stay where they are.

- Closing Rasta during a VS Code debug session now ends gemd and the session;
  GDB no longer pauses on the SIGTERM sent at shutdown.

- Atari programs run through Stout repaint windows moved or enlarged beyond
  the first 640x400 pixels. Stout now reports the host desktop work area to
  `wind_get(0, WF_WORKXYWH)`; screen memory and VDI extents stay 640x400.

- `.txt`, `.md` and `.pdf` files have their own File Manager and desktop icons
  (`icons/.txt.rsc` and so on), built from `samples/data/artwork/icons/`.

- The File Manager right-click menu groups its commands with separators.

- Ted shows the I-beam pointer over text and draws Markdown `#` to `######`
  heading lines in bold. The VDI now renders thickened text (`vst_effects`
  bit 0).

- File Manager's File menu and right-click menu have `Add to Desktop`. It
  places the selected folders, disk images, programs and documents on the
  desktop. Programs launch and documents open with their associated
  application, and `Remove Location...` or Delete removes them again.
  Adding any location no longer hides the Trash icon until Desktop restarts.

- Icons can be assigned by file extension. An icon whose name starts with a
  dot, such as `icons/.txt.rsc`, is used for every `.txt` file in File
  Manager and Trash, regardless of case (`README.TXT` too). An icon named
  after the entry itself still takes precedence; folders are unaffected.

- The three-line system menu now stays open after a click, like application
  menus. Click an entry to choose it, or click elsewhere to close the menu.
  Pressing, dragging to an entry and releasing still works. It is part of the
  menu bar: moving right from it opens the next title, such as Desk, and
  moving back from an application menu reopens it.

- Windows no longer open or move under the menu bar. Programs that request a
  position over the bar, such as the Clock and Atari programs started through
  Stout, open with their title bar just below it.

- Gemscape waits up to ten seconds for a closing Gemscape to release the
  browser profile instead of failing an immediate relaunch. The startup alert
  now gives the actual reason (profile in use, profile not creatable, or
  browser engine failure) rather than always suggesting the profile is in use.

- Moving a browser or document window no longer leaves stale page pixels in
  the area it uncovered until the pointer passes over it. gemd moves overlays
  with their window before repainting, and the Linux presenter now repaints
  areas an overlay leaves, hides or exposes.

- Scrollbar-free resizable windows use a one-pixel bottom/right border.
  The work area reaches that border without a gutter, inner frame or
  L-shaped corner strokes. AES retains native sizing on the corner border;
  windows with scrollbars retain their existing chrome.

- Rejected menu replacements (including negative RPC status) preserve the
  active client tree. Menu labels are rejected when oversized or unterminated
  instead of silently shortened; bounded iterative graph validation avoids
  recursion and rejects malformed input before dispatch.

- Desktop, File Manager and Trash look in the shared icon directory before
  using built-in folder, disk, document, program or trash artwork. Files
  supports `filemanager.rsc`; browser folders and documents also support
  icons named after their entries. Missing or invalid resources fall back
  to the common type icon, then the built-in image.

- Menu bars sent through gemd may hold 256 objects and 256 titles and entries
  (was 64 and 32), enough for a full application menu. Previously a larger
  menu was cut short and silently refused, leaving no menu bar. `menu_bar()`
  now returns 0 for a tree over the limits and keeps the current bar. The
  private RPC protocol is now version 3; rebuild clients with the server.

- Desktop starts empty apart from Trash. The Files, Gemscape and Terminal
  launchers appear only with `[desktop] show_launchers = true` in
  `desktop.cfg`.

- Desktop launchers and executable entries in File Manager windows show a
  program's own icon when an icon-only `<name>.rsc` (made by `resgen icons`
  from 32x32 monochrome artwork) is in the icon directory: `share/gem/icons/`
  of the installation, `~/.local/share/gem/icons/` for the user, or
  `GEM_RESOURCE_DIR/icons/`. The name is the program's file name without its
  extension. Icons beside the program are no longer used. Gemscape, Terminal,
  Clock, Calculator, Gemread and Ted now ship with such icons; artwork for the
  planned Fyodor, Isaac and Blaise applications is included.

- `graf_handle()` now reports the character cell of the font that the AES
  draws object text in (8x16 with the standard system font) instead of a fixed
  6x8 cell, so dialogs sized from it no longer come out too small. Menu trees
  written in character units keep the 6x8 grid, and Stout's Atari metrics are
  unchanged.

- Pushing a `vX.Y.Z` tag builds the hosted and native runtime packages (gemd,
  GEM libraries and all bundled applications) on GitHub Actions and publishes
  them as release archives with SHA-256 checksums.

- Ted replaces its in-window text buttons with 16×16 command icons and the
  shared Gemscape/Gemread toolbar and status-bar layout. Drawing and hit targets
  follow resizing; disabled actions are dimmed and icon hints use the status bar.

- File Manager context menus retain all four borders. Naming prompts, alerts,
  browser/reader settings and website dialogs use titled movable windows,
  parent-relative placement and standard window borders. Classic untitled forms
  retain their double enclosure; titled dialogs have no additional inner frame.
- Animated browser overlays respect dialog coverage and window shadows;
  moving settings preserves its contents while the page continues repainting.
- PDF and supported document extensions default to Gemread; `.text`, `.txt`,
  Markdown, CSV and log files default to the new lightweight Ted editor.
  Explicit Desktop associations continue to override these defaults.
- Desktop starts without a Terminal window. Its Terminal icon launches the
  shell on demand; F5 continues to use `make run` and `make stop`.
- Gemread's three-line menu icon is visible. Its page counter, View menu and
  Ctrl+G open a validated Go to Page dialog.
- Ted provides New/Open/Save/Save As, mouse/keyboard selection, Cut/Copy/Paste,
  single-step Undo/Redo, scrolling, atomic saves and unsaved-change confirmation.

- Runtime packages now contain only their applications, shared dependencies,
  used resources and notices. SDK files, unused Clock artwork, sample disks and
  extracted assets are excluded. Native packages omit the hosted viewer/backend.
- CEF resources are stored once, only the configured UI locale is shipped, and
  staged executables/libraries are stripped without changing development builds.
  Added missing Gemscape toolbar artwork and dependency/Chromium notices.
- Package/SDK exports remove stale generated files. Acceptance checks cover
  exact runtime contents, relocated ELF closure, installed applications and
  standalone sample builds against a relocated SDK.

- Standardized Linux installation with GNUInstallDirs, `make package` and
  `make install PREFIX=... DESTDIR=...`. Installed programs find their libraries,
  resources and private CEF runtime without a build checkout.
- Docker/F5 now share the host's XDG GEM settings, data, HTTP cache and logs;
  runtime files use a private per-user tmpfs. Legacy checkout settings/profile
  data are copied forward without overwriting existing user settings.

- File Manager and Trash now share a right-click menu and file clipboard, with
  rename, cut/copy/paste, folder creation, text/Markdown/HTML/CSV templates and
  selection shortcuts. Trash supports multi-item restore and permanent delete;
  cut out removes Trash metadata. Existing destination names are preserved.
- Added File Manager and Gemscape quick-launch desktop icons using placeholder
  artwork, while preserving configured locations and Trash placement.
- Gemread now has File/View menus, document shortcuts and tabbed Display/Files
  settings for fit mode, zoom, thumbnails, smoothing and remembered folders.
  Settings apply immediately on Save and persist across launches.

- Restored the line beneath Gemscape's address field and silenced routine
  Chromium startup diagnostics. Set `GEMSCAPE_DEBUG=1` for detailed CEF logs;
  fatal diagnostics and application errors remain available normally.

- Gemscape now has address caret/selection editing, browser input and dropdowns,
  native website dialogs, history/loading controls, and native scrollbars that
  follow dynamic page dimensions and zoom.
- Added Gemscape's General, Privacy and Advanced settings, persistent profiles,
  cookie controls, memory-only browsing and confirmed cookie/cache/site-data
  clearing. Profiles and preferences survive `make stop`.
- Fixed GEM's `WF_TOP` query so focused windows receive keyboard input, and
  corrected CEF object ownership during scrolling and shutdown.

- Fixed F5 closing Rasta immediately: VS Code now uses its remote pipe
  transport, so container GDB no longer receives an inaccessible host terminal.
  The Make startup/shutdown tasks remain in place.

- F5 now uses `make run DEBUG=1` for build/session preparation and `make stop`
  when debugging ends, sharing the command-line lifecycle while GDB launches gemd.

- Docker sessions now provide account/group names for the invoking UID/GID
  and a writable private home, fixing Terminal's missing-name prompt and
  `groups: cannot find name` startup warning.
- Read the runtime hostname directly from the kernel, avoiding the host
  `hostname` command's AppProtection preload warning during Docker startup.

- Nested test/sample Makefiles and direct test scripts now use Docker too.
  A checkout-wide lock makes overlapping build/test invocations wait instead
  of overwriting shared binaries, sockets, framebuffers and reports.
- `make run` and VS Code F5 now run Rasta, gemd, applications and GDB in the
  Wischner Docker runtime, with the current graphical display forwarded.
  `make stop` removes this checkout's interactive container.
- Fixed standalone MSA sample builds: the SDK now exports disk-library
  headers and the samples import their matching libraries.

- Added the complete GNU GPL version 2 license and licensed project-owned
  code under GPL-2.0-or-later. SDK and native package exports include the
  license. Gemread and third-party licensing remain unchanged.

- Gemscape now renders its CEF browser with the headless software backend,
  so page display and input work without an X/Wayland server or GPU.
- File-selector paths and labels now fit the active font's measured width,
  preventing long text from drawing through field borders.
- Fixed full-suite prerequisites: generated PDF fixtures replace the optional
  Atari manual, the window-host regression receives its font resources, and
  reviewed chooser references exclude host-specific paths and mount listings.
  Added startup coverage for Rasta's framebuffer and display negotiation.

- All root Make build, test and audit targets now use the Wischner SDL Docker
  toolchain by default, matching F5. Host compiler and SDL2 development packages
  are no longer needed. Rasta and GEM executables remain in `bin/` for direct
  host execution; cached build products live in `build/container-sdl/`.

- Resizable windows without frame scroll controls use a thin right/bottom
  frame instead of empty scrollbar strips. Drag the L-shaped bottom-right
  grip to resize; client clicks stay inside the application. Windows with
  frame scroll controls retain their existing chrome and geometry.

- Background window name/info changes repaint only visible text chrome.
  A disassembly title updating behind another window can no longer draw its
  scrollbar through the foreground window. Standard AES APIs are unchanged.

- Initialize the pie-slice scratch coordinates explicitly, removing GCC
  optimized-build diagnostics without suppressing warnings or changing VDI APIs.

- Added an opt-in hosted physical-key extension in `<gem/input.h>` for
  emulators: real press/release packets and focus/overflow reset, with
  client-owned keyboard shortcut routing. Standard AES APIs and MU_KEYBD
  application behavior remain unchanged; use matching libgem/gemd builds.

- F5 now builds with the `wischner/gcc-x86_64-linux-sdl:1.3.0` Docker
  toolchain, keeping executables in `bin/` for the host debugger. The container
  helper accepts image, build-directory and output-directory overrides.

- Added `make rasta` to prepare the cached Rasta viewer separately. Normal
  builds now recheck its outputs incrementally and restore missing binaries
  before running tests, without repeating the download.

_Updated 2026-09-25._

- Clean GCC builds now complete without project, test or downloaded-dependency
  warnings; bounded text copies, file-selector history, window-title geometry,
  font names and child-shell directory changes are checked explicitly.

- CEF is now a pinned, checksum-verified build dependency cached under
  `build/deps` instead of a 1.5 GiB extracted binary tree in the repository.

- Gemscape CEF overlays now follow AES window stacking: they are hidden while
  another GEM window is on top and restored when Gemscape is raised. Overlay
  movement repaints the old location, and CEF is notified about content-size
  changes during resize.
- Gemscape hides the browser's native scrollbar and keeps the GEM frame and
  status bands outside the browser content area.
- Gemscape now preserves every printable punctuation key when forwarding GEM
  keyboard input to CEF, including period, and keeps the software GEM pointer
  visible above opaque browser pixels.

![What's new: GEM File Manager and Grok running in the VT100 Terminal](docs/images/screenshots/gem_desktop_2026_09_12.png)

### Added

- Added bidirectional classic `DESKTOP.INF` compatibility to `shel_get()` and
  `shel_put()`. Legacy programs receive a generated DRI/FreeGEM view while
  locations, window state, preferences, accessories, application/file
  associations and unknown records persist as structured `desktop.cfg` data.
  gemd reloads direct `libgemconf` saves and refreshes Desktop; concurrent
  legacy translations are serialized and no real `DESKTOP.INF` is created.

- Moved Gemscape into the bundled applications directory and added Gemread, a
  read-only PDF, XPS/OpenXPS, EPUB, MOBI, FB2, CBZ and CBT viewer with a GEM
  File/Open menu and standard window sliders. Gemread now has a color BGRA
  document surface, fit-to-window resizing, zoom controls, a status bar and a
  clickable multipage thumbnail rail. MuPDF is downloaded once into ignored
  `build/deps` storage and reused by subsequent builds. Gemread is licensed
  AGPL-3.0-or-later, separately from the MIT-licensed GEM core.
- Added reusable application toolbar/status-band layout and drawing controls
  to `libgemctl`; Gemscape and Gemread use the same geometry and rendering.

- Routed Stout, BIOS disk-image loading, PRG/MSA loaders, GEM configuration
  paths, VDI binary resources and font-directory enumeration through the
  platform OS HAL. Host-specific filesystem calls now remain in the platform
  backend.
- Stout now accepts `.PRG`, `.TOS`, `.TTP`, `.APP`, `.GTP` and `.ACC` images,
  builds a TOS basepage and command tail, searches platform accessory paths,
  and starts or reuses the GEM Terminal for guest console input/output.
- Added platform `AUTO` startup search locations alongside accessory paths;
  bare startup-program names can resolve from configured `auto/` directories.
- Split Stout's BIOS, XBIOS and GEMDOS services into `lib/stout/tos/` and
  added GEMDOS console, drive, DTA/search, file-handle, memory, directory,
  rename/delete and process-termination services.
- Added writable raw-ST drive support to Stout. GEMDOS file create/open,
  read/write/seek/close, delete, rename and directory operations now persist
  through both FAT12 copies with atomic image replacement. Relative paths stay
  on the drive containing the launched program, and the Tempus and Outside
  self-extractors now unpack nested files and original timestamps back into a
  mounted A: image.
- Fixed the file selector scrollbar thumb and drag/track interaction.
- Replaced the file selector's custom scrollbar with the standard GEM window
  scrollbar (`UPARROW`, `DNARROW`, `VSLIDE`) in all selector modes.
- Extended Stout's mounted-drive services with BIOS `Getbpb`, `Rwabs`,
  `Mediach`, `Drvmap` and XBIOS `Floprd` and `Flopwr`
  handling. F5 now launches the guest with the bundled MSA mounted.
- Added a GEM Terminal console bridge for Stout BIOS/GEMDOS stdin and stdout.
- Fixed disk-image location selection so the selected `.ST`/`.MSA` filename is
  retained instead of saving only its containing directory.

- Moved the reusable FAT12, MSA, PRG, Musashi and Stout implementations into
  `lib/`; `libstout` provides shared writable raw-ST and read-only MSA access.
- Added configured `.ST`/`.MSA` locations. The selector accepts either a
  directory or disk image, images use the disk icon and FAT12 browser, and
  Stout services BIOS `Rwabs` and XBIOS `Floprd` reads from a mounted image.

- Desktop folder icons now come only from configured `[locations]` entries;
  mounted volumes, root and the automatic Workspace folder are no longer added.

- Added the always-available `Add Location...` and `Remove Location...`
  system-menu commands. Remove operates on the selected configured folder
  icon, and is separated from Shutdown.
- Moved configured-location ownership into gemd. Desktop publishes the
  selected location, while gemd handles location RPCs, persistence, Delete-key
  confirmation and refresh notifications.
- Added statically linked `libgemconf`, a small XDG/INI configuration API for
  independent files such as `gem.cfg`, `desktop.cfg` and `clock.cfg`. Desktop
  settings control mounted volumes and Trash, while `[locations]`
  entries provide persistent folder shortcuts.
- Added modern GEM-styled open, save and directory selectors with Locations,
  path/history navigation, file type and size columns, filename editing and
  save-overwrite confirmation. Existing `fsel_input()` callers keep the same
  ABI, and `fsel_exinput()` now opens the same selector with its requested
  title; `fsel_save()` and `fsel_directory()` expose the additional modes.

- Implemented a Desktop Trash Can following the freedesktop Linux Trash
  convention. Home-volume items use `$XDG_DATA_HOME/Trash` or
  `$HOME/.local/share/Trash`; other volumes use `.Trash-$UID`. Each item has a
  percent-encoded `.trashinfo` record containing its original path and deletion
  time.
- Added moving files and non-empty directories to Trash, restoring them to
  their original locations, collision-safe restore names, permanent deletion
  and confirmed Empty Trash. Cross-filesystem moves use the portable OS layer
  and preserve symbolic-link containment.
- Implemented a DEC VT100-compatible Terminal parser and screen model. It
  supports cursor addressing, erase and insertion operations, scrolling
  regions, origin and autowrap modes, tabs, saved cursor state, primary and
  alternate screens, DEC line drawing, device/status reports, and bold,
  underline and reverse-video attributes.
- Added terminal input sequences for cursor, editing and function keys, plus
  application cursor-key mode. The PTY is resized with the GEM window and
  advertises `TERM=vt100` to child programs.
- Added safe handling for modern terminal control strings and UTF-8 box-drawing
  fallbacks. Host VTE, Kitty and color-terminal variables are removed from the
  child environment so applications do not enable capabilities GEM Terminal
  did not advertise.

### Changed

- The VS Code F5 Rasta session now opens a Full HD 1920×1080 GEM desktop and
  hides the Linux cursor over Rasta so only GEM's cursor is visible.
- F5 startup now waits for gemd to complete the Full HD Desktop redraw before
  launching Terminal, preventing an intermittent startup shutdown caused by
  Terminal's connection timeout.
- Added presenter-only BGRA overlay transport and compositing for Rasta and
  Linux. Gemscape now exercises a chunked color content pane without changing
  GEM/VDI monochrome surfaces; Rasta runs display-ready BGRA32 with inverse
  disabled.

- Switched the hosted Rasta backend to its 32-bit BGRA framebuffer mode. VDI
  remains monochrome: its packed shadow is expanded to opaque black/white
  pixels, leaving room for later CEF/Chrome content without changing GEM color
  semantics.

- Expanded File Manager list view with Name, Date, Size and Type columns, a
  fixed header and a file/folder-count status bar. Its
  list text uses the GEM system font; icon captions retain the small icon font.
- Normal F5 startup now launches only Desktop and Terminal. The all-samples
  session remains an explicit integration test.
- Fixed File Manager single-click handling so a second click can open a
  directory, and added launch support for `.TOS` and the other Atari program
  suffixes. Programs inside mounted `.ST`/`.MSA` images are now passed to
  Stout with the image mounted as drive A:.
- Fixed raw Atari ST floppy images whose BPB uses the native zero-reserved-
  sector convention; they now open correctly in File Manager.
- Implemented XBIOS `Supexec` (opcode 38), allowing mounted-drive programs
  such as GNU Chess to execute supervisor callbacks under Stout.
- Guarded `Supexec` callback targets so invalid program pointers cannot jump
  into the TOS basepage and get reported as illegal 68000 instructions.
- Promoted Stout from the independent samples to `src/apps/`; it now builds as
  `bin/apps/stout` and is included in the native Gemix package. Interactive
  guests run without an arbitrary cycle cutoff by default, while
  `STOUT_MAX_CYCLES` can still bound diagnostic runs.
- Made Stout's Musashi callback routing explicit for GEMDOS trap #1, AES/VDI
  trap #2, BIOS trap #13 and XBIOS trap #14, with real guest-vector regression
  coverage for each route.
- Fixed Stout's TOS basepage field layout and initial stack argument, preserved
  the caller-owned trap stack, and ended Musashi's current timeslice on process
  termination. Relocatable self-extracting `.TOS` startup code now runs without
  corrupting its return stack.
- Promoted Desktop, Terminal, Clock and Calculator from independent samples to
  bundled applications under `src/apps/`; their integrated binaries now live
  in `bin/apps/`.
- Popup items use balanced left and right margins with a dedicated checkmark
  gutter.

### Fixed

- Custom `form_dial`/`form_do` dialogs are now modal only to their owning
  application. Other applications can receive input and continue issuing
  drawing and event requests; recursive polling of an already active request
  is guarded, fixing the gemd crash triggered by starting another application
  while QIndex 1.6 was open. Standard alerts and file selectors remain global
  synchronous panels. Custom forms also participate in the shared z-order and
  retain their live tree while `form_do` waits, so a covering window clips the
  form and closing that window reconstructs the exposed form exactly.
- Stout's legacy TEDINFO bridge now follows classic AES object geometry:
  unboxed text begins at the declared x-coordinate, boxed text uses its border
  thickness, and only whole characters that fit the inner rectangle are drawn.
  This fixes QIndex's exact-width percentage fields without changing native
  hosted applications.
- Stout's AES `graf_handle` adapter now reports the Atari high-resolution
  8x16 character cell without changing hosted AES metrics. TEDINFO objects
  honor the Atari 6x6 `SMALL` metrics in embedded resources such as QIndex 1.6,
  while Desktop and File Manager icon labels retain their established unscaled
  `SMALL` face. Stout `form_center` also reserves the 19-pixel high-resolution
  menu strip instead of placing the top of tall dialogs underneath it.
- The Rasta VDI startup handshake now waits for subscriber-driven framebuffer
  reconfiguration before its first remap and present, closing an intermittent
  gemd SIGBUS race during Desktop startup.
- Stout now distinguishes launched applications from desk accessories through
  the basepage parent field. Added the BIOS `Setexc`, XBIOS `Setpalette`,
  `Setcolor`, `Keytbl`, `Setprt` and `Blitmode`, VDI text-attribute and
  `vq_gdos` probes, plus AES `appl_find`, `objc_change` and `shel_find` used by
  QIndex and GEMBench; standard XBIOS floppy argument offsets are now decoded
  correctly. QIndex reaches and responds to its dialog, GEMBench no longer
  falls into the illegal-opcode path, and GMap's Quit flow completes after its
  own final information dialog is dismissed.
- Stout now starts mounted-disk programs in their containing A: directory and
  implements A: `Dsetpath`, `Dgetpath`, `Fsfirst` and `Fsnext`, so programs on
  the Delta and QIndex disks can find relative resources and enumerate sibling
  files. Added classic AES event/resource calls, big-endian `.RSC` relocation,
  AES global resource pointers, GEMDOS `Super`, and the common VDI text calls
  those programs use. GUI guests no longer open a Terminal on startup, and a
  guest `appl_exit` no longer terminates gemd or destabilizes the next client.
- File Manager now applies ordered `desktop.cfg` associations through the real
  AES `shel_write()` command-tail path. `.PRG`, `.TOS`, `.TTP`, `.APP`, `.GTP`
  and `.ACC` default to Stout, with mounted programs receiving both their A:
  path and source image. Classic `form_dial` applications retain input inside
  their dialog, remain above the launching File Manager, and restore the
  covered area if the guest exits unexpectedly without blocking unrelated
  applications.
- Stout now skips optional linker-private symbol records it does not decode,
  while still locating and validating the declared relocation stream. BIOS
  `Kbshift` and XBIOS `Vsync` are routed for programs that poll keyboard state
  once per display interval.
- Stout now runs the extracted TEMPUS demo past startup instead of stopping at
  unsupported XBIOS opcode 3. Added `Physbase`, `Logbase`, `Getrez`,
  `Setscreen`, `Iorec`, `Kbdvbase`, high-resolution Line-A state, classic
  cursor/input-vector VDI calls, endian-safe MFDB raster copies and the AES
  menu/form/object calls used by the demo. BIOS `Drvmap` now reports drive C:
  even when no floppy image is mounted, and AES/VDI dispatch honors the
  low-word trap selector used by 68000 callers.
- Host-launched Stout programs now use their source directory as drive C:
  instead of an empty `.TOS.files` sidecar, and host `Fcreate` securely creates
  missing parent directories. STZip self-extracting `.TOS` files can therefore
  unpack their nested contents after being copied out of a mounted disk. Stout
  now also attaches plain TOS programs to GEM Terminal before execution and
  falls back to standard output when no Terminal is available.
- Stout now places executable text at the mandatory `basepage + 0x100` address
  and applies `Mshrink` to its guest allocator. This prevents STZip's archive
  buffers from being based on an inconsistent process-memory layout.
- Preserved the location-list RPC wire size while adding Desktop preferences,
  preventing a mixed-version Desktop/gemd pair from disconnecting during
  startup.
- Added the `desktop.cfg` `show_hidden` preference, defaulting to false, and
  applied it consistently to Linux, mounted-image, Trash and Add Location file
  lists. Mounted Atari ST images can now be drag-copy sources for files and
  recursive directory trees; they remain read-only for Move and Trash.
- Removed the File Manager's dotted list-row separators. Selected-item drags
  now take precedence over double-click activation once the pointer crosses
  the drag threshold, restoring drag-to-Trash and cross-window drops after an
  item has first been selected. Directory entry paths are preserved before a
  new snapshot replaces the entry array, so navigation no longer stops after
  a few nested folders; mounted-image navigation uses the same safeguard.
- File Manager drag-and-drop now accepts normal filesystem windows as
  destinations instead of recognizing only Trash. Dropping on a folder or a
  window background copies immediately; holding Control moves instead, and
  Shift-click toggles multi-selection. Control-move adds an `M` badge to the
  live drag contour over normal destinations but never over Trash. Recursive
  directory copies do not follow symlinks, collisions are preserved, and every
  affected open window refreshes after a successful operation.
- Fixed Gemread File/Open path assembly so a selected filename replaces the
  selector wildcard instead of being appended after it. Gemread now exposes a
  standard resize handle and clamps its scroll position after resizing.
- Fixed USB-HID scan codes for printable `y`, `k` and `l` being mistaken for
  legacy Enter, Backspace and Tab controls in editable text. File selectors
  now omit dot/OS-hidden entries by default; `fsel_options()` can opt in to
  showing them.
- Gemscape now gives keyboard focus to clicked browser content and forwards
  key events to CEF, while address-bar editing remains active only after an
  address-bar click.
- Fixed Gemread's rejected menu tree, blank first frame, off-screen initial
  scrollbar and swapped MFDB byte order. The File/Open menu, PDF rendering,
  arrow/page scrolling and slider position now have direct/proxy UAT coverage.
- Fixed Gemscape's browser event pump so web buttons, address editing (including
  `y`), Enter navigation and toolbar buttons continue working after the first
  frame. GEM sliders now track and scroll the real web document dimensions.
- Clicking an inactive GEM window's title now runs the complete top-window
  path, restores its client/CEF overlay and requests the exposed repaint.
- Native overlays now recompute occlusion whenever GEM windows open, close,
  move, resize, iconify or change stacking order, and remain hidden while
  their owning window is closed.
- Gemscape now waits for CEF's browser-close callback before global shutdown
  and uses Chromium's direct-exec helper mode to avoid its Linux zygote
  stack-guard failure.
- File selectors now allow typing and editing the toolbar directory path,
  including in Select Folder mode.
- Added the reusable `libgemctl` control library and moved selector text-edit
  behavior into its generic text-edit control.
- Fixed Enter navigation from the selector path field and added an I-beam
  cursor over editable selector fields.
- File Manager drag/drop now distinguishes stationary double-clicks from
  drags, draws the classic icon/title union outline and inverts the Trash title
  while a valid drop remains held over it.
- Successful Trash moves and restores refresh every open File Manager viewing
  an affected directory. Empty Trash remains enabled whenever Trash contains
  items, regardless of which File Manager window is active.
