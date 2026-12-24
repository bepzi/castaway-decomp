#ifndef TARGET_GAME_FLASHPIMENU_H
#define TARGET_GAME_FLASHPIMENU_H

#include "target/game/iobject.h"
#include "common/base/core/e_nodelist.h"

class BString2;
class ERShader;
class ISimInstance;
class Interaction;
class InteractionList;
class cXObject;

class FlashPiMenu
{
public:
    struct DirectControlData;
    struct DirectControlData
    {
        DirectControlData() { Init(); }
        void Init()
        {
            pFocusObject = NULL;
            bShortMenuEnable = false;
            bExpandedMenuLock = false;
            bInDirectControl = false;
        }

        cXObject* pFocusObject;
        bool bShortMenuEnable;
        bool bExpandedMenuLock;
        bool bInDirectControl;
    };

    virtual ~FlashPiMenu();
    virtual void Update();
    void InitDirectControlData() { m_dcData.Init(); }
    bool IsExpandedMenuLocked() { return m_dcData.bExpandedMenuLock; }
    void ResetDirectControlData() { m_dcData.Init(); }
    FlashPiMenu();
    bool CreateMenuForGoHere(bool userRequestsGoHere);
    void SwitchToNextObject();
    void SwitchToPreviousObject();
    void SwitchToExpandedMenu();
    bool DirectControlCreateObjectMenuFromObjList(TNodeList<ISimInstance*>& objlist,
                                                  bool bShortMenu,
                                                  bool bMoveOccured,
                                                  bool dcObjectChange);
    bool CreateObjectMenuFromObjList(TNodeList<ISimInstance*>& objlist);
    void AddObjectInteractionsToMenu(cXObject* pObj, bool singleMenu, bool shortMenu);
    bool CreateInteractionMenu(cXObject* pLeadObj, InteractionList& interactions);
    void CleanupGoHereObject();
    void RequestExit();
    void Die();
    void CreateGoHereObjectForMenu();
    bool ChooseAction(cXObject* pObj, Interaction* pAction, bool calledFromMenu);
    void BackedOutOfMenu();

protected:
    cXObject* m_pGoHereOb;
    bool m_bExit;
    FlashPiMenu::DirectControlData m_dcData;
};

int CountTaggedInteractions(InteractionList& interactions);
void ColorStringForFlash(BString2& text, Interaction::tColor color);
bool ColorIsHigherPriority(Interaction::tColor a, Interaction::tColor b);
const unsigned short* GetObjectMenuName(cXObject* pObj);
int GetShaderForObject(cXObject* pStackOb, ERShader** ppShader);
extern const int MAX_INTERACTIONS;

#endif
