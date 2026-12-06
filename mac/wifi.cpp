#include "../src/base/wifi.h"
#include "../src/base/util.h"

// On macOS the network is the Mac's, see wifi.h.

struct Wifi {
  bool is_connected;
};

WifiRef wifi_init(WifiOptions options) {
  ALLOC_REF(WifiRef, wifi);
  wifi->is_connected = true;
  return wifi;
}

void wifi_update(WifiRef wifi) {
}

bool wifi_is_connected(WifiRef wifi) {
  return wifi && wifi->is_connected;
}

bool wifi_has_failed(WifiRef wifi) {
  return false;
}

void wifi_deinit(WifiRef wifi) {
  if (!wifi) {
    return;
  }
  free(wifi);
}
