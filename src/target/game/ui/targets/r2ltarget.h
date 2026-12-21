#ifndef TARGET_GAME_UI_TARGETS_R2LTARGET_H
#define TARGET_GAME_UI_TARGETS_R2LTARGET_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/neighbor_enums.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"

class ERShader;
class Neighbor;
class R2LRecord;

class R2LRecord
{
public:
    R2LRecord()
        : guid(0)
        , pNeighbor(NULL)
        , shader(NULL)
        , m_bIsMarried(false)
        , m_bIsMaster(false)
        , m_bIsMine(false)
        , m_bIsPack(false)
    {
    }

    unsigned int guid;
    Neighbor* pNeighbor;
    ERShader* shader;
    BString2 firstName;
    BString2 lastName;
    int relValue;
    bool m_bIsMarried;
    bool m_bIsMaster;
    bool m_bIsMine;
    bool m_bIsPack;
};

class R2LTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static const int kNumGridItems = 20;

public:
    virtual ~R2LTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual void onHelpDialogSelection(int);
    R2LTarget();
    void SpawnSummaryDialog();
    void SetupRelationships();
    void ChangeSelection(int newSelection);
    void SetTabState(bool b);

private:
    unsigned int m_ControllerFilterID;
    R2LRecord* m_records;
    int m_recordCount;
    int m_selectedRecord;
    int m_gridItems[kNumGridItems];
    BString2 m_description;
    int m_relationshipValue;
    tRelationshipType m_relationshipLevel;
    bool m_summaryDialogVisible;
    UIDialog m_summaryDialog;
    HelpDialog m_helpDialog;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

int sort_records_by_name(const void* recordAsVoid1, const void* recordAsVoid2);

#endif
