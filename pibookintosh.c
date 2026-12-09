// Copyright 2024 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#include "quantum.h"
#include "i2c_master.h"
#include "mcp23017.h"
#include "pibookintosh.h"

/* Pin definitions */
#define LED_PIN           GP25
#define MCP_RESET_PIN     GP4
#define COL_PINS          {GP14, GP13, GP12, GP10, GP8, GP27, GP7, GP6}
#define META_PINS         {GP18, GP19, GP15, GP26, GP11, GP9, GP5}
#define NUM_COLS          8
#define NUM_META_KEYS     7
#define NUM_PHYSICAL_ROWS 10

#define BLINK_MS 250
#define ROW_SETTLE_US 1000
#define MCP_I2C_OUTPUT_TEST 0
#define MCP_RESET_TEST_INTERVAL_MS 4000
#define MCP_RESET_TEST_LOW_MS 500

static const pin_t column_pins[NUM_COLS] = COL_PINS;
static const pin_t meta_pins[NUM_META_KEYS] = META_PINS;

#define ACTIVE_HIGH false
#define ACTIVE_LOW true

/* Matrix rows and keyboard LEDs on the MCP23017. */
#define MCP_LED_POWER     (1 << 6)
#define MCP_LED_CAPS      (1 << 7)
#define MCP_LED_TEST      (MCP_LED_POWER | MCP_LED_CAPS)
#define MCP_ROW_MASK_A    0x1F
#define MCP_ROW_MASK_B    0xC7

typedef struct {
    uint8_t gpio_a;
    uint8_t gpio_b;
} mcp_row_t;

static const mcp_row_t row_pins[NUM_PHYSICAL_ROWS] = {
    {.gpio_a = 1 << 4, .gpio_b = 0},
    {.gpio_a = 1 << 3, .gpio_b = 0},
    {.gpio_a = 1 << 2, .gpio_b = 0},
    {.gpio_a = 1 << 1, .gpio_b = 0},
    {.gpio_a = 1 << 0, .gpio_b = 0},
    {.gpio_a = 0, .gpio_b = 1 << 0},
    {.gpio_a = 0, .gpio_b = 1 << 1},
    {.gpio_a = 0, .gpio_b = 1 << 2},
    {.gpio_a = 0, .gpio_b = 1 << 6},
    {.gpio_a = 0, .gpio_b = 1 << 7},
};

static uint8_t caps_lock_status = 0;
static uint8_t power_led_status = 0;
static bool power_led_hid_controlled = false;  // Track if LED is controlled via HID


/* ===== Helper Functions ===== */
static void _blink_led(void) {
    // Blink LED periodically (unless controlled via HID)
    if (!power_led_hid_controlled) {
        uint32_t elapsed = timer_read32();
        if ((elapsed / BLINK_MS) % 2 == 0) {
            gpio_write_pin_high(LED_PIN);
            pibookintosh_set_power_led(true);
        } else {
            gpio_write_pin_low(LED_PIN);
            pibookintosh_set_power_led(false);
        }
    }
}

/* Pre-initialization: I2C, MCP23017, and GPIO setup */
void pibookintosh_pre_init_kb(void) {
    // Reset the MCP23017, then hold its active-low reset input high.
    gpio_write_pin_low(MCP_RESET_PIN);
    gpio_set_pin_output(MCP_RESET_PIN);
    wait_us(10);
    gpio_write_pin_high(MCP_RESET_PIN);
    wait_ms(1);

    // Initialize I2C
    i2c_init();

#if !MCP_I2C_OUTPUT_TEST
    // Initialize MCP23017
    mcp23017_init(ACTIVE_HIGH);
    mcp23017_write_data_a(MCP_ROW_MASK_A | power_led_status | caps_lock_status);
    mcp23017_write_data_b(MCP_ROW_MASK_B);
#endif
    
    // Initialize pico LED
    gpio_set_pin_output(LED_PIN);
}

/* Read column inputs from Pico GPIO */
static matrix_row_t _read_cols(bool invert) {
    matrix_row_t cols = 0;
    for (uint8_t i = 0; i < NUM_COLS; i++) {
        if (gpio_read_pin(column_pins[i])) {
            cols |= (1 << i);
        }
    }
    if (!invert) {
        cols = ~cols;
    }
    return cols;
}

/* LED control helpers */
void pibookintosh_set_power_led(bool on) {
    power_led_status = on ? MCP_LED_POWER : 0;
}

/* Set caps lock LED state */
void pibookintosh_set_caps_led(bool on) {
    caps_lock_status = on ? MCP_LED_CAPS : 0;
}

/* ===== Matrix Implementation ===== */

/* Matrix initialization */
void pibookintosh_matrix_init(void) {
    // Initialize column pins as inputs
    for (uint8_t i = 0; i < NUM_COLS; i++) {
        gpio_set_pin_input_high(column_pins[i]);
    }
    
    // Meta keys are active-low switches to a common ground.
    for (uint8_t i = 0; i < NUM_META_KEYS; i++) {
        gpio_set_pin_input_high(meta_pins[i]);
    }
}

static void _write_row(uint8_t row) {
    uint8_t rows_a = MCP_ROW_MASK_A & (uint8_t)~row_pins[row].gpio_a;
    uint8_t rows_b = MCP_ROW_MASK_B & (uint8_t)~row_pins[row].gpio_b;

    mcp23017_write_data_a(rows_a | power_led_status | caps_lock_status);
    mcp23017_write_data_b(rows_b);
}

/* Matrix scan */
bool pibookintosh_matrix_scan(matrix_row_t current_matrix[]) {
#if MCP_I2C_OUTPUT_TEST
    static uint32_t last_toggle = 0;
    static uint32_t last_reset = 0;
    static bool phase = false;

    (void)current_matrix;

    if (timer_elapsed32(last_reset) >= MCP_RESET_TEST_INTERVAL_MS) {
        gpio_write_pin_low(MCP_RESET_PIN);
        gpio_write_pin_low(LED_PIN);
        wait_ms(MCP_RESET_TEST_LOW_MS);
        gpio_write_pin_high(MCP_RESET_PIN);
        wait_ms(1);

        uint8_t outputs = 0x00;
        i2c_write_register(MCP23017_ADDR, MCP23017_IODIRA, &outputs, 1, 10);
        i2c_write_register(MCP23017_ADDR, MCP23017_IODIRB, &outputs, 1, 10);
        last_reset = timer_read32();
    }

    if (timer_elapsed32(last_toggle) >= 500) {
        last_toggle = timer_read32();
        phase = !phase;

        uint8_t pattern = phase ? 0xAA : 0x55;
        uint8_t outputs = 0x00;
        bool configured =
            i2c_write_register(MCP23017_ADDR, MCP23017_IODIRA, &outputs, 1, 10) == I2C_STATUS_SUCCESS &&
            i2c_write_register(MCP23017_ADDR, MCP23017_IODIRB, &outputs, 1, 10) == I2C_STATUS_SUCCESS;
        bool written =
            i2c_write_register(MCP23017_ADDR, MCP23017_OLATA, &pattern, 1, 10) == I2C_STATUS_SUCCESS &&
            i2c_write_register(MCP23017_ADDR, MCP23017_OLATB, &pattern, 1, 10) == I2C_STATUS_SUCCESS;

        uint8_t readback_a = 0;
        uint8_t readback_b = 0;
        bool readback_ok =
            i2c_read_register(MCP23017_ADDR, MCP23017_OLATA, &readback_a, 1, 10) == I2C_STATUS_SUCCESS &&
            i2c_read_register(MCP23017_ADDR, MCP23017_OLATB, &readback_b, 1, 10) == I2C_STATUS_SUCCESS &&
            readback_a == pattern && readback_b == pattern;

        gpio_write_pin(LED_PIN, configured && written && readback_ok && phase);
    }

    return false;
#else
    bool changed = false;

    // Update the power LED blink state before driving the MCP so every row
    // write in this scan uses a consistent LED state.
    _blink_led();

    // Scan each row
    for (uint8_t row = 0; row < NUM_PHYSICAL_ROWS; row++) {
        // Activate row via MCP23017
        _write_row(row);
        
        // Small delay for settling
        wait_us(ROW_SETTLE_US);
        
        // Read columns
        matrix_row_t cols = _read_cols(ACTIVE_HIGH);
        
        // Check if state changed
        if (current_matrix[row] != cols) {
            current_matrix[row] = cols;
            changed = true;
        }
    }

    // Scan active-low meta keys into the virtual row.
    matrix_row_t new_meta = 0;
    for (uint8_t i = 0; i < NUM_META_KEYS; i++) {
        if (!gpio_read_pin(meta_pins[i])) {
            new_meta |= (1 << i);
        }
    }
    
    if (current_matrix[NUM_PHYSICAL_ROWS] != new_meta) {
        current_matrix[NUM_PHYSICAL_ROWS] = new_meta;
        changed = true;
    }

    // Deactivate all rows
    mcp23017_write_data_a(MCP_ROW_MASK_A | power_led_status | caps_lock_status);
    mcp23017_write_data_b(MCP_ROW_MASK_B);
    
    return changed;
#endif
}

/* Raw HID handler for LED control */
void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length < 2) return;
    
    uint8_t command = data[0];
    uint8_t value = data[1];
    
    if (command == 0x01) {  // LED control command
        power_led_hid_controlled = true;
        if (value == 0x00) {  // LED off
            gpio_write_pin_low(LED_PIN);
            pibookintosh_set_power_led(false);
        } else if (value == 0x01) {  // LED on
            gpio_write_pin_high(LED_PIN);
            pibookintosh_set_power_led(true);
        }
    } else if (command == 0x02) {  // Release HID control (return to firmware blinking)
        power_led_hid_controlled = false;
    }
    
    // Send acknowledgment back
    uint8_t response[32] = {0};
    response[0] = command;
    response[1] = 0xAA;  // ACK byte
    host_raw_hid_send(response, 32);
}
