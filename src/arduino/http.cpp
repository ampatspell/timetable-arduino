#include "../base/http.h"
#include "../base/util.h"
#include <HTTPClient.h>

#define BODY_SIZE 1024 // bytes, with the end of the string
#define TIMEOUT_MS 10000
#define TASK_STACK_SIZE 8192 // bytes
#define TASK_PRIORITY 1      // like the loop's
#define TASK_CORE 0          // the loop is on 1

struct Http {
  // Only used by the loop.
  bool is_busy; // from http_get until http_update has seen the end
  HttpHandler handler;
  void *context;

  // Handed over with the semaphores: the task's between start and done, the loop's otherwise.
  const char *url;
  int status; // HTTP status, or negative for an HTTPClient error
  bool is_complete;
  char body[BODY_SIZE];

  SemaphoreHandle_t start; // given by the loop
  SemaphoreHandle_t done;  // given by the task
  TaskHandle_t task;
};

// On the task. Doesn't log: that's left to the loop.
static void prv_request(HttpRef http) {
  http->is_complete = false;
  http->body[0] = '\0';

  NetworkClient network; // before the client, which uses it until it's destroyed
  HTTPClient client;
  client.setReuse(false);
  client.setConnectTimeout(TIMEOUT_MS);
  client.setTimeout(TIMEOUT_MS);
  if (!client.begin(network, http->url)) {
    http->status = HTTPC_ERROR_CONNECTION_REFUSED;
    return;
  }
  http->status = client.GET();
  int size = client.getSize(); // -1 if the server doesn't say
  if (http->status == HTTP_CODE_OK && size < BODY_SIZE) {
    String body = client.getString(); // what came until the timeout, if it's not all
    http->is_complete = body.length() < BODY_SIZE && (size < 0 || body.length() == (size_t)size);
    strlcpy(http->body, body.c_str(), sizeof(http->body));
  }
  client.end();
}

static void prv_run_task(void *context) {
  HttpRef http = (HttpRef)context;
  while (true) {
    xSemaphoreTake(http->start, portMAX_DELAY);
    prv_request(http);
    xSemaphoreGive(http->done);
  }
}

HttpRef http_init(void) {
  ALLOC_REF(HttpRef, http);
  http->start = xSemaphoreCreateBinary();
  http->done = xSemaphoreCreateBinary();
  if (!http->start || !http->done ||
      xTaskCreatePinnedToCore(prv_run_task, "http", TASK_STACK_SIZE, http, TASK_PRIORITY, &http->task, TASK_CORE) !=
          pdPASS) {
    LOG_ERROR("Failed to start the HTTP task");
    http_deinit(http);
    return NULL;
  }
  return http;
}

bool http_get(HttpRef http, const char *url, HttpHandler handler, void *context) {
  if (!http || !url || !handler || http->is_busy) {
    return false;
  }
  http->is_busy = true;
  http->handler = handler;
  http->context = context;
  http->url = url;
  xSemaphoreGive(http->start);
  return true;
}

void http_cancel(HttpRef http, void *context) {
  if (!http || !http->is_busy || http->context != context) {
    return;
  }
  http->handler = NULL;
  http->context = NULL;
}

void http_update(HttpRef http) {
  if (!http || !http->is_busy || xSemaphoreTake(http->done, 0) != pdTRUE) {
    return;
  }
  bool is_ok = http->status == HTTP_CODE_OK && http->is_complete;
  if (is_ok) {
    LOG_INFO("GET %s: %d bytes", http->url, (int)strlen(http->body));
  } else if (http->status < 0) {
    LOG_ERROR("GET %s: %s", http->url, HTTPClient::errorToString(http->status).c_str());
  } else if (http->status != HTTP_CODE_OK) {
    LOG_ERROR("GET %s: status %d", http->url, http->status);
  } else {
    LOG_ERROR("GET %s: the body is incomplete or too long", http->url);
  }
  if (http->handler) {
    http->handler(is_ok ? http->body : NULL, http->context);
  }
  http->is_busy = false; // after the handler, which reads the body
}

void http_deinit(HttpRef http) {
  if (!http) {
    return;
  }
  if (http->is_busy) {
    xSemaphoreTake(http->done, portMAX_DELAY);
  }
  if (http->task) {
    vTaskDelete(http->task);
  }
  if (http->done) {
    vSemaphoreDelete(http->done);
  }
  if (http->start) {
    vSemaphoreDelete(http->start);
  }
  free(http);
}
