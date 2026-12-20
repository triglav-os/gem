# Stout Atari executable runner

[Stout](../../src/apps/stout/main.c) runs Atari `.PRG`, `.TOS`, `.TTP`, `.APP`,
`.GTP` and `.ACC` executables in an emulated 68000 environment and forwards a
limited set of TOS and GEM traps to the hosted system. It is an experimental
runner, not a complete Atari ST or TOS implementation.

The bundled command-line frontend is in `src/apps/stout/`. The reusable runner,
ST/MSA disk access and trap bridge are in `lib/stout/`; GEMDOS, BIOS
and XBIOS services are split under `lib/stout/tos/`. The PRG loader is in
`lib/prg/`, with its public interface in `include/prg/`. The Musashi recipe and
patch are in `lib/musashi/`; the pinned upstream source is fetched into the
ignored build tree. See [cached Musashi](../guides/SAMPLES.md#cached-musashi-dependency).

Musashi calls `stout_handle_trap()` for every guest trap instruction. Stout
routes trap #1 to GEMDOS, #2 to AES or VDI, #13 to BIOS and #14 to XBIOS.
It also installs a minimal Line-A exception entry for the initialization,
line, fill and pointer operations used by existing high-resolution programs.
Guest programs use Atari window field numbers (`WF_WORKXYWH` = 4 and
`WF_CURRXYWH` = 5); the AES bridge translates them to the hosted selectors,
which number the outer frame 4 and work area 5. The `security_guest` integration
test executes real 68000 calls through all four system vectors and also checks
malformed VDI array bounds.

Stout selects the [classic window frame](../guides/HOSTED_DEVELOPMENT.md#compact-resizable-frames)
for guest programs. The size box of a window without scroll bars stays
outside the client area. Stout also initializes `Keytbl`, `_AKP` and `_IDT`
from [regional settings](../guides/REGIONAL.md) at startup. Restart an Atari
program to pick up a changed keyboard table or cookie.

The emulated process uses the standard contiguous TOS layout: its text begins
at `basepage + 0x100`, followed by data and BSS. `Mshrink` validates that block
and establishes the first address available to `Malloc`, so startup libraries
and self-extractors see the memory topology expected on an Atari ST.
Launched `.PRG`, `.APP`, `.GTP`, `.TOS` and `.TTP` programs receive a stable
synthetic parent basepage, while `.ACC` guests retain a null parent. Historical
runtimes can therefore select their application or accessory startup path in
the same way they do under TOS.
GEMDOS `Super` changes the emulated supervisor state and returns a stable
supervisor-stack token; it does not grant host privileges.
Optional 14-byte DRI/GST symbols are decoded when present. Other linker-private
symbol layouts are skipped using the byte count in the executable header, so
they do not prevent the following relocation stream from being applied.

Stout presents a monochrome 640x400 Atari screen at the top of guest RAM.
That geometry applies to screen memory, Line-A and VDI workstation extents.
Guest windows are host AES windows, so `wind_get(0, WF_WORKXYWH)` reports the
host desktop work area below the menu bar. Programs that clip redraws to the
desktop, such as the bundled demo, then repaint windows moved or resized
beyond the first 640x400 pixels.
XBIOS `Physbase`, `Logbase`, `Getrez` and `Setscreen` expose that screen,
`Setpalette` and `Setcolor` retain the guest palette, `Iorec`, `Kbdvbase` and
`Keytbl` return stable guest-memory records, and `Supexec` temporarily enters
validated guest callbacks. `Setprt` retains the classic printer configuration,
`Blitmode` reports that no hardware blitter is installed,
`Vsync` yields for one hosted display interval, and BIOS `Kbshift` reports the
hosted modifier state (zero until the input backend exposes modifier queries).
BIOS `Setexc` supports vector inquiry and replacement, and the direct trap #2
`vq_gdos` probe reports that no GDOS extension is installed. The VDI bridge
translates MFDB headers and big-endian bitmap words for raster copies, and
accepts the classic cursor, text-attribute and input-vector calls used by
existing applications. The AES bridge converts 68k object trees, strings and
text records into hosted objects for menus and dialogs. It also loads
big-endian Atari `.RSC` files, relocates their object, text, icon, bitmap,
string and tree references into guest memory, initializes the AES global
resource pointers, and fixes packed coordinates for embedded resource objects.
The standard keyboard, button, mouse, message and timer event calls are
forwarded to the hosted AES. `appl_find`, `objc_change` and `shel_find` cover
the application lookup, clipped state redraw and guest-drive resource lookup
used by QIndex and GEMBench. Guest callback vectors are retained only as
compatibility state; host input is delivered through AES events rather than by
calling 68k functions from the host VDI.

The root build produces `bin/apps/stout`; the native package installs the same
program as `bin/gemix/bin/stout`. With a matching gemd and display session
running:

```sh
./bin/apps/stout /path/to/program.tos [disk.st|disk.msa] [arguments...]
```

A path beginning `A:/` loads the program from the following disk image. Mounted
raw `.ST` images are drive A: and are writable; compressed `.MSA` images remain
read-only. A program loaded from A: starts with its containing folder as the
drive's current directory, and relative paths resolve from there. `Dsetpath`,
`Dgetpath`, `Fsfirst` and `Fsnext` use the same per-drive state and enumerate
the mounted FAT12 directory rather than the host filesystem. A host-launched
program uses its containing directory as drive C:.
`STOUT_DRIVE_C` can explicitly select a different drive-C root.
`Fcreate`, `Fopen`, `Fread`, `Fwrite`, `Fseek`, `Fclose`, `Fdelete`, `Frename`
and directory creation update either that host tree or FAT12 files and both FAT
copies. Missing parent directories in an `Fcreate` path are created for
compatibility with historical self-extractors, without following host symlinks,
and `Fdatime` preserves their packed FAT timestamps. Each committed FAT update
atomically replaces the mounted raw image, so callers should make a backup when
the original image must remain unchanged.

The `TEMPUS.ST` `TEMPUS.TOS` and `OUTSIDE.TOS` self-extractors are exercised
against a disposable image copy: they create nested directories and persist
their complete output on A:. Their startup also verifies the standard TOS
basepage layout and stack ABI. Trap handlers leave arguments on the guest stack,
as TOS does; guest wrappers remain responsible for removing them.

The extracted `TEMPDEMO.PRG` is also used as a compatibility probe. It now
passes its XBIOS screen and keyboard setup, installs its 131-object menu,
draws its startup form and reaches the AES event loop. This does not imply
complete Atari hardware emulation; direct guest framebuffer writes and guest
VDI callback execution remain outside the hosted bridge.

QIndex 1.6 is checked at its native 320x368 high-resolution resource size.
Its form is centered below the 19-pixel Atari high-resolution menu strip;
guest `IBM` and 6x6 `SMALL` TEDINFOs use classic border, justification and
whole-character fitting rules. Its custom form remains modal to QIndex without
blocking other gemd clients, participates in shared window z-order, and is
reconstructed from its live tree when a covering window exposes it.
GEMBench 4.03 is run from the mounted Delta image and reaches its event loop
without unsupported AES/XBIOS reports or the former illegal-opcode exit.

Set `STOUT_TRACE=1` to trace dispatch. Interactive execution is unlimited by
default and yields between CPU slices. Set `STOUT_MAX_CYCLES` to a positive
decimal value for a bounded diagnostic run; zero also means unlimited.
Stout opens and registers its console bridge before starting `.TOS` and `.TTP`
guests. GUI program types register directly with AES without opening an unused
Terminal; any console output they emit falls back to process standard output.
When no GEM Terminal is available, console output from console guests also
falls back to process standard output.

Unsupported GEMDOS, BIOS, XBIOS, AES, VDI and processor operations are reported
on stderr. The full-session integration check launches a guest and verifies its
gemd connection. The numbered visual UAT scenarios do not establish arbitrary
Atari application compatibility.

An earlier development reference was the
[Atarimania GEM drawing demo](https://www.atarimania.com/demo-atari-st-simple-gem-window-based-drawing-demo_37707.html).
This link records the reference, not a current verified compatibility result.
