/*
BSD 3-Clause License

Copyright (c) 2025, Derek Will
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
*/

#include "hardware/spi.h"

enum {
    REG_NOOP = 0x00,
    REG_DIGIT0 = 0x01,
    REG_DIGIT1 = 0x02,
    REG_DIGIT2 = 0x03,
    REG_DIGIT3 = 0x04,
    REG_DIGIT4 = 0x05,
    REG_DIGIT5 = 0x06,
    REG_DIGIT6 = 0x07,
    REG_DIGIT7 = 0x08,
    REG_DECODEMODE = 0x09,
    REG_INTENSITY = 0x0A,
    REG_SCANLIMIT = 0x0B,
    REG_SHUTDOWN = 0x0C,
    REG_DISPLAYTEST = 0x0F,
}; // Register Addresses

typedef enum {
    BRIGHTNESS_LVL_0 = 0x00,
    BRIGHTNESS_LVL_1 = 0x01,
    BRIGHTNESS_LVL_2 = 0x02,
    BRIGHTNESS_LVL_3 = 0x03,
    BRIGHTNESS_LVL_4 = 0x04,
    BRIGHTNESS_LVL_5 = 0x05,
    BRIGHTNESS_LVL_6 = 0x06,
    BRIGHTNESS_LVL_7 = 0x07,
    BRIGHTNESS_LVL_8 = 0x08,
    BRIGHTNESS_LVL_9 = 0x09,
    BRIGHTNESS_LVL_10 = 0x0A,
    BRIGHTNESS_LVL_11 = 0x0B,
    BRIGHTNESS_LVL_12 = 0x0C,
    BRIGHTNESS_LVL_13 = 0x0D,
    BRIGHTNESS_LVL_14 = 0x0E,
    BRIGHTNESS_LVL_15 = 0x0F,
} BrightnessLevel;

typedef enum {
    DISPLAY_DIGIT_0 = 0x00,
    DISPLAY_DIGITS_0_1 = 0x01,
    DISPLAY_DIGITS_0_2 = 0x02,
    DISPLAY_DIGITS_0_3 = 0x03,
    DISPLAY_DIGITS_0_4 = 0x04,
    DISPLAY_DIGITS_0_5 = 0x05,
    DISPLAY_DIGITS_0_6 = 0x06,
    DISPLAY_DIGITS_0_7 = 0x07,
} ScanLimit;

typedef enum {
    SHUTDOWN_YES = 0x00,
    SHUTDOWN_NO = 0x01,
} ShutdownControl;

typedef enum {
    DISPLAY_TEST_NO = 0x00,
    DISPLAY_TEST_YES = 0x01,
} DisplayTest;

typedef struct {
    spi_inst_t *spi_instance;
    uint32_t baudrate;
    uint32_t pin_cs;
    uint32_t pin_sck;
    uint32_t pin_mosi;
    uint32_t num_8x8_matrix;
    uint32_t smooth_scroll_rate;
    uint32_t discrete_scroll_rate;
} LedSpiConfig;

/*
Initialize SPI interface for controlling the 8x8 LED Matrix array.
*/
void init_led_spi(const LedSpiConfig *config);

/*
Write the designated character to the 8x8 LED Matrix specified by the index.

If an invalid index is specified then the function immediately returns without doing anything.
*/
void write_character(const LedSpiConfig *config, const uint32_t matrix_index, const char character);

/*
Write the designated string to the 8x8 LED Matrix array. 

Note that characters at string indices which exceed those of the LED Matrix array will be ignored (truncated).
*/
void write_string(const LedSpiConfig *config, const char* str);

/*
Show the designated message string on the 8x8 LED Matrix array via discrete (matrix-by-matrix) scrolling. 
*/
void show_message(const LedSpiConfig *config, const char* msg);

/*
Show the designated message string on the 8x8 LED Matrix array via smooth (dot-by-dot) scrolling.
*/
void show_message_smooth(const LedSpiConfig *config, const char* msg);

/*
Clear the display on all LED matrices completely.
*/
void clear_display(const LedSpiConfig *config);

/*
Set the brightness level of the 8x8 LED Matrix array.
*/
void set_brightness_level(const LedSpiConfig *config, const BrightnessLevel level);

/*
Enable/Disable Shutdown Mode on the 8x8 LED Matrix array.
*/
void set_shutdown_mode(const LedSpiConfig *config, const ShutdownControl ctrl);

/*
Enable/Disable Display Test Mode on the 8x8 LED Matrix array.
*/
void set_display_test_mode(const LedSpiConfig *config, const DisplayTest test);

/*
Configure how many digits (0-7) to display. Setting applies across all matrices.
*/
void set_scan_limit(const LedSpiConfig *config, const ScanLimit limit);

/*
Configure which digits are Code B Font decoded and which are not. Setting applies across all matrices.

Each bit in the byte value indicates whether or not Code B Font decoding for the corresponding digit (0-7) is enabled.
*/
void set_decode_mode(const LedSpiConfig *config, const uint8_t value);