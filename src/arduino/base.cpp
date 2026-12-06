#include "../base/base.h"
#include "../app.h"
#include "../base/util.h"
#include "touch.h"
#include "wifi_credentials.h" // not in git: copy wifi_credentials.example.h
#include <Arduino_GFX_Library.h>
#include <pin_config.h> // LCD pins and size

// The base on the board, see base.h.

#define DISPLAY_SPI_HZ 80000000 // above the ST7789's rated 62.5 MHz; the next slower one is 40000000
#define DISPLAY_ROTATION 3      // quarter turns clockwise: 1 is landscape, 280 x 240; 3 is landscape the other way up
#define DISPLAY_ROW_OFFSET 20   // the panel's 280 rows start at row 20 of the controller's memory

struct Base {
  DisplayRef display; // draws on s_gfx
  ContextRef ctx;
  TouchRef touch; // NULL if it didn't start
  WifiRef wifi;   // NULL if it didn't start or there's no network in wifi_credentials.h
  ClockRef clock;
  HttpRef http;
  AppRef app;
};

// The library's C++ objects; static, so there's nothing to allocate or free.
static Arduino_ESP32SPI s_bus(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);
static Arduino_ST7789 s_gfx(&s_bus, LCD_RST, DISPLAY_ROTATION, true /* IPS */, LCD_WIDTH, LCD_HEIGHT, 0,
                            DISPLAY_ROW_OFFSET, 0, DISPLAY_ROW_OFFSET);

static void prv_draw_display(Point origin, const uint16_t *pixels, int16_t width, int16_t height, void *context) {
  // The library doesn't change the pixels, but its parameter isn't const.
  s_gfx.draw16bitRGBBitmap(origin.x, origin.y, (uint16_t *)pixels, width, height);
}

static DisplayRef prv_display_begin(void) {
  GUARD_NOT_NULL(s_gfx.begin(DISPLAY_SPI_HZ), "Failed to start the display");
  s_gfx.fillScreen(BACKGROUND_COLOR); // before the backlight, so what was in its memory doesn't show
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  LOG_INFO("Display ready: %d x %d", s_gfx.width(), s_gfx.height());
  return display_init(DisplayOptions{
      .width = s_gfx.width(),
      .height = s_gfx.height(),
      .handler = prv_draw_display,
  });
}

static void prv_handle_tap(Point point, void *context) {
  app_tap(((BaseRef)context)->app, point);
}

BaseRef base_init(void) {
  platform_init();
  LOG_INFO("Base starting, reset reason: %d", (int)esp_reset_reason());

  ALLOC_REF(BaseRef, base);

  base->display = prv_display_begin();
  GUARD_INIT(base->display, base_deinit, base);

  base->ctx = context_init();
  GUARD_INIT(base->ctx, base_deinit, base);

  // Not guarded: without touch there's still something to see.
  base->touch = touch_init(TouchOptions{
      .gfx = &s_gfx,
      .handler = prv_handle_tap,
      .context = base,
  });

  // Not guarded either. It connects later, in base_loop.
  base->wifi = wifi_init(WifiOptions{.ssid = WIFI_SSID, .password = WIFI_PASSWORD});

  base->clock = clock_init(ClockOptions{.wifi = base->wifi});
  GUARD_INIT(base->clock, base_deinit, base);

  base->http = http_init();
  GUARD_INIT(base->http, base_deinit, base);

  base->app = app_init(AppOptions{.base = base}); // last: it uses the rest
  GUARD_INIT(base->app, base_deinit, base);

  LOG_INFO("Base started");
  return base;
}

void base_loop(BaseRef base) {
  if (!base) {
    return;
  }
  touch_update(base->touch);
  wifi_update(base->wifi);
  clock_update(base->clock);
  http_update(base->http);
  app_update(base->app);
  app_draw(base->app);
  delay(5); // let the CPU idle between updates
}

DisplayRef base_get_display(BaseRef base) {
  return base ? base->display : NULL;
}

ContextRef base_get_context(BaseRef base) {
  return base ? base->ctx : NULL;
}

WifiRef base_get_wifi(BaseRef base) {
  return base ? base->wifi : NULL;
}

ClockRef base_get_clock(BaseRef base) {
  return base ? base->clock : NULL;
}

HttpRef base_get_http(BaseRef base) {
  return base ? base->http : NULL;
}

void base_deinit(BaseRef base) {
  if (!base) {
    return;
  }
  app_deinit(base->app);
  http_deinit(base->http);
  clock_deinit(base->clock);
  wifi_deinit(base->wifi);
  touch_deinit(base->touch);
  context_deinit(base->ctx);
  display_deinit(base->display);
  free(base);
}
