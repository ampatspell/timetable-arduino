#include "main_screen.h"
#include "../api/api.h"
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
  IconsRef icons; // not owned
  MessageItemRef message_item;
  TimeItemRef time_item;
  WeatherItemRef weather_item;
  UvIndexItemRef uv_index_item;
  SunriseItemRef sunrise_item;
  SunsetItemRef sunset_item;
  TramItemRef tram_item;
  BlocksScreenRef blocks_screen; // shows the items' blocks
  ApiRef api;
};

static IconId prv_get_icon(MainScreenRef screen, const char *name) {
  IconId icon = icons_get_id(screen->icons, name);
  if (icon == ICON_ID_COUNT) {
    LOG_ERROR("There's no icon %s", name); // goes on without one
  }
  return icon;
}

static void prv_handle_time(int hours, int minutes, int seconds, void *context) {
  time_item_set_time(((MainScreenRef)context)->time_item, hours, minutes, seconds);
}

static void prv_handle_message(const char *icon, const char *text, void *context) {
  MainScreenRef screen = (MainScreenRef)context;
  message_item_set_message(screen->message_item, prv_get_icon(screen, icon), text);
}

static void prv_handle_weather(ApiWeather weather, void *context) {
  MainScreenRef screen = (MainScreenRef)context;
  weather_item_set_weather(screen->weather_item, prv_get_icon(screen, weather.icon), weather.temperature,
                           weather.description);
  uv_index_item_set_text(screen->uv_index_item, weather.uv_index);
  sunrise_item_set_text(screen->sunrise_item, weather.sunrise);
  sunset_item_set_text(screen->sunset_item, weather.sunset);
}

static void prv_handle_tram(const char *departures, void *context) {
  tram_item_set_departures(((MainScreenRef)context)->tram_item, departures);
}

MainScreenRef main_screen_init(MainScreenOptions options) {
  GUARD_OPTIONS(options.ctx, "Main screen needs a context");
  ALLOC_REF(MainScreenRef, screen);
  screen->icons = context_get_icons(options.ctx);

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

  screen->api = api_init(ApiOptions{
      .http = options.http,
      .wifi = options.wifi,
      .handlers =
          {
              .time = prv_handle_time,
              .message = prv_handle_message,
              .weather = prv_handle_weather,
              .tram = prv_handle_tram,
          },
      .context = screen,
  });
  GUARD_INIT(screen->api, main_screen_deinit, screen);

  return screen;
}

void main_screen_update_items(MainScreenRef screen) {
  if (!screen) {
    return;
  }
  api_update(screen->api);
  time_item_update(screen->time_item);
  weather_item_update(screen->weather_item);
  uv_index_item_update(screen->uv_index_item);
  sunrise_item_update(screen->sunrise_item);
  sunset_item_update(screen->sunset_item);
  tram_item_update(screen->tram_item);
}

bool main_screen_is_up_to_date(MainScreenRef screen) {
  return screen && api_is_up_to_date(screen->api);
}

bool main_screen_has_failed(MainScreenRef screen) {
  return screen && api_has_failed(screen->api);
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
  api_deinit(screen->api);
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
