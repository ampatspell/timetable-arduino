#include "main_screen.h"
#include "../base/util.h"
#include "../items/message_item.h"
#include "../items/sunrise_item.h"
#include "../items/sunset_item.h"
#include "../items/time_item.h"
#include "../items/tram_item.h"
#include "../items/uv_index_item.h"
#include "../items/weather_item.h"
#include "blocks_screen.h"

struct MainScreen {
  MessageItemRef message_item;
  TimeItemRef time_item;
  WeatherItemRef weather_item;
  UvIndexItemRef uv_index_item;
  SunriseItemRef sunrise_item;
  SunsetItemRef sunset_item;
  TramItemRef tram_item;
  BlocksScreenRef blocks_screen; // shows the items' blocks
};

MainScreenRef main_screen_init(MainScreenOptions options) {
  GUARD_OPTIONS(options.ctx, "Main screen needs a context");
  ALLOC_REF(MainScreenRef, screen);

  screen->message_item = message_item_init(MessageItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->message_item, main_screen_deinit, screen);

  screen->time_item = time_item_init(TimeItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->time_item, main_screen_deinit, screen);

  screen->weather_item = weather_item_init(WeatherItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->weather_item, main_screen_deinit, screen);

  screen->uv_index_item = uv_index_item_init(UvIndexItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->uv_index_item, main_screen_deinit, screen);

  screen->sunrise_item = sunrise_item_init(SunriseItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->sunrise_item, main_screen_deinit, screen);

  screen->sunset_item = sunset_item_init(SunsetItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->sunset_item, main_screen_deinit, screen);

  screen->tram_item = tram_item_init(TramItemOptions{.ctx = options.ctx});
  GUARD_INIT(screen->tram_item, main_screen_deinit, screen);

  const BlockRef blocks[] = {
      message_item_get_block(screen->message_item), time_item_get_block(screen->time_item),
      weather_item_get_block(screen->weather_item), uv_index_item_get_block(screen->uv_index_item),
      sunrise_item_get_block(screen->sunrise_item), sunset_item_get_block(screen->sunset_item),
      tram_item_get_block(screen->tram_item),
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
  time_item_update(screen->time_item);
  weather_item_update(screen->weather_item);
  uv_index_item_update(screen->uv_index_item);
  sunrise_item_update(screen->sunrise_item);
  sunset_item_update(screen->sunset_item);
  tram_item_update(screen->tram_item);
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

void main_screen_deinit(MainScreenRef screen) {
  if (!screen) {
    return;
  }
  blocks_screen_deinit(screen->blocks_screen);
  tram_item_deinit(screen->tram_item);
  sunset_item_deinit(screen->sunset_item);
  sunrise_item_deinit(screen->sunrise_item);
  uv_index_item_deinit(screen->uv_index_item);
  weather_item_deinit(screen->weather_item);
  time_item_deinit(screen->time_item);
  message_item_deinit(screen->message_item);
  free(screen);
}
