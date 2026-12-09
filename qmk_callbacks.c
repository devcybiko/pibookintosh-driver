// Copyright 2024 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#include "quantum.h"
#include "pibookintosh.h"

/* ===== QMK Callbacks ===== */

/**
 * Keyboard pre-initialization callback
 * Runs very early - good for GPIO/I2C/device init
 */
void keyboard_pre_init_kb(void) {
    pibookintosh_pre_init_kb();
    keyboard_pre_init_user();
}

/**
 * Matrix initialization callback
 * Initializes the keyboard matrix state
 */
void matrix_init_custom(void) {
    pibookintosh_matrix_init();
}

/**
 * Matrix scan callback
 * Called ~100x/sec to scan keyboard matrix and LEDs
 */
bool matrix_scan_custom(matrix_row_t current_matrix[]) {
    return pibookintosh_matrix_scan(current_matrix);
}

/**
 * LED update callback
 * Handles Caps Lock and other LED state changes
 */
bool led_update_kb(led_t led_state) {
    pibookintosh_set_caps_led(led_state.caps_lock);
    return false;  // Skip default LED handling
}
