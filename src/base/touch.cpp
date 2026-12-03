#include "touch.h"
#include "util.h"
#include <Wire.h>
#include <pin_config.h> // touch pins

#define I2C_HZ 400000
#define I2C_ADDRESS 0x15
#define REGISTER_FINGERS 0x02 // the number of fingers, then x and y, two bytes each
#define REGISTER_CHIP_ID 0xA7
#define RESET_MS 10
#define START_MS 50     // from the end of the reset until the controller answers
#define TAP_DISTANCE 20 // px, how far the finger may move in a tap, in each direction

struct Touch {
  DisplayRef display; // not owned
  TouchHandler handler;
  void *context;
  volatile bool is_interrupted; // set by the interrupt: there's something to read
  bool is_down;
  bool is_moved; // too far for a tap
  Point point;   // where the finger was put down
};

static void IRAM_ATTR prv_handle_interrupt(void *context) {
  ((TouchRef)context)->is_interrupted = true;
}

static bool prv_read(uint8_t reg, uint8_t *data, size_t size) {
  Wire.beginTransmission(I2C_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)I2C_ADDRESS, size) != size) {
    return false;
  }
  return Wire.readBytes(data, size) == size;
}

// The controller's points are those of the panel when it isn't rotated.
static Point prv_rotate(DisplayRef display, Point point) {
  int16_t right = display->width() - 1;
  int16_t bottom = display->height() - 1;
  switch (display->getRotation()) {
  case 1:
    return Point{.x = point.y, .y = (int16_t)(bottom - point.x)};
  case 2:
    return Point{.x = (int16_t)(right - point.x), .y = (int16_t)(bottom - point.y)};
  case 3:
    return Point{.x = (int16_t)(right - point.y), .y = point.x};
  default:
    return point;
  }
}

static void prv_finger_down(TouchRef touch, Point point) {
  if (!touch->is_down) {
    touch->is_down = true;
    touch->is_moved = false;
    touch->point = point;
  } else if (abs(point.x - touch->point.x) > TAP_DISTANCE || abs(point.y - touch->point.y) > TAP_DISTANCE) {
    touch->is_moved = true;
  }
}

static void prv_finger_up(TouchRef touch) {
  if (!touch->is_down) {
    return;
  }
  touch->is_down = false;
  if (!touch->is_moved && touch->handler) {
    touch->handler(touch->point, touch->context);
  }
}

TouchRef touch_init(TouchOptions options) {
  GUARD_OPTIONS(options.display, "Touch needs a display");
  ALLOC_REF(TouchRef, touch);
  touch->display = options.display;
  touch->handler = options.handler;
  touch->context = options.context;

  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);
  delay(RESET_MS);
  digitalWrite(TP_RST, HIGH);
  delay(START_MS);

  pinMode(TP_INT, INPUT_PULLUP);
  attachInterruptArg(TP_INT, prv_handle_interrupt, touch, FALLING);

  uint8_t chip_id = 0;
  if (!Wire.begin(IIC_SDA, IIC_SCL, I2C_HZ) || !prv_read(REGISTER_CHIP_ID, &chip_id, 1)) {
    LOG_ERROR("The touch controller doesn't answer");
    touch_deinit(touch);
    return NULL;
  }
  LOG_INFO("Touch ready: chip 0x%02X", chip_id);
  return touch;
}

void touch_update(TouchRef touch) {
  // The controller sleeps and doesn't answer when it isn't touched, so it's only read after it interrupts, and then
  // until the finger is lifted.
  if (!touch || (!touch->is_interrupted && !touch->is_down)) {
    return;
  }
  touch->is_interrupted = false;
  uint8_t data[5];
  if (!prv_read(REGISTER_FINGERS, data, sizeof(data)) || data[0] > 1) { // it only knows one finger: more is an error
    touch->is_down = false; // not a tap; if the finger is still down, the next interrupt starts over
    return;
  }
  if (data[0] == 0) {
    prv_finger_up(touch);
    return;
  }
  Point point = {
      .x = (int16_t)((data[1] & 0x0F) << 8 | data[2]), // the high bits are something else
      .y = (int16_t)((data[3] & 0x0F) << 8 | data[4]),
  };
  prv_finger_down(touch, prv_rotate(touch->display, point));
}

void touch_deinit(TouchRef touch) {
  if (!touch) {
    return;
  }
  detachInterrupt(TP_INT);
  Wire.end();
  free(touch);
}
