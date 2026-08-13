/*
 * Copyright (c) 2026 The zmk-nice-view-portal Contributors
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>

/* Portrait, the coordinate system everything is composed in. */
#define NVP_W 68
#define NVP_H 160

/* Landscape, how the panel is actually wired. */
#define NVP_PANEL_W 160
#define NVP_PANEL_H 68

lv_obj_t *nvp_screen_create(void);

/* Recompose the portrait canvas and rotate it onto the panel canvas. */
void nvp_screen_render(void);
