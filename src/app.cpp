#include "app.h"
#include "base/util.h"
#include "screens/main_screen.h"
#include "screens/message_screen.h"
#include "screens/screens.h"

// https://www.waveshare.com/ESP32-S3-Touch-LCD-1.69.htm
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69

// The main screen's blocks, in the order of s_main_items.
typedef enum {
  MAIN_ITEM_MESSAGE,
  MAIN_ITEM_BUSES,
  MAIN_ITEM_WEATHER,
  MAIN_ITEM_SUN,
  MAIN_ITEM_COUNT,
} MainItem;

// Only titles for now, there's no data to show yet.
static const MainScreenItem s_main_items[MAIN_ITEM_COUNT] = {
    {.icon = ICON_ID_SUN, .text = "Čau!"},
    {.icon = ICON_ID_BUS_STOP, .text = "Autobusi"},
    {.icon = ICON_ID_CLOUD_SNOW, .text = "Laika ziņas"},
    {.icon = ICON_ID_SUNRISE, .text = "Saullēkts\nun saulriets"},
};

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

static void prv_handle_main_item_tap(int index, void *context) {
  LOG_INFO("Main screen's block %d tapped", index);
  if (index == MAIN_ITEM_MESSAGE) {
    prv_show_message_screen((AppRef)context);
  }
}

static void prv_handle_message_tap(void *context) {
  LOG_INFO("Message tapped");
  prv_show_main_screen((AppRef)context);
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;

  app->main_screen = main_screen_init(MainScreenOptions{
      .ctx = base_get_context(app->base),
      .items = s_main_items,
      .item_count = MAIN_ITEM_COUNT,
      .handler = prv_handle_main_item_tap,
      .context = app,
  });
  GUARD_INIT(app->main_screen, app_deinit, app);

  app->message_screen = message_screen_init(MessageScreenOptions{
      .ctx = base_get_context(app->base),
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
  message_screen_deinit(app->message_screen);
  main_screen_deinit(app->main_screen);
  free(app);
}
