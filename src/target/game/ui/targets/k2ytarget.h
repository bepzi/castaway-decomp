#ifndef TARGET_GAME_UI_TARGETS_K2YTARGET_H
#define TARGET_GAME_UI_TARGETS_K2YTARGET_H

#include "common/engine/core/e_app.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/uibase.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/interactor/interactor.h"
#endif

enum eK2yboardMode
{
    eK2yboardMode_EnteringText = 0,
    eK2yboardMode_Cancelling = 1,
    eK2yboardMode_Accepting = 2
};

class K2YTarget : public UIObjectBase, public CasListener
{
public:
    enum K2Y_INPUT_MAXIMUM
    {
        K2Y_SIM_NAME = 0,
        K2Y_PET_NAME = 1,
        K2Y_GENERIC_NAME = 2
    };

public:
    struct KeyboardInputItem;
    struct KeyboardWorkOrder;
    struct KeyboardInputItem
    {
        KeyboardInputItem();
        ~KeyboardInputItem();

        char* m_TitleLookup;
        unsigned short* m_ScratchSpaceString;
        unsigned short* m_DestinationString;
        unsigned int m_MaxStringLength;
    };
    struct KeyboardWorkOrder
    {
        KeyboardWorkOrder();
        KeyboardWorkOrder(char* titleLookup, const unsigned short* defaultText, unsigned short* destinationString);
        void Initialize(char* titleLookup, const unsigned short* defaultText, unsigned short* destinationString);

        char* m_TitleLookup;
        const unsigned short* m_DefaultText;
        unsigned short* m_DestinationString;
    };

    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
#if defined(EA_PLATFORM_REVOLUTION)
    virtual void Update();
#endif
    virtual ~K2YTarget();
    K2YTarget();
    void InstallCommandsAndTests();
    void CleanupRouterString();
    void CommitEntry();
    void CleanupEntry();
    void SetRouterCompletionString(char* routerSetVariable);
    void InvokeRouterAcceptCommand();
    void InvokeRouterCancelCommand();
    int GetKeybits(int kb, int row);
    void StartUp(K2YTarget::KeyboardWorkOrder* workOrder, int numOrders, K2YTarget::K2Y_INPUT_MAXIMUM input_max);
    unsigned int CalculateMaxLengthFromEnum(K2YTarget::K2Y_INPUT_MAXIMUM input_max);
    static unsigned short* GetCurrentEntry();
    unsigned int GetCurrentMaxLength();

private:
    eK2yboardMode m_Mode;
    K2YTarget::KeyboardInputItem* m_workItems;
    int m_numWorkItems;
    int m_currentWorkItem;
    bool m_Initialized;
    bool m_screenLoaded;
    char* m_RouterSetVariable;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif

    static unsigned short* m_currentEntryPtr;
};

#endif
