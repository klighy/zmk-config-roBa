// clang tools/scroll-probe.c -framework IOKit -framework CoreFoundation -framework ApplicationServices -o /tmp/roba
#include <IOKit/hid/IOHIDManager.h>
#include <ApplicationServices/ApplicationServices.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double ms(void) {
    mach_timebase_info_data_t t;
    mach_timebase_info(&t);
    return mach_absolute_time() * (double)t.numer / t.denom / 1e6;
}
static int word(uint8_t *p) { return (int16_t)(p[0] | p[1]<<8); }
static void raw(void *c, IOReturn r, void *s, IOHIDReportType t, uint32_t id,
                uint8_t *b, CFIndex n) {
    if (r || id != 3 || (n != 9 && n != 10)) return;
    b += n - 4;
    printf("%.3f HID %d %d motion=%d\n",ms(),word(b),word(b+2),word(b-4)!=0 || word(b-2)!=0);
}
static CGEventRef cg(CGEventTapProxy p, CGEventType type, CGEventRef e, void *c) {
    if (type != kCGEventScrollWheel) return e;
#define FIELD(f) (int)CGEventGetIntegerValueField(e,kCGScrollWheelEvent##f)
    printf("%.3f CG %d %d %.5f %.5f %d %d %d %llu\n",ms(),
           FIELD(DeltaAxis1), FIELD(DeltaAxis2),
           CGEventGetDoubleValueField(e,kCGScrollWheelEventFixedPtDeltaAxis1),
           CGEventGetDoubleValueField(e,kCGScrollWheelEventFixedPtDeltaAxis2),
           FIELD(PointDeltaAxis1),FIELD(PointDeltaAxis2),FIELD(IsContinuous),
           (unsigned long long)CGEventGetTimestamp(e));
    return e;
}
int main(int argc,char **argv) {
    setbuf(stdout,NULL);
    if (!CGPreflightListenEventAccess() && !CGRequestListenEventAccess()) {
        puts("Enable Input Monitoring for Terminal, quit Terminal and relaunch.");
        return 1;
    }
    io_iterator_t it;
    io_service_t service;
    IOHIDDeviceRef d=NULL;
    if (IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("IOHIDDevice"),&it)) return 2;
    while ((service=IOIteratorNext(it))) {
        CFTypeRef name=IORegistryEntryCreateCFProperty(service,CFSTR("Product"),NULL,0);
        CFTypeRef transport=IORegistryEntryCreateCFProperty(service,CFSTR("Transport"),NULL,0);
        if (name && transport && CFEqual(name,CFSTR("roBa")) &&
            CFEqual(transport,argc > 2 && !strcmp(argv[2],"usb") ? CFSTR("USB") : CFSTR("Bluetooth Low Energy")))
            d=IOHIDDeviceCreate(NULL,service);
        if(name) CFRelease(name);
        if(transport) CFRelease(transport);
        IOObjectRelease(service);
        if(d) break;
    }
    IOObjectRelease(it);
    uint8_t f[16]={3}, buf[128];
    if(d) {
        printf("device open %x\n", IOHIDDeviceOpen(d,0));
        CFArrayRef a=IOHIDDeviceCopyMatchingElements(d,NULL,0);
        for(CFIndex i=0;a && i<CFArrayGetCount(a);i++){
            IOHIDElementRef el=(IOHIDElementRef)CFArrayGetValueAtIndex(a,i);
            if(IOHIDElementGetType(el)==kIOHIDElementTypeFeature && IOHIDElementGetUsagePage(el)==1 && IOHIDElementGetUsage(el)==0x48)
                printf("multiplier id=%u logical=%ld..%ld physical=%ld..%ld\n",IOHIDElementGetReportID(el),
                    IOHIDElementGetLogicalMin(el),IOHIDElementGetLogicalMax(el),
                    IOHIDElementGetPhysicalMin(el),IOHIDElementGetPhysicalMax(el));
        }
        CFIndex n=sizeof(f);
        IOReturn r=IOHIDDeviceGetReport(d,kIOHIDReportTypeFeature,3,f,&n);
        printf("GET 0x%x length=%ld",r,n);
        if (!r) for(int i=0;i<n;i++) printf(" %02x",f[i]);
        puts("");
        IOHIDDeviceRegisterInputReportCallback(d,buf,sizeof(buf),raw,NULL);
        IOHIDDeviceScheduleWithRunLoop(d,CFRunLoopGetCurrent(),kCFRunLoopDefaultMode);
    } else puts("No matching device handle. CG only.");
    CFMachPortRef tap=CGEventTapCreate(kCGHIDEventTap,kCGHeadInsertEventTap,kCGEventTapOptionListenOnly,CGEventMaskBit(kCGEventScrollWheel),cg,NULL);
    if(tap) CFRunLoopAddSource(CFRunLoopGetCurrent(),CFMachPortCreateRunLoopSource(NULL,tap,0),kCFRunLoopDefaultMode);
    else puts("CG tap unavailable");
    puts("Recording scroll events (HID vertical horizontal motion, CG line V/H fixed V/H point V/H continuous timestamp)");
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,argc>1?atoi(argv[1]):30,false);
}
