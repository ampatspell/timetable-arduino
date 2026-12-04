#pragma once

#include "clock.h"
#include "context.h"
#include "display.h"
#include "http.h"
#include "wifi.h"

typedef struct Base *BaseRef; // opaque: struct is only defined in base.cpp

// The foundation: sets up the serial log and the display, owns the context (font and icons), the touch controller,
// the Wi-Fi connection, the clock, the HTTP requests and the app, and passes taps on to the app. Create only one;
// returns NULL if the display doesn't start or allocation fails. If the touch controller or Wi-Fi doesn't start, it
// goes on without it. Doesn't wait for Wi-Fi to connect. Owned by the sketch (timetable.ino): setup() creates it, and
// it lives as long as the board runs.
BaseRef base_init(void);

// Call from loop(). Reads the touch controller, checks the Wi-Fi connection, the clock and the HTTP request, then
// updates and draws the app. No-op for NULL.
void base_loop(BaseRef base);

// The display, set up, cleared to BACKGROUND_COLOR (app.h) and ready to draw on before the app is created. Don't free
// it. NULL for NULL.
DisplayRef base_get_display(BaseRef base);

// The font and the icons, for modules that draw. Owned by the base. NULL for NULL.
ContextRef base_get_context(BaseRef base);

// The Wi-Fi connection, for modules that use the network. Owned by the base. NULL for NULL, and if Wi-Fi didn't start
// or there's no network in wifi_credentials.h; wifi_is_connected takes that too.
WifiRef base_get_wifi(BaseRef base);

// The local time, see clock.h. Owned by the base. NULL for NULL.
ClockRef base_get_clock(BaseRef base);

// Makes HTTP requests, see http.h; they fail while Wi-Fi isn't connected. Owned by the base. NULL for NULL.
HttpRef base_get_http(BaseRef base);

void base_deinit(BaseRef base);
