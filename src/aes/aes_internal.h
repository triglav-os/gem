/*
 * Declares the private hosted AES runtime state and helper routines
 * shared by the public AES entry points and the internal utility layer.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright (C) 2026 tomaz stih
 */

#ifndef GEM_AES_INTERNAL_H
#define GEM_AES_INTERNAL_H

#include "gem/aes.h"
#include "gem/vdi.h"

#include "platform/hid.h"

#include <stddef.h>

enum {
    AES_MAX_APPS = 16,
    /* Physical input includes modifiers and releases as well as text. */
    AES_APP_INPUT_QUEUE_SIZE = 64,
    /*
     * Shared across every app and message type (WM_REDRAW, WM_TOPPED,
     * WM_MOVED/SIZED, MN_SELECTED, ...) with no per-app reservation --
     * with up to AES_MAX_APPS concurrent apps, 16 total slots left as
     * little as one message of headroom per app, so a single window
     * drag (which can post several WM_SIZED/WM_REDRAW pairs in quick
     * succession) could exhaust it and silently strand other apps'
     * messages. appl_write() has no back-pressure or retry, so a
     * dropped message here was permanently lost. Sized up for real
     * headroom; cost is a few hundred bytes.
     */
    AES_MAX_MESSAGES = 64,
    AES_MAX_WINDOWS = 16,
    AES_MAX_SYSTEM_ITEMS = 6,
    AES_SYSTEM_ITEM_TEXT = 64,
    AES_MAX_MENU_SAVED_REGIONS = 2,
    AES_PATH_LEN = 260,
    AES_DECOR = 8,
    AES_CHAR_WIDTH = 6,
    AES_CHAR_HEIGHT = 8,
    AES_MENU_ITEM_PADDING = 14,
    AES_MENU_TICK_OFFSET = 3,
    AES_MENU_SHORTCUT_GAP = 12
};

typedef struct aes_message {
    WORD used;
    WORD dest;
    uint32_t seq;
    WORD data[8];
} aes_message_t;

typedef struct aes_app {
    WORD used;
    WORD id;
    char name[9];
    OBJECT *menu_tree;
    WORD menu_visible;
    /*
     * This app's own outstanding wind_update(BEG_UPDATE) calls not
     * yet matched by END_UPDATE. aes_state.update_depth is a single global
     * counter shared by every app (gemd can legitimately interleave
     * different apps' BEG/END pairs), so if this app disconnects
     * mid-redraw there is no way to tell how much of the global depth
     * is "owed" to it without tracking each app's own contribution
     * separately. See gemd_cleanup_app.
     */
    WORD update_depth;
    WORD enum_handle;
    WORD enum_stage;
    WORD enum_count;
    WORD enum_index;
    GRECT enum_rects[64];
    gem_hid_event_t input_events[AES_APP_INPUT_QUEUE_SIZE];
    WORD input_event_head;
    WORD input_event_count;
    WORD physical_key_reset;
    WORD physical_key_events;
    /* GEM_TEXT_ATARI unless the client opted into gem/text.h UTF-8. */
    WORD text_mode;
    /* GEM_FRAME_COMPACT unless the client chose gem/frame.h classic. */
    WORD frame_style;
} aes_app_t;

typedef struct aes_system_item {
    WORD used;
    WORD owner;
    char text[AES_SYSTEM_ITEM_TEXT];
} aes_system_item_t;

/* Hosted server cooperation during synchronous panels; absent in direct AES. */
extern int (*aes_wait_hook)(void);
/* gemd routes physical input centrally; evnt_multi consumes app queues only. */
extern int aes_external_input;
/* Optional modal-control cursor selection for non-standard controls. */
extern int (*aes_hover_cursor_hook)(WORD x, WORD y);
/* Case-insensitive selector glob (* and ?); no recursive backtracking. */
int aes_fsel_match_pattern(const char *pattern, const char *name);
/* Temporary alert occlusion; this is not an application-visible window. */
extern const GRECT *aes_modal_cover;

typedef struct aes_window {
    WORD used;
    WORD handle;
    WORD owner;
    WORD open;
    WORD iconified;
    uint32_t z_order;
    UWORD kind;
    GRECT outer;
    GRECT work;
    GRECT previous_outer;
    GRECT restored_outer;
    WORD hslide;
    WORD vslide;
    WORD hslsize;
    WORD vslsize;
    char name[128];
    char info[128];
} aes_window_t;

typedef WORD (*aes_user_draw_t)(LONG parm_block);

typedef struct aes_state {
    WORD initialized;
    WORD next_app_id;
    WORD current_app_id;
    uint32_t next_window_z;
    WORD dclick_rate;
    WORD menu_click;
    UWORD fsel_options;
    WORD update_depth;
    uint32_t next_message_seq;
    WORD vdi_ready;
    VDI_HANDLE vdi_handle;
    WORD work_in[11];
    WORD work_out[57];
    OBJECT *menu_tree;
    WORD menu_visible;
    WORD menu_owner_app_id;
    WORD desktop_owner_app_id;
    WORD active_app_id;
    WORD input_focus_app_id;
    WORD modal_form_owner_app_id;
    GRECT modal_form_rect;
    uint32_t modal_form_z;
    OBJECT *modal_form_tree;
    WORD menu_popup_root_direct;
    OBJECT *hover_tree;
    OBJECT *edit_tree;
    WORD edit_object;
    WORD edit_index;
    WORD mouse_base_cursor;
    WORD mouse_applied_cursor;
    WORD mouse_cursor_hidden;
    WORD key_state;
    /* Unicode text of the last MU_KEYBD press, for UTF-8 form editing. */
    uint32_t last_key_text;
    UWORD last_key;
    WORD menu_saved_count;
    GRECT menu_saved_rects[AES_MAX_MENU_SAVED_REGIONS];
    uint8_t *menu_saved_pixels[AES_MAX_MENU_SAVED_REGIONS];
    char scrap_path[AES_PATH_LEN];
    void *resource_data;
    size_t resource_size;
    WORD resource_is_builtin;
    aes_app_t apps[AES_MAX_APPS];
    aes_system_item_t system_items[AES_MAX_SYSTEM_ITEMS];
    aes_message_t messages[AES_MAX_MESSAGES];
    aes_window_t windows[AES_MAX_WINDOWS];
    WORD desktop_bvdisk;
    WORD desktop_bvhard;
} aes_state_t;

extern aes_state_t aes_state;
extern WORD global[15];

enum {
    AES_WINDOW_PART_NONE = 0,
    AES_WINDOW_PART_WORK = 1,
    AES_WINDOW_PART_TITLE = 2,
    AES_WINDOW_PART_CLOSER = 3,
    AES_WINDOW_PART_FULLER = 4,
    AES_WINDOW_PART_SIZER = 5,
    AES_WINDOW_PART_VUP = 6,
    AES_WINDOW_PART_VDOWN = 7,
    AES_WINDOW_PART_VSLIDE = 8,
    AES_WINDOW_PART_VPAGE_UP = 9,
    AES_WINDOW_PART_VPAGE_DOWN = 10,
    AES_WINDOW_PART_HLEFT = 11,
    AES_WINDOW_PART_HRIGHT = 12,
    AES_WINDOW_PART_HSLIDE = 13,
    AES_WINDOW_PART_HPAGE_LEFT = 14,
    AES_WINDOW_PART_HPAGE_RIGHT = 15
};

/*
 * Starts a deferred VDI update batch so multiple AES drawing calls can
 * be presented as one frame.
 */
void vdi_begin_update(void);

/*
 * Ends a deferred VDI update batch and flushes any pending frame.
 */
void vdi_end_update(void);

/*
 * Ends a deferred VDI update batch without presenting (caller flushes
 * a dirty rectangle via vdi_flush_rect).
 */
void vdi_end_update_no_present(void);

/*
 * Presents the current VDI screen contents immediately.
 */
void vdi_present_screen(void);

/*
 * Updates the shared VDI mouse state from a hosted input event.
 */
void vdi_set_mouse_state(WORD x, WORD y, WORD status);

/*
 * Returns the shared hosted AES chrome height used by menu bars,
 * window titles, and standard dialog buttons.
 */
WORD aes_chrome_height(void);

/*
 * Returns the hosted top menu-bar height, including the white top row
 * and the bottom separator rule used by classic monochrome GEM.
 */
WORD aes_menu_chrome_height(void);

/*
 * Nonzero while any application has a menu installed. The bar strip then
 * stays reserved (and is painted empty) when the active application has
 * no menu, so windows and the desktop keep their positions.
 */
int aes_menu_strip_reserved(void);

/*
 * Paints the reserved menu strip without titles: the active application
 * has no menu. Does nothing when no strip is reserved.
 */
void aes_menu_draw_empty_bar(void);

/*
 * Returns the pixel width of one C string in the active VDI font.
 */
WORD vdi_string_width(const char *string);

/*
 * Returns the ascent of the active VDI font in pixels.
 */
WORD vdi_font_ascent(void);

/*
 * Returns the maximum character cell width of the active VDI font in pixels.
 */
WORD vdi_font_cell_width(void);

/*
 * Returns the full cell height of the active VDI font in pixels.
 */
WORD vdi_font_text_height(void);

/*
 * Returns the active VDI write mode.
 */
WORD vdi_write_mode(void);

/*
 * Push a rectangle (or the full surface) to the physical display even
 * while begin_update has deferred normal presents.
 */
void vdi_flush_rect(WORD x, WORD y, WORD w, WORD h);
void vdi_flush_display(void);

/*
 * Restores any saved software cursor background before direct writes.
 */
void vdi_prepare_screen_write(void);

/*
 * Plots one pixel through the active VDI clipping and write mode path.
 */
void vdi_plot_pixel(WORD x, WORD y, WORD color);

int gem_builtin_rsrc_load(const char *filename);
int gem_builtin_rsrc_gaddr(WORD type, WORD index, void **addr);
void gem_builtin_rsrc_free(void);

void aes_trace(const char *fmt, ...);
WORD aes_dequeue_message(WORD msg[8]);
void aes_dispatch_hid_event(const gem_hid_event_t *evt);
WORD aes_menu_bar_height(void);
void aes_store_mouse_state(const gem_hid_event_t *evt);
void aes_store_key_state(const gem_hid_event_t *evt);
void aes_desktop_rect(GRECT *rect);
void aes_menu_prepare_tree(OBJECT *tree);
void aes_menu_hide_popups(OBJECT *tree);
void aes_menu_redraw_tree(OBJECT *tree);
void aes_menu_clear_saved_region(void);
/* Screen areas the menu bar, an open drop-down or the system popup currently
 * paint over. Presenter overlays are composited above the framebuffer, so
 * they must treat these as occluded. Returns the number written. */
WORD aes_menu_cover_rects(GRECT out[], WORD max_rects);
void aes_menu_switch_to_app(WORD app_id);
int aes_menu_subtree_rect(OBJECT *tree, WORD object, GRECT *rect);
WORD aes_menu_key_event(OBJECT *tree, const gem_hid_event_t *evt,
                        WORD mepbuff[8]);
WORD aes_menu_event(OBJECT *tree, const gem_hid_event_t *first_evt,
                    WORD mepbuff[8]);
/* Application title under (x, y) in a menu-bar tree, or NIL. */
WORD aes_menu_title_at(OBJECT *tree, WORD x, WORD y);
/* Open and track the application title under (x, y), entered from the system
 * popup; returns 1 with MN_SELECTED in mepbuff when an item was chosen. */
WORD aes_menu_track_at(OBJECT *tree, WORD x, WORD y, WORD mepbuff[8]);
/* Track a chrome press to its release; returns MU_MESAG when a resulting
 * window message was dequeued into mepbuff, otherwise 0. */
WORD aes_track_window_interaction(const gem_hid_event_t *first_evt, WORD flags,
                                  WORD mepbuff[8], WORD *pmx, WORD *pmy,
                                  WORD *pmb, WORD *pks);
WORD aes_min_word(WORD left, WORD right);
WORD aes_max_word(WORD left, WORD right);
void aes_set_rect(GRECT *rect, WORD x, WORD y, WORD w, WORD h);
int aes_point_in_rect(WORD x, WORD y, const GRECT *rect);
int aes_rects_intersect(const GRECT *left, const GRECT *right);
int aes_intersect_rects(const GRECT *left, const GRECT *right, GRECT *out);
WORD aes_subtract_rect(const GRECT *source, const GRECT *cover, GRECT out[4]);
/* Clip a layer's damage against higher windows; NULL denotes the desktop. */
WORD aes_clip_visible_rects(const aes_window_t *target, const GRECT *base,
                            GRECT out[], WORD max_rects);
/* Clip a custom form layer against windows raised above it. */
WORD aes_clip_modal_form_rects(const GRECT *base, GRECT out[], WORD max_rects);
int aes_window_is_top(const aes_window_t *window);
void aes_reset_state(void);
int aes_ensure_vdi(void);
aes_app_t *aes_find_app_by_id(WORD id);
aes_window_t *aes_find_window(WORD handle);
aes_window_t *aes_find_top_window(void);
WORD aes_find_parent(OBJECT *tree, WORD object);
LONG aes_resolve_spec(const OBJECT *obj);
int aes_menu_is_separator_text(const char *text);
int aes_menu_split_shortcut(const char *text, char *label, size_t label_size,
                            char *shortcut, size_t shortcut_size);
WORD aes_light_color(void);
WORD aes_dark_color(void);
void aes_compute_work(aes_window_t *window);
WORD aes_wind_set_text(WORD handle, WORD field, const char *text);
void aes_draw_window_frame(const aes_window_t *window);
void aes_clear_window_frame(const aes_window_t *window);
void aes_redraw_open_windows(void);
void aes_redraw_region(const GRECT *dirty);
void aes_redraw_window_change(const GRECT *before, const GRECT *after);
void aes_notify_window_topology_changed(void);
void aes_redraw_window_title_states(const aes_window_t *previous_top,
                                    const aes_window_t *new_top);
void aes_top_window(aes_window_t *window);
void aes_refresh_raised_window(const aes_window_t *window);
void aes_raise_window(aes_window_t *window);
WORD aes_window_hit_part(const aes_window_t *window, WORD x, WORD y);
int aes_window_vtrack_rect(const aes_window_t *window, GRECT *rect);
int aes_window_htrack_rect(const aes_window_t *window, GRECT *rect);
int aes_window_vslot_rect(const aes_window_t *window, GRECT *rect);
int aes_window_hslot_rect(const aes_window_t *window, GRECT *rect);
int aes_window_vthumb_rect(const aes_window_t *window, GRECT *rect);
int aes_window_hthumb_rect(const aes_window_t *window, GRECT *rect);
void aes_object_extent(OBJECT *tree, WORD object, WORD *x, WORD *y);
void aes_draw_tree_recursive(const OBJECT *tree, WORD object, WORD parent_x,
                             WORD parent_y, WORD depth, WORD clip[4]);
WORD aes_find_in_subtree(OBJECT *tree, WORD object, WORD parent_x,
                         WORD parent_y, WORD depth, WORD mx, WORD my);
int aes_load_file(const char *filename, void **data_out, size_t *size_out);
int aes_try_resolve_path(const char *filename, char *resolved,
                         size_t resolved_size);
int aes_save_region_pixels(const GRECT *rect, uint8_t **pixels_out);
void aes_restore_region_pixels(const GRECT *rect, uint8_t *pixels);

/* Resolve the foremost current-application parent, or the desktop. */
void aes_dialog_parent_rect(GRECT *area);

#include "aes_text.h"

#endif
