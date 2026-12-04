#include "app.h"
#include "base/util.h"
#include "screens/main_screen.h"
#include "screens/message_screen.h"
#include "screens/screens.h"

// https://www.waveshare.com/ESP32-S3-Touch-LCD-1.69.htm
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

#define OUTDATED_MS (10 * 60 * 1000) // how long the main screen stays while its data can't be updated

struct App {
  BaseRef base; // not owned
  MainScreenRef main_screen;
  MessageScreenRef message_screen;
  ScreensRef screens;
  bool is_main_screen_shown; // or sliding in
  uint32_t up_to_date_ms;    // when the main screen's data last was up to date
};

// What the message screen says while the main screen's data isn't there, or is outdated.
static const char *prv_get_status_text(AppRef app) {
  WifiRef wifi = base_get_wifi(app->base);
  if (!wifi) {
    return "No Wi-Fi";
  }
  if (!wifi_is_connected(wifi)) {
    return wifi_has_failed(wifi) ? "Connection failed,\nretrying…" : "Connecting to Wi-Fi…";
  }
  return main_screen_has_failed(app->main_screen) ? "Failed to request data" : "Requesting data…";
}

static bool prv_main_screen_update(void *context) {
  return main_screen_update((MainScreenRef)context);
}

static void prv_main_screen_draw(DisplayRef display, void *context) {
  main_screen_draw((MainScreenRef)context, display);
}

static void prv_show_main_screen(AppRef app) {
  Screen screen = {
      .update = prv_main_screen_update,
      .draw = prv_main_screen_draw,
      .context = app->main_screen,
  };
  if (screens_show(app->screens, screen, SCREENS_DIRECTION_LEFT)) {
    app->is_main_screen_shown = true;
  }
}

static bool prv_message_screen_update(void *context) {
  return message_screen_update((MessageScreenRef)context);
}

static void prv_message_screen_draw(DisplayRef display, void *context) {
  message_screen_draw((MessageScreenRef)context, display);
}

static void prv_show_message_screen(AppRef app) {
  Screen screen = {
      .update = prv_message_screen_update,
      .draw = prv_message_screen_draw,
      .context = app->message_screen,
  };
  if (screens_show(app->screens, screen, SCREENS_DIRECTION_RIGHT)) {
    app->is_main_screen_shown = false;
  }
}

// Shows the main screen when its data is up to date, and the message screen when it hasn't been for too long.
static void prv_update_shown_screen(AppRef app) {
  if (main_screen_is_up_to_date(app->main_screen)) {
    app->up_to_date_ms = millis();
    if (!app->is_main_screen_shown) {
      prv_show_main_screen(app);
    }
  } else if (app->is_main_screen_shown && millis() - app->up_to_date_ms >= OUTDATED_MS) {
    prv_show_message_screen(app);
  }
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;

  ContextRef ctx = base_get_context(app->base);

  app->main_screen = main_screen_init(MainScreenOptions{
      .ctx = ctx,
      .clock = base_get_clock(app->base),
      .http = base_get_http(app->base),
      .wifi = base_get_wifi(app->base),
  });
  GUARD_INIT(app->main_screen, app_deinit, app);

  app->message_screen = message_screen_init(MessageScreenOptions{
      .ctx = ctx,
      .icon = ICON_ID_CLOCK,
      .text = prv_get_status_text(app),
  });
  GUARD_INIT(app->message_screen, app_deinit, app);

  app->screens = screens_init(ScreensOptions{
      .display = base_get_display(app->base),
      .background = BACKGROUND_COLOR,
  });
  GUARD_INIT(app->screens, app_deinit, app);

  prv_show_message_screen(app);
  return app;
}

void app_tap(AppRef app, Point point) {
  if (!app) {
    return;
  }
  screens_tap(app->screens, point);
}

void app_update(AppRef app) {
  if (!app) {
    return;
  }
  message_screen_set_text(app->message_screen, prv_get_status_text(app));
  main_screen_update_items(app->main_screen); // also while another screen is shown
  prv_update_shown_screen(app);
  screens_update(app->screens); // after the message and the items, to draw what changed
}

void app_draw(AppRef app) {
  if (!app) {
    return;
  }
  screens_draw(app->screens);
}

void app_deinit(AppRef app) {
  if (!app) {
    return;
  }
  screens_deinit(app->screens);
  message_screen_deinit(app->message_screen);
  main_screen_deinit(app->main_screen);
  free(app);
}
