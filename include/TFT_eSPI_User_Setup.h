#pragma once

// User setup for ESP32 Cheap Yellow Display (ESP32-2432S028R)
// Using TFT_eSPI + XPT2046 touch

#define USER_SETUP_ID 206

// Display is usually ILI9341 or ST7789/ST7796 depending on variant. Most CYD 2.8" are ILI9341.
#define ILI9341_DRIVER

// SPI pins (VSPI)
#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_SCLK 18
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST   4

// Touch (XPT2046) is on the same SPI bus, separate CS and IRQ
#define TOUCH_CS  21
#define TOUCH_IRQ 36

// Backlight pin (some boards use 32)
#define TFT_BL   32
#define TFT_BACKLIGHT_ON HIGH

#define SPI_FREQUENCY  40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY 2500000

// Rotation 1 = landscape with USB on the left typically
#define TFT_ROTATION 1
