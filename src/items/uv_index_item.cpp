#include "uv_index_item.h"
#include "../base/util.h"

struct UvIndexItem {
  BlockRef block;
};

UvIndexItemRef uv_index_item_init(UvIndexItemOptions options) {
  GUARD_OPTIONS(options.ctx, "UV index item needs a context");
  ALLOC_REF(UvIndexItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUN,
      .text = "0.55 - 0.65",
  });
  GUARD_INIT(item->block, uv_index_item_deinit, item);

  return item;
}

BlockRef uv_index_item_get_block(UvIndexItemRef item) {
  return item ? item->block : NULL;
}

void uv_index_item_update(UvIndexItemRef item) {
  if (!item) {
    return;
  }
}

void uv_index_item_deinit(UvIndexItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
