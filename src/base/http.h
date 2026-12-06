#pragma once

#include <Arduino.h>

typedef struct Http *HttpRef; // opaque: struct is only defined in http.cpp

// The end of a request. body is the response's text, only valid during the call; NULL if the request failed: no
// connection, a status other than 200, or a body of more than 1023 bytes. Why is logged.
typedef void (*HttpHandler)(const char *body, void *context);

// Makes HTTP GET requests, one at a time, on a task of its own (src/arduino/http.cpp: HTTPClient on a FreeRTOS task;
// mac/http.mm: NSURLSession), so the loop doesn't wait for the network. http:// only.
// Create only one. Returns NULL if allocation fails. Owned by the base (base.h).
HttpRef http_init(void);

// Starts a request and returns true, or false if it can't: another one hasn't ended yet (try again on a later loop), or
// http, url or handler is NULL. The handler runs once, from http_update. url isn't copied: it has to stay valid until
// http_deinit.
bool http_get(HttpRef http, const char *url, HttpHandler handler, void *context);

// Drops the handler of the request that was started with this context, if there is one, so that the context can be
// freed. The request itself goes on. No-op for NULL.
void http_cancel(HttpRef http, void *context);

// Call on every loop: runs the handler when the request has ended. No-op for NULL.
void http_update(HttpRef http);

// Waits for the request that's going on, if any, without running its handler.
void http_deinit(HttpRef http);
