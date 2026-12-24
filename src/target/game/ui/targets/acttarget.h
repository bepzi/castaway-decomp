#ifndef TARGET_GAME_UI_TARGETS_ACTTARGET_H
#define TARGET_GAME_UI_TARGETS_ACTTARGET_H

#include "target/game/simulator/utility/bstring2.h"
#include <EASTL/allocator.h>
#include <EASTL/list.h>
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/uibase.h"
#include "common/engine/resource/e_rshader.h"

class BString2;
class ERShader;
class Interaction;
class cXPerson;

class ACTTarget : public UIObjectBase
{
public:
    enum
    {
        kMaxItems = 18
    };

    static const int kNumPositions = 9;
    static const int kItemSize = 38;

public:
    struct ACTRecord;
    class iqRecord;
    struct ACTRecord
    {
        int nth;
        bool active;
        bool exiting;
        bool needsToExit;
        int post;
        int x;
        int y;
        int tweenx;
        int tweeny;
        bool tweenActive;
        char* containerName;
        char* shaderName;
        char* frameName;
        char* callbackName;
        BString2 name;
        int actionID;
        const Interaction* action;
        cXPerson* person;
        ACTTarget::ACTRecord* next;
        ACTTarget::ACTRecord* prev;
    };
    class iqRecord
    {
    public:
        cXPerson* person;
        const Interaction* pAction;
        int actionID;
        BString2 strName;
        unsigned int shaderID;
        ERShader* pShader;
        unsigned int insertGUID;

        virtual ~iqRecord()
        {
            if (pShader)
            {
                pShader->DelRef();
            }
        }
        iqRecord(const Interaction* _pAction,
                 int _actionID,
                 cXPerson* _person,
                 const BString2& _strName,
                 unsigned int _shaderID,
                 ERShader* _pShader,
                 unsigned int _insertGUID)
        {
            pAction = _pAction;
            actionID = _actionID;
            person = _person;
            strName = _strName;
            shaderID = _shaderID;
            pShader = _pShader;
            insertGUID = _insertGUID;
        }
    };

    ACTTarget();
    virtual ~ACTTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual void Update();
    void ShowActionQueue();
    void HideActionQueue();
    void AddAction(const Interaction* pAction,
                   const BString2& strName,
                   unsigned int shaderID,
                   ERShader* pShader,
                   unsigned int insertGUID);
    void PlaceItem(ACTTarget::ACTRecord* rec,
                   const Interaction* pAction,
                   int actionID,
                   cXPerson* person,
                   const BString2& name,
                   unsigned int shaderID,
                   ERShader* pShader,
                   unsigned int insertGUID);
    void RemoveAction(const Interaction* pAction);
    void RemoveAllActions();
    bool IsActionQueueAvailable() const;
    ACTTarget::ACTRecord* GetRecord();
    void ReOrderActionQueue();
    void DebugListValidation() const;
    const Interaction* GetInteractionFromID(int id) const;
    void EnterCancelMode();
    void CancelCurrentObject();
    void UpdateCancelModeWidgets();
    void ExitCancelMode();
    void MoveCancelModeSelection(bool next);

private:
    EVec2 m_pos[kNumPositions];
    bool m_ACTLoaded;
    bool m_ACTActive;
    bool m_tweenActive;
    bool m_displayState;
    ACTTarget::ACTRecord* m_head;
    ACTTarget::ACTRecord* m_tail;
    ACTTarget::ACTRecord m_items[kMaxItems];
    bool m_cancelModeEnabled;
    ACTTarget::ACTRecord* m_selectedCancelModeItem;
    ACTTarget::ACTRecord* m_previousCancelModeItem;
    eastl::list<ACTTarget::iqRecord*, eastl::allocator> m_list;
};

#endif
