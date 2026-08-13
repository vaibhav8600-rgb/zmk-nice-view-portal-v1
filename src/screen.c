/*
 * Copyright (c) 2026 The zmk-nice-view-portal Contributors
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>

#include "lv_compat.h"
#include "screen.h"

#if IS_ENABLED(CONFIG_ZMK_SPLIT) && IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#error "nice_view_portal draws the peripheral screen. On a dongle split both halves are peripherals; do not add this shield to the central."
#endif

/*
 * Two canvases, ~10.6 KB each:
 *   compose  68x160 portrait, never displayed, everything is drawn here
 *   panel   160x68  landscape, what the display driver flushes
 *
 * Upstream's paired 68x68 canvases cannot span 160 px, which is the whole
 * reason for composing portrait and rotating once per redraw.
 */
static uint8_t compose_buf[NVP_CANVAS_BUF_SIZE(NVP_W, NVP_H)] __aligned(4);
static uint8_t panel_buf[NVP_CANVAS_BUF_SIZE(NVP_PANEL_W, NVP_PANEL_H)] __aligned(4);

static lv_obj_t *compose;
static lv_obj_t *panel;

/*
 * ponytail: naive per-pixel 90-degree rotate. ~11 k byte copies, and redraws
 * are state-driven at roughly 1 fps -- if this ever runs per animation frame at
 * speed, do it 4 bytes at a time instead.
 */
static void rotate_onto_panel(void) {
    const uint8_t *src = nvp_canvas_data(compose);
    uint8_t *dst = nvp_canvas_data(panel);
    const uint32_t src_stride = nvp_canvas_stride(compose);
    const uint32_t dst_stride = nvp_canvas_stride(panel);
    const bool ccw = IS_ENABLED(CONFIG_NICE_VIEW_PORTAL_ROTATE_CCW);

    for (int y = 0; y < NVP_H; y++) {
        for (int x = 0; x < NVP_W; x++) {
            const int dx = ccw ? y : (NVP_H - 1 - y);
            const int dy = ccw ? (NVP_W - 1 - x) : x;
            dst[dy * dst_stride + dx] = src[y * src_stride + x];
        }
    }
}

void nvp_screen_render(void) {
    lv_draw_label_dsc_t label_dsc;
    lv_draw_label_dsc_init(&label_dsc);
    label_dsc.color = lv_color_black();
    label_dsc.font = &lv_font_montserrat_16;
    label_dsc.align = LV_TEXT_ALIGN_CENTER;

    lv_draw_rect_dsc_t rule_dsc;
    lv_draw_rect_dsc_init(&rule_dsc);
    rule_dsc.bg_color = lv_color_black();

    lv_canvas_fill_bg(compose, lv_color_white(), LV_OPA_COVER);

    /* Placeholder: the two rules bracket where the art slot will live, and the
     * text proves glyphs land upright once rotated. */
    nvp_canvas_draw_rect(compose, 0, 33, NVP_W, 1, &rule_dsc);
    nvp_canvas_draw_text(compose, 0, 70, NVP_W, &label_dsc, "PORTAL\n68x160");
    nvp_canvas_draw_rect(compose, 0, 142, NVP_W, 1, &rule_dsc);

    rotate_onto_panel();
    lv_obj_invalidate(panel);
}

lv_obj_t *nvp_screen_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    compose = lv_canvas_create(screen);
    nvp_canvas_set_buffer(compose, compose_buf, NVP_W, NVP_H);
    lv_obj_add_flag(compose, LV_OBJ_FLAG_HIDDEN);

    panel = lv_canvas_create(screen);
    nvp_canvas_set_buffer(panel, panel_buf, NVP_PANEL_W, NVP_PANEL_H);
    lv_obj_align(panel, LV_ALIGN_TOP_LEFT, 0, 0);

    nvp_screen_render();

    return screen;
}
