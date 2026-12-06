#include "../src/base/http.h"
#include "../src/base/util.h"
#import <Foundation/Foundation.h>

// On macOS: NSURLSession, see http.h. Its completion handler runs on the session's own queue, and hands the response
// over to the loop with a semaphore, like the board's task. Objective-C++ without ARC. Plain http:// needs an exception
// in Info.plist (App Transport Security).

#define BODY_SIZE 1024 // bytes, with the end of the string, like on the board
#define ERROR_SIZE 128 // bytes, with the end of the string
#define TIMEOUT_S 10

struct Http {
  // Only used by the loop.
  bool is_busy; // from http_get until http_update has seen the end
  HttpHandler handler;
  void *context;
  const char *url;
  NSURLSession *session;

  // The completion handler's from http_get until it signals done, the loop's otherwise.
  long status; // HTTP status; 0 if there's no response
  bool is_too_long;
  char error[ERROR_SIZE]; // why the request failed; empty if it didn't
  char body[BODY_SIZE];

  dispatch_semaphore_t done; // signalled by the completion handler
};

// On the session's queue. Doesn't log: that's left to the loop.
static void prv_complete(HttpRef http, NSData *data, NSURLResponse *response, NSError *error) {
  http->status = [response isKindOfClass:NSHTTPURLResponse.class] ? ((NSHTTPURLResponse *)response).statusCode : 0;
  http->is_too_long = data.length >= BODY_SIZE;
  http->error[0] = '\0';
  http->body[0] = '\0';
  if (error) {
    strlcpy(http->error, error.localizedDescription.UTF8String, sizeof(http->error));
  } else if (!http->is_too_long) {
    memcpy(http->body, data.bytes, data.length);
    http->body[data.length] = '\0';
  }
  dispatch_semaphore_signal(http->done);
}

HttpRef http_init(void) {
  ALLOC_REF(HttpRef, http);
  http->done = dispatch_semaphore_create(0);
  NSURLSessionConfiguration *configuration = NSURLSessionConfiguration.ephemeralSessionConfiguration;
  configuration.timeoutIntervalForRequest = TIMEOUT_S;
  configuration.timeoutIntervalForResource = TIMEOUT_S;
  configuration.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData;
  http->session = [[NSURLSession sessionWithConfiguration:configuration] retain];
  if (!http->done || !http->session) {
    LOG_ERROR("Failed to start the HTTP session");
    http_deinit(http);
    return NULL;
  }
  return http;
}

bool http_get(HttpRef http, const char *url, HttpHandler handler, void *context) {
  if (!http || !url || !handler || http->is_busy) {
    return false;
  }
  NSURL *ns_url = [NSURL URLWithString:@(url)];
  if (!ns_url) {
    LOG_ERROR("GET %s: not a URL", url);
    return false;
  }
  http->is_busy = true;
  http->handler = handler;
  http->context = context;
  http->url = url;
  NSURLSessionDataTask *task = [http->session dataTaskWithURL:ns_url
                                            completionHandler:^(NSData *data, NSURLResponse *response, NSError *error) {
                                              prv_complete(http, data, response, error);
                                            }];
  [task resume];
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
  if (!http || !http->is_busy || dispatch_semaphore_wait(http->done, DISPATCH_TIME_NOW) != 0) {
    return;
  }
  bool is_ok = !http->error[0] && http->status == 200 && !http->is_too_long;
  if (is_ok) {
    LOG_INFO("GET %s: %d bytes", http->url, (int)strlen(http->body));
  } else if (http->error[0]) {
    LOG_ERROR("GET %s: %s", http->url, http->error);
  } else if (http->status != 200) {
    LOG_ERROR("GET %s: status %ld", http->url, http->status);
  } else {
    LOG_ERROR("GET %s: the body is too long", http->url);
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
    dispatch_semaphore_wait(http->done, DISPATCH_TIME_FOREVER); // the completion handler writes to http
  }
  [http->session invalidateAndCancel];
  [http->session release];
  if (http->done) {
    dispatch_release(http->done);
  }
  free(http);
}
