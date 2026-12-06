#pragma once

#include <Arduino.h>

typedef struct Wifi *WifiRef; // opaque: struct is only defined in wifi.cpp

typedef struct {
  const char *ssid;     // the network's name, 1 to 32 bytes; only read by wifi_init
  const char *password; // 8 to 63 characters; NULL or empty for an open network; only read by wifi_init
} WifiOptions;

// The connection to a Wi-Fi network, with an address from DHCP. On macOS (mac/wifi.cpp) it's the Mac's own network:
// always connected, never failed, and the options are ignored. On the board (src/arduino/wifi.cpp): Starts connecting
// and returns before it's connected; keeps trying until it is, and connects again when the connection is lost. A wrong
// password isn't an error here: it just never connects. Create only one. Returns NULL without an ssid, if Wi-Fi doesn't
// start (also when the password is too short) or if allocation fails. Owned by the base (base.h).
WifiRef wifi_init(WifiOptions options);

// Call on every loop: notices and logs when it's connected, when that fails and when the connection is lost, and tries
// again. No-op for NULL.
void wifi_update(WifiRef wifi);

// Whether it's connected and has an address, as of the last wifi_update. False for NULL.
bool wifi_is_connected(WifiRef wifi);

// Whether it isn't connected and the last attempt failed, or the connection was lost, as of the last wifi_update. Stays
// true while it tries again, until it's connected. False for NULL.
bool wifi_has_failed(WifiRef wifi);

// Disconnects and turns the radio off.
void wifi_deinit(WifiRef wifi);
