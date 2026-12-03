#include "buses_item.h"
#include "../base/util.h"

struct BusesItem {
  BlockRef block;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  LOG_INFO("Buses item tapped");
}

BusesItemRef buses_item_init(BusesItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Buses item needs a context");
  ALLOC_REF(BusesItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_BUS_STOP,
      .text = "Autobusi",
      .handler = prv_handle_block_tap,
      .context = item,
  });
  GUARD_INIT(item->block, buses_item_deinit, item);

  return item;
}

BlockRef buses_item_get_block(BusesItemRef item) {
  return item ? item->block : NULL;
}

void buses_item_update(BusesItemRef item) {
  if (!item) {
    return;
  }
}

void buses_item_deinit(BusesItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
