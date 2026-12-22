#import <Cocoa/Cocoa.h>
#include "memory.h"
#include "metric.h"
#include <math.h>
#include <string.h>

@interface HistoryView : NSView
@property(nonatomic, copy) NSArray<NSNumber *> *values;
@property(nonatomic, strong) NSColor *accent;
@end

@implementation HistoryView
- (void)drawRect:(NSRect)rect {
    (void)rect;
    NSRect bounds = self.bounds;
    [[NSColor colorWithWhite:0.5 alpha:0.09] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:bounds xRadius:12 yRadius:12] fill];
    CGFloat width = NSWidth(bounds)-18, height = NSHeight(bounds)-20;
    double low = 100, high = 0;
    for (NSNumber *n in self.values) {
        low = fmin(low,n.doubleValue);
        high = fmax(high,n.doubleValue);
    }
    low = fmax(0, floor(low-2));
    high = fmin(100, ceil(high+2));
    [[NSColor separatorColor] setStroke];
    for (int i=0;i<=4;i++) {
        CGFloat y = 10 + height*i/4;
        [NSBezierPath strokeLineFromPoint:NSMakePoint(9,y) toPoint:NSMakePoint(width+9,y)];
    }
    if (!self.values.count) return;
    NSBezierPath *line = [NSBezierPath bezierPath];
    line.lineWidth = 2.5;
    NSPoint point = NSZeroPoint;
    for (NSUInteger i=0; i<self.values.count; i++) {
        point = NSMakePoint(9+width*(1-(self.values.count-i-1)/59.0),
            10+height*(self.values[i].doubleValue-low)/(high-low));
        if (i==0) [line moveToPoint:point];
        else [line lineToPoint:point];
    }
    [self.accent setStroke];
    [line stroke];
    [self.accent setFill];
    [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(point.x-4,point.y-4,8,8)] fill];
}
@end

@interface Monitor : NSObject <NSApplicationDelegate>
@property(nonatomic, strong) NSStatusItem *item;
@property(nonatomic, strong) NSPopover *panel;
@property(nonatomic, strong) NSMutableArray<NSNumber *> *history;
@property(nonatomic, strong) NSTextField *reading, *detail, *stats, *alert, *source, *time;
@property(nonatomic, strong) NSButton *pause, *language, *quit;
@property(nonatomic, strong) NSSlider *slider;
@property(nonatomic, strong) HistoryView *graph;
@property(nonatomic, strong) NSDateFormatter *clock;
@property(nonatomic, copy) NSString *timestamp;
@property(nonatomic, strong) NSTimer *timer;
@property(nonatomic) Memory sample;
@property(nonatomic) BOOL hebrew, paused, valid;
@end

@implementation Monitor
- (NSTextField *)label:(CGFloat)y size:(CGFloat)size {
    NSTextField *field = [NSTextField labelWithString:@""];
    field.font = [NSFont systemFontOfSize:size weight:size>18?NSFontWeightBold:NSFontWeightMedium];
    field.alignment = NSTextAlignmentCenter;
    field.frame = NSMakeRect(12,y,416,size+11);
    [self.panel.contentViewController.view addSubview:field];
    return field;
}
- (NSButton *)control:(CGFloat)x action:(SEL)action {
    NSButton *b = [NSButton buttonWithTitle:@"" target:self action:action];
    b.frame = NSMakeRect(x,12,126,34);
    [self.panel.contentViewController.view addSubview:b];
    return b;
}
- (void)refresh {
    BOOL he = self.hebrew;
    double pct = self.history.lastObject.doubleValue;
    Metric ram = {"RAM",pct,self.slider.doubleValue};
    BOOL warning = self.valid && getStatus(&ram)==STATUS_WARNING;
    NSColor *color = warning ? NSColor.systemOrangeColor : NSColor.systemTealColor;
    self.item.button.title = self.valid ? [NSString stringWithFormat:@"%@ %.0f%%",
        self.paused?@"Ⅱ":warning?@"⚠":@"RAM",pct] : @"RAM —";
    self.item.button.toolTip = @"PulseWatch";
    self.reading.stringValue = self.valid ? [NSString stringWithFormat:@"RAM   %.1f%%",pct] : @"RAM —";
    self.reading.textColor = color;
    self.language.title = he?@"English":@"עברית";
    self.quit.title = he?@"יציאה":@"Quit";
    self.pause.title = self.paused?(he?@"המשך":@"Resume"):(he?@"השהיה":@"Pause");
    self.time.stringValue = self.valid ? [NSString stringWithFormat:@"PulseWatch   ·   %@   ·   %@",
        self.paused?(he?@"מושהה":@"Paused"):(he?@"פעיל":@"Live"),self.timestamp] : @"PulseWatch";
    Memory m = self.sample;
    const double gib = 1073741824.0;
    self.detail.stringValue = self.valid ? [NSString stringWithFormat:
        he?@"בשימוש %.2f   ·   זמין בקירוב %.2f   ·   סה״כ %.2f GiB":@"Used %.2f   ·   Est. available %.2f   ·   Total %.2f GiB",
        (m.total-m.available)/gib,m.available/gib,m.total/gib] : (he?@"אין נתונים":@"Reading unavailable");
    self.source.stringValue = self.valid ? [NSString stringWithFormat:
        @"macOS  ·  Mach VM + sysctl  ·  %@ %lluh %02llum",he?@"זמן פעילות":@"Uptime",
        (unsigned long long)m.uptime/3600,(unsigned long long)m.uptime/60%60] : @"macOS";
    self.graph.values = self.history;
    self.graph.accent = color;
    [self.graph setNeedsDisplay:YES];
    double lo=100, hi=0, sum=0;
    for (NSNumber *n in self.history) {
        lo=fmin(lo,n.doubleValue); hi=fmax(hi,n.doubleValue); sum+=n.doubleValue;
    }
    self.stats.stringValue = self.history.count ? [NSString stringWithFormat:
        he?@"מינימום %.1f%%   ·   ממוצע %.1f%%   ·   מקסימום %.1f%%":@"Min %.1f%%   ·   Avg %.1f%%   ·   Max %.1f%%",
        lo,sum/self.history.count,hi] : @"—";
    self.alert.stringValue = [NSString stringWithFormat:@"%@   %d%%",
        warning?(he?@"סף ההתראה נחצה":@"Threshold reached"):(he?@"סף התראה":@"Alert threshold"),self.slider.intValue];
    self.alert.textColor = warning?color:NSColor.labelColor;
}
- (void)tick:(id)sender {
    (void)sender;
    if (self.paused) return;
    Memory m;
    double value;
    self.valid = collect(&m) && percentage(&m,&value);
    if (self.valid) {
        self.sample = m;
        self.timestamp = [self.clock stringFromDate:[NSDate date]];
        if (self.history.count==60) [self.history removeObjectAtIndex:0];
        [self.history addObject:@(value)];
    }
    [self refresh];
}
- (void)toggle:(id)sender {
    (void)sender;
    if (self.panel.shown) [self.panel performClose:nil];
    else [self.panel showRelativeToRect:self.item.button.bounds ofView:self.item.button preferredEdge:NSRectEdgeMinY];
}
- (void)change:(id)sender {
    if (sender==self.quit) { [NSApp terminate:nil]; return; }
    if (sender==self.language) self.hebrew=!self.hebrew;
    if (sender==self.pause) {
        self.paused=!self.paused;
        if (!self.paused) { [self tick:nil]; return; }
    }
    self.slider.integerValue = lround(self.slider.doubleValue);
    [self refresh];
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    (void)note;
    self.hebrew = [NSLocale.preferredLanguages.firstObject hasPrefix:@"he"];
    self.clock = [NSDateFormatter new];
    self.clock.dateFormat = @"HH:mm:ss";
    self.history = [NSMutableArray array];
    self.item = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    self.item.button.target = self;
    self.item.button.action = @selector(toggle:);
    self.panel = [NSPopover new];
    self.panel.behavior = NSPopoverBehaviorTransient;
    NSViewController *controller = [NSViewController new];
    controller.view = [[NSView alloc] initWithFrame:NSMakeRect(0,0,440,456)];
    self.panel.contentViewController = controller;
    self.panel.contentSize = controller.view.frame.size;
    self.time = [self label:413 size:15];
    self.reading = [self label:360 size:34];
    self.detail = [self label:331 size:13];
    self.graph = [[HistoryView alloc] initWithFrame:NSMakeRect(22,201,396,117)];
    [controller.view addSubview:self.graph];
    self.stats = [self label:166 size:13];
    self.alert = [self label:124 size:15];
    self.slider = [NSSlider sliderWithValue:80 minValue:0 maxValue:100 target:self action:@selector(change:)];
    self.slider.frame = NSMakeRect(24,90,392,26);
    self.slider.continuous = YES;
    [controller.view addSubview:self.slider];
    self.source = [self label:56 size:12];
    self.source.textColor = NSColor.secondaryLabelColor;
    self.pause = [self control:20 action:@selector(change:)];
    self.language = [self control:157 action:@selector(change:)];
    self.quit = [self control:294 action:@selector(change:)];
    [self tick:nil];
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--self-test"]) {
        BOOL ok = self.valid && self.item.button && self.history.count==1;
        [self change:self.pause];
        [self tick:nil];
        ok = ok && self.history.count==1 && self.paused;
        self.slider.integerValue=0;
        [self change:self.pause];
        ok = ok && self.history.count==2 && [self.item.button.title containsString:@"⚠"];
        self.slider.integerValue=80;
        [self change:self.language];
        exit(ok && self.slider.intValue==80 ? 0 : 1);
    }
    self.timer = [NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [self toggle:nil];
}
- (void)applicationWillTerminate:(NSNotification *)note {
    (void)note;
    [self.timer invalidate];
    [NSStatusBar.systemStatusBar removeStatusItem:self.item];
}
@end

int main(void) {
    @autoreleasepool {
        NSApplication *app = NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
        __attribute__((objc_precise_lifetime)) Monitor *monitor = [Monitor new];
        app.delegate=monitor;
        [app run];
    }
    return 0;
}
