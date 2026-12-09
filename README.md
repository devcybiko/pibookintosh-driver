# pibookintosh

*Keyboard driver for classic 1999 iBook keyboard on RPi Pico*

* NOTE: This was compiled for the RP2350 (Pico-2). As such we used git@github.com:emolitor/qmk_firmware.git

* Keyboard Maintainer: [Gregory Smith](https://github.com/devcybiko)
* Hardware Supported: Raspberry Pi Pico with iBook keyboard matrix
* Hardware Availability: Custom handwired prototype

* See the [build environment setup](https://docs.qmk.fm/#/getting_started_build_tools) 
* and the [make instructions](https://docs.qmk.fm/#/getting_started_make_guide) for more information. 
* Brand new to QMK? Start with our [Complete Newbs Guide](https://docs.qmk.fm/#/newbs).

## Building

* This repo is *ONLY* the driver. You should `git clone` it and then cd to the QMK directory
* `cd ~/git/QMK`
* `ln -s ~/git/ibookintosh2 ./keyboards/ibookintosh2`
* `make ibookintosh2:default`
* `make ibookintosh2:default:flash` # to flash to the PICO

## Bootloader

Enter the bootloader in 3 ways:

* **Bootmagic reset**: Hold down the key at (0,0) in the matrix (usually the top left key or Escape) and plug in the keyboard
* **Physical reset button**: Briefly press the button on the back of the PCB - some may have pads you must short instead
* **Keycode in layout**: Press the key mapped to `QK_BOOT` if it is available

## iBookintosh on Dr. Francintosh

* I did a lot of initial work on the keyboard deconstruction and implementation
  * Keyboard Teardown: https://youtu.be/arHyYId8M54?si=swXaMM9lI4FwCPXM
  * Trackpad Teardown: https://www.youtube.com/watch?v=WxdL32Q0Ngg
  * First Board: https://www.youtube.com/watch?v=RTWwxyiINPI
  * iBookintosh perfboard: https://www.youtube.com/watch?v=CoZlI2epuL0
  * Prototype: https://www.youtube.com/watch?v=Ig0eBilQk5M
  * Display: https://www.youtube.com/watch?v=mh07WemxNAs
  * Keyboard: https://www.youtube.com/watch?v=Rv2wCSYIYCY
  * Beta prototype: https://www.youtube.com/watch?v=y6v-qWfB31A&t=1s&pp=0gcJCagIAYcqIYzv
  * piBookintosh Dockable: https://www.youtube.com/watch?v=Gm_YUxXh6bg

* However, it was Aaron Eiche's work that documented it best. He borrowed my notes, implemented his version, and created the matrix mapping. (Attached images are thanks to Aaron Eiche). Thanks Aaron!
    * https://aaroneiche.com/projects/pibook/
    * [connector_image](./images/connector_schematic.png)
    * [connector_schematic](./images/greg_schematic.png)
    * [keyboard_matrix](./images/greg_matrix.png)


## MCP23017

* The iBook keyboard uses 10 rows and 8 columns. But it also uses 7 additional lines for meta keys (shift, option, control, etc...), and 2 more for caps lock and power leds.
* This amounts to 27 GPIO pins which is nearly all the poor RPi Pico has to offer.
* So I used the MCP23017 I/O extender with I2C to add 16 GPIO lines
* (Aaron Eiche used shift registers)
* The MCP23017-specific code is isolated to its own mcp23017.c file

## File Organization

* `qmk_callbacks.c` - all the QMK callbacks / entrypoints 
    * all the QMK callbacks I implemented are here. 
    * QMK has been surprisingly easy to work with. 
    * Still I personally can't easily tell QMK calls from others. 
    * So I isolated them to their own file. 
    * Basically, they call the `pibookintosh_*` functions.
* `mcp23017.c` - all the MCP23017 I/O Extender code is here
* `pibookintosh.c` - the pibookintosh implementation
* `config.h` - PICO config
* `keyboard.json` - the matrix formed in a day
* `keymaps/default/keymap.c` - the lifeforms grew later at a substantially accelerated rate.

## Keyboard Matrix

* [images/greg_matrix.png](images/greg_matrix.png) & [images/greg_schematic.png](images/greg_schematic.png)
  * OUT-x = ROWs (O0-O9)
  * IN-x = COLs ("-0" through "-7")
  * meta keys are KBRD-1, 3, 5, 13, 15, 19, 29
  * caps_lock is KBRD-6
  * power_led is KBRD-20
  * GND: KBRD-38, 36, 37, 35, 24, 22, 12, 10
  * N/C: KBRD-33, 31, 2, 4, 6


| KBRD | KEY    | GPIO | PIN   |  │ | KBRD | KEY   | GPIO | PIN 
|------|--------|------|-------|----|------|-------|------|----
| 40   | OUT-9  | B-7  | XP-8  |  │ | 39   | OUT-8 | B-6  | XP-7  
| 38   |        |      |       |  │ | 37
| 36   |        |      |       |  │ | 35
| 34   | OUT-7  | B-2  | XP-3  |  │ | 33
| 32   | OUT-6  | B-1  | XP-2  |  │ | 31
| 30   | OUT-5  | B0   | XP-1  |  │ | 29 | RSHIFT | GP-5 | RPI-7 |
| 28   | OUT-4  | A0   | XP-21 |  │ | 27 | IN-7   | GP-6 | RPI-9
| 26   | OUT-3  | A1   | XP-22 |  │ | 25 | IN-6   | GP-7 | RPI-10
| 24   |        |      |       |  │ | 23 | IN-5   | GP-27 | RPI-32
| 22   |        |      |       |  │ | 21 | IN-4   | GP-8 | RPI-11
| 20   | PWR_LED| A6   | XP-26 |  │ | 19 | R-OPT | GP-9 | RPI-12
| 18   | OUT-2  | A2   | XP-23 |  │ | 17 | IN-3  | GP-10 | RPI-14
| 16   | OUT-1  | A3   | XP-24 |  │ | 15 | LSHIFT | GP-11 | RPI-15
| 14   | OUT-0  | A4   | XP-25 |  │ | 13 | CTL | GP-26 | RPI-31
| 12   |        |      |       |  │ | 11 | IN-2 | GP-12 | RPI-16
| 10   | GND    |      |       |  │ | 9 | IN-1 | GP-13 | RPI-17
|  8   |CAPS_LED| A7   | XP-27 |  │ | 7 | IN-0 | GP-14 | RPI-19
|  6   |        |      |       |  │ | 5 | CMD | GP-15 | RPI-20
|  4   |        |      |       |  │ | 3 | OPT | GP-19 | RPI-25
|  2   |        |      |       |  │ | 1 | FN | GP-18 | RPI-24

## I2C Selection

* I2C0 is used for the I2C connection to MCP23017 and the trackpad
* GP20 and GP21 are wired for I2C control
* It is id 0x20
* The ~RESET pin is wired to GP-4 (active low)

## TPS65 Trackpad

* The trackpad is the TPS65 which is a multitouch trackpad that is the same dimensions as the original iBook touch pad
* It uses I2C and is wired to the same bus as the MCP23017
* The I2C address is 0x74