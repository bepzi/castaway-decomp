#ifndef TARGET_GAME_BG_H
#define TARGET_GAME_BG_H
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsleep.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2sleep.h"
#endif

class BG;

class BG
{
public:
    BG() { s_bBGComplete = true; }
    ~BG() {}
    bool IsComplete() const
    {
        ESleep sleeper;
        sleeper.Sleep(16);
        return s_bBGComplete;
    }
    void Start() const { s_bBGComplete = false; }
    void End() const { s_bBGComplete = true; }

    static bool s_bBGComplete;
};

extern BG _bg;

inline bool BGCall_IsComplete() { return _bg.IsComplete(); }
void BGCall_LoadDefaultNeighborhood();
void BGCall_LoadHouse();
void BGCall_CurHouseInit();
void BGCall_FlushResQueue();
void BGCall_SetCurHouse();
void BGCall_SetGameModeAndResumeSounds();
void BGCall_CASTargetInit(bool skipUI);

#endif
