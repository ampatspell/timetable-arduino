#include "app.h"
#include "base/util.h"
#include "placeholder/placeholder.h"
#include "screens/screens.h"

// https://www.waveshare.com/ESP32-S3-Touch-LCD-1.69.htm
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

#define SCREEN_INTERVAL_MS 3000 // how long a screen is shown, including the slide to it

struct App {
  BaseRef base; // not owned
  PlaceholderRef first;
  PlaceholderRef second;
  ScreensRef screens;
  bool is_second_shown;
  uint32_t shown_ms; // when the current screen was shown
};

static void prv_placeholder_draw(DisplayRef display, void *context) {
  placeholder_draw((PlaceholderRef)context, display);
}

static void prv_show(AppRef app, bool is_second) {
  Screen screen = {
      .update = NULL, // never changes
      .draw = prv_placeholder_draw,
      .context = is_second ? app->second : app->first,
  };
  if (screens_show(app->screens, screen, is_second ? SCREENS_DIRECTION_LEFT : SCREENS_DIRECTION_RIGHT)) {
    app->is_second_shown = is_second;
    app->shown_ms = millis();
  }
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;

  app->first = placeholder_init(PlaceholderOptions{
      .font = base_get_font(app->base),
      .title = "First screen",
      .text = "Čau, Maija saule! ❤",
  });
  GUARD_INIT(app->first, app_deinit, app);

  app->second = placeholder_init(PlaceholderOptions{
      .font = base_get_font(app->base),
      .title = "Second screen",
      .text = "Timetable goes here",
  });
  GUARD_INIT(app->second, app_deinit, app);

  app->screens = screens_init(ScreensOptions{
      .display = base_get_display(app->base),
      .background = BACKGROUND_COLOR,
  });
  GUARD_INIT(app->screens, app_deinit, app);

  prv_show(app, false);
  return app;
}

void app_update(AppRef app) {
  if (!app) {
    return;
  }
  if (millis() - app->shown_ms >= SCREEN_INTERVAL_MS) {
    prv_show(app, !app->is_second_shown);
  }
  screens_update(app->screens);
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
  placeholder_deinit(app->second);
  placeholder_deinit(app->first);
  free(app);
}
