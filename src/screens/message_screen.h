#pragma once

#include "../base/display.h"
#include "../base/font.h"
#include "../base/icons.h"

typedef struct MessageScreen *MessageScreenRef; // opaque: struct is only defined in message_screen.cpp

typedef struct {
  FontRef font;     // not owned, must outlive the message screen
  IconsRef icons;   // not owned, must outlive the message screen
  IconId icon;      // the first icon, above the message; ICON_ID_COUNT is none (leaving it out is the first icon)
  const char *text; // the first message, see message_screen_set_text; NULL is an empty one
} MessageScreenOptions;

// A screen with an icon and a message below it in the middle, in the app's colours. Returns NULL without a font or
// icons, or if allocation fails. Owned by the app (app.h), which passes it to the screens module (screens.h).
MessageScreenRef message_screen_init(MessageScreenOptions options);

// Changes the message: UTF-8, copied, up to 127 bytes; the rest is cut off. "\n" starts a new line, and each line is
// centred. Lines aren't wrapped: 28 characters fit across the display. NULL is an empty message. If the screen is
// shown, it's drawn again after the next message_screen_update. No-op for a NULL message screen.
void message_screen_set_text(MessageScreenRef screen, const char *text);

// Changes the icon; ICON_ID_COUNT is none, and the message alone is centred. Drawn again like after
// message_screen_set_text. No-op for a NULL message screen.
void message_screen_set_icon(MessageScreenRef screen, IconId icon);

// For Screen.update: returns whether the message or the icon has changed since it was last drawn. False for NULL.
bool message_screen_update(MessageScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL message
// screen or display.
void message_screen_draw(MessageScreenRef screen, DisplayRef display);

void message_screen_deinit(MessageScreenRef screen);
