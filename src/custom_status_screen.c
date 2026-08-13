/*
 * Copyright (c) 2026 The zmk-nice-view-portal Contributors
 * SPDX-License-Identifier: MIT
 */

#include <lvgl.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include "screen.h"

lv_obj_t *zmk_display_status_screen() { return nvp_screen_create(); }
