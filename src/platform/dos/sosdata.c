/** @file sosdata.c
 *  @brief HMI SOS: the state of the digital driver, the timer events and the driver detection (the library's SOSDATA.C).
 *  @cflags -5s -od -s
 *
 *  DOS VA 0x168aa0, 0x186978-0x18769b, 0x1876bc, 0x211804, 0x2604ec-0x260631.  From _sosDIGIData_Start to _sosDIGIData_End the data is locked in
 *  memory, so everything between them has an initial value (which keeps it in one segment) and stays in the original's order.
 *  _sosDIGIData1_Start and _End stand around the data of sostimer.asm.
 *  MS-DOS target only: the SDL target implements the SOS driver in its platform layer. */
#include "sos_lib.h"

enum { TIMER_EVENTS = 16, DRIVER_PATH_BYTES = 255, DMA_PORTS = 8 };

WORD _sosDIGIData_Start = 0xffffffff;
LPSTR _lpSOSDriver[_SOS_MAX_DRIVERS] = {0};
LPSTR _lpSOSDriverCS[_SOS_MAX_DRIVERS] = {0};
LPSTR _lpSOSTimer[_SOS_MAX_DRIVERS] = {0};
LPSTR _lpSOSTimerCS[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSDriverMemHandle[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSTimerMemHandle[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSDriverLinear[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSTimerLinear[_SOS_MAX_DRIVERS] = {0};
BOOL _wSOSDriverLoaded[_SOS_MAX_DRIVERS] = {0};
BOOL _wSOSTimerLoaded[_SOS_MAX_DRIVERS] = {0};
BOOL _wSOSDriverInitialized[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSOutputRate[_SOS_MAX_DRIVERS] = {11000, 11000, 11000, 11000, 1000};
WORD _wSOSDMABuffersize[_SOS_MAX_DRIVERS] = {0};
LPSTR _lpSOSDMABuffer[_SOS_MAX_DRIVERS] = {0};
LONG _dwSOSDMABufferPhysical[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSRealSeg[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSDriverType[_SOS_MAX_DRIVERS] = {0};
VOID (far *_lpSOSFillHandler[_SOS_MAX_DRIVERS])(VOID) = {0};
_SOS_SAMPLE far *_lpSOSSampleList[_SOS_MAX_DRIVERS][_MAX_VOICES] = {0};
LPWORD _lpSOSDMAIrqCount[_SOS_MAX_DRIVERS] = {0};
LPWORD _lpSOSDMAFillCount[_SOS_MAX_DRIVERS] = {0};
WORD _wSOSDriverID[_SOS_MAX_DRIVERS + 1] = {0};
_SOS_CAPABILITIES _sSOSDriverCaps[_SOS_MAX_DRIVERS + 1] = {0};
WORD _wSOSDMAPortList[DMA_PORTS] = {1, 3, 5, 7, 0xc2, 0xc6, 0xca, 0xce};
BYTE _bSOSDMAChannel[_SOS_MAX_DRIVERS] = {0};
_SOS_INIT_DRIVER _sSOSDIGIInitDriver[_SOS_MAX_DRIVERS] = {0};
WORD _wTIMERValue = 0xffffffff;
VOID (far *_lpTIMEREvents[TIMER_EVENTS])(VOID) = {0};
WORD _wTIMEREventRate[TIMER_EVENTS] = {0};
WORD _dwTIMEREventFraction[TIMER_EVENTS] = {0};
WORD _dwTIMEREventFractionCurrent[TIMER_EVENTS] = {0};
BYTE _bSOSMIDITimerSongHandler[TIMER_EVENTS] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
BYTE _bSOSMIDISongHandle = 1;
BYTE _pSOSDriverPath[DRIVER_PATH_BYTES] = {0};
BYTE _pSOSTempDriverPath[DRIVER_PATH_BYTES] = {0};
WORD _wSOSTimerEntered = 1;
WORD _sosDIGIData_End = 0xffffffff;

/** The texts of the error codes (_SOS_ERR_*). */
PSTR _pSOSErrorStrings[] = {
    "Error Code Does Not Indicate An Error",
    "Specified Driver Is Not Loaded",
    "Specified Pointer Is NULL",
    "Detection System Is Already Initialized",
    "File Open Failure",
    "Memory Allocation Failure",
    "Invalid Driver ID",
    "Driver Not Found",
    "Detection System Failed To Find Hardware",
    "Driver Already Loaded Using Specified Handle",
    "Invalid Handle",
    "No Handles Available",
    "Hardware Already Paused",
    "Hardware Not Paused",
    "Data Is Not Valid",
    "HMI*.386 File Open Failure",
    "Incorrect Port",
    "Incorrect IRQ",
    "Incorrect DMA",
    "Incorrect DMA/IRQ",
};

BOOL _wSOSBufferAllocated[_SOS_MAX_DRIVERS] = {0};
BOOL _wSOSSystemInitialized = 0;

/* The detection of the sound card. */
BOOL _wDETInitialized;
WORD _wDETLinear;
WORD _wDETDriverIndexCur;
_DRIVERHEADER _sDETDriverHeader;
WORD _hDETFile;
DWORD _dwDETDriverIndex;
_SOS_CAPABILITIES _sDETCaps;
WORD _wDETMemHandle;
_FILEHEADER _sDETFileHeader;
LPSOSDEVICECAPS _lpDETDeviceCaps;
LPSTR _lpDETDriverBuffer;
LPSTR _lpDETDriverBufferCS;

/* The loader of the driver file. */
_DRIVERHEADER sLOADDriverHeader;
_FILEHEADER sLOADFileHeader;

_SOS_FILL_INFO _sSOSFillInfo;
VDS_STRUCT _sSOSVDSInfo;
WORD _wSOSTimerEventIndex;
