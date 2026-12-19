/*
 * Verifies gemctl single-line editing in both encodings: Atari edits keep
 * one byte per character and accept layout characters 128-255; UTF-8 edits
 * insert typed codepoints and move and delete whole characters.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#include <gem/gemctl.h>

#include <assert.h>
#include <string.h>

enum {
    key_backspace = 0x2a08,
    key_left = 0x5000,
    key_right = 0x4f00,
    key_delete = 0x4c00
};

static void test_atari(void)
{
    char text[8] = "";
    gemctl_text_edit_t edit;

    gemctl_text_edit_init(&edit, text, sizeof(text));
    gemctl_text_edit_focus(&edit, 0);
    assert(gemctl_text_edit_key(&edit, 0x0461) == GEMCTL_TEXT_EDIT_CHANGED);
    /* Atari a-umlaut (0x84) from a German layout is kept as one byte. */
    assert(gemctl_text_edit_key(&edit, 0x3484) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\x84") == 0);
    /* A codepoint the Atari set lacks (c-caron) is ignored. */
    assert(gemctl_text_edit_codepoint(&edit, 0x010du) ==
           GEMCTL_TEXT_EDIT_IGNORED);
    assert(gemctl_text_edit_codepoint(&edit, 0x00e9u) ==
           GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\x84\x82") == 0);
    assert(gemctl_text_edit_key(&edit, key_backspace) ==
           GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\x84") == 0);
}

static void test_utf8(void)
{
    char text[16] = "";
    gemctl_text_edit_t edit;

    gemctl_text_edit_init(&edit, text, sizeof(text));
    gemctl_text_edit_set_utf8(&edit, 1);
    gemctl_text_edit_focus(&edit, 0);
    assert(gemctl_text_edit_key(&edit, 0x0461) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(gemctl_text_edit_codepoint(&edit, 0x010du) ==
           GEMCTL_TEXT_EDIT_CHANGED);
    assert(gemctl_text_edit_codepoint(&edit, 0x20acu) ==
           GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\xc4\x8d\xe2\x82\xac") == 0);
    /* An Atari byte from MU_KEYBD becomes its UTF-8 form. */
    assert(gemctl_text_edit_key(&edit, 0x3484) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\xc4\x8d\xe2\x82\xac\xc3\xa4") == 0);
    /* Caret and deletion step over whole characters. */
    assert(gemctl_text_edit_key(&edit, key_left) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(edit.cursor == 6u);
    assert(gemctl_text_edit_key(&edit, key_left) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(edit.cursor == 3u);
    assert(gemctl_text_edit_key(&edit, key_backspace) ==
           GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\xe2\x82\xac\xc3\xa4") == 0 && edit.cursor == 1u);
    assert(gemctl_text_edit_key(&edit, key_delete) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(strcmp(text, "a\xc3\xa4") == 0);
    assert(gemctl_text_edit_key(&edit, key_right) == GEMCTL_TEXT_EDIT_CHANGED);
    assert(edit.cursor == 3u);
    /* Malformed UTF-8 and characters that do not fit are rejected. */
    assert(gemctl_text_edit_insert(&edit, "\xc3") == GEMCTL_TEXT_EDIT_IGNORED);
    assert(gemctl_text_edit_insert(&edit,
                                   "\xe2\x82\xac\xe2\x82\xac"
                                   "\xe2\x82\xac\xe2\x82\xac"
                                   "\xe2\x82\xac") == GEMCTL_TEXT_EDIT_IGNORED);
    assert(strcmp(text, "a\xc3\xa4") == 0);
}

int main(void)
{
    test_atari();
    test_utf8();
    return 0;
}
