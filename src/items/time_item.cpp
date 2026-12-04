#include "time_item.h"
#include "../base/util.h"

struct TimeItem {
  BlockRef block;
};

TimeItemRef time_item_init(TimeItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Time item needs a context");
  ALLOC_REF(TimeItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_CLOCK,
      .text = "23:05:43",
  });
  GUARD_INIT(item->block, time_item_deinit, item);

  return item;
}

BlockRef time_item_get_block(TimeItemRef item) {
  return item ? item->block : NULL;
}

void time_item_update(TimeItemRef item) {
  if (!item) {
    return;
  }
}

void time_item_deinit(TimeItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
