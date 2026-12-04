#pragma once

#include "../base/http.h"
#include "../base/wifi.h"

typedef struct Poller *PollerRef; // opaque: struct is only defined in poller.cpp

// A response's text, only valid during the call.
typedef void (*PollerHandler)(const char *body, void *context);

typedef struct {
  HttpRef http;         // not owned, must outlive the poller
  WifiRef wifi;         // not owned, must outlive the poller; NULL never requests anything
  const char *url;      // not copied, has to stay valid as long as http
  uint32_t interval_ms; // > 0, from a response to the next request
  PollerHandler handler;
  void *context; // passed to the handler
} PollerOptions;

// Requests a URL again and again: the first time as soon as Wi-Fi is connected, then every interval. After a failed
// request it tries again in a minute, or after the interval if that's shorter; the handler only runs for successful
// ones, from http_update. While Wi-Fi isn't connected it waits, and catches up with one request when it is. Returns
// NULL without http, a url, an interval or a handler, or if allocation fails. Owned by the API (api.h).
PollerRef poller_init(PollerOptions options);

// Call on every loop: starts a request when it's time to. No-op for NULL.
void poller_update(PollerRef poller);

void poller_deinit(PollerRef poller);
