#pragma once

#include "../block/block.h"

typedef struct WeatherItem *WeatherItemRef; // opaque: struct is only defined in weather_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} WeatherItemOptions;

// The main screen's item for the weather: owns its block and decides what it shows. Shows "…" until it's set.
// Returns NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
WeatherItemRef weather_item_init(WeatherItemOptions options);

// Shows the temperature, with the description below it. NULL is an empty line. No-op for a NULL item.
void weather_item_set_weather(WeatherItemRef item, IconId icon, const char *temperature, const char *description);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef weather_item_get_block(WeatherItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void weather_item_update(WeatherItemRef item);

void weather_item_deinit(WeatherItemRef item);
