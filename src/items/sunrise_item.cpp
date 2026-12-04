#include "sunrise_item.h"
#include "../base/util.h"

struct SunriseItem {
  BlockRef block;
};

SunriseItemRef sunrise_item_init(SunriseItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Sunrise item needs a context");
  ALLOC_REF(SunriseItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUNRISE,
      .text = "…",
  });
  GUARD_INIT(item->block, sunrise_item_deinit, item);

  return item;
}

void sunrise_item_set_text(SunriseItemRef item, const char *text) {
  if (!item) {
    return;
  }
  block_set_text(item->block, text);
}

BlockRef sunrise_item_get_block(SunriseItemRef item) {
  return item ? item->block : NULL;
}

void sunrise_item_update(SunriseItemRef item) {
  if (!item) {
    return;
  }
}

void sunrise_item_deinit(SunriseItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
