#ifndef TARGET_GAME_UI_CORE_UISCREENMANAGER_H
#define TARGET_GAME_UI_CORE_UISCREENMANAGER_H

#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/ui/core/uibase.h"

enum UISuspensionRule
{
    UISuspensionRule_None = 0,
    UISuspensionRule_Own = 1,
    UISuspensionRule_Share = 2,
    UISuspensionRule_GPD = 3,
    UISuspensionRule_Tools = 4,
    UISuspensionRule_Recipes = 5,
    UISuspensionRule_KP = 6,
    UISuspensionRule_Tutorial = 7,

    UISuspensionRule_LAST
};

struct UIScreenData
{
    UIScreenID screenId;
    UISuspensionRule rule;
    bool handlesInput;
    const char** ppLayout;
    char* pFlashInterfaceName;
};

enum UIScreenState
{
    UIScreenState_None = 0,
    UIScreenState_Active = 1,
    UIScreenState_Suspended = 2,
    UIScreenState_Unloading = 3,

    UIScreenState_LAST
};

struct UIManagedScreenRecord
{
    UIScreenID id;
    UIScreenState active;
    int groupWeAreSuspendedIn;
    int weSuspendedThisGroup;
#if defined(EA_PLATFORM_REVOLUTION)
    int screenFocusNumber;
#endif
};

class UIScreenManager : public UIObjectBase
{
public:
    static const int kLoadQueueSize = 8;

    static const int kMaxActiveScreens = 24;

public:
    virtual ~UIScreenManager();
    virtual void SetVariable(const char* szVariable, const char* szParams);
    virtual void Update();
    UIScreenManager();
    UIScreenData* FindDataByID(UIScreenID id) const;
    bool LoadUIScreen(UIScreenID id);
    bool UnloadUIScreen(UIScreenID id);
    bool IsScreenManaged(UIScreenID id);
    int SuspendAllActiveScreens();
#if defined(EA_PLATFORM_REVOLUTION)
    bool ScreenHasFocus(UIScreenID id);
    void FixCurrentFocusNumber();
#endif
    int SuspendScreenList(const UIScreenID* screenlist);
    bool AddScreen(UIScreenID id, int group);
    int FindRecordIndexByID(UIScreenID id) const;
    bool IsUIScreenSuspended(UIScreenID id);
    bool GetScreenFlashName(char* pOutName, UIScreenID id);
    bool IsUIScreenUnloaded(UIScreenID id);
    bool IsUIScreenMarkedForUnloading(UIScreenID id);
    bool SetHandlesInput(UIScreenID id, bool value);
    void PopQueue(int nIndex);

    static UIScreenData UIScreenDataTable[];
    static int m_groupNumber;

private:
    UIManagedScreenRecord m_activeScreens[kMaxActiveScreens];
    UIScreenID m_loadQueue[kLoadQueueSize];
#if defined(EA_PLATFORM_REVOLUTION)
    int m_currentFocusNumber;
#endif
};

#endif
