#pragma once

#include "../base/http.h"
#include "../base/wifi.h"

typedef struct Poller *PollerRef; // opaque: struct is only defined in poller.cpp

// A response's text, only valid during the call. Returns whether it's as expected; if not, the request has failed.
typedef bool (*PollerHandler)(const char *body, void *context);

typedef struct {
  HttpRef http;         // not owned, must outlive the poller
  WifiRef wifi;         // not owned, must outlive the poller; NULL never requests anything
  const char *url;      // not copied, has to stay valid as long as http
  uint32_t interval_ms; // > 0, from a response to the next request
  PollerHandler handler;
  void *context; // passed to the handler
} PollerOptions;

// Requests a URL again and again: the first time as soon as Wi-Fi is connected, then every interval. After a failed
// request it tries again in a minute, or after the interval if that's shorter. The handler runs from http_update, when
// there's a response. While Wi-Fi isn't connected it waits, and catches up with one request when it is. Returns
// NULL without http, a url, an interval or a handler, or if allocation fails. Owned by the API (api.h).
PollerRef poller_init(PollerOptions options);

// Call on every loop: starts a request when it's time to. No-op for NULL.
void poller_update(PollerRef poller);

// Whether the last request succeeded and the next one isn't due yet. So it's false until the first response, during
// every request, while requests fail, and when one is due but Wi-Fi isn't connected. False for NULL.
bool poller_is_up_to_date(PollerRef poller);

// Whether the last request failed. Stays true while it tries again, until one succeeds. False for NULL.
bool poller_has_failed(PollerRef poller);

void poller_deinit(PollerRef poller);
