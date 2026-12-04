#include "weather_item.h"
#include "../base/util.h"

struct WeatherItem {
  BlockRef block;
};

WeatherItemRef weather_item_init(WeatherItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Weather item needs a context");
  ALLOC_REF(WeatherItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_CLOUD_SNOW,
      .text = "…",
  });
  GUARD_INIT(item->block, weather_item_deinit, item);

  return item;
}

void weather_item_set_weather(WeatherItemRef item, IconId icon, const char *temperature, const char *description) {
  if (!item) {
    return;
  }
  char text[128];
  snprintf(text, sizeof(text), "%s\n%s", temperature ? temperature : "", description ? description : "");
  block_set_icon(item->block, icon);
  block_set_text(item->block, text);
}

BlockRef weather_item_get_block(WeatherItemRef item) {
  return item ? item->block : NULL;
}

void weather_item_update(WeatherItemRef item) {
  if (!item) {
    return;
  }
}

void weather_item_deinit(WeatherItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
