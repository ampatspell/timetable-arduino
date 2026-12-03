#pragma once

#include "../block/block.h"

typedef struct WeatherItem *WeatherItemRef; // opaque: struct is only defined in weather_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} WeatherItemOptions;

// The main screen's item for the weather: owns its block and decides what it shows and what a tap does. For now it only
// has a title, and taps are logged. Returns NULL without a context or if allocation fails. Owned by the app (app.h),
// which passes its block to the main screen (main_screen.h).
WeatherItemRef weather_item_init(WeatherItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef weather_item_get_block(WeatherItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void weather_item_update(WeatherItemRef item);

void weather_item_deinit(WeatherItemRef item);
