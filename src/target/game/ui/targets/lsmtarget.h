#ifndef TARGET_GAME_UI_TARGETS_LSMTARGET_H
#define TARGET_GAME_UI_TARGETS_LSMTARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/tsupport.h"

class BString2;
class EVec2;

enum eLotShaderState
{
    eLotShaderState_none = 0,
    eLotShaderState_not_visible = 1,
    eLotShaderState_visible = 2,
    eLotShaderState_visible_highlight = 3,
    eLotShaderState_blocked = 4,
    eLotShaderState_blocked_highlight = 5,
    eLotShaderState_wrong_island = 6,

    eLotShaderState_cardinal
};

enum eMapState
{
    eMapState_map = 0,
    eMapState_legend = 1
};

enum eTikiState
{
    eTikiState_none = 0,
    eTikiState_unlit = 1,
    eTikiState_lit = 2
};

class LSMTarget : public UIObjectBase
{
public:
    static const int kNumIslands = 3;
    static const int kNumAnimFrames = 4;
    static const int kFirstIslandLastLot = kLotCrystalIsland - 1;
    static const int kSecondIslandLastLot = kLotHiddenLagoon - 1;
    static const int kLotCursorInset = 10;
    static const int kInfoFontSize = 12;
    static const int kInfoGadgetPadding = 96;
    static const int kInfoGadgetHeight = 50;
    static const int kInfoGadgetBkgPadding = 108;
    static const int kInfoGadgetBkgHeight = 62;
    static const int kInfoGadgetOpenMS = 100;
    static const int kInfoGadgetCloseMS = 125;
    static const int kInfoGadgetCloseDelay = 6;

    enum Island
    {
        kFirstIsland = 0,
        kSecondIsland = 1,
        kThirdIsland = 2
    };

    enum Direction
    {
        kDirectionLeft = -1,
        kDirectionNone = 0,
        kDirectionRight = 1
    };

public:
    struct LotRecord;
    struct LotRect
    {
        int lx;
        int ty;
        int rx;
        int by;
    };
    struct LotRecord
    {
        LotRecord()
        {
            visible = false;
            blocked = false;
            highlight = false;
            plumbbob = false;
            tiki = eTikiState_none;
            shaderState = eLotShaderState_none;
        }

        bool visible;
        bool blocked;
        bool highlight;
        bool plumbbob;
        eTikiState tiki;
        eLotShaderState shaderState;
    };

    virtual ~LSMTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    LSMTarget();
    void UpdateAllLotVisibility();
    void UpdateAllLotShaders();
    void ResetCursor();
    void SetCursor(unsigned int x, unsigned int y);
    bool UpdateStickDeflection();
    int GetLotAtCursor(EVec2& pt);
    bool IsValidLot(int lot);
    bool DoesIslandHaveVisibleLot(int island);
    int GetIslandFromLot(int lot);
    void GetLotCenterPoint(int lot, int& x, int& y);
    void SetupIslandText();
    EVec2 GetTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR, float fontSize);
    const unsigned short* GetLotName(int lot);
    void MakeTravelTimeMsg(BString2& msg);

    static LotRect m_LotRectTable[LotManager::kNumLots];
    static unsigned int m_wrongIslandShaderTable[LotManager::kNumLots];
    static unsigned int m_visibleShaderTable[LotManager::kNumLots];
    static unsigned int m_visibleHighlightShaderTable[LotManager::kNumLots];
    static unsigned int m_blockedShaderTable[LotManager::kNumLots];
    static unsigned int m_blockedHighlightShaderTable[LotManager::kNumLots];
    static unsigned int m_plumbbobShaderTable[kNumAnimFrames];
    static unsigned int m_litTikiShaderTable[kNumAnimFrames];
    static int m_islandCenterPointTable[kNumIslands][2];
    static int m_scrollTimeTable[kNumIslands][kNumIslands];

private:
    unsigned int m_filterId;
    LSMTarget::LotRecord* m_lots[LotManager::kNumLots];
    UIReflow m_reflow;
    UIStringGenerator m_shaderNameTable;
    UIStringGenerator m_tikiShaderNameTable;
    int m_lotHighlighted;
    int m_currentLot;
    int m_homeLot;
    int m_offsetX;
    int m_offsetY;
    int m_neighborId;
    int m_updateCounter;
    eMapState m_displayState;
    int m_currentIsland;
    int m_desiredIsland;
    bool m_tweenActive;
    bool m_infoTweenActive;
    bool m_infoTweenActive2;
    int m_displayInfoLot;
    int m_lastDisplayInfoLot;
    bool m_infoBoxOpen;
    int m_openBoxLength;
    int m_infoBoxCloseDelayCounter;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
    bool m_lotHightlightInitialized;
#if defined(EA_PLATFORM_REVOLUTION)
    int m_directionHighlighted;
#endif
    float m_CurrentXStickDeflection;
    float m_CurrentYStickDeflection;
    float m_StickDeflectionThreshold;
    int m_lastFireFrame;
};

#endif
