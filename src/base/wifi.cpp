#include "wifi.h"
#include "util.h"
#include <WiFi.h> // the library's, not wifi.h

#define RETRY_MS 30000 // without a connection, from one attempt to the next

struct Wifi {
  bool is_connected;
  uint32_t attempt_ms; // when it last started connecting, or lost the connection
};

WifiRef wifi_init(WifiOptions options) {
  GUARD_OPTIONS(options.ssid && options.ssid[0], "Wi-Fi needs an ssid");
  ALLOC_REF(WifiRef, wifi);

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

void wifi_update(WifiRef wifi) {
  if (!wifi) {
    return;
  }
  prv_set_connected(wifi, WiFi.isConnected());
  // The library connects again by itself after most failures, but gives up after some, like a refused password.
  if (!wifi->is_connected && millis() - wifi->attempt_ms >= RETRY_MS) {
    wifi->attempt_ms = millis();
    LOG_INFO("Wi-Fi not connected, trying again");
    WiFi.disconnectAsync(); // an attempt that's still going on
    WiFi.reconnect();
  }
}

bool wifi_is_connected(WifiRef wifi) {
  return wifi && wifi->is_connected;
}

void wifi_deinit(WifiRef wifi) {
  if (!wifi) {
    return;
  }
  WiFi.disconnect(true);
  free(wifi);
}
