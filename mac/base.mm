// AppKit first, with MacTypes.h's Point renamed: the portable code has a Point of its own, and doesn't use that one.
#define Point MacTypesPoint
#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
#undef Point

#include "../src/app.h"
#include "../src/base/base.h"
#include "../src/base/util.h"

// The base on macOS, see base.h: a click on an icon in the status bar opens a drop-down that shows the panel, where the
// Wi-Fi and Sound menus open, but all of it pink: a borderless window, since a menu has a grey edge. A click elsewhere
// (also on the menu bar),
// Escape or another click on the icon closes it. A right click on the icon opens a menu with Quit. A click on the
// panel is a tap. Objective-C++ without ARC: the struct
// holds the AppKit objects and releases them in base_deinit.

#define DISPLAY_WIDTH 280  // px, like the board's panel in landscape
#define DISPLAY_HEIGHT 240 // px
#define WINDOW_SCALE 1     // points for each pixel
#define TAP_DISTANCE 20    // px, how far the mouse may move between press and release in a tap, in each direction
#define STATUS_ICON ICON_ID_BUS_STOP // the timetable's
#define STATUS_ICON_SIZE 18          // pt, in the status bar
#define DROPDOWN_PADDING_X 14        // pt, around the panel in the drop-down
#define DROPDOWN_PADDING_Y 10        // pt
#define DROPDOWN_CORNER_RADIUS 12    // pt, like a menu's
#define DROPDOWN_GAP 1               // pt, between the menu bar and the drop-down
#define SCREEN_MARGIN_X 6            // pt, that the drop-down keeps from the screen's edges
#define REOPEN_DELAY 0.3             // s: a click on the icon that just closed the drop-down doesn't open it again

@class BaseController;

struct Base {
  NSPanel *dropdown;    // DropdownPanel
  NSView *content_view; // the drop-down's: the panel view with padding around it
  NSView *view;         // PanelView
  NSStatusItem *status_item;
  NSMenu *status_menu;        // for a right click
  BaseController *controller; // the status item's target and the drop-down's delegate
  uint16_t *pixels;           // RGB565, the panel's
  uint16_t *shown;            // RGB565, what the view shows
  uint8_t *rgbx;              // 8 bits each, for the view's image
  DisplayRef display;
  bool is_down;
  Point down_point;
  ContextRef ctx;
  WifiRef wifi;
  ClockRef clock;
  HttpRef http;
  AppRef app;
};

static void prv_handle_mouse(BaseRef base, Point point, bool is_down);

// Shows the panel's pixels, sharp, and passes mouse presses on to the base.
@interface PanelView : NSView
@property(nonatomic, assign) BaseRef base;
@end

@implementation PanelView

- (BOOL)isFlipped {
  return YES; // y down, like the panel
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event {
  return YES; // the drop-down takes clicks without the app being active
}

- (Point)pointForEvent:(NSEvent *)event {
  NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
  return Point{
      .x = (int16_t)floor(point.x * DISPLAY_WIDTH / self.bounds.size.width),
      .y = (int16_t)floor(point.y * DISPLAY_HEIGHT / self.bounds.size.height),
  };
}

- (void)mouseDown:(NSEvent *)event {
  prv_handle_mouse(self.base, [self pointForEvent:event], true);
}

- (void)mouseUp:(NSEvent *)event {
  prv_handle_mouse(self.base, [self pointForEvent:event], false);
}

@end

// Opens and closes the drop-down from the status item, and opens the menu on a right click.
@interface BaseController : NSObject <NSWindowDelegate>
@property(nonatomic, assign) NSPanel *dropdown;
@property(nonatomic, assign) NSStatusItem *statusItem;
@property(nonatomic, assign) NSMenu *statusMenu;
- (void)hideDropdown;
@end

@implementation BaseController {
  NSTimeInterval _hidden_at; // NSDate.timeIntervalSinceReferenceDate
  id _click_monitor;         // while the drop-down is open
}

// Clicks that go to other apps and the menu bar, which don't take the key window away from the drop-down. Clicks in
// this app, like on the icon, aren't seen here.
- (void)startClickMonitor {
  if (_click_monitor) {
    return;
  }
  NSEventMask mask = NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown | NSEventMaskOtherMouseDown;
  _click_monitor = [[NSEvent addGlobalMonitorForEventsMatchingMask:mask
                                                           handler:^(NSEvent *event) {
                                                             [self hideDropdown];
                                                           }] retain];
}

- (void)stopClickMonitor {
  if (!_click_monitor) {
    return;
  }
  [NSEvent removeMonitor:_click_monitor];
  [_click_monitor release];
  _click_monitor = nil;
}

- (void)dealloc {
  [self stopClickMonitor];
  [super dealloc];
}

// Below the icon, left edges lined up like a menu's, and inside the screen.
- (void)showDropdown {
  NSWindow *bar = self.statusItem.button.window;
  NSRect item = bar.frame;
  NSRect screen = bar.screen.frame;
  NSSize size = self.dropdown.frame.size;
  CGFloat x = MIN(item.origin.x, NSMaxX(screen) - size.width - SCREEN_MARGIN_X);
  x = MAX(x, screen.origin.x + SCREEN_MARGIN_X);
  [self.dropdown setFrameTopLeftPoint:NSMakePoint(x, item.origin.y - DROPDOWN_GAP)];
  [self.dropdown makeKeyAndOrderFront:nil];
  [self startClickMonitor];
  // After the button's own mouse handling, which would take the highlight away again.
  NSStatusBarButton *button = self.statusItem.button;
  dispatch_async(dispatch_get_main_queue(), ^{
    button.highlighted = self.dropdown.isVisible;
  });
}

- (void)hideDropdown {
  if (!self.dropdown.isVisible) {
    return;
  }
  [self.dropdown orderOut:nil];
  [self stopClickMonitor];
  self.statusItem.button.highlighted = NO;
  _hidden_at = NSDate.timeIntervalSinceReferenceDate;
}

- (void)windowDidResignKey:(NSNotification *)notification {
  [self hideDropdown]; // a click on another window
}

- (void)statusItemClicked:(id)sender {
  NSEvent *event = NSApp.currentEvent;
  if (event.type == NSEventTypeRightMouseDown || (event.modifierFlags & NSEventModifierFlagControl)) {
    [self hideDropdown];
    // Opened by the status item, which places it like its other menus; only for this click, so that a left click still
    // opens the drop-down.
    self.statusItem.menu = self.statusMenu;
    [self.statusItem.button performClick:nil];
    self.statusItem.menu = nil;
    return;
  }
  if (self.dropdown.isVisible) {
    [self hideDropdown];
  } else if (NSDate.timeIntervalSinceReferenceDate - _hidden_at >= REOPEN_DELAY) { // not closed by this same click
    [self showDropdown];
  }
}

@end

// A borderless panel that can take Escape without making the app active.
@interface DropdownPanel : NSPanel
@end

@implementation DropdownPanel

- (BOOL)canBecomeKeyWindow {
  return YES;
}

- (void)cancelOperation:(id)sender {
  [(BaseController *)self.delegate hideDropdown];
}

@end

// Like the board's touch module: a tap when the button is released close to where it was pressed.
static void prv_handle_mouse(BaseRef base, Point point, bool is_down) {
  if (!base) {
    return;
  }
  if (is_down) {
    base->is_down = true;
    base->down_point = point;
    return;
  }
  if (!base->is_down) {
    return;
  }
  base->is_down = false;
  bool is_tap = abs(point.x - base->down_point.x) <= TAP_DISTANCE && abs(point.y - base->down_point.y) <= TAP_DISTANCE;
  bool is_inside = point.x >= 0 && point.x < DISPLAY_WIDTH && point.y >= 0 && point.y < DISPLAY_HEIGHT;
  if (is_tap && is_inside) {
    app_tap(base->app, base->down_point);
  }
}

// Expands an RGB565 colour to 8 bits a channel, repeating the high bits in the low ones, so that white stays white.
static void prv_expand_color(uint16_t color, uint8_t *r, uint8_t *g, uint8_t *b) {
  uint8_t red = color >> 11, green = (color >> 5) & 0x3F, blue = color & 0x1F;
  *r = red << 3 | red >> 2;
  *g = green << 2 | green >> 4;
  *b = blue << 3 | blue >> 2;
}

static CGColorRef prv_create_cg_color(uint16_t color) {
  uint8_t r, g, b;
  prv_expand_color(color, &r, &g, &b);
  CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGFloat components[] = {r / 255.0, g / 255.0, b / 255.0, 1};
  CGColorRef cg_color = CGColorCreate(space, components);
  CGColorSpaceRelease(space);
  return cg_color;
}

// The drop-down: the panel view, with padding around it in the panel's background colour, rounded like a menu.
static bool prv_dropdown_begin(BaseRef base) {
  NSRect frame =
      NSMakeRect(DROPDOWN_PADDING_X, DROPDOWN_PADDING_Y, DISPLAY_WIDTH * WINDOW_SCALE, DISPLAY_HEIGHT * WINDOW_SCALE);
  NSRect content_frame =
      NSMakeRect(0, 0, frame.size.width + 2 * DROPDOWN_PADDING_X, frame.size.height + 2 * DROPDOWN_PADDING_Y);
  base->dropdown =
      [[DropdownPanel alloc] initWithContentRect:content_frame
                                       styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                                         backing:NSBackingStoreBuffered
                                           defer:NO];
  base->content_view = [[NSView alloc] initWithFrame:content_frame];
  PanelView *view = [[PanelView alloc] initWithFrame:frame];
  base->view = view;
  base->controller = [[BaseController alloc] init];
  if (!base->dropdown || !base->content_view || !view || !base->controller) {
    return false;
  }
  base->dropdown.releasedWhenClosed = NO; // the base releases it
  base->dropdown.hidesOnDeactivate = NO;  // the app is never active
  base->dropdown.level = NSPopUpMenuWindowLevel;
  base->dropdown.opaque = NO;
  base->dropdown.backgroundColor = NSColor.clearColor; // outside the rounded corners
  base->dropdown.hasShadow = YES;
  base->dropdown.delegate = base->controller;
  base->controller.dropdown = base->dropdown;

  CGColorRef background = prv_create_cg_color(BACKGROUND_COLOR);
  base->content_view.wantsLayer = YES;
  base->content_view.layer.backgroundColor = background;
  base->content_view.layer.cornerRadius = DROPDOWN_CORNER_RADIUS;
  base->content_view.layer.cornerCurve = kCACornerCurveContinuous;
  base->content_view.layer.masksToBounds = YES;
  CGColorRelease(background);

  view.base = base;
  view.wantsLayer = YES;
  view.layer.magnificationFilter = kCAFilterNearest; // sharp pixels, like the panel's
  view.layer.contentsGravity = kCAGravityResize;
  [base->content_view addSubview:view];
  base->dropdown.contentView = base->content_view;
  return true;
}

// The icon as a template image: the status bar colours it for light and dark menu bars.
static NSImage *prv_create_status_image(BaseRef base) {
  IconsRef icons = context_get_icons(base->ctx);
  const uint8_t *coverage = icons_get_coverage(icons, STATUS_ICON);
  if (!coverage) {
    return nil;
  }
  int16_t width = icons_get_width(icons);
  int16_t height = icons_get_height(icons);
  NSBitmapImageRep *rep = [[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                                   pixelsWide:width
                                                                   pixelsHigh:height
                                                                bitsPerSample:8
                                                              samplesPerPixel:4
                                                                     hasAlpha:YES
                                                                     isPlanar:NO
                                                               colorSpaceName:NSDeviceRGBColorSpace
                                                                  bytesPerRow:width * 4
                                                                 bitsPerPixel:32] autorelease];
  uint8_t *pixels = rep.bitmapData;
  for (int i = 0; i < width * height; i++) {
    pixels[i * 4 + 0] = 0; // black, premultiplied: only the alpha counts in a template
    pixels[i * 4 + 1] = 0;
    pixels[i * 4 + 2] = 0;
    pixels[i * 4 + 3] = coverage[i];
  }
  NSImage *image = [[[NSImage alloc] initWithSize:NSMakeSize(STATUS_ICON_SIZE, STATUS_ICON_SIZE)] autorelease];
  [image addRepresentation:rep];
  [image setTemplate:YES]; // not image.template: that is a C++ keyword
  return image;
}

// A click on the status item opens the drop-down, a right click the menu with Quit.
static bool prv_status_item_begin(BaseRef base) {
  base->status_item = [[NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength] retain];
  NSStatusBarButton *button = base->status_item.button;
  if (!button) {
    return false;
  }
  button.image = prv_create_status_image(base);
  button.toolTip = @"Timetable";
  button.target = base->controller;
  button.action = @selector(statusItemClicked:);
  [button sendActionOn:NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown]; // on press, like a menu

  base->status_menu = [[NSMenu alloc] init];
  [base->status_menu addItemWithTitle:@"Quit Timetable" action:@selector(terminate:) keyEquivalent:@"q"];
  base->controller.statusItem = base->status_item;
  base->controller.statusMenu = base->status_menu;
  return true;
}

static DisplayRef prv_display_begin(BaseRef base) {
  size_t size = DISPLAY_WIDTH * DISPLAY_HEIGHT;
  base->pixels = (uint16_t *)calloc(size, sizeof(uint16_t));
  base->shown = (uint16_t *)calloc(size, sizeof(uint16_t));
  base->rgbx = (uint8_t *)calloc(size, 4);
  GUARD_NOT_NULL(base->pixels && base->shown && base->rgbx, "Failed to allocate the display's pixels");
  GUARD_NOT_NULL(prv_dropdown_begin(base), "Failed to create the drop-down");
  DisplayRef display = display_init(DisplayOptions{
      .width = DISPLAY_WIDTH,
      .height = DISPLAY_HEIGHT,
      .pixels = base->pixels,
  });
  display_fill(display, BACKGROUND_COLOR);
  LOG_INFO("Display ready: %d x %d", DISPLAY_WIDTH, DISPLAY_HEIGHT);
  return display;
}

// Gives the view an image of the pixels, if they've changed since the last one.
static void prv_present(BaseRef base) {
  size_t size = DISPLAY_WIDTH * DISPLAY_HEIGHT;
  if (base->view.layer.contents && memcmp(base->pixels, base->shown, size * sizeof(uint16_t)) == 0) {
    return;
  }
  memcpy(base->shown, base->pixels, size * sizeof(uint16_t));
  for (size_t i = 0; i < size; i++) {
    prv_expand_color(base->pixels[i], &base->rgbx[i * 4 + 0], &base->rgbx[i * 4 + 1], &base->rgbx[i * 4 + 2]);
  }
  CFDataRef data = CFDataCreate(NULL, base->rgbx, size * 4);
  CGDataProviderRef provider = CGDataProviderCreateWithCFData(data);
  CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGImageRef image = CGImageCreate(DISPLAY_WIDTH, DISPLAY_HEIGHT, 8, 32, DISPLAY_WIDTH * 4, space,
                                   (CGBitmapInfo)kCGImageAlphaNoneSkipLast | (CGBitmapInfo)kCGBitmapByteOrder32Big,
                                   provider, NULL, false, kCGRenderingIntentDefault);
  base->view.layer.contents = (id)image;
  CGImageRelease(image);
  CGColorSpaceRelease(space);
  CGDataProviderRelease(provider);
  CFRelease(data);
}

BaseRef base_init(void) {
  platform_init();
  LOG_INFO("Base starting");

  ALLOC_REF(BaseRef, base);

  base->display = prv_display_begin(base);
  GUARD_INIT(base->display, base_deinit, base);

  base->ctx = context_init();
  GUARD_INIT(base->ctx, base_deinit, base);

  // After the context, for the icon. Without it there's nothing to see.
  if (!prv_status_item_begin(base)) {
    LOG_ERROR("Failed to add the status bar icon");
    base_deinit(base);
    return NULL;
  }

  base->wifi = wifi_init(WifiOptions{});
  GUARD_INIT(base->wifi, base_deinit, base);

  base->clock = clock_init(ClockOptions{.wifi = base->wifi});
  GUARD_INIT(base->clock, base_deinit, base);

  base->http = http_init();
  GUARD_INIT(base->http, base_deinit, base);

  base->app = app_init(AppOptions{.base = base}); // last: it uses the rest
  GUARD_INIT(base->app, base_deinit, base);

  LOG_INFO("Base started");
  return base;
}

void base_loop(BaseRef base) {
  if (!base) {
    return;
  }
  wifi_update(base->wifi);
  clock_update(base->clock);
  http_update(base->http);
  app_update(base->app);
  app_draw(base->app);
  prv_present(base);
}

DisplayRef base_get_display(BaseRef base) {
  return base ? base->display : NULL;
}

ContextRef base_get_context(BaseRef base) {
  return base ? base->ctx : NULL;
}

WifiRef base_get_wifi(BaseRef base) {
  return base ? base->wifi : NULL;
}

ClockRef base_get_clock(BaseRef base) {
  return base ? base->clock : NULL;
}

HttpRef base_get_http(BaseRef base) {
  return base ? base->http : NULL;
}

void base_deinit(BaseRef base) {
  if (!base) {
    return;
  }
  app_deinit(base->app);
  http_deinit(base->http);
  clock_deinit(base->clock);
  wifi_deinit(base->wifi);
  context_deinit(base->ctx);
  display_deinit(base->display);
  if (base->status_item) {
    [NSStatusBar.systemStatusBar removeStatusItem:base->status_item];
    [base->status_item release];
  }
  [base->status_menu release];
  ((PanelView *)base->view).base = NULL; // in case AppKit still sends it an event
  [base->view release];
  [base->content_view release];
  base->dropdown.delegate = nil;
  [base->dropdown orderOut:nil];
  [base->dropdown release];
  [base->controller release];
  free(base->rgbx);
  free(base->shown);
  free(base->pixels);
  free(base);
}
