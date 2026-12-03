#include "font.h"
#include "font_10x21.h"
#include "util.h"

#define GLYPH_SIZE (FONT_10X21_WIDTH * FONT_10X21_HEIGHT) // px, and bytes in font_10x21_data
#define UNKNOWN_CHARACTER "?"                             // drawn for the ones the font doesn't have

struct Font {
  DisplayRef display;          // not owned
  uint16_t pixels[GLYPH_SIZE]; // RGB565, the character being drawn
};

// The length in bytes of the UTF-8 character at the start of text; 0 at the end of the text.
static size_t prv_get_character_length(const char *text) {
  if (!text[0]) {
    return 0;
  }
  size_t length = 1;
  while ((text[length] & 0xC0) == 0x80) { // the bytes after the first are 10xxxxxx
    length++;
  }
  return length;
}

// The pixels of a character's glyph in font_10x21_data; NULL if the font doesn't have it.
static const uint8_t *prv_find_glyph(const char *character, size_t length) {
  const char *candidate = FONT_10X21_CHARACTERS;
  for (int i = 0; i < FONT_10X21_COUNT; i++) {
    size_t candidate_length = prv_get_character_length(candidate);
    if (candidate_length == length && memcmp(candidate, character, length) == 0) {
      return &font_10x21_data[i * GLYPH_SIZE];
    }
    candidate += candidate_length;
  }
  return NULL;
}

// One colour channel: from background at coverage 0 to color at 255, rounded.
static uint16_t prv_blend_channel(uint16_t color, uint16_t background, uint8_t coverage) {
  return (color * coverage + background * (255 - coverage) + 127) / 255;
}

// RGB565: 5 bits of red, 6 of green, 5 of blue.
static uint16_t prv_blend(uint16_t color, uint16_t background, uint8_t coverage) {
  uint16_t r = prv_blend_channel(color >> 11, background >> 11, coverage);
  uint16_t g = prv_blend_channel((color >> 5) & 0x3F, (background >> 5) & 0x3F, coverage);
  uint16_t b = prv_blend_channel(color & 0x1F, background & 0x1F, coverage);
  return (r << 11) | (g << 5) | b;
}

// A NULL glyph is an empty cell.
static void prv_draw_glyph(FontRef font, const uint8_t *glyph, int16_t x, FontTextOptions options) {
  for (int i = 0; i < GLYPH_SIZE; i++) {
    font->pixels[i] = prv_blend(options.color, options.background, glyph ? glyph[i] : 0);
  }
  font->display->draw16bitRGBBitmap(x, options.y, font->pixels, FONT_10X21_WIDTH, FONT_10X21_HEIGHT);
}

FontRef font_init(FontOptions options) {
  GUARD_OPTIONS(options.display, "Font needs a display");
  ALLOC_REF(FontRef, font);
  font->display = options.display;
  return font;
}

int16_t font_draw_text(FontRef font, const char *text, FontTextOptions options) {
  if (!font || !text) {
    return options.x;
  }
  int16_t x = options.x;
  size_t length;
  while ((length = prv_get_character_length(text)) > 0) {
    const uint8_t *glyph = NULL;
    if (text[0] != ' ') {
      glyph = prv_find_glyph(text, length);
      if (!glyph) {
        glyph = prv_find_glyph(UNKNOWN_CHARACTER, strlen(UNKNOWN_CHARACTER));
      }
    }
    prv_draw_glyph(font, glyph, x, options);
    x += FONT_10X21_WIDTH;
    text += length;
  }
  return x;
}

int16_t font_get_text_width(FontRef font, const char *text) {
  if (!font || !text) {
    return 0;
  }
  int16_t width = 0;
  size_t length;
  while ((length = prv_get_character_length(text)) > 0) {
    width += FONT_10X21_WIDTH;
    text += length;
  }
  return width;
}

int16_t font_get_height(FontRef font) {
  return font ? FONT_10X21_HEIGHT : 0;
}

void font_deinit(FontRef font) {
  if (!font) {
    return;
  }
  free(font);
}
