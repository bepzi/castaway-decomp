#include <revolution/MIX.h>
#include <EABase/eabase.h>
#include "common/base/core/e_version.h"
#include <revolution/wpad.h>
#include "common/engine/ngc/e_ngcengine.h"
#include <revolution/OS/OSAlarm.h>
#include <revolution/OS/OSFont.h>
#include <revolution/OS/OSThread.h>
#include <revolution/OS/OSContext.h>
#include <revolution/DVD.h>
#include "common/base/ngc/dvd_fileinfo.h"
#include <revolution/OS.h>
#include <revolution/OS/OSFastCast.h>
#include "common/base/e_standard_heap.h"
#include <revolution/VI.h>
#include <string.h>
#include "common/base/ngc/e_ngcfilesystem.h"
#include "common/base/ngc/e_ngcsleep.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include <revolution/SC/scapi.h>
#include "common/base/e_standard_macros.h"
#include "target/game/Wii/homebuttonmenu.h"
#include "common/engine/ngc/xfont.h"
#include "common/base/e_standard_trace.h"

static const int kEventThreadStackSize = 4096;
static const int kEventAlarmPeriodMs = 10;
static const int kNumDvdErrors = 4;
static const int kMaxDvdErrorLength = 140;

enum EDvdErrorText
{
    kDvdErrorCannotRead = 0,
    kDvdErrorCoverOpen = 1,
    kDvdErrorNoDisk = 2,
    kDvdErrorWrongDisk = 3
};

ENgcEngine _ngcEngine;
void (*ENgcEngine::sDefaultErrorHandler[kNumErrorHandlers])(unsigned short, OSContext*);
static OSAlarm sEventAlarm;
static OSThread sEventThread;
static char sEventThreadStack[kEventThreadStackSize] __attribute__((aligned(32)));
static OSThread sEventIdleThread;
static char sEventIdleThreadStack[kEventThreadStackSize] __attribute__((aligned(32)));
static DVDFileInfo s_forceRead;
static EA_ALIGNED(unsigned char, s_dummyReadLocation[32], 32);
static int sEventIdleThreadPriority = 1;
#ifdef E_LOCALIZATION
static int SelectedLanguage = -1;
#endif
static unsigned char s_doneRead = 1;
EEngine* _pEngine;
void* ENgcEngine::s_pArenaHi;
void* ENgcEngine::s_pArenaLo;
void* ENgcEngine::s_pArena2Hi;
void* ENgcEngine::s_pArena2Lo;
static int sEventAlarmTicks = OS_MSEC_TO_TICKS(kEventAlarmPeriodMs);
void (*sEventOldPostRetrace)(unsigned long);
void (*sEventOldPreRetrace)(unsigned long);
static int sEventThreadPriority;
bool s_bShuttingDown;
int s_nPreviousErrorState;
static bool s_DiskError;
unsigned int gNumDiskErrors;
static volatile ResetType s_RequestedReset;
static void XOSFontStartup();
static void XOSFontShutdown();
static void XOSFontSetXFB(void* xfb, int width, int size);
static void XOSFontClearScreen();
static void XOSFontGetStringLineSize(unsigned short* string, int& xMax, int& stringLengthMax);
static int XOSFontDrawString(int lx, int ly, unsigned short* string);
OSFontHeader* s_OSFontData;
void* s_OSFontTempArea;
unsigned char* s_OSFontXfb;
unsigned int s_OSFontXfbWidth;
unsigned int s_OSFontXfbSize;
static const wchar_t kNgcDvdErrorEnglish[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"The Game Disc could not be read.  Please read the Wii Operations Manual for more information.",
    L"The Disc Cover is open.  If you want to continue the game, please close the Disc Cover.",
    L"Please insert The Sims\x99 2 Castaway Game Disc.",
    L"Please insert The Sims\x99 2 Castaway Game Disc.",
};
#ifdef E_LOCALIZATION
static const wchar_t kNgcDvdErrorFrench[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"Impossible de lire le disque. Veuillez vous r\xFFE9"
    L"f\xFFE9rer au mode d'emploi Wii pour plus de d\xFFE9tails.",
    L"Le couvercle est ouvert. Pour continuer \xFFE0 jouer, veuillez fermer le couvercle.",
    L"Veuillez ins\xFFE9rer le disque \nLes Sims\x99 2 Naufrag\xFFE9s.",
    L"Veuillez ins\xFFE9rer le disque \nLes Sims\x99 2 Naufrag\xFFE9s.",
};
static const wchar_t kNgcDvdErrorGerman[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"Diese Disc kann nicht gelesen werden. Bitte lies die Wii-Bedienungsanleitung, um weitere Informationen zu erhalten.",
    L"Der Disc-Deckel ist ge\xFFF6"
    L"ffnet. Bitte den Disc-Deckel schlie\xFFDF"
    L"en, um mit dem Spiel fortzufahren.",
    L"Bitte schiebe die Die Sims\x99 2 Gestrandet-Disc ein.",
    L"Bitte schiebe die Die Sims\x99 2 Gestrandet-Disc ein.",
};
static const wchar_t kNgcDvdErrorItalian[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"Impossibile leggere il disco.\x2020Per maggiori informazioni, consulta il manuale di istruzioni della console Wii.",
    L"Il coperchio del disco \xFFE8 aperto. Se vuoi proseguire nel gioco, chiudi il coperchio del disco.",
    L"Inserisci il disco di The Sims\x99 2 Island.",
    L"Inserisci il disco di The Sims\x99 2 Island.",
};
static const wchar_t kNgcDvdErrorSpanish[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"No se puede leer el disco. Consulta el manual de instrucciones de la consola Wii para obtener m\xFFE1s informaci\xFFF3n.",
    L"La tapa est\xFFE1 abierta. Si quieres seguir jugando, debes cerrar la tapa.",
    L"Inserta el disco de Los Sims\x99 2 N\xFFE1ufragos.",
    L"Inserta el disco de Los Sims\x99 2 N\xFFE1ufragos.",
};
static const wchar_t kNgcDvdErrorDutch[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"De disk kan niet worden gelezen. Lees de Wii-handleiding voor meer informatie.",
    L"De disc-deksel is open. Sluit de disc-deksel als je verder wilt spelen.",
    L"Voer de disk van De Sims\x99 2 op een Onbewoond Eiland in.",
    L"Voer de disk van De Sims\x99 2 op een Onbewoond Eiland in.",
};
static const wchar_t kNgcDvdErrorPortuguese[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"O Disco de Jogo n\xFFE3o pode ser lido. Favor ler o Manual de Opera\xFFE7\xFFF5"
    L"es Wii para mais informa\xFFE7\xFFF5"
    L"es.",
    L"A Tampa do Disco est\xFFE1 aberta. Se deseja continuar a jogar, por favor feche a Tampa do Disco.",
    L"Introduza o Disco de Jogo Os Sims\x99 2 N\xFFE1ufragos.",
    L"Introduza o Disco de Jogo Os Sims\x99 2 N\xFFE1ufragos.",
};
static const wchar_t kNgcDvdErrorJapanese[kNumDvdErrors][kMaxDvdErrorLength] = {
    L"\x8366\x8342\x8358\x834E\x82F0\x93C7\x82DF\x82DC\x82B9\x82F1\x82C5\x82B5\x82BD\x8142\xA00\x82AD\x82ED\x82B5\x82AD\x82CD\x8141\x967B\x91CC\x82CC\x8EE6\x88B5\x90E0\x96BE\x8F91\x82F0\xA00\x82A8\x93C7\x82DD\x82AD\x82BE\x82B3\x82A2\x8142",
    L"\x8366\x8342\x8358\x834E\x834A\x836F\x815B\x82AA\x8A4A\x82A2\x82C4\x82A2\x82DC\x82B7\x8142\xA00\x8351\x815B\x8380\x82F0\x91B1\x82AF\x82E9\x8FEA\x8D87\x82CD\x8366\x8342\x8358\x834E\x834A\x836F\x815B\x82F0\xA00\x95C2\x82DF\x82C4\x89BA\x82B3\x82A2\x8142",
    L"\x8355\x8145\x8341\x815B\x8375\x8359\x82CC\x8366\x8342\x8358\x834E\x82F0\x93FC\x82EA\x82C4\x82AD\x82BE\x82B3\x82A2\x8142",
    L"\x8355\x8145\x8341\x815B\x8375\x8359\x82CC\x8366\x8342\x8358\x834E\x82F0\x93FC\x82EA\x82C4\x82AD\x82BE\x82B3\x82A2\x8142",
};

void NGCSetLanguage(int language) { SelectedLanguage = language; }
#endif

int NGCGetLanguage()
{
#ifdef E_LOCALIZATION
    int language;
    if (SelectedLanguage != -1)
    {
        return SelectedLanguage;
    }

    int browserLanguage = SCGetLanguage();
    switch (browserLanguage)
    {
        case SC_LANG_EN:
            language = kLanguageEnglish;
            break;
        case SC_LANG_FR:
            language = kLanguageFrench;
            break;
        case SC_LANG_DE:
            language = kLanguageGerman;
            break;
        case SC_LANG_IT:
            language = kLanguageItalian;
            break;
        case SC_LANG_SP:
            language = kLanguageSpanish;
            break;
        case SC_LANG_NL:
            language = kLanguageDutch;
            break;
        default:
            language = kLanguageEnglish;
            break;
    }

    return language;
#else
    return 0;
#endif
}

#pragma auto_inline off
unsigned short* ENgcGetDVDErrorString(int dvdError)
{
#ifdef E_LOCALIZATION
    int osLanguage = NGCGetLanguage();
    switch (osLanguage)
    {
        case kLanguageDefault:
        case kLanguageEnglish:
#endif
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCannotRead];

#ifdef E_LOCALIZATION
        case kLanguageFrench:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorFrench[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorFrench[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorFrench[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorFrench[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorFrench[kDvdErrorCannotRead];

        case kLanguageGerman:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorGerman[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorGerman[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorGerman[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorGerman[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorGerman[kDvdErrorCannotRead];

        case kLanguageItalian:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorItalian[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorItalian[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorItalian[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorItalian[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorItalian[kDvdErrorCannotRead];

        case kLanguageSpanish:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorSpanish[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorSpanish[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorSpanish[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorSpanish[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorSpanish[kDvdErrorCannotRead];

        case kLanguageDutch:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorDutch[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorDutch[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorDutch[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorDutch[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorDutch[kDvdErrorCannotRead];

        case kLanguagePortuguese:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorPortuguese[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorPortuguese[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorPortuguese[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorPortuguese[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorPortuguese[kDvdErrorCannotRead];

        case kLanguageJapanese:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorJapanese[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorJapanese[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorJapanese[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorJapanese[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorJapanese[kDvdErrorCannotRead];

        default:
            switch (dvdError)
            {
                case DVD_STATE_RETRY:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCannotRead];
                case DVD_STATE_COVER_OPEN:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCoverOpen];
                case DVD_STATE_NO_DISK:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorNoDisk];
                case DVD_STATE_WRONG_DISK:
                    return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorWrongDisk];
            }
            return (unsigned short*)kNgcDvdErrorEnglish[kDvdErrorCannotRead];
    }
#endif
}
#pragma auto_inline reset

void ForceReadCallback(long, DVDFileInfo*) { s_doneRead = 1; }

ENgcEngine::~ENgcEngine() {}

bool ENgcEngine::Init()
{
    // POTENTIAL RETAIL BUG: Hi and Low are swapped
    EORDbgTrace("Engine[NGC]: OSArenaLow = %X, OSArenaHi = %X, Mem = %.1fMB\n", s_pArenaHi, s_pArenaLo,
                ((unsigned int)s_pArenaHi - (unsigned int)s_pArenaLo) / 1048576.0f);
    EORDbgTrace("Engine[Wii]: OSArena2Low = %X, OSArena2Hi = %X, Mem = %.1fMB\n", s_pArena2Hi, s_pArena2Lo,
                ((unsigned int)s_pArena2Hi - (unsigned int)s_pArena2Lo) / 1048576.0f);

    m_frameRatePredictiveSmoothing = false;
    OSInitFastCast();
    bool retval = EEngine::Init();
    return retval;
}

bool ENgcEngine::InitConsole()
{
    static bool needsInit = true;
    if (!needsInit)
    {
        return true;
    }

    needsInit = false;
    InitializeProfiler();
    DVDInit();

    OSCreateThread(&sEventThread, EventThread, &sEventThread, sEventThreadStack + sizeof(sEventThreadStack),
                   sizeof(sEventThreadStack), sEventThreadPriority, OS_THREAD_DETACHED);
    OSResumeThread(&sEventThread);
    while (!DVDOpen("data/index.ind", &s_forceRead)) {}
    return true;
}

static const unsigned int kMaxMem2Size = 64 * 1024 * 1024;
static const unsigned int kModelHeapSize = 3000 * 1024;
static const unsigned int kTextureHeapSize = 8800 * 1024;
static const unsigned int kShaderHeapSize = 160 * 1024;
static const unsigned int kAnimationHeapSize = 1600 * 1024;
static const unsigned int kAptHeapSize = 320 * 1024;
static const unsigned int kFlashesHeapSize = 800 * 1024;
static const unsigned int kAudioHeapSize = 8000 * 1024;
static const unsigned int kFixedHeapsSize = kModelHeapSize + kTextureHeapSize + kShaderHeapSize + kAnimationHeapSize +
                                            kAptHeapSize + kFlashesHeapSize + kAudioHeapSize;

bool ENgcEngine::InitMemoryManager()
{
    static bool initialized = false;
    unsigned int heapSize1;
    if (!initialized)
    {
        initialized = true;
        OSInit();
        OSInitFastCast();
        s_pArenaLo = OSGetMEM1ArenaLo();
        s_pArenaHi = OSGetMEM1ArenaHi();
        s_pArena2Lo = OSGetMEM2ArenaLo();
        s_pArena2Hi = OSGetMEM2ArenaHi();
        EORDbgTrace("   OSGetArenaLo   = 0x%08X\n", s_pArenaLo);
        EORDbgTrace("   OSGetArenaHi   = 0x%08X\n", s_pArenaHi);

        heapSize1 = (unsigned int)s_pArenaHi - (unsigned int)s_pArenaLo;
        unsigned int heapSize2 = (unsigned int)s_pArena2Hi - (unsigned int)s_pArena2Lo;
        if (heapSize2 > kMaxMem2Size)
        {
            heapSize2 = kMaxMem2Size;
        }

        EORDbgTrace("Memory available from OS MEM1 is %d KB\n", heapSize1 >> 10);
        EORDbgTrace("Memory available from OS MEM2 is %d KB\n", heapSize2 >> 10);

        unsigned int heapStart1 = (unsigned int)s_pArenaLo;
        unsigned int heapStart2 = (unsigned int)s_pArena2Lo;

        EORDbgTrace("Initializing %s:\n", "ResourceHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", heapSize2 - kFixedHeapsSize);
        ResourceHeap()->Init((void*)heapStart2, heapSize2 - kFixedHeapsSize);
        heapStart2 += heapSize2 - kFixedHeapsSize;

        EORDbgTrace("Initializing %s:\n", "ModelHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kModelHeapSize);
        ModelHeap()->Init((void*)heapStart2, kModelHeapSize);
        heapStart2 += kModelHeapSize;

        EORDbgTrace("Initializing %s:\n", "TextureHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kTextureHeapSize);
        TextureHeap()->Init((void*)heapStart2, kTextureHeapSize);
        heapStart2 += kTextureHeapSize;

        EORDbgTrace("Initializing %s:\n", "ShaderHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kShaderHeapSize);
        ShaderHeap()->Init((void*)heapStart2, kShaderHeapSize);
        heapStart2 += kShaderHeapSize;

        EORDbgTrace("Initializing %s:\n", "AnimationHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kAnimationHeapSize);
        AnimationHeap()->Init((void*)heapStart2, kAnimationHeapSize);
        heapStart2 += kAnimationHeapSize;

        EORDbgTrace("Initializing %s:\n", "AptHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kAptHeapSize);
        AptHeap()->Init((void*)heapStart2, kAptHeapSize);
        heapStart2 += kAptHeapSize;

        EORDbgTrace("Initializing %s:\n", "FlashesHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kFlashesHeapSize);
        FlashesHeap()->Init((void*)heapStart2, kFlashesHeapSize);
        heapStart2 += kFlashesHeapSize;

        EORDbgTrace("Initializing %s:\n", "AudioHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart2);
        EORDbgTrace("   size        = 0%08d\n", kAudioHeapSize);
        AudioHeap()->Init((void*)heapStart2, kAudioHeapSize);

        EORDbgTrace("Initializing %s:\n", "MainHeap");
        EORDbgTrace("   start       = 0x%08X\n", heapStart1);
        EORDbgTrace("   size        = 0%08d\n", heapSize1);
        MainHeap()->Init((void*)heapStart1, heapSize1);

        OSSetArenaLo(s_pArenaHi);
        EAHeap::InitializeHeapStatics();
        FPHeap::InitializeHeapStatics();
    }
    return true;
}

void ENgcEngine::InitializeProfiler() {}

void ENgcEngine::PreFrameUpdate() { EEngine::PreFrameUpdate(); }

void ENgcEngine::EnterMovieMode()
{
    EEngine::EnterMovieMode();
    _ngcRenderer.ForceDisableFullSceneAA(true);
    _ngcRenderer.ForceDisableFog(true);
}

void ENgcEngine::ExitMovieMode()
{
    EEngine::ExitMovieMode();
    _ngcRenderer.ForceDisableFullSceneAA(false);
    _ngcRenderer.ForceDisableFog(false);
}

void EventPostRetraceCallback(unsigned long) {}

void EventPreRetraceCallback(unsigned long) {}

void RequestReset(ResetType requestedReset) { s_RequestedReset = requestedReset; }

void PowerButtonCallback() { s_RequestedReset = RESET_POWER_OFF; }

void ResetCallback() { s_RequestedReset = RESET_RESTART_GAME; }

bool PerformReset(ResetType resetType)
{
    bool result = false;
    if (resetType == RESET_NONE)
    {
        return false;
    }

    bool irRestore = OSDisableInterrupts();
    bool engineAllowsReset = _pEngine->IsResetAllowed() && !g_backgroundSaveInProgress;
    bool canReset = engineAllowsReset && _wiiMemCard.IsNandIdle();

    if (canReset)
    {
        result = true;
        sEventOldPostRetrace = VISetPostRetraceCallback(EventPostRetraceCallback);
        sEventOldPreRetrace = VISetPreRetraceCallback(EventPreRetraceCallback);
        OSResumeThread(&sEventIdleThread);
        OSRestoreInterrupts(irRestore);

        s_bShuttingDown = true;
        _eorFileSys.ShutdownResetList();
        ESleep sleep;
        sleep.Sleep(50);

        VISetBlack(TRUE);
        VIFlush();
        VIWaitForRetrace();
        VIWaitForRetrace();

        WPADControlMotor(WPAD_CHAN0, WPAD_MOTOR_STOP);
        WPADControlMotor(WPAD_CHAN1, WPAD_MOTOR_STOP);
        WPADControlMotor(WPAD_CHAN2, WPAD_MOTOR_STOP);
        WPADControlMotor(WPAD_CHAN3, WPAD_MOTOR_STOP);

        if (gAudioEnabled && gAudioInitialised)
        {
            if (streamer)
            {
                SAFE_DELETE(streamer);
            }
            AXRegisterCallback(NULL);
            MIXQuit();
            AXQuit();
            gAudioInitialised = 0;
        }

        switch (resetType)
        {
            case RESET_RETURN_TO_MENU:
                OSReturnToMenu();
                break;
            case RESET_RESTART_GAME:
                OSRestart(0);
                break;
            case RESET_POWER_OFF:
                OSShutdownSystem();
                break;
        }
    }
    else
    {
        OSRestoreInterrupts(irRestore);
    }
    return result;
}

bool ENgcEngine::IsResetting() { return s_bShuttingDown; }

int ENgcEngine::NgcDvdGetDriveStatus() { return DVDGetDriveStatus(); }

bool DvdCheck()
{
    int status = DVDGetDriveStatus();
    switch (status)
    {
        case DVD_STATE_END:
        case DVD_STATE_WAITING:
        case DVD_STATE_PAUSING:
            break;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            s_nPreviousErrorState = status;
            if (!s_DiskError)
            {
                bool restore = OSDisableInterrupts();
                sEventOldPostRetrace = VISetPostRetraceCallback(EventPostRetraceCallback);
                sEventOldPreRetrace = VISetPreRetraceCallback(EventPreRetraceCallback);
                OSResumeThread(&sEventIdleThread);
                OSRestoreInterrupts(restore);

                WPADControlMotor(WPAD_CHAN0, WPAD_MOTOR_STOP);
                WPADControlMotor(WPAD_CHAN1, WPAD_MOTOR_STOP);
                WPADControlMotor(WPAD_CHAN2, WPAD_MOTOR_STOP);
                WPADControlMotor(WPAD_CHAN3, WPAD_MOTOR_STOP);

                _GXRenderModeObj* rmode = _ngcRenderer.GetRenderMode();
                if (!rmode)
                {
                    int dummyX;
                    int dummyY;
                    _ngcRenderer.InitVideo(dummyX, dummyY);
                    rmode = _ngcRenderer.GetRenderMode();
                }

                ESleep sleep;
                sleep.Sleep(33);

                unsigned int fbSize = (unsigned short)ROUND_UP(rmode->fbWidth, 16) * (rmode->xfbHeight * 2);
                void* xfb = _ngcRenderer.GetExternalFrameBuffer();
                if (_ngcEngine.statusCallback)
                {
                    _ngcEngine.statusCallback(status);
                }

                XOSFontStartup();
                XOSFontSetXFB(xfb, rmode->fbWidth, fbSize);
                XFONTInit(s_OSFontXfbWidth, fbSize);
                XFONTSetFrameBuffer(s_OSFontXfb);
                XOSFontClearScreen();

                int dvdError = status;
                unsigned short* str = ENgcGetDVDErrorString(dvdError);

                unsigned short* pStr = str;
                int xLineWidth = 0;
                int iLineLength = 0;
                XOSFontGetStringLineSize(pStr, xLineWidth, iLineLength);
                int leftpos = (rmode->fbWidth - xLineWidth) / 2;
                XOSFontDrawString(leftpos, 180, pStr);

                DCFlushRange(xfb, fbSize);
                VISetNextFrameBuffer(xfb);
                VIFlush();

                s_DiskError = true;
                gNumDiskErrors++;
            }
            break;

        default:
            if (s_DiskError)
            {
                XOSFontShutdown();
                bool restore = OSDisableInterrupts();
                VISetPostRetraceCallback(sEventOldPostRetrace);
                VISetPreRetraceCallback(sEventOldPreRetrace);
                sEventOldPostRetrace = NULL;
                sEventOldPreRetrace = NULL;
                OSSuspendThread(&sEventIdleThread);
                OSRestoreInterrupts(restore);
            }
            s_DiskError = false;
            break;
    }

    if (s_DiskError)
    {
        if (DVDGetCommandBlockStatus(&s_forceRead.cb) == DVD_STATE_END)
        {
            s_doneRead = 0;
            DVDReadAsyncPrio(&s_forceRead, s_dummyReadLocation, sizeof(s_dummyReadLocation), 0, ForceReadCallback, 2);
        }

        if (HomeButton_DiskEjectUpdate())
        {
            _GXRenderModeObj* rmode = _ngcRenderer.GetRenderMode();
            void* xfb = _ngcRenderer.GetExternalFrameBuffer();
            unsigned int fbSize = (unsigned short)ROUND_UP(rmode->fbWidth, 16) * (rmode->xfbHeight * 2);
            DCFlushRange(xfb, fbSize);
            VISetNextFrameBuffer(xfb);
            VIFlush();
        }
    }

    return !s_DiskError;
}

void EventAlarmHandler(OSAlarm*, OSContext*)
{
    bool enable = OSDisableInterrupts();
    OSResumeThread(&sEventThread);
    if (gWarmupMilliCount > 0)
    {
        gWarmupMilliCount -= kEventAlarmPeriodMs;
        if (gWarmupMilliCount < 0)
        {
            gWarmupMilliCount = 0;
        }
    }
    OSRestoreInterrupts(enable);
}

void* EventIdleThread(void*)
{
    volatile int idle = 0;
    while (true)
    {
        idle++;
    }
}

void* EventThread(void*)
{
    OSCreateThread(&sEventIdleThread, EventIdleThread, &sEventIdleThread,
                   sEventIdleThreadStack + sizeof(sEventIdleThreadStack), sizeof(sEventIdleThreadStack),
                   sEventIdleThreadPriority, OS_THREAD_DETACHED);

    OSSetPowerCallback(PowerButtonCallback);
    OSSetResetCallback(ResetCallback);
    OSCreateAlarm(&sEventAlarm);

    while (true)
    {
        OSSetAlarm(&sEventAlarm, sEventAlarmTicks, EventAlarmHandler);
        OSSuspendThread(&sEventThread);

        bool eventDone;
        do
        {
            if (_pActualAudio)
            {
                _pActualAudio->Update();
            }
            if (s_RequestedReset)
            {
                PerformReset(s_RequestedReset);
            }
            eventDone = DvdCheck();
        } while (!eventDone);
    }
}

static void XOSFontStartup()
{
    if (s_OSFontData)
    {
        return;
    }

    if (OSGetFontEncode() == OS_FONT_ENCODE_SJIS)
    {
        s_OSFontData = (OSFontHeader*)MainHeap()->MallocAlignedWrapper(OS_FONT_SIZE_SJIS, 32, 0, 0);
        s_OSFontTempArea = MainHeap()->MallocAlignedWrapper(OS_FONT_ROM_SIZE_SJIS, 32, 0, 0);
    }
    else
    {
        s_OSFontData = (OSFontHeader*)MainHeap()->MallocAlignedWrapper(OS_FONT_SIZE_ANSI, 32, 0, 0);
        s_OSFontTempArea = MainHeap()->MallocAlignedWrapper(OS_FONT_ROM_SIZE_ANSI, 32, 0, 0);
    }

    OSLoadFont(s_OSFontData, s_OSFontTempArea);
    MainHeap()->Free(s_OSFontTempArea);
    s_OSFontTempArea = NULL;
}

static void XOSFontShutdown()
{
    if (s_OSFontData)
    {
        MainHeap()->Free(s_OSFontData);
        s_OSFontData = NULL;
    }
    s_OSFontXfbWidth = 0;
    s_OSFontXfb = NULL;
}

static void XOSFontSetXFB(void* xfb, int width, int size)
{
    s_OSFontXfb = (unsigned char*)xfb;
    s_OSFontXfbWidth = width;
    s_OSFontXfbSize = size;
}

static void XOSFontClearScreen()
{
    for (unsigned int* p = (unsigned int*)s_OSFontXfb; p < (unsigned int*)(s_OSFontXfb + s_OSFontXfbSize); p++)
    {
        *p = kBlackYUYV;
    }
}

static const int kFontCellSize = 24;
static const int kFontImageWords = kFontCellSize * kFontCellSize / 8; // 4 bits per pixel
static const int kFontLineWidth = 6;
static const int kTabWidth = 48;
static const int kScreenMargin = 48;
static const unsigned short kSwappedNewline = 0xA00;
static const unsigned short kUnicodeTrademark = 0x2122;
static const unsigned char kCp1252Trademark = 0x99;

static void XOSFontDrawChar(unsigned int* image, int x, int yPos)
{
    static unsigned short kColorLUT[16] = {
        0x1080, 0x1E80, 0x2C80, 0x3980, 0x4780, 0x5580, 0x6380, 0x7080,
        0x7E80, 0x8C80, 0x9A80, 0xA780, 0xB580, 0xC380, 0xD180, 0xEB80,
    };

    int j;
    for (int y = 0; y < kFontCellSize; y++)
    {
        unsigned short* dst = (unsigned short*)s_OSFontXfb + s_OSFontXfbWidth * (yPos + y) + x;
        j = (y % 8) + (y / 8) * 24;

        for (int k = 0; k < 3; k++)
        {
            unsigned char* src = (unsigned char*)&image[j + (k * 32) / sizeof(unsigned int)];
            for (int i = 0; i < 4; i++)
            {
                unsigned char c1 = (*src & 0xF0) >> 4;
                unsigned char c2 = *src & 0xF;
                src++;
                *dst = kColorLUT[c1];
                dst++;
                *dst = kColorLUT[c2];
                dst++;
            }
        }
    }
}

static void XOSFontGetWordSize(unsigned short* string, int& x, int& wordlength)
{
    long width;
    unsigned int image[kFontImageWords];
    char text[2] = { 0 };
    x = 0;
    wordlength = 0;

    while (*string)
    {
        char c = (unsigned char)*string;
        text[0] = c;
        if (c == '\n' || *string == kSwappedNewline)
        {
            return;
        }

        if (c == ' ')
        {
            if (wordlength == 0)
            {
                wordlength = 1;
                OSGetFontTexel(text, image, 0, kFontLineWidth, (u32*)&width);
                x += width;
            }
            break;
        }

        OSGetFontTexel(text, image, 0, kFontLineWidth, (u32*)&width);
        string++;
        x += width;
        wordlength++;
    }
}

static void XOSFontGetStringLineSize(unsigned short* string, int& xMax, int& stringLengthMax)
{
    long width;
    unsigned int image[kFontImageWords];
    char text[2] = { 0 };
    int x = 0;
    int stringLength = 0;
    stringLengthMax = 0;
    xMax = 0;

    while (*string)
    {
        char c = (unsigned char)*string;
        text[0] = c;
        if (c == '\n' || *string == kSwappedNewline)
        {
            if (x > xMax)
            {
                xMax = x;
            }
            if (stringLength > stringLengthMax)
            {
                stringLengthMax = stringLength;
            }

            stringLength = 0;
            x = 0;
        }

        OSGetFontTexel(text, image, 0, kFontLineWidth, (u32*)&width);
        x += width;
        stringLength++;
        string++;
    }

    if (x > xMax)
    {
        xMax = x;
    }
    if (stringLength > stringLengthMax)
    {
        stringLengthMax = stringLength;
    }
}

static int XOSFontDrawString(int lx, int ly, unsigned short* string)
{
    int kPixelSafeRight = s_OSFontXfbWidth - kScreenMargin;
    unsigned char text[2] = { 0 };
    unsigned int image[kFontImageWords];
    long width;
    int dx = lx;
    int dy = ly;
    int xsize;
    int wordlength;

    while (*string)
    {
        switch (*string)
        {
            case '\n':
            case kSwappedNewline:
                dx = lx;
                dy += kFontCellSize;
                string++;
                continue;
            case '\t':
                dx += kTabWidth;
                string++;
                continue;
        }

        XOSFontGetWordSize(string, xsize, wordlength);
        if (dx + xsize > kPixelSafeRight && *string != ' ')
        {
            dx = lx;
            dy += kFontCellSize;
        }
        if (dx < kScreenMargin)
        {
            dx = kScreenMargin;
        }

        unsigned short* word = string;
        string += wordlength;
        for (int i = 0; i < wordlength; i++)
        {
            text[0] = *word == kUnicodeTrademark ? kCp1252Trademark : (unsigned char)*word;
            memset(image, 0, sizeof(image));
            OSGetFontTexel((char*)text, image, 0, kFontLineWidth, (u32*)&width);
            XOSFontDrawChar(image, dx, dy);
            word++;
            dx += width;
        }
    }
    return 0;
}
