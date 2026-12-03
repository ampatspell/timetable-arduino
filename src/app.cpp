#include "app.h"
#include "base/util.h"
#include "screens/main_screen.h"
#include "screens/message_screen.h"
#include "screens/screens.h"

// https://www.waveshare.com/ESP32-S3-Touch-LCD-1.69.htm
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

struct App {
  BaseRef base; // not owned
  MainScreenRef main_screen;
  MessageScreenRef message_screen;
  ScreensRef screens;
};

static bool prv_main_screen_update(void *context) {
  return main_screen_update((MainScreenRef)context);
}

static void prv_main_screen_draw(DisplayRef display, void *context) {
  main_screen_draw((MainScreenRef)context, display);
}

static void prv_main_screen_tap(Point point, void *context) {
  main_screen_tap((MainScreenRef)context, point);
}

static bool prv_message_screen_update(void *context) {
  return message_screen_update((MessageScreenRef)context);
}

static void prv_message_screen_draw(DisplayRef display, void *context) {
  message_screen_draw((MessageScreenRef)context, display);
}

static void prv_message_screen_tap(Point point, void *context) {
  message_screen_tap((MessageScreenRef)context, point);
}

static void prv_show_main_screen(AppRef app) {
  Screen screen = {
      .update = prv_main_screen_update,
      .draw = prv_main_screen_draw,
      .tap = prv_main_screen_tap,
      .context = app->main_screen,
  };
  screens_show(app->screens, screen, SCREENS_DIRECTION_RIGHT);
}

static void prv_show_message_screen(AppRef app) {
  Screen screen = {
      .update = prv_message_screen_update,
      .draw = prv_message_screen_draw,
      .tap = prv_message_screen_tap,
      .context = app->message_screen,
  };
  screens_show(app->screens, screen, SCREENS_DIRECTION_LEFT);
}

static void prv_handle_message_item_tap(void *context) {
  prv_show_message_screen((AppRef)context);
}

static void prv_handle_message_tap(void *context) {
  LOG_INFO("Message tapped");
  prv_show_main_screen((AppRef)context);
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;

  ContextRef ctx = base_get_context(app->base);

  app->main_screen = main_screen_init(MainScreenOptions{
      .ctx = ctx,
      .message_handler = prv_handle_message_item_tap,
      .context = app,
  });
  GUARD_INIT(app->main_screen, app_deinit, app);

  app->message_screen = message_screen_init(MessageScreenOptions{
      .ctx = ctx,
      .icon = ICON_ID_SUN,
      .text = "Čau,\nMaija saule! ❤",
      .handler = prv_handle_message_tap,
      .context = app,
  });
  GUARD_INIT(app->message_screen, app_deinit, app);

  app->screens = screens_init(ScreensOptions{
      .display = base_get_display(app->base),
      .background = BACKGROUND_COLOR,
  });
  GUARD_INIT(app->screens, app_deinit, app);

  prv_show_main_screen(app);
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
  main_screen_update_items(app->main_screen); // also while another screen is shown
  screens_update(app->screens);               // after the items, to draw what they changed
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
