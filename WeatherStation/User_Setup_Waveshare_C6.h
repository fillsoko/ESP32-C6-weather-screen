// TFT_eSPI configuration for Waveshare ESP32-C6-LCD-1.47
// Copy the contents of this file into:
//   ~/Documents/Arduino/libraries/TFT_eSPI/User_Setup.h
// (replace ALL existing content)

#define ST7789_DRIVER

#define TFT_WIDTH  172
#define TFT_HEIGHT 320

// SPI pins for Waveshare ESP32-C6-LCD-1.47
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   14
#define TFT_DC   15
#define TFT_RST  21
#define TFT_BL   22

#define TFT_BACKLIGHT_ON HIGH

// Fonts
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

#define SPI_FREQUENCY  40000000
#define SPI_READ_FREQUENCY  20000000
