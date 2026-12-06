#pragma once

// What the portable code needs from the platform it runs on, besides the base's modules (base.h). Implemented in
// src/arduino/platform.cpp for the board and in mac/platform.cpp for macOS. Arduino.h gives millis(), delay() and the C
// library: on macOS it's a shim (mac/shim/Arduino.h).
#include <Arduino.h>

// Starts the log. Called first by the base (base.h), before anything logs.
void platform_init(void);

// Writes printf-style text to the log: over USB on the board (USBSerial, see CLAUDE.md), to stdout and the unified log
// on macOS. A line longer than 255 bytes is cut off on the board, 511 on macOS. Use LOG_INFO and LOG_ERROR (util.h)
// instead.
void platform_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// Allocates size bytes for a large buffer, like a canvas's pixels: in PSRAM on the board. NULL if there isn't enough
// memory. Free it with free().
void *platform_alloc_large(size_t size);
