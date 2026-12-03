#include "context.h"
#include "util.h"

struct Context {
  FontRef font;
  IconsRef icons;
};

ContextRef context_init(void) {
  ALLOC_REF(ContextRef, ctx);

  ctx->font = font_init();
  GUARD_INIT(ctx->font, context_deinit, ctx);

  ctx->icons = icons_init();
  GUARD_INIT(ctx->icons, context_deinit, ctx);

  return ctx;
}

FontRef context_get_font(ContextRef ctx) {
  return ctx ? ctx->font : NULL;
}

IconsRef context_get_icons(ContextRef ctx) {
  return ctx ? ctx->icons : NULL;
}

void context_deinit(ContextRef ctx) {
  if (!ctx) {
    return;
  }
  icons_deinit(ctx->icons);
  font_deinit(ctx->font);
  free(ctx);
}
