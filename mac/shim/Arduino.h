#pragma once

// The part of the Arduino core that the portable code (src/) uses, for macOS. Implemented in mac/platform.cpp.

#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ms since the program started; wraps around after 49 days, like on the board.
uint32_t millis(void);

void delay(uint32_t ms);
