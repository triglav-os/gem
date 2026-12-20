#!/usr/bin/env python3
"""Exercise the Regional time zone list through GEM and a private TZDIR.

SPDX-License-Identifier: GPL-2.0-or-later
Copyright (C) 2026 tomaz stih
"""
import argparse
import configparser
import json
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / 'tools/scripts'))
from docker_context import ensure_container
ensure_container()
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from run import Session
from gemread import crop, field, type_text


def check(session, config):
    x, y, _, _ = field(session, 1, 5)
    initial = session.frame('system_default')

    def open_list(offset):
        session.click(x + offset, y + 144)
        top = field(session, 0, 10)[0]
        assert top > 1, 'Time zone control did not open the list'
        return field(session, top, 5)[:2]

    def selected(frame, row):
        # The selection inverts the whole row, including its empty right end.
        return all(crop(frame, px + 380, py + 51 + row * 20, 40, 10))

    px, py = open_list(424)  # Arrow.
    assert selected(session.frame('first_page'), 0)
    session.click(px + 151, py + 285)  # Next.
    page = session.frame('second_page')
    assert selected(page, 0)
    session.click(px + 90, py + 77)
    assert selected(session.frame('mouse_selection'), 1)
    session.click(px + 285, py + 285)  # OK changes the draft only.
    assert not config.exists()
    px, py = open_list(200)  # Value.
    assert selected(session.frame('reopened'), 1)
    session.key(75)  # Page Up.
    assert selected(session.frame('page_up'), 0)
    session.key(41)  # Escape keeps the draft.
    px, py = open_list(200)
    assert selected(session.frame('after_cancel'), 1)

    type_text(session, 'bad')
    session.key(40)
    assert field(session, 0, 10)[0] > 1, 'Accepted a non-zone file'
    assert not selected(session.frame('no_match'), 0)
    for _ in range(3):
        session.key(42)
    type_text(session, 'europe')
    assert selected(session.frame('filtered'), 0)
    session.key(81)  # Berlin -> Ljubljana.
    assert selected(session.frame('keyboard_selection'), 1)
    session.key(40)
    assert field(session, 0, 10)[0] == 1
    assert not config.exists()
    draft = session.frame('draft')
    assert crop(initial, x + 144, y + 132, 266, 24) != \
        crop(draft, x + 144, y + 132, 266, 24)
    session.click(x + 260, y + 211)  # Save.
    session.wait(lambda: session.demo.poll() is not None, 'Regional exit')
    assert session.demo.returncode == 0
    parser = configparser.ConfigParser()
    parser.read(config)
    assert parser['regional']['timezone'] == 'Europe/Ljubljana'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('binary', 'gemd', 'artifacts', 'resources'):
        parser.add_argument('--' + name, required=True)
    args = parser.parse_args()
    args.mode, args.demo, args.capture = 'proxy', 'regional', True
    session = Session(args)
    session.path = Path(args.artifacts).resolve() / 'regional_proxy'
    session.path.mkdir(parents=True, exist_ok=True)
    result = {'passed': False}
    try:
        with tempfile.TemporaryDirectory(dir=session.path) as directory:
            base = Path(directory)
            zones = base / 'zones'
            (zones / 'Europe').mkdir(parents=True)
            (zones / 'UTC').write_bytes(b'TZif2-fixture')
            for name in ['Europe/Berlin', 'Europe/Ljubljana'] + \
                    [f'Area/Place_{i:02}' for i in range(10)]:
                path = zones / name
                path.parent.mkdir(exist_ok=True)
                path.symlink_to(zones / 'UTC')
            (zones / 'Bad').write_text('invalid')
            (zones / 'Loop').symlink_to(zones)
            session.env.update(GEM_RASTA_FRAMEBUFFER=str(session.path / 'framebuffer'),
                               GEMD_SOCKET=str(session.path / 'socket'),
                               XDG_CONFIG_HOME=str(base), XDG_CONFIG_DIRS='/missing',
                               TZDIR=str(zones))
            try:
                session.run()
                check(session, base / 'gem/regional.cfg')
            finally:
                session.close()
            result['passed'] = True
    except Exception as error:
        result['error'] = str(error)
        raise
    finally:
        (session.path / 'result.json').write_text(json.dumps(result, indent=2) + '\n')


if __name__ == '__main__':
    main()
