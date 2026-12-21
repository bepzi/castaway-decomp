#ifndef TARGET_GAME_MEMORYMETERWIN_H
#define TARGET_GAME_MEMORYMETERWIN_H

#include "target/game/panelstateman.h"

class EMemoryMeterWin : public Panelstateman
{
public:
    virtual ~EMemoryMeterWin();
    virtual void SetState(Panelstateman::Panelstate);
    virtual void SetEvent(Panelstateman::PanelEvent, unsigned int) {}
    void SkipPollMemoryLevels(bool skip) { m_skip = skip; }
    EMemoryMeterWin();
    void Init();
    void Reset();
    void PollMemoryLevels();
    bool TestPlacementCostOK(int a, int b, int c);

    float m_curPercent;
    float m_calcPercent;

private:
    float m_totalRamWeight;
    int m_totalRam;
    float m_totalWeight;
    int m_totalObjects;
    float m_totalNodesWeight;
    int m_totalNodes;
    int m_totalStructures;
    bool m_skip;
};

#endif
