#!/usr/bin/env python3
"""Check desktop icons and details-view browsing with real Rasta mouse input.

SPDX-License-Identifier: GPL-2.0-or-later
Copyright (C) 2026 tomaz stih.
"""
from pathlib import Path as _Path
import sys as _sys
_sys.path.insert(0, str(_Path(__file__).resolve().parents[3] / "tools/scripts"))
from docker_context import ensure_container
ensure_container()
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from run import Session


def crop(frame, x, y, w, h):
    return bytes((frame[row * 80 + col // 8] >> (7 - col % 8)) & 1
                 for row in range(y, y + h) for col in range(x, x + w))


def double_click(session, x, y):
    session.event(3, x, y)
    for _ in range(2):
        session.event(10, x, y)
        session.event(11, x, y)
    session.event(3, 639, 399)
    session.pause()


def check(session):
    import re
    assets = (Path(__file__).resolve().parents[3] /
              'src/apps/desktop/desktop_assets.c').read_text()
    def words(name):
        body = assets.split('static const UWORD ' + name + '[] = {')[1]
        return [int(v, 16) for v in re.findall(r'0x[0-9a-f]+', body.split('};')[0])]
    def matches(frame, name, x, y):
        mask, data = words(name + '_mask'), words(name + '_data')
        pixels = crop(frame, x, y, 32, 32)
        return all(pixels[row * 32 + col] == bool(data[row * 2 + col // 16] & (0x8000 >> (col % 16)))
                   for row in range(32) for col in range(32)
                   if mask[row * 2 + col // 16] & (0x8000 >> (col % 16)))
    initial = session.frame('desktop_icons')
    positions = [(36 + col * 78, 38 + row * 66)
                 for col in range(7) for row in range(5)]
    folders = [(x, y) for x, y in positions if matches(initial, 'folder', x, y)]
    assert len(folders) == 2, 'Workspace and File Manager icons are missing'
    assert matches(initial, 'prg', 36, 170), 'Gemscape launcher icon is missing'
    # icons/terminal.rsc in the resource directory replaces the standard icon.
    assert matches(initial, 'trash', 36, 236), \
        'Terminal launcher does not show icons/terminal.rsc'
    assert matches(initial, 'trash', 576, 332), 'Trash icon missing'
    x, y = folders[0]
    session.click(x + 16, y + 16)
    session.key(76)  # USB HID Delete.
    remove_alert = session.frame('location_remove_alert')
    assert crop(remove_alert, 180, 150, 280, 90) != \
        crop(initial, 180, 150, 280, 90), 'Delete did not open location confirmation'
    session.key(41)  # Cancel; keep the fixture location for the rest of the test.
    session.pause(.4)
    session.pause(.85)
    session.click(x + 16, y + 16)
    delayed_repeat = session.frame('workspace_delayed_repeat')
    assert crop(delayed_repeat, 220, 40, 400, 245) == \
        crop(initial, 220, 40, 400, 245), \
        'A delayed click on a selected icon opened the file manager'
    session.click(639, 399)
    # The bare desktop keeps the GEM-owned system menu available even though
    # the file-manager titles are hidden. Its first command opens Locations.
    session.event(3, 12, 10)
    session.event(10, 12, 10)
    menu = session.frame('system_menu')
    assert crop(menu, 0, 18, 110, 50) != crop(initial, 0, 18, 110, 50), \
        'System menu did not show Locations and Shutdown'
    session.event(3, 60, 32)
    session.event(11, 60, 32)
    chooser = session.frame('locations_chooser')
    assert crop(chooser, 120, 85, 450, 250) != \
        crop(initial, 120, 85, 450, 250), 'Locations did not open the folder chooser'
    session.key(41)
    dismissed = session.frame('locations_closed')
    assert crop(dismissed, 230, 150, 180, 90) == \
        crop(initial, 230, 150, 180, 90), 'Folder chooser did not cancel cleanly'
    session.pause(.85)
    double_click(session, x + 16, y + 16)
    opened = session.frame('workspace_open')
    assert crop(opened, 240, 42, 280, 16) != crop(initial, 240, 42, 280, 16), 'No file manager title'
    header = crop(opened, 220, 62, 360, 20)
    assert sum(header) < 1500, 'List column header must not be highlighted'
    assert sum(header[-360:]) >= 300, 'List column separator is missing'
    assert all(sum(crop(opened, 220, 82 + row * 18, 360, 18)) < 2000
               for row in range(10)), 'List view preselected an entry'
    assert sum(crop(opened, 220, 262, 360, 1)) >= 300, 'Status separator is missing'
    assert sum(crop(opened, 220, 263, 360, 18)) > 0, 'File count status is missing'
    assert sum(crop(opened, 356, 99, 88, 18)) > 0, 'List date column is empty'
    assert sum(crop(opened, 516, 99, 64, 18)) > 0, 'List type column is empty'
    session.event(3, 52, 10)
    session.event(10, 52, 10)
    populated = session.frame('desk_one_window')
    assert crop(populated, 4, 90, 165, 80) == crop(opened, 4, 90, 165, 80), 'Desk reserves blank rows below its browser entry'
    session.event(3, 630, 380)
    session.event(11, 630, 380)
    session.pause()
    # The system title is part of the bar. After a click opens it, sliding
    # right opens Desk exactly as a direct press would, and sliding back
    # reopens the system popup; one click outside closes the whole bar.
    session.event(3, 12, 10)
    session.event(10, 12, 10)
    session.event(11, 12, 10)
    session.event(3, 30, 10)
    session.event(3, 52, 10)
    handoff = session.frame('system_to_desk')
    assert crop(handoff, 0, 0, 300, 180) == crop(populated, 0, 0, 300, 180), \
        'Sliding from the system menu did not open Desk'
    session.event(3, 12, 10)
    back = session.frame('desk_to_system')
    assert crop(back, 0, 18, 110, 50) != crop(opened, 0, 18, 110, 50), \
        'Sliding back from Desk did not reopen the system menu'
    session.event(3, 630, 380)
    session.event(10, 630, 380)
    session.event(11, 630, 380)
    session.pause()
    restored = session.frame('bar_closed')
    assert crop(restored, 0, 0, 300, 180) == crop(opened, 0, 0, 300, 180), \
        'Closing the menu bar left a popup behind'
    double_click(session, 300, 108)  # First child directory, below header and parent.
    child = session.frame('child_open')
    assert crop(child, 240, 42, 280, 16) != crop(opened, 240, 42, 280, 16), 'Folder navigation did not change title'
    assert crop(child, 240, 100, 280, 140) != crop(opened, 240, 100, 280, 140), 'Directory contents did not change'
    assert sum(crop(child, 356, 100, 88, 18)) > 0, 'File date is not visible in list view'
    assert sum(crop(child, 444, 100, 72, 18)) > 0, 'File size is not visible in list view'
    assert sum(crop(child, 516, 100, 64, 18)) > 0, 'File type is not visible in list view'
    assert sum(crop(child, 220, 82, 360, 2)) == 0, 'List text is not vertically centered'
    assert sum(crop(child, 220, 99, 360, 1)) == 0, \
        'List rows must not have dotted separators'
    first_file = crop(child, 220, 100, 360, 18)
    session.click(590, 272)  # Scroll down one row.
    scrolled = session.frame('list_scrolled')
    assert crop(scrolled, 220, 62, 360, 20) == header, 'List header moved while scrolling'
    assert crop(scrolled, 220, 82, 360, 180) != crop(child, 220, 82, 360, 180), 'List rows did not scroll'
    session.click(470, 70)  # Size column header.
    size_sorted = session.frame('size_sorted')
    assert crop(size_sorted, 220, 100, 360, 18) != first_file, 'Size header did not sort the list'
    assert all(sum(crop(size_sorted, 220, 82 + row * 18, 360, 18)) < 2000
               for row in range(10)), 'Sorting preselected a list entry'
    double_click(session, 300, 90)  # Parent row below the list header.
    parent = session.frame('parent_open')
    assert crop(parent, 240, 42, 280, 16) == crop(opened, 240, 42, 280, 16), 'Parent navigation failed'
    # While a file manager is open, the File menu is present and drops a popup.
    session.event(3, 104, 10)
    session.event(10, 104, 10)
    file_menu = session.frame('file_menu')
    assert crop(file_menu, 62, 24, 120, 60) != crop(parent, 62, 24, 120, 60), 'File menu did not drop while a file manager is open'
    session.event(11, 104, 10)
    session.pause()
    # The first click leaves click-mode menu tracking; the second activates the
    # closer. Closing the browser also removes its File and Arrange titles.
    session.click(229, 50)
    session.click(229, 50)
    session.pause(.5)
    closed = session.frame('browser_closed')
    assert crop(closed, 240, 42, 280, 220) == crop(initial, 240, 42, 280, 220), 'Desktop was not restored after close'
    # Only the system menu and Options remain on the bare desktop's bar.
    assert crop(closed, 24, 0, 616, 19) == crop(initial, 24, 0, 616, 19), \
        'File menu must be absent once the file manager is closed'
    session.event(3, 78, 10)
    session.event(10, 78, 10)
    options = session.frame('options_menu')
    assert crop(options, 42, 22, 180, 36) != crop(initial, 42, 22, 180, 36), \
        'Options menu did not drop on the bare desktop'
    session.event(11, 78, 10)
    session.event(3, 639, 399)
    session.event(10, 639, 399)
    session.event(11, 639, 399)
    session.pause()
    options_closed = session.frame('options_closed')
    # Below the pointer, which still rests on the Options title.
    assert crop(options_closed, 0, 28, 300, 50) == \
        crop(initial, 0, 28, 300, 50), 'Options menu did not close'
    double_click(session, 52, 120)  # Files launcher.
    launched = session.frame('file_manager_launcher')
    assert crop(launched, 240, 42, 280, 16) == crop(opened, 240, 42, 280, 16), \
        'Files launcher did not open its working directory'
    session.click(229, 50)
    double_click(session, 52, 186)  # Gemscape launcher through AES shell.
    session.wait(lambda: (session.path/'browser-launched').exists(),
                 'Gemscape launcher to execute its resolved program')
    double_click(session, 52, 252)
    session.wait(lambda: (session.path/'terminal-launched').exists(),
                 'Terminal desktop launcher')
    double_click(session, 52, 54)
    double_click(session, 300, 108)  # uat_child directory.
    session.click(260, 70)  # Return to Name sorting after the earlier Size check.
    session.frame('association_files')
    # Names sort before a_small.txt and are safe host files, not executables.
    double_click(session, 300, 108)
    session.wait(lambda: (session.path/'pdf-launched').exists(), 'PDF association')
    assert (session.path/'pdf-launched').read_text() == str(session.path/'uat_child/0 book.PDF')
    double_click(session, 300, 126)
    session.wait(lambda: (session.path/'text-launched').exists(), 'Ted association')
    assert (session.path/'text-launched').read_text() == str(session.path/'uat_child/1 note.text')
    print('PASS desktop file manager shows four list columns, icons, navigation and close')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', choices=('direct', 'proxy'), required=True)
    for name in ('binary', 'gemd', 'artifacts', 'resources', 'resgen'):
        parser.add_argument('--' + name, required=True)
    args = parser.parse_args()
    args.demo, args.capture = 'desktop', True
    session = Session(args)
    session.path = Path(args.artifacts).resolve()/f'desktop_{args.mode}'
    session.path.mkdir(parents=True, exist_ok=True)
    # Session environment was prepared for the original generated path.
    session.env['GEM_RASTA_FRAMEBUFFER'] = str(session.path/'framebuffer')
    session.env['GEMD_SOCKET'] = str(session.path/'socket')
    shutil.rmtree(session.path/'config', ignore_errors=True)
    shutil.rmtree(session.path/'.config', ignore_errors=True)
    config_home = session.path.parent/f'.desktop-config-{args.mode}'
    session.env['XDG_CONFIG_HOME'] = str(config_home)
    config_dir = config_home/'gem'
    config_dir.mkdir(parents=True, exist_ok=True)
    (config_dir/'desktop.cfg').write_text(
        '[desktop]\nshow_trash = true\nshow_hidden = false\n'
        'show_launchers = true\n\n'
        '[locations]\n' + str(session.path) + ' = Workspace\n')
    (session.path/'uat_child').mkdir(exist_ok=True)
    (session.path/'uat_child/0 book.PDF').unlink(missing_ok=True)
    (session.path/'uat_child/1 note.text').unlink(missing_ok=True)
    (session.path/'uat_child'/'marker.txt').write_text('Desktop UAT fixture\n')
    (session.path/'uat_child'/'a_small.txt').write_text('x')
    (session.path/'uat_child'/'z_large.txt').write_bytes(b'x' * 2048)
    for index in range(16):
        (session.path/'uat_child'/f'scroll_{index:02d}.dat').write_text(str(index))
    (session.path/'browser-launched').unlink(missing_ok=True)
    launcher_probe = session.path/'gemscape'
    launcher_probe.write_text('#!/bin/sh\nprintf ready > browser-launched\n')
    launcher_probe.chmod(0o700)
    (session.path/'terminal-launched').unlink(missing_ok=True)
    terminal = session.path/'terminal'
    terminal.write_text('#!/bin/sh\nprintf ready > terminal-launched\ntouch \"uat_child/0 book.PDF\" \"uat_child/1 note.text\"\n')
    terminal.chmod(0o700)
    # Program icons come from <resources>/icons/<program>.rsc. Use a private
    # resource directory so the fixture's icon replaces the shipped ones: the
    # Terminal launcher gets the Trash artwork and Gemscape has no icon.
    # Kept outside the browsed Workspace so its listing is unchanged.
    resources = session.path.parent/(session.path.name + '_resources')
    shutil.rmtree(resources, ignore_errors=True)
    (resources/'icons').mkdir(parents=True)
    for item in Path(session.env['GEM_RESOURCE_DIR']).iterdir():
        if item.name != 'icons':
            (resources/item.name).symlink_to(item.resolve())
    session.env['GEM_RESOURCE_DIR'] = str(resources)
    (session.path/'terminal.rsc').unlink(missing_ok=True)
    subprocess.run([args.resgen, 'icons', '-o', str(resources/'icons/terminal.rsc'),
                    str(Path(__file__).resolve().parents[3] /
                        'samples/data/artwork/icons/TRASH.PNG')],
                   check=True, stdout=subprocess.DEVNULL)
    for program, marker in (('gemread', 'pdf-launched'), ('ted', 'text-launched')):
        (session.path/marker).unlink(missing_ok=True)
        probe = session.path/program
        probe.write_text('#!/bin/sh\nprintf %s "$1" > '+marker+'\n')
        probe.chmod(0o700)
    result = {'passed': False}
    try:
        try:
            session.run()
            check(session)
        finally:
            session.close()
        result['passed'] = True
    except Exception as error:
        result['error'] = str(error)
        raise
    finally:
        (session.path/'result.json').write_text(json.dumps(result, indent=2)+'\n')


if __name__ == '__main__':
    main()
