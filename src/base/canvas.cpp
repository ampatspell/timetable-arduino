#include "canvas.h"
#include "util.h"
#include <esp_heap_caps.h>

// The library's canvas allocates its pixels wherever there's room, internal RAM first; this one only in PSRAM.
// The library's destructor frees them.
class PsramCanvas : public Arduino_Canvas {
public:
  PsramCanvas(int16_t width, int16_t height) : Arduino_Canvas(width, height, NULL) {
  }

  bool begin(int32_t speed = GFX_NOT_DEFINED) override {
    if (!_framebuffer) {
      _framebuffer = (uint16_t *)heap_caps_aligned_alloc(16, WIDTH * HEIGHT * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    }
    return _framebuffer != NULL;
  }

  // Allocated like the other modules' structs: new returns NULL if there's no memory. Instead of
  // new (std::nothrow), which VS Code shows as an error: it takes the ESP32 for a 64-bit chip, so its size_t isn't the
  // headers'. That's also why the size's type is spelled out.
  static void *operator new(decltype(sizeof(0)) size) noexcept {
    return calloc(1, size);
  }

  static void operator delete(void *canvas) {
    free(canvas);
  }
};

struct Canvas {
  PsramCanvas *display;
};

CanvasRef canvas_init(CanvasOptions options) {
  GUARD_OPTIONS(options.width > 0 && options.height > 0, "Canvas size must be > 0");
  ALLOC_REF(CanvasRef, canvas);
  canvas->display = new PsramCanvas(options.width, options.height);
  if (!canvas->display || !canvas->display->begin()) {
    LOG_ERROR("Failed to allocate a %d x %d canvas, free PSRAM: %u", options.width, options.height,
              (unsigned)ESP.getFreePsram());
    canvas_deinit(canvas);
    return NULL;
  }
  return canvas;
}

DisplayRef canvas_get_display(CanvasRef canvas) {
  return canvas ? canvas->display : NULL;
}

void canvas_draw(CanvasRef canvas, DisplayRef display, Point origin) {
  if (!canvas || !display) {
    return;
  }
  display->draw16bitRGBBitmap(origin.x, origin.y, canvas->display->getFramebuffer(), canvas->display->width(),
                              canvas->display->height());
}

void canvas_deinit(CanvasRef canvas) {
  if (!canvas) {
    return;
  }
  delete canvas->display;
  free(canvas);
}
