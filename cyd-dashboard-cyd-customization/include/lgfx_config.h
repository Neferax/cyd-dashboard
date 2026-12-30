#pragma once

// ─────────────────────────────────────────────────────────────
//  Desktop / SDL2 simulation
//  LovyanGFX auto-detects SDL when LGFX_AUTODETECT is defined
//  and SDL2 headers are on the include path.
// ─────────────────────────────────────────────────────────────
#ifdef LGFX_SDL

#define LGFX_AUTODETECT
#include <LovyanGFX.h>
#include <LGFX_AUTODETECT.hpp>
// LGFX is now the auto-detected SDL class.
// Constructor: LGFX(int width, int height, uint8_t scaling = 1)

// ─────────────────────────────────────────────────────────────
//  Hardware – Cheap Yellow Display (ESP32 + ILI9341 + XPT2046)
// ─────────────────────────────────────────────────────────────
#else  // BOARD_CYD

#include <LovyanGFX.hpp>

// Board variant switches, override in platformio.ini (-DCYD_...=x).
#ifndef CYD_ST7789
#define CYD_ST7789     0   // 1 = ST7789 panel (most boards with 2 USB ports)
#endif
#ifndef CYD_INVERT
#define CYD_INVERT     0   // 1 if colours look like a photo negative
#endif
#ifndef CYD_RGB_ORDER
#define CYD_RGB_ORDER  0   // 1 if red and blue are swapped
#endif
#ifndef CYD_ROTATION
#define CYD_ROTATION   1   // 1 / 3 = landscape, 4..7 = mirrored variants
#endif

#if FALSE
#define CYD28_TouchR_CAL_XMIN   185
#define CYD28_TouchR_CAL_XMAX   3700
#define CYD28_TouchR_CAL_YMIN   280
#define CYD28_TouchR_CAL_YMAX   3850
#else
#define CYD28_TouchR_CAL_XMIN   300
#define CYD28_TouchR_CAL_XMAX   3900
#define CYD28_TouchR_CAL_YMIN   200
#define CYD28_TouchR_CAL_YMAX   3700
#endif




/**
 * @brief LovyanGFX device for the standard Cheap Yellow Display (ILI9341 + XPT2046).
 *
 * Wires up the display on HSPI, the PWM backlight, and the XPT2046 touch panel.
 * The touch is deliberately software bit-banged (spi_host = -1) so the VSPI
 * hardware peripheral stays free for the SD card (see the touch config below).
 */
class LGFX : public lgfx::LGFX_Device
{
#if CYD_ST7789
    lgfx::Panel_ST7789   _panel_instance;
#else
    lgfx::Panel_ILI9341  _panel_instance;
#endif
    lgfx::Bus_SPI        _bus_instance;
    lgfx::Light_PWM      _light_instance;
    lgfx::Touch_XPT2046  _touch_instance;

public:
    /** @brief Construct and configure the display bus, panel, backlight, and touch. */
    LGFX(void)
    {
        {   // SPI bus – display (HSPI)
            auto cfg = _bus_instance.config();
            cfg.spi_host    = HSPI_HOST;
            cfg.spi_mode    = 0;
            cfg.freq_write  = 40000000;  // Conservative ILI9341 clock for reliable CYD output
            cfg.freq_read   = 20000000;
            cfg.spi_3wire   = false;
            cfg.use_lock    = true;
            cfg.dma_channel = 0;  // Disable SPI DMA: avoids corrupted/partial rows on affected CYD panels
            cfg.pin_sclk    = 14;
            cfg.pin_mosi    = 13;
            cfg.pin_miso    = 12;
            cfg.pin_dc      = 2;
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }

        {   // TFT panel (controller selected for CYD revision)
            auto cfg = _panel_instance.config();
            cfg.pin_cs           = 15;
            cfg.pin_rst          = -1;
            cfg.pin_busy         = -1;
            // ILI9341 native coordinates are portrait 240x320. main.cpp uses
            // setRotation(1), exposing the dashboard's logical 320x240 landscape.
            cfg.memory_width     = CYD_PANEL_W;
            cfg.memory_height    = CYD_PANEL_H;
            cfg.panel_width      = CYD_PANEL_W;
            cfg.panel_height     = CYD_PANEL_H;
            cfg.offset_x         = 0;
            cfg.offset_y         = 0;
            cfg.offset_rotation  = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits  = 1;
            cfg.readable         = true;
            cfg.invert           = CYD_INVERT;
            cfg.rgb_order        = CYD_RGB_ORDER;
            cfg.dlen_16bit       = false;
            cfg.bus_shared       = true;
            _panel_instance.config(cfg);
        }

        {   // Backlight PWM
            auto cfg = _light_instance.config();
            cfg.pin_bl      = 21;
            cfg.invert      = false;
            cfg.freq        = 44100;
            cfg.pwm_channel = 7;
            _light_instance.config(cfg);
            _panel_instance.setLight(&_light_instance);
        }

        {   // Touch – XPT2046 (VSPI)
            auto cfg = _touch_instance.config();
            cfg.x_min           = CYD28_TouchR_CAL_XMIN;
            cfg.x_max           = CYD28_TouchR_CAL_XMAX;
            cfg.y_min           = CYD28_TouchR_CAL_YMIN;
            cfg.y_max           = CYD28_TouchR_CAL_YMAX;
            cfg.pin_int         = 36;
            cfg.bus_shared      = true;
            // Display rotation is set in main.cpp; touch rotation offset remains independent.
            //cfg.offset_rotation = 0;      //  0,0 top right
            //cfg.offset_rotation = 1;    //  0,0 top left. X & Y swapped.  
            //cfg.offset_rotation = 2;    //  0,0 bottom left.
            //cfg.offset_rotation = 3;    //  0,0 bottom right. X & Y swapped.
            //cfg.offset_rotation = 4;    //  0,0 bottom right.        
            //cfg.offset_rotation = 5;    //  0,0 top right. X & Y swapped.
            cfg.offset_rotation = 0;
            //cfg.offset_rotation = 7;    //  0,0 bottom left. X & Y swapped.
            // spi_host = -1 → LovyanGFX bit-bangs the touch in software, leaving
            // the VSPI hardware peripheral free for the SD card (which is wired to
            // the VSPI pins 18/19/23/5). Touch is low-bandwidth, so bit-banging is
            // fine; this is how the SD screenshot feature can coexist with touch.
            cfg.spi_host        = -1;
            cfg.freq            = 2500000;
            cfg.pin_sclk        = 25;
            cfg.pin_mosi        = 32;
            cfg.pin_miso        = 39;
            cfg.pin_cs          = 33;
            _touch_instance.config(cfg);
            _panel_instance.setTouch(&_touch_instance);
        }

        setPanel(&_panel_instance);
    }
};

#endif  // LGFX_SDL / BOARD_CYD

extern LGFX tft;
