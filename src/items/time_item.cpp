#include "time_item.h"
#include "../base/util.h"

struct TimeItem {
  ClockRef clock; // not owned
  BlockRef block;
};

TimeItemRef time_item_init(TimeItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Time item needs a context");
  ALLOC_REF(TimeItemRef, item);
  item->clock = options.clock;

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_CLOCK,
      .text = "…",
  });
  GUARD_INIT(item->block, time_item_deinit, item);

  return item;
}

BlockRef time_item_get_block(TimeItemRef item) {
  return item ? item->block : NULL;
}

void time_item_update(TimeItemRef item) {
  struct tm time;
  if (!item || !clock_get_time(item->clock, &time)) {
    return;
  }
  char text[16];
  strftime(text, sizeof(text), "%H:%M:%S", &time);
  block_set_text(item->block, text); // only changes it once a second
}

void time_item_deinit(TimeItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
