#include "common/base/core/e_globalmanagerclient.h"
#include "common/base/core/e_fixedstring.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rmovie.h"
#include "common/engine/manager/e_movieman.h"
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#include <string.h>
#include "common/engine/core/e_audio.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_thread.h"
#include "common/base/e_standard_trace.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/dvd_fileinfo.h"
#include "common/engine/ngc/e_ngcengine.h"
#endif

static const int kMaxArgs = 100;
static const int kMaxArgLength = 512;
#if defined(EA_PLATFORM_PS2)
static const int kApplicationThreadPriority = 97;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kApplicationThreadPriority = 24;
#else
static const int kApplicationThreadPriority = 3;
#endif

EApp* _pApp = NULL;

EApp::EApp()
{
    m_done = false;
    m_appState = E_APPSTATE_NORMAL;
    m_appNextState = E_APPSTATE_NORMAL;
    m_pRMovie = NULL;
    m_uNextMovieID = 0;
    m_pRootPath = NULL;
    EORDbgTrace("\nConstructing application.\n\n");
    _pApp = this;
    SetGameState(GAME_STATE_SINGLE_PLAYER);
}

EApp::~EApp() { _pApp = NULL; }

void EApp::SetupPaths()
{
#if defined(EA_PLATFORM_PS2)
    m_pUnknownPath = "p:";
    const char* pUnknownPath = GetArg("-mp");
    if (pUnknownPath)
    {
        m_pUnknownPath = pUnknownPath;
    }
#endif

    if (!m_pRootPath)
    {
        m_pRootPath = new EString;
    }

    const char* pPath = GetArg("-rp");
    if (pPath)
    {
        *m_pRootPath = pPath;
    }
    else
    {
        *m_pRootPath = "/";
    }
}

void EApp::Main()
{
    EORDbgTrace("Datatype sizes:\n");
    EORDbgTrace("  sizeof(char)      = %d\n", sizeof(char));
    EORDbgTrace("  sizeof(short)     = %d\n", sizeof(short));
    EORDbgTrace("  sizeof(long)      = %d\n", sizeof(long));
    EORDbgTrace("  sizeof(long long) = %d\n", sizeof(long long));
    EORDbgTrace("  sizeof(int)       = %d\n", sizeof(int));
    EORDbgTrace("  sizeof(float)     = %d\n", sizeof(float));
    EORDbgTrace("  sizeof(double)    = %d\n", sizeof(double));
#if defined(EA_PLATFORM_PS2)
    if (sizeof(double) != 4)
    {
        EORDbgTrace("sizeof( double )!=4, when compile switch EA_SINGLE_PRECISION_DOUBLE is enabled\n");
    }
#endif

    _pApp->SetupPaths();
    if (!_pEngine->Init())
    {
        return;
    }

    SystemInit();
    while (!m_done)
    {
        SystemUpdate();
    }

    Shutdown();
    _pEngine->ShutdownThreads(true);
}

void StartApplicationThread(EApp* pApp)
{
    pApp->Create(kApplicationThreadPriority, pApp->GetAppStackSize(), NULL);
    pApp->SetName("Application");
    pApp->Start();
}

void EApp::SystemInit() { Init(); }

void EApp::SetupForMovie() {}

void EApp::CleanupAfterMovie() {}

void EApp::SystemUpdate()
{
#if defined(EA_PLATFORM_REVOLUTION)
    static bool bWasInError;
    int status = ENgcEngine::NgcDvdGetDriveStatus();
    switch (status)
    {
        case DVD_STATE_END:
        case DVD_STATE_PAUSING:
            break;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            bWasInError = true;
            break;
        default:
            bWasInError = false;
            break;
    }

    if (bWasInError || ENgcEngine::IsResetting())
    {
        return;
    }
#endif

    if (m_appState == E_APPSTATE_MOVIEPLAY && m_appNextState != E_APPSTATE_MOVIEPLAY)
    {
        _pGfx->Flush();
#if defined(EA_PLATFORM_REVOLUTION)
        _pEngine->ExitMovieMode();
#endif

        if (m_pRMovie)
        {
            m_pRMovie->Stop();
            _movieman.DelRef(m_pRMovie, EResourceManager::ENABLE_CACHING);
            m_pRMovie = NULL;
        }

#if !defined(EA_PLATFORM_REVOLUTION)
        _pEngine->ExitMovieMode();
#endif
        CleanupAfterMovie();
    }

    if (m_appNextState == E_APPSTATE_NEXTMOVIEPLAY)
    {
        _pActualAudio->StopMusic();
        SetupForMovie();

        m_pRMovie = (ERMovie*)_movieman.AddRef(m_uNextMovieID, NULL, 0);
        if (m_pRMovie)
        {
            _pEngine->EnterMovieMode();
            m_pRMovie->Start(m_MovieX, m_MovieY);
            m_appNextState = E_APPSTATE_MOVIEPLAY;
        }
        else
        {
            m_appNextState = E_APPSTATE_NORMAL;
        }

        m_uNextMovieID = 0;
    }

    m_appState = m_appNextState;

    _pEngine->PreFrameUpdate();
    if (m_pRMovie)
    {
        m_pRMovie->Update();
    }

    Update();
    _pEngine->PostFrameUpdate();
    PostFrameUpdate();

    if (m_pRMovie && m_pRMovie->IsFinished())
    {
        m_appNextState = E_APPSTATE_NORMAL;
    }

    EThread::ValidateAllStacks();
}

void EApp::PlayMovie(unsigned int movieID, int x, int y)
{
    if (!movieID)
    {
        return;
    }

    m_uNextMovieID = movieID;
    m_appNextState = E_APPSTATE_NEXTMOVIEPLAY;
    m_MovieX = x;
    m_MovieY = y;
}

void EApp::StopMovie() { m_appNextState = E_APPSTATE_NORMAL; }

bool EApp::IsMovieStarting()
{
    if (m_appNextState == E_APPSTATE_NEXTMOVIEPLAY || m_appNextState == E_APPSTATE_MOVIEPLAY)
    {
        return true;
    }
    return false;
}

bool EApp::IsMoviePlaying()
{
    if (m_appState == E_APPSTATE_NEXTMOVIEPLAY || m_appState == E_APPSTATE_MOVIEPLAY)
    {
        return true;
    }
    return false;
}

EAHeap* EApp::GetMovieHeap() { return MainHeap(); }

void EApp::SetArgs(int nArgc, char** ppszArgv)
{
    szArgumentString[0] = 0;
    if (nArgc < 0 || nArgc > kMaxArgs)
    {
        nArgc = 0;
    }

    for (int c = 0; c < nArgc; c++)
    {
        if (c)
        {
            strcat(szArgumentString, " ");
        }

        // POTENTIAL RETAIL BUG: overflows szArgumentString
        strcat(szArgumentString, ppszArgv[c]);

        TString<kMaxArgLength> strArg(ppszArgv[c]);
        strArg.Remove('"');
        strcpy(ppszArgv[c], strArg);
    }

    m_nArgc = nArgc;
    m_ppszArgv = (const char**)ppszArgv;
}

const char* EApp::GetArg(const char* pszFlag) const
{
    int iArg;
    const char* pszArg = NULL;
    if (!pszFlag)
    {
        pszArg = m_ppszArgv[0];
    }
    else
    {
        for (iArg = 0; iArg < m_nArgc; iArg++)
        {
            TString<kMaxArgLength> strArg(m_ppszArgv[iArg]);
            if (strArg.FindNoCase(pszFlag) == 0)
            {
                pszArg = m_ppszArgv[iArg] + strlen(pszFlag);
                break;
            }
        }
    }

    return pszArg;
}
