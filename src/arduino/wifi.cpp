#include "../base/wifi.h"
#include "../base/util.h"
#include <WiFi.h> // the library's, not wifi.h

#define RETRY_MS 30000 // without a connection, from one attempt to the next

struct Wifi {
  bool is_connected;
  bool has_failed;
  uint32_t attempt_ms; // when it last started connecting, or lost the connection
  wifi_event_id_t event_id;
  volatile uint8_t failure; // a wifi_err_reason_t, set by the library's event task; 0 is none, or the loop has seen it
  uint8_t logged_failure;   // the last one logged since it was connected: often it's the same one again and again
};

// On the library's event task. Every failed attempt ends with this event, and so does a lost connection.
static void prv_handle_disconnected(WifiRef wifi, uint8_t reason) {
  if (reason != WIFI_REASON_ASSOC_LEAVE) { // that's when it's disconnected from here, to try again
    wifi->failure = reason ? reason : (uint8_t)WIFI_REASON_UNSPECIFIED;
  }
}

WifiRef wifi_init(WifiOptions options) {
  GUARD_OPTIONS(options.ssid && options.ssid[0], "Wi-Fi needs an ssid");
  ALLOC_REF(WifiRef, wifi);

  wifi->event_id = WiFi.onEvent(
      [wifi](arduino_event_id_t id, arduino_event_info_t info) {
        prv_handle_disconnected(wifi, info.wifi_sta_disconnected.reason);
      },
      ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  if (WiFi.begin(options.ssid, options.password) == WL_CONNECT_FAILED) {
    LOG_ERROR("Failed to start Wi-Fi");
    wifi_deinit(wifi);
    return NULL;
  }
  wifi->attempt_ms = millis();
  LOG_INFO("Wi-Fi connecting to %s", options.ssid);
  return wifi;
}

static void prv_set_connected(WifiRef wifi, bool is_connected) {
  if (wifi->is_connected == is_connected) {
    return;
  }
  wifi->is_connected = is_connected;
  if (is_connected) {
    LOG_INFO("Wi-Fi connected: %s, %d dBm", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    wifi->attempt_ms = millis(); // the library tries first
    LOG_INFO("Wi-Fi connection lost");
  }
}

static void prv_update_failure(WifiRef wifi) {
  uint8_t failure = wifi->failure;
  wifi->failure = 0;
  if (wifi->is_connected) {
    wifi->has_failed = false;
    wifi->logged_failure = 0;
    return;
  }
  if (!failure) {
    return;
  }
  wifi->has_failed = true;
  if (failure != wifi->logged_failure) {
    wifi->logged_failure = failure;
    LOG_ERROR("Wi-Fi failed: %s", WiFi.disconnectReasonName((wifi_err_reason_t)failure));
  }
}

void wifi_update(WifiRef wifi) {
  if (!wifi) {
    return;
  }
  prv_set_connected(wifi, WiFi.isConnected());
  prv_update_failure(wifi);
  // The library connects again by itself after most failures, but gives up after some, like a refused password.
  if (!wifi->is_connected && millis() - wifi->attempt_ms >= RETRY_MS) {
    wifi->attempt_ms = millis();
    wifi->has_failed = true; // also without an event, like when there's no address
    LOG_INFO("Wi-Fi not connected, trying again");
    WiFi.disconnectAsync(); // an attempt that's still going on
    WiFi.reconnect();
  }
}

bool wifi_is_connected(WifiRef wifi) {
  return wifi && wifi->is_connected;
}

bool wifi_has_failed(WifiRef wifi) {
  return wifi && wifi->has_failed;
}

void wifi_deinit(WifiRef wifi) {
  if (!wifi) {
    return;
  }
  WiFi.removeEvent(wifi->event_id);
  WiFi.disconnect(true);
  free(wifi);
}
