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

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "font_8x8_dot.h"
#include "LED_SPI.h"

static const uint8_t NUM_ROWS = 8;
static const uint8_t NUM_COLS = 8;  

/*
Message format (16 bits):
    D15-D12: 'Don't Care' bits
    D11-D8: Register Address
    D7-D0: Data
*/
static void max7219_spi_write(const LedSpiConfig *config, const uint8_t register_address, const uint8_t data) {
    uint8_t buf[2] = { register_address, data };
    spi_write_blocking(config->spi_instance, buf, 2);
}

/*
Typically, multiple MAX7219 8x8 LED Matrix Modules are cascaded together. 

Each module will process a message based on where the module is in the sequence. 
The module closest to the Pico processes the last message, while the module furthest from the Pico processes the first message.

In this code, the closest matrix unit is index 'NUM_8x8_MATRIX - 1' and the furthest matrix unit is always index 0.
For example, in the scenario where 4 MAX7219 8x8 LED Matrix Modules are connected together, then the closest unit is index 3.

[0][1][2][3]<-Pico
*/
static void write_register_all_matrices(const LedSpiConfig *config, const uint8_t register_address, const uint8_t data) {
    gpio_put(config->pin_cs, 0); // active low
    for (uint32_t i = 0; i < config->num_8x8_matrix; i++) {
        max7219_spi_write(config, register_address, data);
    }
    gpio_put(config->pin_cs, 1); // inactive high
}

/* See note on `write_register_all_matrices` */
static void write_all_rows(const LedSpiConfig *config, const uint32_t matrix_index, const uint8_t rows[NUM_ROWS]) {
    for (uint8_t row_idx = 0; row_idx < NUM_ROWS; row_idx++) {
        gpio_put(config->pin_cs, 0); // active low

        // write NOOPs to the non-selected matrices that are before our selected matrix
        for (uint32_t i = 0; i < matrix_index; i++) {
            max7219_spi_write(config, REG_NOOP, REG_NOOP);
        }

        // add one to the row index in order to compute the proper register address which corresponds to the row
        max7219_spi_write(config, REG_DIGIT0 + row_idx, rows[row_idx]);

         // write NOOPs so non-selected matrices after our selected matrix are not updated
        for (uint32_t i = 0; i < config->num_8x8_matrix - matrix_index - 1; i++) {
            max7219_spi_write(config, REG_NOOP, REG_NOOP);
        }

        gpio_put(config->pin_cs, 1); // inactive high
    }
}

static bool is_string_valid(const char* str) {
    int32_t len = strlen(str);
    int32_t limit = (sizeof(FONT_8x8_DOT) / NUM_ROWS) - 1;
    for (int32_t i = 0; i < len; i++) {
        if (str[i] > limit) {
            return false;
        }
    }
    return true;
}

static void smooth_offset_write(const LedSpiConfig *config, const char* str, const uint32_t col_idx) {
    const uint8_t CURR_MATRIX_OFFSET = 8;
    const uint8_t RIGHT_MATRIX_OFFSET = 16;
    uint32_t len = strlen(str);
    uint8_t currMatrix[3 * NUM_ROWS];  // bitmap for the current matrix and each neighboring matrix
    uint32_t byteOffset = col_idx / NUM_COLS;
    uint32_t bitOffset = col_idx - (byteOffset * NUM_COLS);
    
    for (uint32_t matrix_idx = 0; matrix_idx < config->num_8x8_matrix; matrix_idx++) {
        memset(currMatrix, 0, sizeof(currMatrix));

        // get left character, if possible
        uint32_t leftCharIdx = byteOffset + matrix_idx - 1;
        if (leftCharIdx >= 0) {     
            // get data to the left of current character
            for (uint8_t i = 0; i < NUM_ROWS; i++) {
                currMatrix[i] = FONT_8x8_DOT[str[leftCharIdx]][i];
            }
        }

        // get the current character, if possible
        uint32_t currCharIdx = byteOffset + matrix_idx;
        if (currCharIdx < len) {
            for (uint8_t i = 0; i < NUM_ROWS; i++) {
                currMatrix[i + CURR_MATRIX_OFFSET] = FONT_8x8_DOT[str[currCharIdx]][i];
            }
        }

        // get right character, if possible
        uint32_t rightCharIdx = byteOffset + matrix_idx + 1;
        if (rightCharIdx < len) {
            // get data to the right of the current character
            for (uint8_t i = 0; i < NUM_ROWS; i++) {
                currMatrix[i + RIGHT_MATRIX_OFFSET] = FONT_8x8_DOT[str[rightCharIdx]][i];
            }
        }

        // merge, shift by appropriate offset, and extract resulting bitmap values
        uint8_t matrix_rows[NUM_ROWS];
        for (uint8_t i = 0; i < NUM_ROWS; i++) {
            uint32_t mergeValue = (currMatrix[i] << 16 | currMatrix[i + CURR_MATRIX_OFFSET] << 8 | currMatrix[i + RIGHT_MATRIX_OFFSET]);
            uint32_t shiftValue = mergeValue << bitOffset;
            matrix_rows[i] = shiftValue >> 8;
        }

        write_all_rows(config, matrix_idx, matrix_rows);
    }
}

void init_led_spi(const LedSpiConfig *config)
{
    // SPI initialisation: MOSI Only
    spi_init(config->spi_instance, config->baudrate);
    gpio_set_function(config->pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(config->pin_mosi, GPIO_FUNC_SPI);

    // Initialize Chip Select: CS is active-low so initialize in high state 
    gpio_set_function(config->pin_cs, GPIO_FUNC_SIO);
    gpio_set_dir(config->pin_cs, GPIO_OUT);
    gpio_put(config->pin_cs, 1);
}

void write_character(const LedSpiConfig *config, const uint32_t matrix_index, const char character) {
    if (matrix_index >= config->num_8x8_matrix)
        return;

    if (character >= sizeof(FONT_8x8_DOT) / NUM_ROWS)
        return;

    uint8_t matrix_rows[NUM_ROWS];
    for (uint8_t row_idx = 0; row_idx < NUM_ROWS; row_idx++) {
        matrix_rows[row_idx] = FONT_8x8_DOT[character][row_idx];
    }

    write_all_rows(config, matrix_index, matrix_rows);
}

void write_string(const LedSpiConfig *config, const char* str) {
    if (is_string_valid(str)) {
        uint32_t matrix_idx;
        for (matrix_idx = 0; matrix_idx < config->num_8x8_matrix && *str; matrix_idx++) {
            write_character(config, matrix_idx, *str++);
        }

        // write space character for the rest of the available matrices
        while (matrix_idx < config->num_8x8_matrix) {
            write_character(config, matrix_idx++, ' ');
        }
    }
}

void show_message(const LedSpiConfig *config, const char* msg) {
    if (is_string_valid(msg)) {
        write_string(config, msg);
        uint32_t msgCharOffset = 0;
        while (config->num_8x8_matrix + msgCharOffset++ < strlen(msg)) {
            sleep_ms(config->discrete_scroll_rate);
            write_string(config, &msg[msgCharOffset]);
        }

        while (msgCharOffset--) {
            sleep_ms(config->discrete_scroll_rate);
            write_string(config, &msg[msgCharOffset]);
        }
    }
}

void show_message_smooth(const LedSpiConfig *config, const char* msg) {
    if (is_string_valid(msg)) {
        write_string(config, msg);
        uint32_t msgColOffset = 0;
        uint32_t upperColLimit = strlen(msg) * NUM_COLS;
        uint32_t displayColCount = config->num_8x8_matrix * NUM_COLS;
        while (displayColCount + msgColOffset++ < upperColLimit) {
            sleep_ms(config->smooth_scroll_rate);
            smooth_offset_write(config, msg, msgColOffset);
        }

        while(msgColOffset--) {
            sleep_ms(config->smooth_scroll_rate);
            smooth_offset_write(config, msg, msgColOffset);
        }
    }
}

void clear_display(const LedSpiConfig *config) {
    for (uint8_t i = 0; i < NUM_ROWS; i++) {
        write_register_all_matrices(config, REG_DIGIT0 + i, 0);
    }
}

void set_brightness_level(const LedSpiConfig *config, const BrightnessLevel level) {
    write_register_all_matrices(config, REG_INTENSITY, level);
}

void set_shutdown_mode(const LedSpiConfig *config, const ShutdownControl ctrl) {
    write_register_all_matrices(config, REG_SHUTDOWN, ctrl);
}

void set_display_test_mode(const LedSpiConfig *config, const DisplayTest test) {
    write_register_all_matrices(config, REG_DISPLAYTEST, test);
}

void set_scan_limit(const LedSpiConfig *config, const ScanLimit limit) {
    write_register_all_matrices(config, REG_SCANLIMIT, limit);
}

void set_decode_mode(const LedSpiConfig *config, const uint8_t value) {
    write_register_all_matrices(config, REG_DECODEMODE, value);
}