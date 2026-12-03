#pragma once

#include "../base/context.h"
#include "../base/display.h"
#include "../base/point.h"

typedef struct MessageScreen *MessageScreenRef; // opaque: struct is only defined in message_screen.cpp

// The message was tapped, on its text or icon.
typedef void (*MessageScreenHandler)(void *context);

typedef struct {
  ContextRef ctx;               // for its font and icons; not owned, must outlive the message screen
  IconId icon;                  // the first icon, see message_screen_set_icon
  const char *text;             // the first message, see message_screen_set_text; NULL is an empty one
  MessageScreenHandler handler; // may be NULL
  void *context;                // passed to the handler
} MessageScreenOptions;

// A screen with a single block (block.h), an icon and a message of one or two lines: at the left margin, centred
// vertically. Returns NULL without a context, or if allocation fails. Owned by the app (app.h), which passes it
// to the screens module (screens.h).
MessageScreenRef message_screen_init(MessageScreenOptions options);

// Changes the message, see block_set_text: one or two lines, separated by "\n" and not wrapped; 22 characters fit on
// each. NULL is an empty message. If the screen is shown, it's drawn again after the next message_screen_update. No-op
// for a NULL message screen.
void message_screen_set_text(MessageScreenRef screen, const char *text);

// Changes the icon; ICON_ID_COUNT is none, and the message stays where it is. Drawn again like after
// message_screen_set_text. No-op for a NULL message screen.
void message_screen_set_icon(MessageScreenRef screen, IconId icon);

// For Screen.update: returns whether the message or the icon has changed since it was last drawn. False for NULL.
bool message_screen_update(MessageScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL message
// screen or display.
void message_screen_draw(MessageScreenRef screen, DisplayRef display);

// For Screen.tap: calls the handler if the tap is on the message, see block_tap. No-op for NULL.
void message_screen_tap(MessageScreenRef screen, Point point);

void message_screen_deinit(MessageScreenRef screen);
