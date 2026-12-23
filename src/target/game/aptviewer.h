#ifndef TARGET_GAME_APTVIEWER_H
#define TARGET_GAME_APTVIEWER_H

#include <stddef.h>
#include "target/game/interactor/interactorinputmanager_enums.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/core/e_mutex.h"

class AptViewer;
class EClock;
class EController;
class EMat4;
class ERC;
class UIObjectBase;

class AptViewer
{
public:
    enum RepeatDirection
    {
        kRepeatUp = 0,
        kRepeatDown = 1,
        kRepeatLeft = 2,
        kRepeatRight = 3
    };

    static const int kNumRepeatDirections = 4;

    static const char* GetLoadFunctionsName();

    class AddDirectionToQue;
    struct aptFilterStackEntry;
    class AddDirectionToQue
    {
    public:
        AddDirectionToQue()
        {
            bAddVar = false;
            controllerNum = 0;
        }
        void Reset() { bAddVar = false; }
        void Set(bool b, int ctrl)
        {
            bAddVar = b;
            controllerNum = ctrl;
        }
        bool bAdd(int ctrl)
        {
            bool bRet = false;
            if (bAddVar && controllerNum == ctrl)
            {
                bRet = true;
            }
            return bRet;
        }

        bool bAddVar;
        int controllerNum;
    };
    struct aptFilterStackEntry
    {
        aptFilterStackEntry()
        {
            filterId = 0;
            targetName = NULL;
        }

        unsigned int filterId;
        const char* targetName;
    };

    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    const EMat4& GetNormalizedProjection() const { return m_win.GetNormalizedProjection(); }
    void SetUnmappedControllerRead(int player) { m_unmappedControllerPlayer = player; }
    void SetUseButtonFilters(bool b) { m_bAllowFilters = b; }
#if defined(EA_PLATFORM_REVOLUTION)
    void AnalogOnlyNavigation(bool b) { m_bAnalogOnlyNavigation = b; }
    void AddUpToQue(int ctrl) { m_AddUpToQue.Set(true, ctrl); }
    void AddDownToQue(int ctrl) { m_AddDownToQue.Set(true, ctrl); }
#endif
    AptViewer();
    ~AptViewer();
    void CallFunction(char* szName, char* szReturnValue, char* szThisObject, int nNumParams, ...) const;
    void NewCallFunction(const char* szName, char* szReturnValue, const char* szThisObject, int nNumParams, ...);
    void NewCallFunction2(const char* szName,
                          char* szReturnValue,
                          const char* szThisObject,
                          int nNumParams,
                          const char* const* pParams) const;
    void Init(UIObjectBase* messageHandler);
    void UpdateAll();
    void Draw(ERC* rc);
    void Load(const char* szName, bool bBlock);
    void UnLoad();
    void RepeatClear(int d) const;
    bool RepeatCheck(int d) const;
    unsigned int NewReadController(int, bool, int, bool);
    unsigned int OnePlayerReadController(int playerNum, int controllerNum);
    unsigned int PushAptButtonFilter(const char* targetName);
    void PopAptButtonFilter(unsigned int in_filterId);
    void AddCmdToAptButtonFilter(unsigned int filterId, ECTRL_CMD eButtonCommandIndex);
    void RemoveCmdFromAptButtonFilter(unsigned int filterId, ECTRL_CMD eButtonCommandIndex);
    unsigned int GetCurrentAptButtonFilter() const;
    int GetPlayersControllerNumber();
    EController* GetPlayersController() const;
    UIObjectBase* NewSetMessageHandler(UIObjectBase* uiObject) const;
    bool NewRemoveMessageHandler(UIObjectBase* uiObject) const;
    bool AllowControllerReading(bool bAllow);

    static float repeatSeconds;
    static int repeatRate[kNumRepeatDirections];
    static int repeatCount[kNumRepeatDirections];

protected:
    E3DWindow m_win;
    bool m_bAnimLoaded;
    bool m_bWindowCorrectSize;
    EMutex m_mutex;
    EClock* m_pClock;
    float m_startTime;
    float m_repeatTime;
    char m_loadedFile[32];
    bool m_bInitialized;
    bool m_bReadController;
    bool m_bAllowFilters;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bAnalogOnlyNavigation;
#endif
    int m_unmappedControllerPlayer;
    static const int kMaxAptFilters = 10;
    AptViewer::aptFilterStackEntry m_aptFilterStack[kMaxAptFilters];
    int m_topOfAptFilterStack;
    int m_ViewportLeft;
    int m_ViewportRight;
    int m_ViewportTop;
    int m_ViewportBottom;
#if defined(EA_PLATFORM_REVOLUTION)
    AptViewer::AddDirectionToQue m_AddUpToQue;
    AptViewer::AddDirectionToQue m_AddDownToQue;
    AptViewer::AddDirectionToQue m_AddLeftToQue;
    AptViewer::AddDirectionToQue m_AddRightToQue;
#endif
};

AptViewer* CreateAptViewer();

#endif
