/*
 * Copyright (c) 2026 The zmk-nice-view-portal Contributors
 * SPDX-License-Identifier: MIT
 *
 * THE ONLY VERSION-AWARE FILE IN THIS MODULE.
 *
 * Covers ZMK v0.3 (Zephyr 3.5 / LVGL 8.3) and ZMK main (Zephyr 4.1 / LVGL 9.3).
 * If you find yourself writing LVGL_VERSION_MAJOR anywhere else, put it here
 * instead.
 */

#pragma once

#include <lvgl.h>

#ifndef LVGL_VERSION_MAJOR
#error "lvgl.h did not define LVGL_VERSION_MAJOR -- cannot pick a compat path"
#endif

/*
 * One byte per pixel on both generations. The LVGL 9 leg uses L8, not I1.
 *
 * ZMK main's own widgets/util.h pins the canvas to LV_COLOR_FORMAT_L8 with the
 * comment "smallest type supported by sw_rotate", so upstream is already
 * paying 1 B/px on LVGL 9. We rotate with our own byte loop rather than
 * lv_draw_sw_rotate, so that particular constraint is not binding on us -- but
 * LVGL's I1 canvas rendering defects are the reason upstream chose L8 in the
 * first place, and unverified is unverified.
 *
 * TODO(I1): if I1 renders correctly on the LVGL 9 leg, each canvas drops from
 * 10,880 B to ~1,360 B -- 19 KB back. Requires: NVP_CANVAS_CF ->
 * LV_COLOR_FORMAT_I1, a 2-colour palette via lv_canvas_set_palette(), packed
 * bit addressing in the rotate loop and the blitter, and text still landing
 * correctly through lv_draw_label. Prove it on hardware, not in CI -- a build
 * that links says nothing about whether the panel shows anything.
 */
#if LVGL_VERSION_MAJOR >= 9

#define NVP_CANVAS_CF LV_COLOR_FORMAT_L8
#define NVP_CANVAS_BUF_SIZE(w, h) LV_CANVAS_BUF_SIZE(w, h, 8, LV_DRAW_BUF_STRIDE_ALIGN)
/* L8: full luminance is white, zero is black. */
#define NVP_BYTE_PAPER 0xFF

#else

#define NVP_CANVAS_CF LV_IMG_CF_TRUE_COLOR
#define NVP_CANVAS_BUF_SIZE(w, h) LV_CANVAS_BUF_SIZE_TRUE_COLOR(w, h)
/* LV_COLOR_DEPTH 1: lv_color_t is one byte holding a single bit. */
#define NVP_BYTE_PAPER 0x01

#endif

/* Sharp memory LCD: the panel is light, drawn pixels are dark. */
#define NVP_BYTE_INK 0x00

static inline void nvp_canvas_set_buffer(lv_obj_t *canvas, void *buf, int32_t w, int32_t h) {
    lv_canvas_set_buffer(canvas, buf, w, h, NVP_CANVAS_CF);
}

/* Raw pixel bytes of a canvas -- what the blitter and the rotator write. */
static inline uint8_t *nvp_canvas_data(lv_obj_t *canvas) {
#if LVGL_VERSION_MAJOR >= 9
    return lv_canvas_get_draw_buf(canvas)->data;
#else
    return (uint8_t *)lv_canvas_get_img(canvas)->data;
#endif
}

/* Bytes per pixel row, which LVGL 9 may pad for alignment. */
static inline uint32_t nvp_canvas_stride(lv_obj_t *canvas) {
#if LVGL_VERSION_MAJOR >= 9
    return lv_canvas_get_draw_buf(canvas)->header.stride;
#else
    return lv_canvas_get_img(canvas)->header.w; /* 1 B/px, never padded */
#endif
}

static inline void nvp_canvas_draw_rect(lv_obj_t *canvas, int32_t x, int32_t y, int32_t w,
                                        int32_t h, lv_draw_rect_dsc_t *dsc) {
#if LVGL_VERSION_MAJOR >= 9
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_area_t coords = {x, y, x + w - 1, y + h - 1};
    lv_draw_rect(&layer, dsc, &coords);
    lv_canvas_finish_layer(canvas, &layer);
#else
    lv_canvas_draw_rect(canvas, x, y, w, h, dsc);
#endif
}

static inline void nvp_canvas_draw_text(lv_obj_t *canvas, int32_t x, int32_t y, int32_t max_w,
                                        lv_draw_label_dsc_t *dsc, const char *txt) {
#if LVGL_VERSION_MAJOR >= 9
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    dsc->text = txt;
    lv_area_t coords = {x, y, x + max_w - 1, LV_COORD_MAX};
    lv_draw_label(&layer, dsc, &coords);
    lv_canvas_finish_layer(canvas, &layer);
#else
    lv_canvas_draw_text(canvas, x, y, max_w, dsc, txt);
#endif
}
