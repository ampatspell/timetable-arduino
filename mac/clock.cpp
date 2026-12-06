#include "../src/base/clock.h"
#include "../src/base/util.h"

// On macOS the time is the Mac's, see clock.h.

struct Clock {
  bool is_set;
};

ClockRef clock_init(ClockOptions options) {
  ALLOC_REF(ClockRef, clock);
  setenv("TZ", CLOCK_TIME_ZONE, 1);
  tzset();
  return clock;
}

void clock_update(ClockRef clock) {
  if (!clock || clock->is_set) {
    return;
  }
  clock->is_set = true;
  struct tm time;
  clock_get_time(clock, &time);
  LOG_INFO("Clock set: %02d:%02d:%02d", time.tm_hour, time.tm_min, time.tm_sec);
}

bool clock_is_set(ClockRef clock) {
  return clock && clock->is_set;
}

bool clock_get_time(ClockRef clock, struct tm *time) {
  if (!clock || !clock->is_set || !time) {
    return false;
  }
  time_t now = ::time(NULL);
  localtime_r(&now, time);
  return true;
}

void clock_deinit(ClockRef clock) {
  if (!clock) {
    return;
  }
  free(clock);
}
