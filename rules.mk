# MCU name
MCU = RP2350

# Bootloader selection
BOOTLOADER = rp2350

# Enable custom matrix scanning
CUSTOM_MATRIX = lite

# Enable I2C driver
I2C_DRIVER_REQUIRED = yes

# Project specific files
SRC += pibookintosh.c mcp23017.c qmk_callbacks.c

EXTRAKEY_ENABLE = yes
RAW_ENABLE = yes
CONSOLE_ENABLE = no

# Allow unused variables/functions as warnings (not errors)
CFLAGS += -Wno-error=unused-variable -Wno-error=unused-function
