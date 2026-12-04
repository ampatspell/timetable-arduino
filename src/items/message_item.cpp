#include "message_item.h"
#include "../base/util.h"

struct MessageItem {
  BlockRef block;
};

MessageItemRef message_item_init(MessageItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Message item needs a context");
  ALLOC_REF(MessageItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUN,
      .text = "…",
  });
  GUARD_INIT(item->block, message_item_deinit, item);

  return item;
}

void message_item_set_message(MessageItemRef item, IconId icon, const char *text) {
  if (!item) {
    return;
  }
  block_set_icon(item->block, icon);
  block_set_text(item->block, text);
}

BlockRef message_item_get_block(MessageItemRef item) {
  return item ? item->block : NULL;
}

void message_item_deinit(MessageItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
