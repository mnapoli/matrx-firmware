#pragma once

/* Two quick presses on RESET (back of the board) enter the bootloader: the RPI-RP2 drive shows up. */
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 500U

/* Edge LEDs: the pulse of rgb_matrix_kb.inc, drawn 200 times per second in one go */
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_CUSTOM_PULSE
#define RGB_MATRIX_LED_FLUSH_LIMIT 5
#define RGB_MATRIX_LED_PROCESS_LIMIT 18

/* Screen: bare ST7789 1.14" 135x240 panel on J2 */
#define SPI_DRIVER SPID1
#define SPI_SCK_PIN GP26
#define SPI_MOSI_PIN GP27
#define SPI_MISO_PIN NO_PIN // GP28 and the other MISO pins are taken
#define LCD_CS_PIN GP25
#define LCD_DC_PIN GP28
#define LCD_RST_PIN GP0
#define LCD_BL_PIN GP1
#define QUANTUM_PAINTER_DISPLAY_TIMEOUT 0
