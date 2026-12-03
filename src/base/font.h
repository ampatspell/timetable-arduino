#pragma once

#include "display.h"
#include "point.h"

typedef struct Font *FontRef; // opaque: struct is only defined in font.cpp

typedef struct {
  DisplayRef display;  // what to draw on: the panel or a canvas (canvas.h)
  Point origin;        // the top left corner of the first character's cell, not the baseline
  uint16_t color;      // RGB565
  uint16_t background; // RGB565; fills the characters' cells, and the text's smooth edges are blended into it
} FontTextOptions;

// Draws antialiased text in the 10x21 px monospace font (generated/font_10x21.h). Returns NULL if allocation
// fails. Owned by the context (context.h).
FontRef font_init(void);

// Draws UTF-8 text on one line, straight to options.display: no wrapping, and what's outside the display is cut off.
// Each character covers its whole cell, so it replaces what was there without clearing first; only the end of a longer
// old text stays. A space is an empty cell; characters the font doesn't have are drawn as "?". Returns the x after the
// last character, to go on from there. Draws nothing and returns options.origin.x for a NULL font, text or display.
int16_t font_draw_text(FontRef font, const char *text, FontTextOptions options);

// How wide font_draw_text draws it, in px. 0 for a NULL font or text.
int16_t font_get_text_width(FontRef font, const char *text);

// The height of a line, in px. 0 for NULL.
int16_t font_get_height(FontRef font);

// From the top of a line to its baseline, which the letters stand on, in px. 0 for NULL.
int16_t font_get_baseline(FontRef font);

void font_deinit(FontRef font);
