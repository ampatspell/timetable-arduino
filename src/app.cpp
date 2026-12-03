#include "app.h"
#include "base/util.h"
#include "placeholder/placeholder.h"
#include "screens/message_screen.h"
#include "screens/screens.h"

// https://www.waveshare.com/ESP32-S3-Touch-LCD-1.69.htm
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

#define SCREEN_INTERVAL_MS 3000 // how long a screen is shown, including the slide to it

struct App {
  BaseRef base; // not owned
  MessageScreenRef message_screen;
  PlaceholderRef placeholder;
  ScreensRef screens;
  bool is_placeholder_shown;
  uint32_t shown_ms; // when the current screen was shown
};

static bool prv_message_screen_update(void *context) {
  return message_screen_update((MessageScreenRef)context);
}

static void prv_message_screen_draw(DisplayRef display, void *context) {
  message_screen_draw((MessageScreenRef)context, display);
}

static void prv_placeholder_draw(DisplayRef display, void *context) {
  placeholder_draw((PlaceholderRef)context, display);
}

static bool prv_show_message_screen(AppRef app) {
  Screen screen = {
      .update = prv_message_screen_update,
      .draw = prv_message_screen_draw,
      .context = app->message_screen,
  };
  return screens_show(app->screens, screen, SCREENS_DIRECTION_RIGHT);
}

static bool prv_show_placeholder(AppRef app) {
  Screen screen = {
      .update = NULL, // never changes
      .draw = prv_placeholder_draw,
      .context = app->placeholder,
  };
  return screens_show(app->screens, screen, SCREENS_DIRECTION_LEFT);
}

static void prv_show(AppRef app, bool is_placeholder) {
  if (is_placeholder ? prv_show_placeholder(app) : prv_show_message_screen(app)) {
    app->is_placeholder_shown = is_placeholder;
    app->shown_ms = millis();
  }
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;

  app->message_screen = message_screen_init(MessageScreenOptions{
      .font = base_get_font(app->base),
      .icons = base_get_icons(app->base),
      .icon = ICON_ID_SUN,
      .text = "Čau,\nMaija saule! ❤",
  });
  GUARD_INIT(app->message_screen, app_deinit, app);

  app->placeholder = placeholder_init(PlaceholderOptions{
      .font = base_get_font(app->base),
      .title = "Second screen",
      .text = "Timetable goes here",
  });
  GUARD_INIT(app->placeholder, app_deinit, app);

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
    prv_show(app, !app->is_placeholder_shown);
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
  placeholder_deinit(app->placeholder);
  message_screen_deinit(app->message_screen);
  free(app);
}
