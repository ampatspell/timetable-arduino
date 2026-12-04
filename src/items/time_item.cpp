#include "time_item.h"
#include "../base/util.h"

#define DAY_SECONDS (24 * 60 * 60)

struct TimeItem {
  BlockRef block;
  bool is_set;
  int32_t set_seconds;   // the time when it was set, from midnight
  uint32_t set_ms;       // millis() then
  int32_t shown_seconds; // from midnight; -1 is none
};

TimeItemRef time_item_init(TimeItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Time item needs a context");
  ALLOC_REF(TimeItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_CLOCK,
      .text = "…",
  });
  GUARD_INIT(item->block, time_item_deinit, item);

  return item;
}

void time_item_set_time(TimeItemRef item, int hours, int minutes, int seconds) {
  if (!item) {
    return;
  }
  item->is_set = true;
  item->set_seconds = hours * 3600 + minutes * 60 + seconds;
  item->set_ms = millis();
  item->shown_seconds = -1;
}

BlockRef time_item_get_block(TimeItemRef item) {
  return item ? item->block : NULL;
}

void time_item_update(TimeItemRef item) {
  if (!item || !item->is_set) {
    return;
  }
  int32_t seconds = (item->set_seconds + (millis() - item->set_ms) / 1000) % DAY_SECONDS;
  if (seconds == item->shown_seconds) {
    return;
  }
  item->shown_seconds = seconds;
  char text[16];
  snprintf(text, sizeof(text), "%02d:%02d:%02d", (int)(seconds / 3600), (int)(seconds / 60 % 60), (int)(seconds % 60));
  block_set_text(item->block, text);
}

void time_item_deinit(TimeItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
