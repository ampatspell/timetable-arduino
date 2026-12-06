#include "icons.h"
#include "color.h"
#include "util.h"

#define ICON_SIZE (ICONS_24X24_WIDTH * ICONS_24X24_HEIGHT) // px, and bytes in icons_24x24_data

struct Icons {
  uint16_t pixels[ICON_SIZE]; // RGB565, the icon being drawn
};

IconsRef icons_init(void) {
  ALLOC_REF(IconsRef, icons);
  return icons;
}

void icons_draw(IconsRef icons, IconId id, IconsDrawOptions options) {
  if (!icons || !options.display || id < 0 || id >= ICON_ID_COUNT) {
    return;
  }
  const uint8_t *icon = &icons_24x24_data[id * ICON_SIZE];
  for (int i = 0; i < ICON_SIZE; i++) {
    icons->pixels[i] = color_blend(options.color, options.background, icon[i]);
  }
  display_draw_bitmap(options.display, options.origin, icons->pixels, ICONS_24X24_WIDTH, ICONS_24X24_HEIGHT);
}

IconId icons_get_id(IconsRef icons, const char *name) {
  if (!icons || !name) {
    return ICON_ID_COUNT;
  }
  for (int i = 0; i < ICON_ID_COUNT; i++) {
    if (strcmp(icons_24x24_names[i], name) == 0) {
      return (IconId)i;
    }
  }
  return ICON_ID_COUNT;
}

const uint8_t *icons_get_coverage(IconsRef icons, IconId id) {
  if (!icons || id < 0 || id >= ICON_ID_COUNT) {
    return NULL;
  }
  return &icons_24x24_data[id * ICON_SIZE];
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
