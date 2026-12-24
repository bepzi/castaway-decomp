#ifndef COMMON_ENGINE_CORE_E_APP_H
#define COMMON_ENGINE_CORE_E_APP_H

#include "common/engine/core/e_app_enums.h"
#include "common/base/core/e_thread.h"
#include "common/base/core/e_string.h"
#include "common/base/e_standard_macros.h"

#if defined(FORCE_WII_MATCH) && defined(VERSION_EU)
#define E_BUILD_TIME_AND_DATE "18:12:51 Aug 25 2007"
#elif defined(FORCE_WII_MATCH) && defined(VERSION_NA)
#define E_BUILD_TIME_AND_DATE "17:57:21 Aug 25 2007"
#elif defined(FORCE_PS2_MATCH) && defined(VERSION_EU) && defined(E_BUILD_TIME)
#define E_BUILD_TIME_AND_DATE E_STRINGIFY(E_BUILD_TIME) " Aug 25 2007"
#elif defined(FORCE_PS2_MATCH) && defined(VERSION_NA) && defined(E_BUILD_TIME)
#define E_BUILD_TIME_AND_DATE E_STRINGIFY(E_BUILD_TIME) " Aug 20 2007"
#else
#define E_BUILD_TIME_AND_DATE __TIME__ " " __DATE__
#endif

#if defined(EA_PLATFORM_PS2)
static const int kAppStackSize = 64 * 1024;
#else
static const int kAppStackSize = 128 * 1024;
#endif

class EAHeap;
class EApp;
class ERMovie;
class EString;

enum EAppState
{
    E_APPSTATE_NORMAL = 0,
    E_APPSTATE_NEXTMOVIEPLAY = 1,
    E_APPSTATE_MOVIEPLAY = 2
};

class EApp : public EThread
{
public:
    virtual ~EApp();
    virtual void Main();
    virtual void SetupPaths();
    virtual void SetupForMovie();
    virtual void CleanupAfterMovie();
#if defined(EA_PLATFORM_PS2)
    virtual const char* GetUnknownPath() { return m_pUnknownPath; }
#endif
    virtual char* GetRootDirectory() { return m_pRootPath->c_str(); }
    virtual const char* GetBuildVersion() { return "EOR/Maxis Engine v3.0 built " E_BUILD_TIME_AND_DATE " "; }
    virtual const char* GetAppName() { return "Untitled"; }
    virtual unsigned int GetPrefetchBlockSize() { return 0; }
    virtual unsigned int GetScratchBuffSize() { return 0; }
    virtual void PlayMovie(unsigned int movieID, int x, int y);
    virtual void StopMovie();
    virtual bool IsMovieStarting();
    virtual bool IsMoviePlaying();
    virtual EAHeap* GetMovieHeap();
    virtual int GetEventTableSize() { return 0x8; }
    virtual void SetGameState(OVERALL_GAME_STATE state) { gameState = state; }
    virtual void SetMenuOwner(OVERALL_GAME_STATE p0) { menuOwner = p0; }
    virtual void ShowInitialDisplay() {}
    virtual void Init() {}
    virtual void Update() {}
    virtual void PostFrameUpdate() {}
    virtual void UpdateAfterHotSync() {}
    virtual void SystemInit();
    virtual void SystemUpdate();
    virtual int GetAppStackSize() { return kAppStackSize; }
    virtual void Shutdown() {}
    OVERALL_GAME_STATE GetGameState() const { return gameState; }
    EApp();
    void SetArgs(int nArgc, char** ppszArgv);
    const char* GetArg(const char* pszFlag) const;

    bool m_done;
    unsigned char m_activeApp;
    int m_nArgc;
    const char** m_ppszArgv;
    char szArgumentString[256];
    EAppState m_appState;
    EAppState m_appNextState;
    ERMovie* m_pRMovie;
    unsigned int m_uNextMovieID;
    int m_MovieX;
    int m_MovieY;

private:
    OVERALL_GAME_STATE gameState;
    OVERALL_GAME_STATE menuOwner;
#if defined(EA_PLATFORM_PS2)
    const char* m_pUnknownPath;
#endif
    EString* m_pRootPath;
};

extern EApp* _pApp;

#endif
