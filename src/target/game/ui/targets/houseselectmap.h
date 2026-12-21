#ifndef TARGET_GAME_UI_TARGETS_HOUSESELECTMAP_H
#define TARGET_GAME_UI_TARGETS_HOUSESELECTMAP_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "target/game/fader.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/simulator/qdata/objdefinition.h"

class EAnimController;
class ERAnim;
class ERC;
class ERCharacter;
class ERLevel;
class ERModel;
class ESimsCam;
class ISimInstance;
class ISimsObjectModel;

struct RandomLotInfo
{
    int nLotNumber;
    EVec3 cameraEye;
    EVec3 cameraTarget;
};

class CHouseSelectMap
{
public:
    static const float kFadeOutTime;
    static const float kFadeInTime;
    static const float s_fNextLotBaseWaitTime;

public:
    static RandomLotInfo s_lots[];

    CHouseSelectMap();
    ~CHouseSelectMap();
    void DeallocateCurrentLot();
    void DeallocateNextLot();
    void Reset();
    void ResetToNextLot();
    void Update();
    bool UpdateLoad();
    void UpdateController();
    void UpdateNextLotLoad();
    void Draw(ERC* prc);
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void PauseSlideshow() { m_bNextLotCountdownPaused = true; }
    void UnpauseSlideshow() { m_bNextLotCountdownPaused = false; }

private:
    ESimsCam* m_pCamera;
    int m_nNumChooseableLots;
    int m_nRandomLotIndex;
    ERLevel* m_pWorldBg;
    unsigned int m_nLevelID;
    GameTime m_currentTime;
    ERModel* m_pWorldSceneryModel;
    ERAnim* m_pWorldSceneryAnim;
    ERCharacter* m_pWorldSceneryChar;
    ISimInstance* m_pWorldSceneryInstance;
    ISimsObjectModel* m_pWorldSimObjModel;
    ObjAnimDef m_worldSceneryObjAnimDef;
    EAnimController* m_pAC;
    float m_timeInHours;
    float m_timeScale;
    float m_dt;
    unsigned int m_nLotDatasetID;
    bool m_bAnimateEnable;
    bool m_bWaitingForWorldLoad;
    bool m_bWaitingForDatasetLoad;
    int m_nNextLoadState;
    float m_fNextLotWaitTime;
    int m_nNextRandomLotIndex;
    ERLevel* m_pNextWorldBg;
    unsigned int m_nNextLevelID;
    unsigned int m_nNextLotDatasetID;
    Fader m_fader;
    bool m_bWaitingForNextWorldLoad;
    bool m_bWaitingForNextDatasetLoad;
    bool m_bNextLotCountdownPaused;
};

#endif
