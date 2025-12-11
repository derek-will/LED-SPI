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

/* 
Wiring Connections

   Raspberry Pi Pico           MAX7219
   =========================   =======
   Pin 22 (GPIO 17) SPI0 CS    CS (LOAD)
   Pin 24 (GPIO 18) SPI0 SCK   CLK
   Pin 25 (GPIO 19) SPI0 TX    DIN
   Pin 38 GND                  GND
   Pin 40 VBUS                 VCC

*/

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "LED_SPI.h"

// SPI Defines
#define SPI_PORT spi0
#define PIN_CS   17
#define PIN_SCK  18
#define PIN_MOSI 19
#define SPI_BAUD_RATE 10000000

// Number of MAX7219 modules linked together 
#define NUM_8x8_MATRIX 4

#define SMOOTH_SCROLL_RATE_MS 300
#define DISCRETE_SCROLL_RATE_MS 1000

int main() {
    stdio_init_all();

    LedSpiConfig config;
    memset(&config, 0, sizeof(config));
    config.spi_instance = SPI_PORT;
    config.baudrate = SPI_BAUD_RATE;
    config.pin_cs = PIN_CS;
    config.pin_sck = PIN_SCK;
    config.pin_mosi = PIN_MOSI;
    config.num_8x8_matrix = NUM_8x8_MATRIX;
    config.smooth_scroll_rate = SMOOTH_SCROLL_RATE_MS;
    config.discrete_scroll_rate = DISCRETE_SCROLL_RATE_MS;
    init_led_spi(&config);

    set_shutdown_mode(&config, SHUTDOWN_YES);
    set_display_test_mode(&config, DISPLAY_TEST_NO);
    set_scan_limit(&config, DISPLAY_DIGITS_0_7); // use 8 digits
    set_decode_mode(&config, 0x00); // no decode mode
    set_shutdown_mode(&config, SHUTDOWN_NO);  
    set_brightness_level(&config, BRIGHTNESS_LVL_4);
    clear_display(&config);

    // demo single character writing
    write_character(&config, 0, 'A');
    write_character(&config, 3, 0x34);
    write_character(&config, 2, 0x37);
    write_character(&config, 1, '+');
    sleep_ms(2000);

    // demo string writing
    write_string(&config, "Leaf");
    sleep_ms(2000);
    
    // demo discrete message scrolling
    show_message(&config, "Sample Text");
    sleep_ms(2000);

    // demo smooth message scrolling
    show_message_smooth(&config, "Nice job!");
}