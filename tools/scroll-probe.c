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
    printf("%.3f HID %d %d\n",ms(),word(b),word(b+2));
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
    IOHIDManagerRef m=IOHIDManagerCreate(NULL,0);
    const void *keys[]={CFSTR("Product")}, *vals[]={CFSTR("roBa")};
    CFDictionaryRef match=CFDictionaryCreate(NULL,keys,vals,1,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    IOHIDManagerSetDeviceMatching(m,match);
    printf("open %x listen %d\n", IOHIDManagerOpen(m,0),CGPreflightListenEventAccess());
    CFSetRef devices=IOHIDManagerCopyDevices(m);
    if (!devices || CFSetGetCount(devices)!=1) return 2;
    IOHIDDeviceRef d;
    CFSetGetValues(devices,(const void **)&d);
    CFArrayRef a=IOHIDDeviceCopyMatchingElements(d,NULL,0);
    for(CFIndex i=0;a && i<CFArrayGetCount(a);i++){
        IOHIDElementRef el=(IOHIDElementRef)CFArrayGetValueAtIndex(a,i);
        if(IOHIDElementGetUsagePage(el)==1 && IOHIDElementGetUsage(el)==0x48)
            printf("multiplier id=%u logical=%ld..%ld physical=%ld..%ld\n",IOHIDElementGetReportID(el),
                IOHIDElementGetLogicalMin(el),IOHIDElementGetLogicalMax(el),
                IOHIDElementGetPhysicalMin(el),IOHIDElementGetPhysicalMax(el));
    }
    uint8_t f[16]={3}, buf[128];
    CFIndex n=sizeof(f);
    IOReturn r=IOHIDDeviceGetReport(d,kIOHIDReportTypeFeature,3,f,&n);
    printf("GET 0x%x length=%ld",r,n);
    if (!r) for(int i=0;i<n;i++) printf(" %02x",f[i]);
    puts("");
    IOHIDDeviceRegisterInputReportCallback(d,buf,sizeof(buf),raw,NULL);
    IOHIDManagerScheduleWithRunLoop(m,CFRunLoopGetCurrent(),kCFRunLoopDefaultMode);
    CFMachPortRef tap=CGEventTapCreate(kCGHIDEventTap,kCGHeadInsertEventTap,kCGEventTapOptionListenOnly,CGEventMaskBit(kCGEventScrollWheel),cg,NULL);
    if(tap) CFRunLoopAddSource(CFRunLoopGetCurrent(),CFMachPortCreateRunLoopSource(NULL,tap,0),kCFRunLoopDefaultMode);
    else puts("CG tap unavailable");
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,argc>1?atoi(argv[1]):30,false);
}
