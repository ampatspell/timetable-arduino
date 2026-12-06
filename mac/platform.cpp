#include "../src/base/platform.h"
#include <os/log.h>
#include <time.h>

#define LOG_SUBSYSTEM "com.amateurinmotion.timetable" // the bundle's id
#define LOG_LINE_SIZE 512                             // bytes, with the end of the string; the rest is cut off

static struct timespec s_start;
static os_log_t s_log;

void platform_init(void) {
  clock_gettime(CLOCK_MONOTONIC, &s_start);
  setvbuf(stdout, NULL, _IOLBF, 0); // a line at a time, also when it's piped
  s_log = os_log_create(LOG_SUBSYSTEM, "app");
}

// To stdout, for the terminal (tools/run-mac.sh), and to the unified log, for when the app is opened from Finder: see
// it in Console.app or with `log stream --predicate 'subsystem == "com.amateurinmotion.timetable"'`.
void platform_log(const char *fmt, ...) {
  char line[LOG_LINE_SIZE];
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);
  fputs(line, stdout);
  size_t length = strlen(line);
  if (length > 0 && line[length - 1] == '\n') {
    line[length - 1] = '\0'; // the unified log has lines of its own
  }
  bool is_error = strncmp(line, "[E]", 3) == 0; // LOG_ERROR, util.h
  os_log_with_type(s_log ? s_log : OS_LOG_DEFAULT, is_error ? OS_LOG_TYPE_ERROR : OS_LOG_TYPE_DEFAULT, "%{public}s",
                   line);
}

void *platform_alloc_large(size_t size) {
  return malloc(size);
}

uint32_t millis(void) {
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (uint32_t)((now.tv_sec - s_start.tv_sec) * 1000 + (now.tv_nsec - s_start.tv_nsec) / 1000000);
}

void delay(uint32_t ms) {
  struct timespec duration = {.tv_sec = ms / 1000, .tv_nsec = (long)(ms % 1000) * 1000000};
  nanosleep(&duration, NULL);
}
