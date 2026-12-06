# timetable

Arduino sketch for the **Waveshare ESP32-S3-Touch-LCD-1.69** (ESP32-S3, 1.69" 240x280 ST7789 LCD; [docs](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.69)). Board: `esp32:esp32:waveshare_esp32_s3_touch_lcd_169`. Libraries: GFX Library for Arduino, and `board_config` for `pin_config.h` (LCD and touch pins). It also builds for macOS, as a status bar app, see macOS.

The code is in three parts:

- **Portable** (`src/`, except `src/arduino`): the app, screens, items, blocks, API, font and icons. It draws on a `DisplayRef` (`src/base/display.h`), not the GFX library, and needs from the platform only the base's modules (`base.h`, `wifi.h`, `clock.h`, `http.h`: headers in `src/base`, one implementation for each platform), `platform.h` (log, large allocations) and `<Arduino.h>` (`millis()`, the C library).
- **Board** (`src/arduino`): the base with the ST7789 panel (GFX library), the touch controller, Wi-Fi, NTP, `HTTPClient` and `USBSerial`.
- **macOS** (`mac/`, outside `src/` so the Arduino build skips it): a native status bar app (`Timetable.app`): the base with the panel in the status item's menu (a click is a tap), `NSURLSession`, the Mac's network and clock, and a shim for `<Arduino.h>` (`mac/shim`).

Keep ESP32 and Arduino library calls out of the portable code: they go in `src/arduino`, with a macOS counterpart in `mac/`.

## Build

`arduino-cli` isn't on PATH; use the one bundled with the Arduino IDE. Board, options and port are in `.vscode/arduino.yaml`:

```bash
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile \
  --fqbn "esp32:esp32:waveshare_esp32_s3_touch_lcd_169:$(sed -n 's/^configuration: //p' .vscode/arduino.yaml)" \
  --build-path build .
```

`tools/upload.sh` (VS Code task "Upload and monitor") builds and uploads, then runs `arduino-cli monitor` at 115200 in the terminal. It stops a previous run's monitor first; the VS Code Serial Monitor tab has to be stopped by hand before uploading (the extension doesn't release the port). The monitor needs a terminal: started in the background without one it shows no log.

`LOG_*` (util.h) go over USB through the `HWCDC` in `src/arduino/platform.cpp`, not `Serial`: `CDCOnBoot` is off in `.vscode/arduino.yaml`, so `Serial` is the UART pins. `USBMode=hwcdc` has to stay. `base_init` doesn't wait for USB, unlike watchy's: tested on the board, waiting for `USBSerial` made no difference. After an upload the monitor shows the boot log from "Display ready" on, about 2 s after it opens; the first line ("Base starting") is lost either way. After boot only the Wi-Fi connection, the clock being set and the HTTP requests are logged.

## macOS

`tools/run-mac.sh` (VS Code task "Run on macOS") builds `mac/CMakeLists.txt` into `build-mac/Timetable.app` and runs the app's executable, so the log shows in the terminal. It also goes to the unified log, also when the app is opened from Finder: `/usr/bin/log stream --predicate 'subsystem == "com.amateurinmotion.timetable"'` (in zsh, plain `log` is a builtin), or Console.app. The app has no Dock icon and no window: it's in the status bar, with the tram item's icon (`STATUS_ICON` in `base.mm`, from `icons_get_coverage`). A click there opens a drop-down with the 280x240 panel, where the Wi-Fi and Sound menus open: a borderless window (not a menu, which has a grey edge), all of it in `BACKGROUND_COLOR`, rounded, at `WINDOW_SCALE` points a pixel and with sharp pixels. A click elsewhere (a global mouse monitor, for the menu bar and other apps), Escape or another click on the icon closes it. A right click on the icon opens a menu with Quit. The app keeps running while the drop-down is closed. It needs `cmake` from Homebrew, and only the system's frameworks. The app's icon, `mac/Timetable.icns`, is the status bar's bus stop in white on a pink rounded square: `tools/app-icon/app-icon.swift` draws it from `tools/app-icon/bus-stop.svg` (Tabler Icons, MIT, the vector original of `tools/icons/tabler-icon-bus-stop.png`) and `BACKGROUND_COLOR` in `src/app.h`; don't edit the `.icns`, run the script again after changing either. Every build signs the bundle ad-hoc (`CODESIGN_IDENTITY` in `mac/CMakeLists.txt`, `-`): it runs on this Mac, other Macs' Gatekeeper blocks it. It compiles everything in `src/` except `src/arduino`, with `mac/*.cpp` and `mac/*.mm`. The `.mm` files are Objective-C++ without ARC: the base holds its AppKit objects in its struct and releases them in `base_deinit`. They import AppKit first with `Point` renamed, since `MacTypes.h` has a `Point` of its own. `main.mm` runs `base_loop` on a 60 Hz timer until the app quits. Wi-Fi is always connected and the clock is set from the start, so it goes straight to requesting data; the time is still Riga's (`CLOCK_TIME_ZONE` in `clock.h`). It doesn't use `wifi_credentials.h`. The server is plain `http://`, which App Transport Security only allows for the domains in `mac/Info.plist.in`: change it there too if the server moves.

## Display

The base sets up the display, clears it to `BACKGROUND_COLOR` and turns on the backlight. The app's colours (`COLOR_RGB`, `color.h`) and the screens' left margin are in `src/app.h`. The display is used in landscape, 280x240 (`DISPLAY_ROTATION` in `src/arduino/base.cpp`); take its size from `display_get_width` and `display_get_height`, not `LCD_WIDTH` and `LCD_HEIGHT`, which are the unrotated panel's. A `DisplayRef` is either a buffer of pixels (a canvas's, or the macOS drop-down's) or a panel the base draws on with a handler (the board's: `draw16bitRGBBitmap` of the GFX library). `base_get_display(base)` returns it as a `DisplayRef` (`src/base/display.h`) to code that holds the base, like the app. Only the screens module draws on the panel; a screen draws on the `DisplayRef` it's given on each draw, which is a canvas.

The SPI clock is 80 MHz (`DISPLAY_SPI_HZ` in `src/arduino/base.cpp`), above the ST7789's rated 62.5 MHz; if the picture is corrupted, use 40 MHz, the next slower one. Measured on the board, a full frame takes 26 ms at 80 MHz and 39 ms at 40 MHz. The library's DMA bus (`Arduino_ESP32SPIDMA`) is slower during a slide, 30 ms at 80 MHz.

## Screens

`screens_show` (`src/screens/screens.h`) slides to a `Screen`, a struct of handlers: `update` returns whether the screen has to be drawn again, `draw` draws all of it. The app has one `Screen` per feature that fills the display, and decides which to show and from which side it comes in. It starts with the message screen (`src/screens/message_screen.h`), which shows the status: connecting to Wi-Fi or requesting data, that either failed (it keeps trying), or no Wi-Fi when `base_get_wifi` is NULL (the app sets its text on every loop). The app slides to the main screen, a list of items, once the clock is set and every endpoint's data is up to date (`main_screen_is_up_to_date`). It goes back to the message screen when the data hasn't been up to date for 10 minutes (`OUTDATED_MS` in `app.cpp`): a request to any endpoint keeps failing, or is due and there's no Wi-Fi.

Each block on the main screen belongs to an item (`src/items`), a module with that item's logic: it owns the block and changes what it shows. The main screen owns the items and passes their blocks to a blocks screen (`src/screens/blocks_screen.h`), which only lays them out and draws them. The app calls `main_screen_update_items` on every loop, also while another screen is shown; it calls the items' `_update`. `main_screen_update` is the `Screen`'s `update` and only runs while the main screen is shown. The items show "…" until the API has data for them, see Requests. The seven blocks fill the display with two lines each in the message, weather and tram: one more line doesn't fit.

Screens are drawn on two full-size canvases (`src/base/canvas.h`) and copied to the panel from there, always the whole frame. On the board the canvases are in PSRAM (`platform_alloc_large`), so `PSRAM=enabled` in `.vscode/arduino.yaml` has to stay.

## Touch

On the board the touch module (`src/arduino/touch.h`) reads the CST816T over I2C (`Wire`, no touch library) and reports taps in the display's rotated coordinates. On macOS a click on the panel in the drop-down is a tap. A tap goes from the base to `app_tap`, `screens_tap` and the shown `Screen`'s `tap`, if it has one. No screen has one for now. Blocks don't take taps.

The controller sleeps when it isn't touched and then doesn't answer on I2C, so it's only read after its interrupt. The RTC and the IMU are on the same I2C bus, which the touch module starts.

## Wi-Fi

On the board the Wi-Fi module (`src/arduino/wifi.cpp`) connects in the background, after boot, and again when the connection is lost; `wifi_is_connected(base_get_wifi(base))` tells whether the network can be used. The pollers wait for it, see Requests, and the app's message screen shows the status, see Screens.

The network's name and password are in `src/arduino/wifi_credentials.h`, which git ignores; the sketch doesn't compile without it. In a new checkout, copy `wifi_credentials.example.h` to it. With an empty `WIFI_SSID` the device runs without Wi-Fi. Never commit the credentials or put them in another file.

`wifi.h` is the module and `WiFi.h` the library, and macOS file names ignore case: include the library as `<WiFi.h>`, with angle brackets, and the module as `"wifi.h"`.

## Clock

On the board the clock (`src/arduino/clock.cpp`) gets the time from `pool.ntp.org` with the SDK's SNTP, first when Wi-Fi connects and then every 3 hours, and keeps running without Wi-Fi. The time zone, Riga with its summer time rule, is `CLOCK_TIME_ZONE` in `clock.h`. The SDK waits up to 5 s before the first request; that's built into the core. The time item shows it with `clock_get_time`. A failed sync isn't reported: the message screen stays on "Requesting data…" until the clock is set.

## Requests

The API module (`src/api/api.h`) requests the timetable server's endpoints; their URLs, intervals and parsing are in `api.cpp`. The responses are lines of plain text. The main screen owns it and passes the data on to the items.

| Endpoint | Every | Lines | Items |
|---|---|---|---|
| `/message` | 6 hours | icon, then the text | message |
| `/weather` | 10 minutes | icon, temperature, description, UV index, sunrise, sunset | weather, UV index, sunrise, sunset |
| `/timetable` | minute | a departure on each; none is an empty body | tram |

Each endpoint has a poller (`src/api/poller.h`), which waits for Wi-Fi and tries again a minute after a failure, also when the response isn't as expected. The HTTP module (`src/base/http.h`) makes one request at a time on its own task (`NSURLSession` on macOS), so the loop and the slides don't wait for the network; handlers run on the loop, from `http_update`.

The server names icons like `cloud-snow`, which is `ICON_ID_CLOUD_SNOW` (`icons_get_id`); a name that isn't in `tools/icons` is logged and shown without an icon.

## Context

The context (`src/base/context.h`) owns the font and the icons. Modules that draw take the `ContextRef` in their options, as `ctx` (`context` is a handler's `void *context`), and pass it on to the modules they create; `base_get_context(base)` returns it.

## Font

Modules draw text with `font_draw_text` (`src/base/font.h`) on the `DisplayRef` in its options; they get the `FontRef` with `context_get_font(ctx)`, see Context. It blends the text's edges into the background colour it's given: it can't read what's on the display.

`tools/font/font.py` renders the glyphs listed in `tools/font/glyphs.txt` in Ubuntu Mono Regular, 20 px, antialiased, to `tools/font/font-10x21.png`, and writes the same pixels to `src/base/generated/font_10x21.h`; don't edit either. To add a character, add it to `glyphs.txt` (line breaks and spaces there don't count) and run `./tools/font/font.py`. It needs `uv` and the font in `~/Library/Fonts`. `❤` isn't in Ubuntu Mono: it comes from macOS's Zapf Dingbats, scaled to fit the cell. The font size, baseline and weight (`GAMMA`) match the previous timetable project's font.

The font doesn't have every ASCII character (no `/`, `%` or `'`): the font module draws those as `?`, and a space as an empty cell. Only `font.cpp` includes the generated file.

## Icons

Modules draw icons with `icons_draw` (`src/base/icons.h`) on the `DisplayRef` in its options, in any colour on a given background, like text; they get the `IconsRef` with `context_get_icons(ctx)`, see Context.

`tools/icons/icons.py` writes the alpha channels of the 24x24 PNGs in `tools/icons` to `src/base/generated/icons_24x24.h`, in the same format as the font; don't edit it. Each icon gets an `IconId` from its file name without the icon set's prefix: `tabler-icon-bus-stop.png` is `ICON_ID_BUS_STOP`. To add an icon, put its PNG there and run `./tools/icons/icons.py` (needs `uv`).

## Code style: modules with opaque types

Same conventions as the user's Pebble C projects (`pebble` skill, `c-modules.md`), adapted to Arduino. Write C-style code in C++ files (the GFX library is C++, so modules are `.cpp`).

```
timetable.ino                     #include "src/base/base.h"; setup() → base_init(), loop() → base_loop(base); nothing else
src/app.cpp/.h                    what the device does: owns the screens and switches between them
src/base/base.h                   the foundation: starts the log and the display, owns the context, the touch, the Wi-Fi, the clock, the HTTP and the app; one base.cpp for each platform
src/base/platform.h               the log, large allocations and <Arduino.h>; one platform.cpp for each platform
src/base/display.cpp/.h           DisplayRef, something to draw on: a buffer of pixels or a panel
src/base/canvas.cpp/.h            an off-screen buffer (PSRAM on the board) to draw on like on the display
src/base/clock.h                  the local time; owned by the base; one clock.cpp for each platform
src/base/color.cpp/.h             COLOR_RGB, and blends RGB565 colours, for the smooth edges of text and icons
src/base/context.cpp/.h           the font and the icons, in one ref to pass to modules; owned by the base
src/base/font.cpp/.h              draws antialiased text; owned by the context
src/base/generated/font_10x21.h   the font's pixels and characters; generated, see Font
src/base/http.h                   makes HTTP GET requests on its own task; owned by the base; one http.cpp for each platform
src/base/icons.cpp/.h             draws antialiased icons; owned by the context
src/base/generated/icons_24x24.h  the icons' pixels and ids; generated, see Icons
src/base/point.h                  Point, a position; use it instead of separate x and y
src/base/rect.h                   Rect, a Point and a size
src/base/util.h                   logging, guards, MIN/MAX/CLAMP
src/base/wifi.h                   keeps the Wi-Fi connected; owned by the base; one wifi.cpp for each platform
src/arduino/                      the board: base, platform, clock (NTP), http (HTTPClient), wifi
src/arduino/touch.cpp/.h          reports taps from the touch controller; owned by the board's base
src/arduino/wifi_credentials.h    the network's name and password; not in git, see Wi-Fi
mac/                              macOS: main.mm (app delegate), base.mm (status item and drop-down), http.mm (NSURLSession), platform, clock, wifi; CMakeLists.txt, Info.plist.in
mac/shim/Arduino.h                millis(), delay() and the C library, for the portable code
mac/Timetable.icns                the app's icon; generated by tools/app-icon/app-icon.swift
src/api/api.cpp/.h                requests the timetable server's data and parses it; owned by the main screen
src/api/poller.cpp/.h             requests one URL at an interval; owned by the API
src/screens/screens.cpp/.h        shows one screen at a time and slides to the next; owned by the app
src/screens/main_screen.cpp/.h    the list of items: owns the items and the API, and shows the items' blocks on a blocks screen; owned by the app
src/screens/blocks_screen.cpp/.h  lays out a list of blocks on a screen; owned by the screen that uses it, the main screen
src/screens/message_screen.cpp/.h  the first screen: a single block, a message that can be changed; owned by the app
src/items/<name>_item.cpp/.h      one item on the main screen, with its logic and block: message, time, weather, uv_index, sunrise, sunset, tram; owned by the main screen
src/block/block.cpp/.h            an icon with one or two lines of text, to put on a screen; owned by the screen or an item
src/<folder>/<name>.cpp/.h        one feature each
```

All the board's code lives in `src/` (Arduino compiles `src/` recursively; other subfolders are ignored); the macOS-only code is in `mac/`. Include siblings as `"name.h"`, and across folders by relative path (`"../ticker/ticker.h"`, `"../base/util.h"`).

### Header

```cpp
#pragma once

#include <Arduino.h>

typedef struct Ticker *TickerRef;   // opaque: struct is only defined in ticker.cpp

typedef void (*TickerHandler)(uint32_t now, void *context);

// What it wraps, when the handler runs, ownership and limits.
TickerRef ticker_init(uint32_t interval_ms, TickerHandler handler, void *context);
void ticker_deinit(TickerRef ticker);
```

- Handle type is `<Name>Ref`, a pointer to an incomplete `struct <Name>`. Callers never see fields.
- Functions are `<name>_<verb>`: `_init`, `_deinit`, `_get_<x>`, `_set_<x>`.
- Callbacks always carry a `void *context`, passed at init and handed back on every call.
  - One callback: `typedef void (*<Name>Handler)(..., void *context);`
  - Several: a struct of function pointers passed by value; any member may be NULL.
- UI components take one options struct by value, each field commented (units, constraints).
- Document non-obvious behaviour in the header comment: when handlers fire (and don't), what 0/NULL means.
- End the `_init` comment with who owns it, e.g. `// Owned by the app (app.h).` (or who creates it and who it's handed to).
- No classes, no `new`/`delete`, no exceptions, no STL in module APIs.

### Implementation

```cpp
#include "ticker.h"
#include "../base/util.h"

struct Ticker {
  uint32_t interval_ms;
  uint32_t last_ms;
  TickerHandler handler;
  void *context;
};

static void prv_fire(TickerRef ticker) { ... }   // private: prv_ prefix

TickerRef ticker_init(uint32_t interval_ms, TickerHandler handler, void *context) {
  GUARD_OPTIONS(interval_ms > 0, "Ticker interval must be > 0");
  ALLOC_REF(TickerRef, ticker);
  ticker->interval_ms = interval_ms;
  ticker->handler = handler;
  ticker->context = context;
  return ticker;
}

void ticker_deinit(TickerRef ticker) {
  if (!ticker) {
    return;
  }
  free(ticker);
}
```

- Includes: own header first, then `util.h`, then library headers.
- Allocate with `ALLOC_REF(<Name>Ref, name)` (util.h): declares `name`, `calloc`s the struct zeroed, and logs and returns NULL if there's no memory. Allocate the struct first, before creating anything it holds. Structs hold only plain data and pointers.
- Validate options at the top of `_init` with `GUARD_OPTIONS(<what valid options look like>, fmt, ...)` (util.h; logs and returns NULL). When something created later in `_init` fails, clean up with the module's own `_deinit` and return NULL: `GUARD_INIT(app->ticker, app_deinit, app)` (util.h). The struct is zeroed and every `_deinit` takes NULL, so it frees just what was created so far.
- Every public function is NULL-safe: `_deinit(NULL)` is a no-op, getters return 0/NULL, setters return.
- Setters return early when the value is unchanged; state setters call their change handler only on a real change.
- Call handlers only if non-NULL: `if (x->handler) x->handler(..., x->context);`
- Static functions use `prv_`, file-level statics use `s_`.
- Global hardware/services (display, touch, RTC) get one owning module. Modules keep no `static s_<name>` instance and don't refuse a second `_init`: its owner (`Base`, `App`, or the module it belongs to) creates it once and holds the only ref; say "create only one" in the header when a second would clash.
- Arduino has no event loop: modules that need time get a `<name>_update(ref)`, which drives their handlers. `base_loop` calls `app_update` (state and input, no drawing) and `app_draw`; the app passes on to its features' `<name>_update` and `<name>_draw`.
- `<name>_draw` runs on every loop (except a screen's, see Screens), so it returns early unless something changed (`is_dirty`, set at init and on a change). Don't `delay()` in modules: compare `millis()` in `_update`.
- The sketch creates `Base`, which creates `App`, which creates the features. `Base` holds the hardware refs, `App` the features' refs; each converts between its modules in its handlers. Deinit in reverse order of init.

### Formatting

Run `./tools/format.sh` after changing code: it runs `clang-format` (from Homebrew) on `timetable.ino` and everything in `src/` and `mac/`.

`.clang-format`: LLVM base, `IndentWidth: 2`, `UseTab: Never`, `PointerAlignment: Right`, `ColumnLimit: 120`, `AllowShortFunctionsOnASingleLine: None`.
