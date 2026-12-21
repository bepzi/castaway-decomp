#ifndef TARGET_GAME_UI_TARGETS_RSPTARGET_H
#define TARGET_GAME_UI_TARGETS_RSPTARGET_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/core/uibase.h"

class ERShader;
class Neighbor;
class RSPRecord;
class cXPerson;

class RSPRecord
{
public:
    RSPRecord() : guid(0), pNeighbor(NULL), shader(NULL), relValue(0), bIsMarried(false), distance(0) {}

    unsigned int guid;
    Neighbor* pNeighbor;
    ERShader* shader;
    int relValue;
    bool bIsMarried;
    int distance;
    BString2 firstName;
    BString2 lastName;
};

class RSPTarget : public UIObjectBase
{
public:
    virtual ~RSPTarget();
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    bool IsRelationshipSidePanelDisplayed() { return m_displayState; }
    RSPTarget();
    void UpdateRelationshipSidePanel();
    void ShowRelationshipSidePanel();
    bool HideRelationshipSidePanel();
    bool IsRelationshipSidePanelActive();
    void SetTextButtonPressed(bool);
    void RefreshRelationships();
    void RelationshipChangeOccured();

private:
    bool m_RSPLoaded;
    bool m_RSPActive;
    bool m_displayState;
    bool m_textButtonPressed;
    bool m_textPanelVisible;
    RSPRecord* m_records;
    int m_recordCount;
    int m_displayCount;
    bool m_updateImmediately;
    float m_updateCountDownTimer;
    float m_dtAccumulation;
    cXPerson* m_lastSelectedSim;
    int m_socialHighlight;
};

int sort_records_by_distance(const void* recordAsVoid1, const void* recordAsVoid2);
int sort_records_by_relationship(const void* a, const void* b);

#endif
