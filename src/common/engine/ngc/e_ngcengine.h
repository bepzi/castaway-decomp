#ifndef COMMON_ENGINE_NGC_E_NGCENGINE_H
#define COMMON_ENGINE_NGC_E_NGCENGINE_H

#include "common/engine/core/e_engine.h"
#include "common/engine/core/e_language.h"
#include "common/base/core/e_version.h"
#include <revolution/OS/OSFont.h>
#include <revolution/OS/OSAlarm.h>
#include <revolution/OS/OSContext.h>
#include <revolution/DVD/dvdfatal.h>

struct DVDFileInfo;
class EAudio;
class EEngine;
class ENgcEngine;
struct OSContext;

class EEngine;
extern EEngine* _pEngine;

class ENgcEngine : public EEngine
{
public:
    static const int kNumErrorHandlers = 17;

public:
    ENgcEngine()
    {
        _pEngine = this;
        DVDSetAutoFatalMessaging(1);
        statusCallback = NULL;
    }
    virtual ~ENgcEngine();
    virtual bool Init();
    virtual void EnterMovieMode();
    virtual void ExitMovieMode();
    virtual void PreFrameUpdate();
    virtual unsigned int GetClockCycles() { return OSGetTick(); }
    static bool InitConsole();
    static bool InitMemoryManager();
    static void InitializeProfiler();
    static bool IsResetting();
    static int NgcDvdGetDriveStatus();

    unsigned short* (*statusCallback)(int);

    static void* s_pArenaHi;
    static void* s_pArenaLo;
    static void* s_pArena2Hi;
    static void* s_pArena2Lo;
    static void (*sDefaultErrorHandler[kNumErrorHandlers])(unsigned short, OSContext*);
};

#ifdef E_LOCALIZATION
void NGCSetLanguage(int language);
#endif
int NGCGetLanguage();
unsigned short* ENgcGetDVDErrorString(int dvdError);
void ForceReadCallback(long, DVDFileInfo*);
void EventPostRetraceCallback(unsigned long);
void EventPreRetraceCallback(unsigned long);
void PowerButtonCallback();
void ResetCallback();
bool DvdCheck();
void EventAlarmHandler(OSAlarm*, OSContext*);
void* EventIdleThread(void*);
void* EventThread(void*);
extern ENgcEngine _ngcEngine;
extern void (*sEventOldPostRetrace)(unsigned long);
extern void (*sEventOldPreRetrace)(unsigned long);
extern int s_nPreviousErrorState;
extern unsigned int gNumDiskErrors;
extern OSFontHeader* s_OSFontData;
extern void* s_OSFontTempArea;
extern unsigned char* s_OSFontXfb;
extern unsigned int s_OSFontXfbWidth;
extern unsigned int s_OSFontXfbSize;

enum ResetType
{
    RESET_NONE = 0,
    RESET_POWER_OFF = 1,
    RESET_RESTART_GAME = 2,
    RESET_RETURN_TO_MENU = 3
};
void RequestReset(ResetType requestedReset);

#endif
