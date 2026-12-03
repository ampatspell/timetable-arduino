#include "icons.h"
#include "color.h"
#include "util.h"

#define ICON_SIZE (ICONS_24X24_WIDTH * ICONS_24X24_HEIGHT) // px, and bytes in icons_24x24_data

struct Icons {
  DisplayRef display;         // not owned
  uint16_t pixels[ICON_SIZE]; // RGB565, the icon being drawn
};

IconsRef icons_init(IconsOptions options) {
  GUARD_OPTIONS(options.display, "Icons need a display");
  ALLOC_REF(IconsRef, icons);
  icons->display = options.display;
  return icons;
}

void icons_draw(IconsRef icons, IconId id, IconsDrawOptions options) {
  if (!icons || id < 0 || id >= ICON_ID_COUNT) {
    return;
  }
  const uint8_t *icon = &icons_24x24_data[id * ICON_SIZE];
  for (int i = 0; i < ICON_SIZE; i++) {
    icons->pixels[i] = color_blend(options.color, options.background, icon[i]);
  }
  icons->display->draw16bitRGBBitmap(options.x, options.y, icons->pixels, ICONS_24X24_WIDTH, ICONS_24X24_HEIGHT);
}

int16_t icons_get_width(IconsRef icons) {
  return icons ? ICONS_24X24_WIDTH : 0;
}

int16_t icons_get_height(IconsRef icons) {
  return icons ? ICONS_24X24_HEIGHT : 0;
}

void icons_deinit(IconsRef icons) {
  if (!icons) {
    return;
  }
  free(icons);
}
