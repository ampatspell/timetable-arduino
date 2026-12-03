#include "weather_item.h"
#include "../base/util.h"

struct WeatherItem {
  BlockRef block;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  LOG_INFO("Weather item tapped");
}

WeatherItemRef weather_item_init(WeatherItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Weather item needs a context");
  ALLOC_REF(WeatherItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_CLOUD_SNOW,
      .text = "Laika ziņas",
      .handler = prv_handle_block_tap,
      .context = item,
  });
  GUARD_INIT(item->block, weather_item_deinit, item);

  return item;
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
