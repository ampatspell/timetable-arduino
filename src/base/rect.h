#pragma once

#include "point.h"

// A position and size in px.
typedef struct {
  Point origin; // the top left corner
  int16_t width;
  int16_t height;
} Rect;

// Whether the point is inside the rect, or at most margin px outside it.
static inline bool rect_contains(Rect rect, Point point, int16_t margin) {
  return point.x >= rect.origin.x - margin && point.x < rect.origin.x + rect.width + margin &&
         point.y >= rect.origin.y - margin && point.y < rect.origin.y + rect.height + margin;
}
