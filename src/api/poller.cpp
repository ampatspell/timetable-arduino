#include "poller.h"
#include "../base/util.h"

#define RETRY_MS (60 * 1000)

struct Poller {
  HttpRef http; // not owned
  WifiRef wifi; // not owned
  const char *url;
  uint32_t interval_ms;
  PollerHandler handler;
  void *context;
  bool is_requesting;
  uint32_t last_ms; // when the last request ended
  uint32_t wait_ms; // from then to the next one; 0 is right away
};

static void prv_handle_response(const char *body, void *context) {
  PollerRef poller = (PollerRef)context;
  poller->is_requesting = false;
  poller->last_ms = millis();
  poller->wait_ms = body ? poller->interval_ms : MIN(poller->interval_ms, RETRY_MS);
  if (body) {
    poller->handler(body, poller->context);
  }
}

PollerRef poller_init(PollerOptions options) {
  GUARD_OPTIONS(options.http && options.url && options.interval_ms > 0 && options.handler,
                "Poller needs http, a url, an interval and a handler");
  ALLOC_REF(PollerRef, poller);
  poller->http = options.http;
  poller->wifi = options.wifi;
  poller->url = options.url;
  poller->interval_ms = options.interval_ms;
  poller->handler = options.handler;
  poller->context = options.context;
  return poller;
}

void poller_update(PollerRef poller) {
  if (!poller || poller->is_requesting || !wifi_is_connected(poller->wifi)) {
    return;
  }
  if (millis() - poller->last_ms < poller->wait_ms) {
    return;
  }
  // False while another poller's request is going on: then it's tried again on the next loop.
  poller->is_requesting = http_get(poller->http, poller->url, prv_handle_response, poller);
}

void poller_deinit(PollerRef poller) {
  if (!poller) {
    return;
  }
  http_cancel(poller->http, poller);
  free(poller);
}
