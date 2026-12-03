#include "sun_item.h"
#include "../base/util.h"

struct SunItem {
  BlockRef block;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  LOG_INFO("Sun item tapped");
}

SunItemRef sun_item_init(SunItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Sun item needs a context");
  ALLOC_REF(SunItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUNRISE,
      .text = "Saullēkts\nun saulriets",
      .handler = prv_handle_block_tap,
      .context = item,
  });
  GUARD_INIT(item->block, sun_item_deinit, item);

  return item;
}

BlockRef sun_item_get_block(SunItemRef item) {
  return item ? item->block : NULL;
}

void sun_item_update(SunItemRef item) {
  if (!item) {
    return;
  }
}

void sun_item_deinit(SunItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
