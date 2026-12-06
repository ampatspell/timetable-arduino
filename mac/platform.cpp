#include "../src/base/platform.h"
#include <time.h>

static struct timespec s_start;

void platform_init(void) {
  clock_gettime(CLOCK_MONOTONIC, &s_start);
  setvbuf(stdout, NULL, _IOLBF, 0); // a line at a time, also when it's piped
}

void platform_log(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vprintf(fmt, args);
  va_end(args);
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
