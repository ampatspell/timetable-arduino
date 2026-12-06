// AppKit first, with MacTypes.h's Point renamed: the portable code has a Point of its own, and doesn't use that one.
#define Point MacTypesPoint
#import <AppKit/AppKit.h>
#undef Point

#include "../src/base/base.h"

// The app on macOS, like timetable.ino on the board: creates the base when the app has launched and runs its loop on a
// timer until the app quits. It lives in the status bar (base.mm), without a Dock icon. Objective-C++ without ARC.

#define LOOP_INTERVAL (1.0 / 60) // s, from one base_loop to the next

@interface AppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation AppDelegate {
  BaseRef _base;
  NSTimer *_timer;
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
  _base = base_init();
  if (!_base) {
    [NSApp terminate:nil];
    return;
  }
  _timer = [[NSTimer timerWithTimeInterval:LOOP_INTERVAL target:self selector:@selector(loop:) userInfo:nil
                                   repeats:YES] retain];
  // Common modes: also while a menu is open.
  [NSRunLoop.currentRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
}

- (void)loop:(NSTimer *)timer {
  base_loop(_base);
}

- (void)applicationWillTerminate:(NSNotification *)notification {
  [_timer invalidate];
  [_timer release];
  _timer = nil;
  base_deinit(_base);
  _base = NULL;
}

@end

int main(void) {
  @autoreleasepool {
    NSApplication *app = NSApplication.sharedApplication;
    app.activationPolicy = NSApplicationActivationPolicyAccessory; // no Dock icon, also from the terminal
    AppDelegate *delegate = [[AppDelegate alloc] init];
    app.delegate = delegate;
    [app run];
    [delegate release];
  }
  return 0;
}
