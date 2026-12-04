// Display mit umschaltbarem Treiber. Diese 2.4"-Module gibt es mit ILI9341
// und mit ST7789; welcher verbaut ist, steht nirgends dran.
#pragma once

#include <LovyanGFX.hpp>

#include "board.h"

class MultiLGFX : public lgfx::LGFX_Device {
 public:
  lgfx::Bus_SPI        bus;
  lgfx::Light_PWM      light;
  lgfx::Panel_ILI9341  panelIli;
  lgfx::Panel_ST7789   panelSt;

  MultiLGFX() {
    auto bcfg = bus.config();
    bcfg.spi_host    = SPI2_HOST;
    bcfg.spi_mode    = 0;
    bcfg.freq_write  = 40000000;
    bcfg.freq_read   = 16000000;
    bcfg.spi_3wire   = false;
    bcfg.use_lock    = true;
    bcfg.dma_channel = SPI_DMA_CH_AUTO;
    bcfg.pin_sclk    = PIN_TFT_SCLK;
    bcfg.pin_mosi    = PIN_TFT_MOSI;
    bcfg.pin_miso    = PIN_TFT_MISO;
    bcfg.pin_dc      = PIN_TFT_DC;
    bus.config(bcfg);

    auto lcfg = light.config();
    lcfg.pin_bl      = PIN_TFT_BL;
    lcfg.invert      = false;
    lcfg.freq        = 12000;
    lcfg.pwm_channel = 7;
    light.config(lcfg);

    setupPanel(panelIli);
    setupPanel(panelSt);
    setPanel(&panelIli);
  }

  void setupPanel(lgfx::Panel_Device& p) {
    auto cfg = p.config();
    cfg.pin_cs           = PIN_TFT_CS;
    cfg.pin_rst          = -1;
    cfg.pin_busy         = -1;
    cfg.panel_width      = 240;
    cfg.panel_height     = 320;
    cfg.offset_x         = 0;
    cfg.offset_y         = 0;
    cfg.offset_rotation  = 0;
    cfg.dummy_read_pixel = 8;
    cfg.dummy_read_bits  = 1;
    cfg.readable         = true;
    cfg.invert           = false;
    cfg.rgb_order        = false;
    cfg.dlen_16bit       = false;
    cfg.bus_shared       = true;
    p.config(cfg);
    p.setBus(&bus);
    p.setLight(&light);
  }

  void useDriver(uint8_t d) {
    setPanel(d == 0 ? (lgfx::Panel_Device*)&panelIli
                    : (lgfx::Panel_Device*)&panelSt);
    init();
    setBrightness(220);
  }
};

