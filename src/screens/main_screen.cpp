#include "main_screen.h"
#include "../base/util.h"
#include "../items/buses_item.h"
#include "../items/message_item.h"
#include "../items/sun_item.h"
#include "../items/weather_item.h"
#include "blocks_screen.h"

struct MainScreen {
  MessageItemRef message_item;
  BusesItemRef buses_item;
  WeatherItemRef weather_item;
  SunItemRef sun_item;
  BlocksScreenRef blocks_screen; // shows the items' blocks
  MainScreenMessageHandler message_handler;
  void *context;
};

static void prv_handle_message_item_tap(void *context) {
  MainScreenRef screen = (MainScreenRef)context;
  if (screen->message_handler) {
    screen->message_handler(screen->context);
  }
}

MainScreenRef main_screen_init(MainScreenOptions options) {
  GUARD_OPTIONS(options.ctx, "Main screen needs a context");
  ALLOC_REF(MainScreenRef, screen);
  screen->message_handler = options.message_handler;
  screen->context = options.context;

  screen->message_item = message_item_init(MessageItemOptions{
      .ctx = options.ctx,
      .handler = prv_handle_message_item_tap,
      .context = screen,
  });
  GUARD_INIT(screen->message_item, main_screen_deinit, screen);

  screen->buses_item = buses_item_init(BusesItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->buses_item, main_screen_deinit, screen);

  screen->weather_item = weather_item_init(WeatherItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->weather_item, main_screen_deinit, screen);

  screen->sun_item = sun_item_init(SunItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->sun_item, main_screen_deinit, screen);

  const BlockRef blocks[] = {
      message_item_get_block(screen->message_item),
      buses_item_get_block(screen->buses_item),
      weather_item_get_block(screen->weather_item),
      sun_item_get_block(screen->sun_item),
  };
  screen->blocks_screen = blocks_screen_init(BlocksScreenOptions{
      .blocks = blocks,
      .block_count = sizeof(blocks) / sizeof(blocks[0]),
  });
  GUARD_INIT(screen->blocks_screen, main_screen_deinit, screen);

  return screen;
}

void main_screen_update_items(MainScreenRef screen) {
  if (!screen) {
    return;
  }
  buses_item_update(screen->buses_item);
  weather_item_update(screen->weather_item);
  sun_item_update(screen->sun_item);
}

bool main_screen_update(MainScreenRef screen) {
  return screen && blocks_screen_update(screen->blocks_screen);
}

void main_screen_draw(MainScreenRef screen, DisplayRef display) {
  if (!screen) {
    return;
  }
  blocks_screen_draw(screen->blocks_screen, display);
}

void main_screen_tap(MainScreenRef screen, Point point) {
  if (!screen) {
    return;
  }
  blocks_screen_tap(screen->blocks_screen, point);
}

void main_screen_deinit(MainScreenRef screen) {
  if (!screen) {
    return;
  }
  blocks_screen_deinit(screen->blocks_screen);
  sun_item_deinit(screen->sun_item);
  weather_item_deinit(screen->weather_item);
  buses_item_deinit(screen->buses_item);
  message_item_deinit(screen->message_item);
  free(screen);
}
