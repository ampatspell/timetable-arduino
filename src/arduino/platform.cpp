#include "../base/platform.h"
#include <HWCDC.h>
#include <esp_heap_caps.h>

#define SERIAL_BAUD 115200
#define LOG_LINE_SIZE 256 // bytes, with the end of the string

// The log, over USB. Serial is the UART pins while the CDCOnBoot board option is off.
static HWCDC s_usb_serial;

void platform_init(void) {
  s_usb_serial.begin(SERIAL_BAUD);
}

void platform_log(const char *fmt, ...) {
  char line[LOG_LINE_SIZE];
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);
  s_usb_serial.print(line);
}

void *platform_alloc_large(size_t size) {
  return heap_caps_aligned_alloc(16, size, MALLOC_CAP_SPIRAM);
}
