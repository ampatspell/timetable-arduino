#pragma once

#include "font.h"
#include "icons.h"

typedef struct Context *ContextRef; // opaque: struct is only defined in context.cpp

// What modules need to draw, in one ref to pass on: owns the font and the icons. In options it's called ctx; context is
// what's passed to a handler. Returns NULL if allocation fails.
// Owned by the base (base.h).
ContextRef context_init(void);

// Draws text, on the display or a canvas. Owned by the context. NULL for NULL.
FontRef context_get_font(ContextRef ctx);

// Draws icons, on the display or a canvas. Owned by the context. NULL for NULL.
IconsRef context_get_icons(ContextRef ctx);

void context_deinit(ContextRef ctx);
