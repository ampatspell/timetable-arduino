#pragma once

#include "display.h"
#include "font.h"
#include "icons.h"

typedef struct Base *BaseRef; // opaque: struct is only defined in base.cpp

// The foundation: sets up the serial log and the display, owns the font, the icons and the app. Create only one;
// returns NULL if the display doesn't start or allocation fails. Owned by the sketch (timetable.ino): setup() creates
// it, and it lives as long as the board runs.
BaseRef base_init(void);

// Call from loop(). Updates and draws the app. No-op for NULL.
void base_loop(BaseRef base);

// The display, set up, cleared to BACKGROUND_COLOR (app.h) and ready to draw on before the app is created. Don't free
// it. NULL for NULL.
DisplayRef base_get_display(BaseRef base);

// Draws text, on the display or a canvas. Owned by the base. NULL for NULL.
FontRef base_get_font(BaseRef base);

// Draws icons, on the display or a canvas. Owned by the base. NULL for NULL.
IconsRef base_get_icons(BaseRef base);

void base_deinit(BaseRef base);
