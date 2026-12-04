#include "api.h"
#include "../base/util.h"
#include "poller.h"

#define BASE_URL "http://timetable.app.amateurinmotion.com"
#define TIME_URL BASE_URL "/now"
#define MESSAGE_URL BASE_URL "/message"
#define WEATHER_URL BASE_URL "/weather?lat=56.95570916409245&lng=24.12422103404933"
#define TRAM_URL BASE_URL "/timetable?route=riga_tram_1&stop=3123&direction=1"

#define MINUTE_MS (60UL * 1000)
#define HOUR_MS (60 * MINUTE_MS)
#define TIME_INTERVAL_MS (1 * HOUR_MS)
#define MESSAGE_INTERVAL_MS (6 * HOUR_MS)
#define WEATHER_INTERVAL_MS (10 * MINUTE_MS)
#define TRAM_INTERVAL_MS (1 * MINUTE_MS)

#define WEATHER_BUFFER_SIZE 256 // bytes, with the end of the string
#define ICON_BUFFER_SIZE 32     // bytes, with the end of the string

struct Api {
  ApiHandlers handlers;
  void *context;
  PollerRef time_poller;
  PollerRef message_poller;
  PollerRef weather_poller;
  PollerRef tram_poller;
};

// Hours, minutes and seconds, each on a line.
static void prv_handle_time(const char *body, void *context) {
  ApiRef api = (ApiRef)context;
  int hours, minutes, seconds;
  if (sscanf(body, "%d %d %d", &hours, &minutes, &seconds) != 3 || hours < 0 || hours > 23 || minutes < 0 ||
      minutes > 59 || seconds < 0 || seconds > 59) {
    LOG_ERROR("Unexpected time: %s", body);
    return;
  }
  if (api->handlers.time) {
    api->handlers.time(hours, minutes, seconds, api->context);
  }
}

// The icon's name on the first line, then the text.
static void prv_handle_message(const char *body, void *context) {
  ApiRef api = (ApiRef)context;
  const char *end = strchr(body, '\n');
  if (!end || end - body >= ICON_BUFFER_SIZE) {
    LOG_ERROR("Unexpected message: %s", body);
    return;
  }
  char icon[ICON_BUFFER_SIZE];
  strlcpy(icon, body, end - body + 1);
  if (api->handlers.message) {
    api->handlers.message(icon, end + 1, api->context);
  }
}

// ApiWeather's members, each on a line, in the same order.
static void prv_handle_weather(const char *body, void *context) {
  ApiRef api = (ApiRef)context;
  char text[WEATHER_BUFFER_SIZE];
  strlcpy(text, body, sizeof(text));
  char *rest = text;
  ApiWeather weather = {
      .icon = strsep(&rest, "\n"), // NULL from the first missing line on
      .temperature = strsep(&rest, "\n"),
      .description = strsep(&rest, "\n"),
      .uv_index = strsep(&rest, "\n"),
      .sunrise = strsep(&rest, "\n"),
      .sunset = strsep(&rest, "\n"),
  };
  if (!weather.sunset) {
    LOG_ERROR("Unexpected weather: %s", body);
    return;
  }
  if (api->handlers.weather) {
    api->handlers.weather(weather, api->context);
  }
}

static void prv_handle_tram(const char *body, void *context) {
  ApiRef api = (ApiRef)context;
  if (api->handlers.tram) {
    api->handlers.tram(body, api->context);
  }
}

static PollerRef prv_create_poller(ApiRef api, ApiOptions options, const char *url, uint32_t interval_ms,
                                   PollerHandler handler) {
  return poller_init(PollerOptions{
      .http = options.http,
      .wifi = options.wifi,
      .url = url,
      .interval_ms = interval_ms,
      .handler = handler,
      .context = api,
  });
}

ApiRef api_init(ApiOptions options) {
  GUARD_OPTIONS(options.http, "API needs http");
  ALLOC_REF(ApiRef, api);
  api->handlers = options.handlers;
  api->context = options.context;

  api->time_poller = prv_create_poller(api, options, TIME_URL, TIME_INTERVAL_MS, prv_handle_time);
  GUARD_INIT(api->time_poller, api_deinit, api);

  api->message_poller = prv_create_poller(api, options, MESSAGE_URL, MESSAGE_INTERVAL_MS, prv_handle_message);
  GUARD_INIT(api->message_poller, api_deinit, api);

  api->weather_poller = prv_create_poller(api, options, WEATHER_URL, WEATHER_INTERVAL_MS, prv_handle_weather);
  GUARD_INIT(api->weather_poller, api_deinit, api);

  api->tram_poller = prv_create_poller(api, options, TRAM_URL, TRAM_INTERVAL_MS, prv_handle_tram);
  GUARD_INIT(api->tram_poller, api_deinit, api);

  return api;
}

void api_update(ApiRef api) {
  if (!api) {
    return;
  }
  poller_update(api->time_poller);
  poller_update(api->message_poller);
  poller_update(api->weather_poller);
  poller_update(api->tram_poller);
}

void api_deinit(ApiRef api) {
  if (!api) {
    return;
  }
  poller_deinit(api->tram_poller);
  poller_deinit(api->weather_poller);
  poller_deinit(api->message_poller);
  poller_deinit(api->time_poller);
  free(api);
}
