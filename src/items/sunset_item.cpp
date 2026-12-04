#include "sunset_item.h"
#include "../base/util.h"

struct SunsetItem {
  BlockRef block;
};

SunsetItemRef sunset_item_init(SunsetItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Sunset item needs a context");
  ALLOC_REF(SunsetItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUNSET,
      .text = "…",
  });
  GUARD_INIT(item->block, sunset_item_deinit, item);

  return item;
}

void sunset_item_set_text(SunsetItemRef item, const char *text) {
  if (!item) {
    return;
  }
  block_set_text(item->block, text);
}

BlockRef sunset_item_get_block(SunsetItemRef item) {
  return item ? item->block : NULL;
}

void sunset_item_update(SunsetItemRef item) {
  if (!item) {
    return;
  }
}

void sunset_item_deinit(SunsetItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
