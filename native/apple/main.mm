#include "liquidui.h"
#include <cmath>
#import <CoreGraphics/CoreGraphics.h>
#import <QuartzCore/QuartzCore.h>
#import <TargetConditionals.h>

#if TARGET_OS_IPHONE
#import <UIKit/UIKit.h>
#else
#import <AppKit/AppKit.h>
#endif

namespace {

void paintFrame(LiquidUI* model, CGContextRef context, CGRect bounds, CGFloat scale) {
    const auto w = static_cast<int>(ceil(bounds.size.width * scale));
    const auto h = static_cast<int>(ceil(bounds.size.height * scale));
    if (w <= 0 || h <= 0) return;
    const auto* pixels = liquidui_draw(model, w, h, float(scale), CACurrentMediaTime());
    auto colorSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto bytes = CGDataProviderCreateWithData(nullptr, pixels, size_t(w) * h * 4, nullptr);
    auto image = CGImageCreate(w, h, 8, 32, 4 * w, colorSpace,
        kCGBitmapByteOrder32Little | static_cast<CGBitmapInfo>(kCGImageAlphaNoneSkipFirst),
        bytes, nullptr, false, kCGRenderingIntentDefault);
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, 0, bounds.size.height);
    CGContextScaleCTM(context, 1, -1);
    CGContextDrawImage(context, bounds, image);
    CGContextRestoreGState(context);
    CGImageRelease(image);
    CGDataProviderRelease(bytes);
    CGColorSpaceRelease(colorSpace);
}

}

#if TARGET_OS_IPHONE

@interface LiquidView : UIView <UITextFieldDelegate>
@end

@implementation LiquidView {
    LiquidUI* _model;
    UITextField* _editor;
    CADisplayLink* _display;
    UITouch* _touch;
    BOOL _syncing;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if (!(self = [super initWithFrame:frame])) return nil;
    _model = liquidui_create();
    self.opaque = YES;
    self.multipleTouchEnabled = NO;
    _editor = [[UITextField alloc] initWithFrame:CGRectMake(0, 0, 1, 1)];
    _editor.delegate = self;
    _editor.textColor = UIColor.clearColor;
    _editor.tintColor = UIColor.clearColor;
    _editor.alpha = 0.015;
    [_editor addTarget:self action:@selector(changed:) forControlEvents:UIControlEventEditingChanged];
    [self addSubview:_editor];
    NSNotificationCenter* notifications = NSNotificationCenter.defaultCenter;
    [notifications addObserver:self selector:@selector(appearance) name:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil];
    [self appearance];
    return self;
}

- (void)dealloc {
    [_display invalidate];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    liquidui_destroy(_model);
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    [_display invalidate];
    _display = nil;
    if (self.window) {
        _display = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
        [_display addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
        [self appearance];
    }
}

- (void)appearance {
    liquidui_theme(_model, self.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark);
    liquidui_reduce_motion(_model, UIAccessibilityIsReduceMotionEnabled());
    [self setNeedsDisplay];
}

- (void)traitCollectionDidChange:(UITraitCollection*)previous {
    [super traitCollectionDidChange:previous];
    [self appearance];
}

- (void)tick { if (liquidui_needs_frame(_model)) [self setNeedsDisplay]; }

- (void)drawRect:(CGRect)dirty {
    (void)dirty;
    paintFrame(_model, UIGraphicsGetCurrentContext(), self.bounds, self.contentScaleFactor);
}

- (void)sync {
    LiquidUIField field{};
    _syncing = YES;
    if (liquidui_field(_model, &field)) {
        _editor.frame = CGRectMake(field.x, field.y, 1, field.height);
        NSString* value = [NSString stringWithUTF8String:field.text];
        if (![_editor.text isEqualToString:value]) _editor.text = value;
        _editor.returnKeyType = field.search ? UIReturnKeySearch : UIReturnKeyDone;
        if (!_editor.isFirstResponder) [_editor becomeFirstResponder];
    } else if (_editor.isFirstResponder) {
        [_editor resignFirstResponder];
    }
    _syncing = NO;
    if (const auto* copy = liquidui_take_copy(_model)) UIPasteboard.generalPasteboard.string = [NSString stringWithUTF8String:copy];
    if (const auto* url = liquidui_take_url(_model)) {
        [UIApplication.sharedApplication openURL:[NSURL URLWithString:[NSString stringWithUTF8String:url]] options:@{} completionHandler:nil];
    }
    [self setNeedsDisplay];
}

- (void)changed:(UITextField*)field {
    if (_syncing) return;
    liquidui_text(_model, field.text.UTF8String);
    [self setNeedsDisplay];
}

- (BOOL)textFieldShouldReturn:(UITextField*)field {
    (void)field;
    liquidui_key(_model, LUI_ENTER, 0);
    [self sync];
    return YES;
}

- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;
    if (_touch) return;
    _touch = touches.anyObject;
    CGPoint at = [_touch locationInView:self];
    liquidui_pointer(_model, LUI_DOWN, float(at.x), float(at.y), 1);
    [self setNeedsDisplay];
}

- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;
    if (!_touch || ![touches containsObject:_touch]) return;
    CGPoint at = [_touch locationInView:self];
    liquidui_pointer(_model, LUI_MOVE, float(at.x), float(at.y), 1);
    [self setNeedsDisplay];
}

- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;
    if (!_touch || ![touches containsObject:_touch]) return;
    CGPoint at = [_touch locationInView:self];
    liquidui_pointer(_model, LUI_UP, float(at.x), float(at.y), 1);
    _touch = nil;
    [self sync];
}

- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)touches;
    (void)event;
    liquidui_pointer(_model, LUI_CANCEL, 0, 0, 1);
    _touch = nil;
    [self sync];
}

@end

@interface LiquidSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow* window;
@end

@implementation LiquidSceneDelegate
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    (void)session;
    (void)options;
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    auto* controller = [[UIViewController alloc] init];
    controller.view.backgroundColor = UIColor.systemBackgroundColor;
    auto* view = [[LiquidView alloc] initWithFrame:CGRectZero];
    view.translatesAutoresizingMaskIntoConstraints = NO;
    [controller.view addSubview:view];
    auto* safe = controller.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [view.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [view.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [view.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [view.bottomAnchor constraintEqualToAnchor:controller.view.keyboardLayoutGuide.topAnchor],
    ]];
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
}
@end

@interface LiquidAppDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation LiquidAppDelegate
@end

int main(int argc, char** argv) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(LiquidAppDelegate.class)); }
}

#else

@interface LiquidView : NSView <NSTextFieldDelegate>
@end

@implementation LiquidView {
    LiquidUI* _model;
    NSTextField* _editor;
    NSTimer* _timer;
    BOOL _syncing;
}

- (instancetype)initWithFrame:(NSRect)frame {
    if (!(self = [super initWithFrame:frame])) return nil;
    _model = liquidui_create();
    _editor = [[NSTextField alloc] initWithFrame:NSMakeRect(-2, -2, 1, 1)];
    _editor.bordered = NO;
    _editor.drawsBackground = NO;
    _editor.textColor = NSColor.clearColor;
    _editor.delegate = self;
    [self addSubview:_editor];
    return self;
}

- (void)dealloc {
    [_timer invalidate];
    liquidui_destroy(_model);
}

- (BOOL)isFlipped { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }

- (void)viewDidMoveToWindow {
    [super viewDidMoveToWindow];
    [_timer invalidate];
    if (!self.window) return;
    __weak LiquidView* weakSelf = self;
    _timer = [NSTimer timerWithTimeInterval:1.0 / 60 repeats:YES block:^(NSTimer* timer) {
        (void)timer;
        [weakSelf tick];
    }];
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
    [self appearance];
}

- (void)viewDidChangeEffectiveAppearance {
    [super viewDidChangeEffectiveAppearance];
    [self appearance];
}

- (void)appearance {
    NSString* appearance = [self.effectiveAppearance bestMatchFromAppearancesWithNames:@[NSAppearanceNameAqua, NSAppearanceNameDarkAqua]];
    if (!_model) return;
    liquidui_theme(_model, [appearance isEqualToString:NSAppearanceNameDarkAqua]);
    liquidui_reduce_motion(_model, NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion);
    self.needsDisplay = YES;
}

- (void)tick { if (liquidui_needs_frame(_model)) self.needsDisplay = YES; }

- (void)drawRect:(NSRect)dirty {
    (void)dirty;
    paintFrame(_model, NSGraphicsContext.currentContext.CGContext, self.bounds, self.window.backingScaleFactor);
}

- (void)sync {
    LiquidUIField field{};
    _syncing = YES;
    if (liquidui_field(_model, &field)) {
        NSString* value = [NSString stringWithUTF8String:field.text];
        if (![_editor.stringValue isEqualToString:value]) _editor.stringValue = value;
        if (![_editor currentEditor]) [self.window makeFirstResponder:_editor];
    } else if ([_editor currentEditor]) {
        [self.window makeFirstResponder:self];
    }
    _syncing = NO;
    if (const auto* copy = liquidui_take_copy(_model)) {
        [NSPasteboard.generalPasteboard clearContents];
        [NSPasteboard.generalPasteboard setString:[NSString stringWithUTF8String:copy] forType:NSPasteboardTypeString];
    }
    if (const auto* url = liquidui_take_url(_model)) {
        [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:[NSString stringWithUTF8String:url]]];
    }
    self.needsDisplay = YES;
}

- (void)controlTextDidChange:(NSNotification*)notification {
    (void)notification;
    if (_syncing) return;
    liquidui_text(_model, _editor.stringValue.UTF8String);
    self.needsDisplay = YES;
}

- (BOOL)control:(NSControl*)control textView:(NSTextView*)view doCommandBySelector:(SEL)selector {
    (void)control;
    (void)view;
    if (selector == @selector(cancelOperation:) || selector == @selector(insertNewline:) || selector == @selector(insertTab:)) {
        liquidui_key(_model, selector == @selector(cancelOperation:) ? LUI_ESCAPE :
                            selector == @selector(insertNewline:) ? LUI_ENTER : LUI_TAB, 0);
        [self sync];
        return YES;
    }
    return NO;
}

- (void)pointer:(NSEvent*)event phase:(LiquidUIPointer)phase {
    CGPoint at = [self convertPoint:event.locationInWindow fromView:nil];
    liquidui_pointer(_model, phase, float(at.x), float(at.y), 0);
    [self sync];
}
- (void)mouseDown:(NSEvent*)event { [self pointer:event phase:LUI_DOWN]; }
- (void)mouseDragged:(NSEvent*)event { [self pointer:event phase:LUI_MOVE]; }
- (void)mouseUp:(NSEvent*)event { [self pointer:event phase:LUI_UP]; }
- (void)rightMouseUp:(NSEvent*)event { [self pointer:event phase:LUI_CONTEXT]; }

- (void)scrollWheel:(NSEvent*)event {
    CGPoint at = [self convertPoint:event.locationInWindow fromView:nil];
    liquidui_scroll(_model, at.x, at.y, -event.scrollingDeltaY * (event.hasPreciseScrollingDeltas ? 1.f : 14.f));
    self.needsDisplay = YES;
}

- (void)keyDown:(NSEvent*)event {
    const unsigned modifiers = ((event.modifierFlags & NSEventModifierFlagShift) ? LUI_SHIFT : 0) |
        ((event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) ? LUI_COMMAND : 0);
    LiquidUIKey key;
    switch (event.keyCode) {
        case 48: key = LUI_TAB; break;
        case 53: key = LUI_ESCAPE; break;
        case 36: case 76: key = LUI_ENTER; break;
        case 49: key = LUI_SPACE; break;
        case 44: key = LUI_SLASH; break;
        case 123: key = LUI_LEFT; break;
        case 124: key = LUI_RIGHT; break;
        case 125: key = LUI_DOWN_ARROW; break;
        case 126: key = LUI_UP_ARROW; break;
        case 115: key = LUI_HOME; break;
        case 119: key = LUI_END; break;
        default: [super keyDown:event]; return;
    }
    if (liquidui_key(_model, key, modifiers)) [self sync];
    else [super keyDown:event];
}

@end

@interface LiquidAppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic, strong) NSWindow* window;
@end

@implementation LiquidAppDelegate
- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    (void)notification;
    const NSRect frame = NSMakeRect(0, 0, 1200, 840);
    self.window = [[NSWindow alloc] initWithContentRect:frame
        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
        backing:NSBackingStoreBuffered defer:NO];
    self.window.title = @"LiquidUI";
    self.window.contentMinSize = NSMakeSize(360, 420);
    auto* view = [[LiquidView alloc] initWithFrame:frame];
    self.window.contentView = view;
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    [self.window makeFirstResponder:view];
    [NSApplication.sharedApplication activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)application {
    (void)application;
    return YES;
}
@end

int main() {
    @autoreleasepool {
        NSApplication* app = NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        [[clang::objc_precise_lifetime]] LiquidAppDelegate* delegate = [[LiquidAppDelegate alloc] init];
        app.delegate = delegate;
        [app run];
    }
    return 0;
}

#endif
