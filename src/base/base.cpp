#include "base.h"
#include "../app.h"
#include "util.h"
#include <pin_config.h> // LCD pins and size

#define SERIAL_BAUD 115200
#define DISPLAY_SPI_HZ 80000000 // above the ST7789's rated 62.5 MHz; the next slower one is 40000000
#define DISPLAY_ROTATION 1      // quarter turns clockwise: 1 is landscape, 280 x 240; 3 is landscape the other way up
#define DISPLAY_ROW_OFFSET 20   // the panel's 280 rows start at row 20 of the controller's memory

struct Base {
  DisplayRef display; // s_display, not owned
  FontRef font;
  IconsRef icons;
  AppRef app;
};

HWCDC USBSerial; // declared in util.h, for LOG_*

// The library's C++ objects; static, so there's nothing to allocate or free.
static Arduino_ESP32SPI s_bus(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);
static Arduino_ST7789 s_display(&s_bus, LCD_RST, DISPLAY_ROTATION, true /* IPS */, LCD_WIDTH, LCD_HEIGHT, 0,
                                DISPLAY_ROW_OFFSET, 0, DISPLAY_ROW_OFFSET);

static DisplayRef prv_display_begin(void) {
  DisplayRef display = &s_display;
  GUARD_NOT_NULL(display->begin(DISPLAY_SPI_HZ), "Failed to start the display");
  display->fillScreen(BACKGROUND_COLOR); // before the backlight, so what was in its memory doesn't show
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  LOG_INFO("Display ready: %d x %d", display->width(), display->height());
  return display;
}

BaseRef base_init(void) {
  USBSerial.begin(SERIAL_BAUD);
  LOG_INFO("Base starting, reset reason: %d", (int)esp_reset_reason());

  ALLOC_REF(BaseRef, base);

  base->display = prv_display_begin();
  GUARD_INIT(base->display, base_deinit, base);

  base->font = font_init();
  GUARD_INIT(base->font, base_deinit, base);

  base->icons = icons_init();
  GUARD_INIT(base->icons, base_deinit, base);

  base->app = app_init(AppOptions{.base = base}); // last: it uses the rest
  GUARD_INIT(base->app, base_deinit, base);

  LOG_INFO("Base started");
  return base;
}

void base_loop(BaseRef base) {
  if (!base) {
    return;
  }
  app_update(base->app);
  app_draw(base->app);
  delay(5); // let the CPU idle between updates
}

DisplayRef base_get_display(BaseRef base) {
  return base ? base->display : NULL;
}

FontRef base_get_font(BaseRef base) {
  return base ? base->font : NULL;
}

IconsRef base_get_icons(BaseRef base) {
  return base ? base->icons : NULL;
}

void base_deinit(BaseRef base) {
  if (!base) {
    return;
  }
  app_deinit(base->app);
  icons_deinit(base->icons);
  font_deinit(base->font);
  free(base);
}
