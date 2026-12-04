/* PalmPy native C bring-up test; not a Python interpreter. */
#include <PalmOS.h>

#define PALMPY_HEAP_BYTES (32UL * 1024UL)
#define ALERT_HEAP_OK 1000
#define ALERT_HEAP_FAIL 1001

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemPtr heap;
    (void)cmdPBP;
    (void)launchFlags;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;

    heap = MemPtrNew(PALMPY_HEAP_BYTES);
    if (heap != NULL) {
        /* Touch the complete allocation, then free it before showing UI. */
        MemSet(heap, PALMPY_HEAP_BYTES, 0);
        MemPtrFree(heap);
        FrmAlert(ALERT_HEAP_OK);
    } else {
        FrmAlert(ALERT_HEAP_FAIL);
    }
    return 0;
}
