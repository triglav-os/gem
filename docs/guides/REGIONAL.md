# Regional settings, keyboards and characters

GEM keeps the original Atari GEM behaviour by default. Regional support adds
four things on top of it, and the standard AES and VDI calls do not change:

- keyboard layouts built into GEM,
- date, time, number and currency conventions plus a time zone,
- characters outside the Atari ST set, drawn from GNU Unifont,
- an opt-in UTF-8 mode for applications.

## regional.cfg

Settings use the same gemconf files as the rest of GEM (see the
[configuration guide](CONFIGURATION.md)). System defaults go in
`/etc/xdg/gem/regional.cfg` and user settings in
`$HOME/.config/gem/regional.cfg`:

```ini
[regional]
keyboard = si
time = si
numeric = si
currency = si
timezone = Europe/Ljubljana
```

Each convention is either `system` or a preset id:

| Id | Name | Date | Time | Number | Currency | Keyboard |
|---|---|---|---|---|---|---|
| `us` | US English | `12/31/2026` | `09:30 PM` | `1,234.56` | `$1,234.56` | QWERTY |
| `gb` | UK English | `31/12/2026` | `21:30` | `1,234.56` | `£1,234.56` | UK QWERTY |
| `de` | German | `31.12.2026` | `21:30` | `1.234,56` | `1.234,56 €` | QWERTZ |
| `fr` | French | `31/12/2026` | `21:30` | `1 234,56` | `1 234,56 €` | AZERTY |
| `it` | Italian | `31/12/2026` | `21:30` | `1.234,56` | `€1.234,56` | Italian |
| `es` | Spanish | `31/12/2026` | `21:30` | `1.234,56` | `1.234,56 €` | Spanish |
| `si` | Slovenian | `31. 12. 2026` | `21:30` | `1.234,56` | `1.234,56 €` | Slovenian QWERTZ |

With `system`, each setting comes from the host:

- Keyboard: the first built-in layout named in `XKBLAYOUT` in
  `/etc/default/keyboard` or `/etc/vconsole.conf`, otherwise US.
- Date, time, numbers and currency: the C library locale (`LC_TIME`,
  `LC_NUMERIC`, `LC_MONETARY`, `LANG`), if that locale is installed.
  Otherwise ISO dates and a 24-hour clock.
- Time zone: the time zone gemd inherited.

`timezone` must be an IANA zone installed under `$TZDIR` or
`/usr/share/zoneinfo`. Unknown presets and time zones are ignored, and the
setting falls back to `system`.

gemd reads regional.cfg when it starts, and rereads it within 100 ms after
the user file changes. On each read it:

- selects the keyboard layout for every client;
- exports `TZ` (and `LC_TIME`, `LC_NUMERIC` and `LC_MONETARY` when the preset
  locale is installed) to programs that it starts afterwards;
- sends `GEM_MSG_REGIONAL_CHANGED` to UTF-8 applications.

gemd never calls `setlocale()` on itself. Direct-mode programs (those that
link the AES in-process) read regional.cfg once, at `appl_init`.

### Changing the settings

![Regional settings with Slovenian presets and a format preview](../images/screenshots/regional-v1.1.0.png)

There are three ways:

- Choose **Options › Regional settings…** on the Desktop, or run
  **Regional** (`bin/apps/regional`, installed as `regional`). Click a
  convention to step through `system` and the presets; Shift-click steps
  back. Click the time zone or its arrow to [choose a time zone](#choosing-a-time-zone).
  **Save** writes regional.cfg.
- Use the shell command `gem-regional`:
  ```sh
  gem-regional --list                 # presets
  gem-regional                        # current settings and a preview
  gem-regional --set si --timezone Europe/Ljubljana
  gem-regional --keyboard de --currency system
  ```
- Edit the file by hand.

### Choosing a time zone

The list opens with your current setting highlighted. **Host system default**
is the first entry. The remaining entries are installed zone names in
alphabetical order.

![Time zone list with Europe/Ljubljana highlighted](../images/screenshots/time-zone-v1.1.0.png)

- Click a row or use the Up and Down keys. **Previous** and **Next** move
  ten rows at a time, as do Page Up and Page Down.
- Optionally type a city or region in **Filter**. Matching ignores case and
  accepts spaces for underscores, so `new york` finds `America/New_York`.
  Only a listed zone can be selected. With no matches, **OK** is disabled.
- **OK** or Enter returns the selection to Regional Settings. **Cancel** or
  Escape keeps the previous choice. Click **Save** in Regional Settings to
  apply the change.

Regional reads the zone database each time you open the list. It skips
duplicate `posix` and `right` trees and system files such as `localtime`.
It keeps a valid previously configured alias visible. If no zone data is
installed, you can still choose **Host system default**.

### Where the conventions apply

- **Desktop:** list-view dates. A running Desktop also switches to a new
  time zone.
- **Calculator:** shows the decimal separator, and accepts both `.` and `,`
  from the keyboard.
- **DESKTOP.INF `#E` and TOS:** if `desktop.cfg` sets no `date_format` or
  `time_format`, they follow the `time` preset.

## Keyboard layouts

The layouts are compiled into GEM: `us`, `gb`, `de`, `fr`, `it`, `es` and
`si`. GEM needs no X server and no xkb library. Both backends (evdev and
Rasta) translate physical keys by USB usage through the same tables.

- Shift and Caps Lock work as on the physical keyboard. On layouts that have
  AltGr, right Alt is AltGr. On US, right Alt stays Alt.
- Dead keys compose with the next letter. For example, Slovenian
  AltGr+2 (caron) then `c` gives `č`. Pressing the dead key twice, or then
  Space, gives the accent itself. A letter that does not compose gives the
  accent followed by the letter.
- The key word stays `scan << 8 | character`. Scan codes are USB usages.
  The character byte is the Atari ST form of the typed character, or 0 when
  the Atari set lacks it (for example `č`). US input gives the same key
  words as before.
- Stout gives Atari programs:
  - `Keytbl` tables generated from the active layout;
  - a cookie jar at `_p_cookies` holding `_AKP` (the TOS keyboard country:
    US 0, DE 1, FR 2, UK 3, ES 4, IT 5, Slovenia 26) and `_IDT` (the date
    and time format);
  - `Kbshift`, which returns the host Shift, Ctrl, Alt and Caps Lock state.

## Characters and fonts

The resident GEM fonts are not modified. This includes `AtariSTHigh.fnt`,
with all 256 Atari ST characters.

[GNU Unifont](https://unifoundry.com/unifont/) 17.0.03 is a separate
fallback:

- At build time it is downloaded once into `build/deps/downloads` and its
  SHA-256 is checked.
- `resgen unifont` converts it to `share/gem/fonts/unifont.ugf`: 57,086
  Basic Multilingual Plane glyphs, 8x16 or 16x16 pixels each.
- The VDI loads the file the first time it is needed. Any program that draws
  in UTF-8 has its own loaded copy, about 2 MiB.
- Configure with `-DGEM_UNIFONT=OFF` to build offline without the fallback.
- Unifont is dual-licensed: GPL-2.0-or-later with the font embedding
  exception, or SIL OFL 1.1. See `docs/licenses/UNIFONT.txt`, which is
  installed as `share/licenses/unifont/UNIFONT.txt`.

How each character is drawn:

- **Atari applications (the default):** text is drawn byte by byte exactly as
  before. A byte the font lacks becomes `?`.
- **UTF-8 applications:**
  1. A character in the Atari ST set comes from the current GEM font, so it
     looks the same as before.
  2. Otherwise it comes from Unifont, scaled to the font cell. Wide glyphs
     take two cells.
  3. Otherwise it becomes `?`.

  Malformed UTF-8 bytes are shown as Atari characters.

The AES picks the encoding for each piece of text:

- window titles and info lines use the window owner's mode;
- the menu bar and its drop-downs use the menu owner's mode;
- the file selector always uses UTF-8, because Linux file names are UTF-8.

## UTF-8 applications (`gem/text.h`)

```c
#include <gem/text.h>

if (gem_text_mode(GEM_TEXT_UTF8) == GEM_TEXT_UTF8) {
    /* VDI and AES text of this application is UTF-8 */
}
```

`gem_text_mode` returns the mode now in effect. A gemd without this extension
rejects the request, and the application stays in `GEM_TEXT_ATARI`. Lengths
in AES and VDI calls are always byte counts. In UTF-8 mode, the `character`
argument of `vqt_width` is a Unicode codepoint.

Typing a non-ASCII character is reported as an AES message, not a key event.
A UTF-8 application that waits for `MU_MESAG` receives `GEM_MSG_TEXT`
(0x7f30) in place of that press's `MU_KEYBD` or `GEM_MU_KEY` press event:

| Word | Contents |
|---|---|
| `msg[3]` | Standard key word (`scan << 8 \| Atari byte`) |
| `msg[4]` | `K_*` modifier state |
| `msg[5]`, `msg[6]` | Codepoint, high and low 16 bits (`GEM_TEXT_CODEPOINT(msg)`) |

ASCII, control keys and Ctrl/Alt shortcuts still arrive as standard events.

Fields edited by the AES are UTF-8 in UTF-8 applications. This covers
`form_do`, `objc_edit` and the file selector, as well as gemctl edits that
call `gemctl_text_edit_set_utf8` and `gemctl_prompt`. The caret moves, and
characters are deleted, a whole character at a time. A character is inserted
only if all of its bytes fit within `te_txtlen`.

In Atari applications, editable fields now also accept Atari characters
128–255, as typed through a layout.

`GEM_MSG_REGIONAL_CHANGED` (0x7f31) tells UTF-8 applications to reread their
settings with the `gem/regional.h` functions, for example
`gem_regional_format_date` or `gem_regional_decimal_point`. Programs that use
`gem/regional.h` link `gemregional` and `gemconf`; the charset helpers in
`gem/charset.h` are in `gemtext`. All three libraries are included in the SDK.

Desktop, Ted, Terminal, Network and Regional request UTF-8. `gemctl_prompt`
follows whatever mode the calling application is in.

- Ted inserts and draws typed Unicode text.
- The Terminal sends UTF-8 to the shell. If no UTF-8 locale is configured it
  sets `LC_CTYPE=C.UTF-8`, and it shows UTF-8 output.

## Limits

- Unifont covers only the Basic Multilingual Plane. The Terminal stores BMP
  codepoints and shows other characters as U+FFFD.
- Ted and the Terminal give every character one cell. Wide glyphs therefore
  overlap the next cell instead of moving the grid.
- Combining marks and right-to-left text are not shaped.
- Layouts beyond the seven built-in ones need new tables in
  `lib/keyboard/layouts.c`.
- Stout builds `Keytbl` and the cookie jar when it starts. Atari programs
  already running do not see later changes.
