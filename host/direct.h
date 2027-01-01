// Keys, mouse buttons and the movement of the mouse straight from the devices, on a thread of their own. What macOS tells
// went through its window server and the event queue first. Both tell of every key: the first to come counts, and the
// other one is left out. Only while a map is played; otherwise what the devices say is thrown away unread.
enum { DIRECT_RING = 4096, KEY_CODES = 128, FIRST_OF = KEY_CODES + 2, NOT_A_KEY = 255, PEN = 100 };
typedef struct { double at, came; uint32_t kind, code; float dx, dy; uint8_t mods; Nib nib; } Felt;

static struct {
    IOHIDManagerRef manager;
    pthread_t thread;
    CFRunLoopRef loop;
    Felt ring[DIRECT_RING];
    _Atomic uint32_t head, tail;
    atomic_bool live, poked;
    uint8_t mods;
    bool on, swapped;
    int ahead[2][FIRST_OF];
    double told[2][FIRST_OF];
    double moved, took[3][TAPS];
    uint32_t taken[3], moves;
} direct;

static const uint8_t KEY_OF_USAGE[] = {
    NOT_A_KEY, NOT_A_KEY, NOT_A_KEY, NOT_A_KEY, 0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6, // A to Z
    18, 19, 20, 21, 23, 22, 26, 28, 25, 29, 36, 53, 51, 48, 49, 27, 24, 33, 30, 42, 42, 41, 39, 50, 43, 47, 44, 57, // 1 to 0, Enter to Caps Lock
    122, 120, 99, 118, 96, 97, 98, 100, 101, 109, 103, 111, 105, 107, 113, 114, 115, 116, 117, 119, 121, 124, 123, 125, 126, // F1 to F12, arrows
    71, 75, 67, 78, 69, 76, 83, 84, 85, 86, 87, 88, 89, 91, 92, 82, 65, 10, // the keypad and the key beside the left Shift of ISO
};

// True for the first of the two ways that tells of this press or release. What only one of them told is forgotten soon.
static bool first_told(uint32_t kind, uint32_t code, bool straight, double now) {
    uint32_t k = kind == RELEASED, i = code >= MOUSE_LEFT ? KEY_CODES + code - MOUSE_LEFT : code;
    if (i >= FIRST_OF) return true;
    int *ahead = &direct.ahead[k][i], step = straight ? 1 : -1;
    if (now - direct.told[k][i] > 0.25) *ahead = 0;
    bool first = *ahead * step >= 0;
    *ahead += step;
    direct.told[k][i] = now;
    return first;
}

static void time_told(uint32_t way, double took) { if (took >= 0.0 && took < 0.1) direct.took[way][direct.taken[way]++ % TAPS] = took * 1e3; }

static void felt(Felt f, bool wakes) {
    uint32_t head = atomic_load_explicit(&direct.head, memory_order_relaxed);
    if (head - atomic_load_explicit(&direct.tail, memory_order_acquire) >= DIRECT_RING) return;
    direct.ring[head % DIRECT_RING] = f;
    atomic_store_explicit(&direct.head, head + 1, memory_order_release);
    // Movement waits for the frame that shows it: 8000 wakes a second would only cost time.
    if (wakes && !atomic_exchange(&direct.poked, true)) @autoreleasepool { poke(); }
}

static void felt_pen(uint32_t kind, const Nib *n, double at) { felt((Felt){ .at = at, .came = bc_now(), .kind = PEN, .code = kind, .nib = *n }, true); }

static void feel(void *ctx, IOReturn result, void *sender, IOHIDValueRef value) {
    (void)ctx, (void)sender;
    if (result != kIOReturnSuccess || IOHIDValueGetLength(value) > 8) return;
    IOHIDElementRef e = IOHIDValueGetElement(value);
    uint32_t page = IOHIDElementGetUsagePage(e), usage = IOHIDElementGetUsage(e);
    CFIndex v = IOHIDValueGetIntegerValue(value);
    if (page == kHIDPage_KeyboardOrKeypad && usage >= kHIDUsage_KeyboardLeftControl && usage <= kHIDUsage_KeyboardRightGUI) {
        uint8_t bit = (uint8_t)(1u << (usage - kHIDUsage_KeyboardLeftControl));
        direct.mods = v ? direct.mods | bit : direct.mods & ~bit;
        return;
    }
    if (!atomic_load(&direct.live)) return;
    Felt f = { .at = ticks_at(IOHIDValueGetTimeStamp(value)), .came = bc_now(), .mods = direct.mods, .kind = v ? PRESSED : RELEASED };
    if (page == kHIDPage_KeyboardOrKeypad && usage < sizeof KEY_OF_USAGE && KEY_OF_USAGE[usage] != NOT_A_KEY) {
        if (f.mods & 0x88) return; // Shortcuts with Cmd belong to macOS.
        f.code = KEY_OF_USAGE[usage];
        felt(f, true);
    } else if (page == kHIDPage_Button && (usage == 1 || usage == 2)) {
        f.code = (usage == 1) != direct.swapped ? MOUSE_LEFT : MOUSE_RIGHT;
        felt(f, true);
    } else if (page == kHIDPage_GenericDesktop && v && (usage == kHIDUsage_GD_X || usage == kHIDUsage_GD_Y) && IOHIDElementIsRelative(e)) {
        f.kind = MOVED;
        if (usage == kHIDUsage_GD_X) f.dx = (float)v; else f.dy = (float)v;
        felt(f, false);
    }
}

// A tablet that says it is a mouse moves the pointer to a place and not by a distance, and has its own reader.
static void meet_device(void *ctx, IOReturn result, void *sender, IOHIDDeviceRef device) {
    (void)ctx, (void)result, (void)sender;
    uint32_t vendor = number_in(device, CFSTR(kIOHIDVendorIDKey));
    for (size_t i = 0; i < sizeof SEATS / sizeof *SEATS; i++) if (SEATS[i].vendor == vendor) return;
    if (IOHIDDeviceOpen(device, kIOHIDOptionsTypeNone) != kIOReturnSuccess) return;
    IOHIDDeviceRegisterInputValueCallback(device, feel, NULL);
    IOHIDDeviceScheduleWithRunLoop(device, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
}

static void never(CFRunLoopTimerRef timer, void *ctx) { (void)timer, (void)ctx; }

static void *feel_all(void *ctx) {
    dispatch_semaphore_t ready = (__bridge dispatch_semaphore_t)ctx;
    pthread_setname_np("input");
    mach_timebase_info_data_t base;
    mach_timebase_info(&base);
    double ticks = 1e9 * base.denom / base.numer;
    thread_time_constraint_policy_data_t policy = { 0, (uint32_t)(ticks * 5e-5), (uint32_t)(ticks * 2e-4), true };
    thread_policy_set(pthread_mach_thread_np(pthread_self()), THREAD_TIME_CONSTRAINT_POLICY, (thread_policy_t)&policy, THREAD_TIME_CONSTRAINT_POLICY_COUNT);
    // A loop with nothing to wait for would end at once.
    CFRunLoopAddTimer(CFRunLoopGetCurrent(), CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 1e9, 1e9, 0, 0, never, NULL), kCFRunLoopDefaultMode);
    direct.loop = (CFRunLoopRef)CFRetain(CFRunLoopGetCurrent());
    dispatch_semaphore_signal(ready);
    for (;;) @autoreleasepool { CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1e9, true); }
    return NULL;
}

// Does something on the thread of the devices and waits until it is done.
static void on_input(void (^work)(CFRunLoopRef loop)) {
    if (!direct.thread) {
        dispatch_semaphore_t ready = dispatch_semaphore_create(0);
        if (pthread_create(&direct.thread, NULL, feel_all, (__bridge void *)ready)) {
            direct.thread = NULL;
            return;
        }
        dispatch_semaphore_wait(ready, DISPATCH_TIME_FOREVER);
    }
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    CFRunLoopPerformBlock(direct.loop, kCFRunLoopDefaultMode, ^{
        work(direct.loop);
        dispatch_semaphore_signal(done);
    });
    CFRunLoopWakeUp(direct.loop);
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
}

static void hear_devices(CFRunLoopRef loop) {
    @autoreleasepool {
        NSArray *kinds = @[ @(kHIDUsage_GD_Keyboard), @(kHIDUsage_GD_Keypad), @(kHIDUsage_GD_Mouse) ];
        NSMutableArray *wanted = [NSMutableArray new];
        for (NSNumber *kind in kinds) [wanted addObject:@{ @kIOHIDDeviceUsagePageKey : @(kHIDPage_GenericDesktop), @kIOHIDDeviceUsageKey : kind }];
        direct.manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
        IOHIDManagerSetDeviceMatchingMultiple(direct.manager, (__bridge CFArrayRef)wanted);
        IOHIDManagerRegisterDeviceMatchingCallback(direct.manager, meet_device, NULL);
        IOHIDManagerScheduleWithRunLoop(direct.manager, loop, kCFRunLoopDefaultMode);
    }
}

// Hands on what the devices told since the last time. Called before each event is taken, so also right before a frame.
static void take_felt(void) {
    atomic_store(&direct.poked, false);
    uint32_t tail = atomic_load_explicit(&direct.tail, memory_order_relaxed), head = atomic_load_explicit(&direct.head, memory_order_acquire);
    if (tail == head) return;
    double now = bc_now();
    bool moved = false;
    for (; tail != head; tail++) {
        Felt f = direct.ring[tail % DIRECT_RING];
        if (f.kind == PEN) {
            time_told(2, f.came - f.at);
            if (pen.seat) move_pen(f.code, &f.nib, f.at);
            continue;
        }
        if (!g.aiming) continue;
        if (f.kind == MOVED) {
            direct.moved = now;
            direct.moves++;
            if (!g.grabbed) continue;
            travel(f.dx, f.dy);
            g.raw_at = now;
            moved = true;
            continue;
        }
        bool button = f.code >= MOUSE_LEFT;
        time_told(true, f.came - f.at);
        if (!first_told(f.kind, f.code, true, now)) continue;
        if (button && now - pen.at < PEN_HOLDS) continue;
        NSPoint p = !button ? NSZeroPoint : g.grabbed ? g.spot : pointer_spot();
        // A press belongs to the place where the mouse was at that time, so the way there comes first.
        if (moved) push((Touch){ f.at, (float)(g.spot.x / g.zoom), (float)(g.spot.y / g.zoom), MOVED, 0 });
        moved = false;
        Touch t = { f.at, (float)(p.x / g.zoom), (float)(p.y / g.zoom), f.kind, f.code };
        if (!button) t.x = f.mods & 0x44 ? 1.0f : 0.0f, t.y = (f.mods & 0x22 ? 1 : 0) | (f.mods & 0x11 ? 2 : 0);
        push(t);
    }
    if (moved) push((Touch){ now, (float)(g.spot.x / g.zoom), (float)(g.spot.y / g.zoom), MOVED, 0 });
    atomic_store_explicit(&direct.tail, tail, memory_order_release);
}

// 0: off, 1: on, 2: macOS has to allow it first, which the player does in the system settings.
uint32_t bc_direct(uint32_t on) {
    direct.on = on != 0;
    if (!direct.on || !g.window) {
        atomic_store(&direct.live, false);
        return 0;
    }
    if (IOHIDCheckAccess(kIOHIDRequestTypeListenEvent) != kIOHIDAccessTypeGranted && !IOHIDRequestAccess(kIOHIDRequestTypeListenEvent)) return 2;
    direct.swapped = [[NSUserDefaults.standardUserDefaults objectForKey:@"com.apple.mouse.swapLeftRightButton"] boolValue];
    if (!direct.manager) on_input(^(CFRunLoopRef loop) { hear_devices(loop); });
    if (!direct.manager) return 0;
    atomic_store(&direct.live, g.aiming);
    return 1;
}

static void tell_direct(void) {
    for (int straight = 2; straight >= 0; straight--) {
        uint32_t n = MIN(direct.taken[straight], (uint32_t)TAPS);
        qsort(direct.took[straight], n, sizeof(double), rising);
        fprintf(stderr, "%s ms: p50 %.3f p99 %.3f of %u; ", straight == 2 ? "pen to reader" : straight ? "key to reader" : "key through macOS", n ? direct.took[straight][n / 2] : 0.0, n ? direct.took[straight][(uint32_t)((n - 1) * 0.99)] : 0.0, direct.taken[straight]);
    }
    fprintf(stderr, "mouse reports %u\n", direct.moves);
}
