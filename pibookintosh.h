// Copyright 2024 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "matrix.h"

/* Keyboard pre-initialization */
void pibookintosh_pre_init_kb(void);

/* Matrix helpers needed by callbacks */
void pibookintosh_matrix_init(void);
bool pibookintosh_matrix_scan(matrix_row_t current_matrix[]);
uint8_t pibookintosh_get_mods(void);

/* LED helpers */
void pibookintosh_set_power_led(bool on);
void pibookintosh_set_caps_led(bool on);
