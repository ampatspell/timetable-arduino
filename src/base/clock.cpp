#include "clock.h"
#include "util.h"
#include <esp_sntp.h>

#define TIME_ZONE "EET-2EEST,M3.5.0/3,M10.5.0/4" // Riga: summer time from the last Sunday of March to that of October
#define NTP_SERVER "pool.ntp.org"

struct Clock {
  WifiRef wifi; // not owned
  bool is_started;
  bool is_set;
};

ClockRef clock_init(ClockOptions options) {
  ALLOC_REF(ClockRef, clock);
  clock->wifi = options.wifi;
  return clock;
}

void clock_update(ClockRef clock) {
  if (!clock) {
    return;
  }
  if (!clock->is_started) {
    if (!wifi_is_connected(clock->wifi)) {
      return; // NTP would fail, and then wait longer and longer to try again
    }
    clock->is_started = true;
    configTzTime(TIME_ZONE, NTP_SERVER);
  }
  // Not whether time() is plausible: it keeps running through a reset, without having been set since. Getting the
  // status also resets it, so it's completed once for every answer.
  if (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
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
  if (clock->is_started) {
    esp_sntp_stop();
  }
  free(clock);
}
