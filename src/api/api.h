#pragma once

#include "../base/http.h"
#include "../base/wifi.h"

typedef struct Api *ApiRef; // opaque: struct is only defined in api.cpp

// Texts as the server formats them, only valid during the handler's call.
typedef struct {
  const char *icon;        // an icon's name, see icons_get_id (icons.h)
  const char *temperature; // "+6.8°"
  const char *description; // "Apmācies"
  const char *uv_index;    // "0.55 - 0.65", or a single number
  const char *sunrise;     // "08:41:00 +2m", with the change from the day before, if any
  const char *sunset;      // like sunrise
} ApiWeather;

// Run when there's a new response, also if it's the same as the last one. The strings are only valid during the call.
// Any of them may be NULL.
typedef struct {
  void (*time)(int hours, int minutes, int seconds, void *context);   // local time
  void (*message)(const char *icon, const char *text, void *context); // text may have several lines
  void (*weather)(ApiWeather weather, void *context);
  void (*tram)(const char *departures,
               void *context); // the next ones, one "20:41:00" per line; empty if there are none
} ApiHandlers;

typedef struct {
  HttpRef http; // not owned, must outlive the API
  WifiRef wifi; // not owned, must outlive the API; NULL never requests anything
  ApiHandlers handlers;
  void *context; // passed to the handlers
} ApiOptions;

// The timetable server: requests the time once a day, the message every 6 hours, the weather every 10 minutes and the
// tram's departures every 5 minutes, all of them first when Wi-Fi connects (see poller.h for failures). What to ask
// for, like the place and the tram stop, is in api.cpp. A response that isn't as expected is logged and counts as
// failed. Returns NULL without http or if allocation fails. Owned by the main screen (main_screen.h).
ApiRef api_init(ApiOptions options);

// Call on every loop. The handlers don't run from here but from http_update. No-op for NULL.
void api_update(ApiRef api);

// Whether every endpoint's last request succeeded and none is due, see poller_is_up_to_date (poller.h): it's also false
// for a moment during every request. False for NULL.
bool api_is_up_to_date(ApiRef api);

// Whether the last request to any endpoint failed. Stays true while it tries again, until it succeeds. False for NULL.
bool api_has_failed(ApiRef api);

void api_deinit(ApiRef api);
