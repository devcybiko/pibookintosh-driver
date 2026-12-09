// Copyright 2023 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

/* Debounce reduces chatter (unintended double-presses) - set 0 if not needed */
#define DEBOUNCE 5

/* Custom matrix with MCP23017 expander */
#define CUSTOM_MATRIX_ENABLE
#define MATRIX_ROWS 11 // 10+1 for meta key row
#define MATRIX_COLS 8

/* I2C settings for MCP23017 */
#define I2C_DRIVER I2CD0
#define I2C1_SDA_PIN GP20
#define I2C1_SCL_PIN GP21
/* Slow the bus and rely on the RP default PAL mode, which enables the
 * internal pull-ups (PAL_RP_PAD_PUE). Overriding the PAL mode with a bare
 * PAL_MODE_ALTERNATE_I2C drops the pull-up and stalls the bus. */
#define I2C1_CLOCK_SPEED 100000
