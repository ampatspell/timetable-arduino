#pragma once

#include "wifi.h"
#include <time.h>

#define CLOCK_TIME_ZONE                                                                                                \
  "EET-2EEST,M3.5.0/3,M10.5.0/4" // Riga: summer time from the last Sunday of March to that of October

typedef struct Clock *ClockRef; // opaque: struct is only defined in clock.cpp

typedef struct {
  WifiRef wifi; // not owned, must outlive the clock; NULL never sets it
} ClockOptions;

// The time in Riga, with summer time (CLOCK_TIME_ZONE). On macOS (mac/clock.cpp) it's the Mac's clock, set from the
// start. On the board (src/arduino/clock.cpp) it comes from an NTP server: Asks for it when Wi-Fi first connects, which
// takes up to 5 s more than the answer (the SDK waits a random time first), then every 3 hours. Runs by itself in
// between, also without Wi-Fi. Create only one: it sets the system's time and time zone. Returns NULL if allocation
// fails. Owned by the base (base.h).
ClockRef clock_init(ClockOptions options);

// Call on every loop: starts NTP when Wi-Fi is connected, and notices and logs when the time is set. No-op for NULL.
void clock_update(ClockRef clock);

// Whether the time has been set since the start, as of the last clock_update. Stays true from then on. False for NULL.
bool clock_is_set(ClockRef clock);

// Puts the local time in *time and returns true, or returns false and leaves it as it is when the time isn't set, or
// for NULL.
bool clock_get_time(ClockRef clock, struct tm *time);

void clock_deinit(ClockRef clock);
