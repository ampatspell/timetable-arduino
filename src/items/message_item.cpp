#include "message_item.h"
#include "../base/util.h"

struct MessageItem {
  BlockRef block;
  MessageItemHandler handler;
  void *context;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  LOG_INFO("Message item tapped");
  MessageItemRef item = (MessageItemRef)context;
  if (item->handler) {
    item->handler(item->context);
  }
}

MessageItemRef message_item_init(MessageItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Message item needs a context");
  ALLOC_REF(MessageItemRef, item);
  item->handler = options.handler;
  item->context = options.context;

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_SUN,
      .text = "Čau!",
      .handler = prv_handle_block_tap,
      .context = item,
  });
  GUARD_INIT(item->block, message_item_deinit, item);

  return item;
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
