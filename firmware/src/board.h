// Display-, Touch- und Peripherie-Konfiguration des Sunton ESP32-2432S024.
// Die Pins stammen aus der Board-Definition des Projekts esp32-smartdisplay
// (rzeldent/platformio-espressif32-sunton, Datei esp32-2432S024R.json).
#pragma once

#include <LovyanGFX.hpp>

// --- Pinbelegung ------------------------------------------------------------
#define PIN_TFT_SCLK 14
#define PIN_TFT_MOSI 13
#define PIN_TFT_MISO 12
#define PIN_TFT_CS   15
#define PIN_TFT_DC    2
#define PIN_TFT_BL   27   // Hintergrundbeleuchtung, PWM-faehig

#define PIN_TOUCH_CS 33   // XPT2046 haengt am selben SPI-Bus wie das Display
#define PIN_TOUCH_IRQ 36

#define PIN_BOOT      0   // BOOT-Taster, gegen GND
#define PIN_LED_R     4   // Onboard-RGB-LED, LOW = an
#define PIN_LED_G    16
#define PIN_LED_B    17
#define PIN_LDR      34   // Fotowiderstand, nur Eingang
#define PIN_SPEAK    26   // kleiner Lautsprecher / Summer

// Welcher Controller verbaut ist, steht nirgends auf der Platine. Auf diesem
// Board ist es ein ST7789; mit dem ILI9341-Treiber kamen Spiegelschrift, ein
// verschobener Streifen und ein doppeltes Bild heraus. Umschaltbar, weil es
// dieselbe Platine auch mit ILI9341 gibt.
class LGFX : public lgfx::LGFX_Device {
#ifdef PANEL_ILI9341
  lgfx::Panel_ILI9341 _panel;
#else
  lgfx::Panel_ST7789  _panel;
#endif
  lgfx::Bus_SPI       _bus;
  lgfx::Light_PWM     _light;
#ifdef TOUCH_XPT2046
  lgfx::Touch_XPT2046 _touch;
#endif

 public:
  LGFX() {
    {  // SPI-Bus
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_TFT_SCLK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = PIN_TFT_MISO;
      cfg.pin_dc      = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {  // Panel
      auto cfg = _panel.config();
      cfg.pin_cs           = PIN_TFT_CS;
      cfg.pin_rst          = -1;      // haengt am Reset des ESP32
      cfg.pin_busy         = -1;
      cfg.panel_width      = 240;
      cfg.panel_height     = 320;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;       // bei spiegelverkehrtem Bild: 2 probieren
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = true;
      cfg.invert           = false;
      cfg.rgb_order        = false;   // Panel ist BGR
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = true;    // Touch teilt sich den Bus
      _panel.config(cfg);
    }
    {  // Hintergrundbeleuchtung
      auto cfg = _light.config();
      cfg.pin_bl      = PIN_TFT_BL;
      cfg.invert      = false;
      cfg.freq        = 12000;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
#ifdef TOUCH_XPT2046
    {  // Resistiver Touch -- Rohwerte, muss kalibriert werden
      auto cfg = _touch.config();
      cfg.x_min           = 300;
      cfg.x_max           = 3900;
      cfg.y_min           = 300;
      cfg.y_max           = 3900;
      cfg.pin_int         = PIN_TOUCH_IRQ;
      cfg.bus_shared      = true;
      cfg.offset_rotation = 0;
      cfg.spi_host        = SPI2_HOST;
      cfg.freq            = 1000000;
      cfg.pin_sclk        = PIN_TFT_SCLK;
      cfg.pin_mosi        = PIN_TFT_MOSI;
      cfg.pin_miso        = PIN_TFT_MISO;
      cfg.pin_cs          = PIN_TOUCH_CS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
#endif
    setPanel(&_panel);
  }
};
