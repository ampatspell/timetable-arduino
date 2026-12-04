#include "tram_item.h"
#include "../base/util.h"

struct TramItem {
  BlockRef block;
};

TramItemRef tram_item_init(TramItemOptions options) {
  GUARD_OPTIONS(options.ctx, "Tram item needs a context");
  ALLOC_REF(TramItemRef, item);

  item->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = ICON_ID_BUS_STOP,
      .text = "…",
  });
  GUARD_INIT(item->block, tram_item_deinit, item);

  return item;
}

void tram_item_set_departures(TramItemRef item, const char *departures) {
  if (!item) {
    return;
  }
  block_set_text(item->block, departures && departures[0] ? departures : "-");
}

BlockRef tram_item_get_block(TramItemRef item) {
  return item ? item->block : NULL;
}

void tram_item_update(TramItemRef item) {
  if (!item) {
    return;
  }
}

void tram_item_deinit(TramItemRef item) {
  if (!item) {
    return;
  }
  block_deinit(item->block);
  free(item);
}
