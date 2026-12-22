#include "target/game/memorymeterwin.h"
#include "target/game/panelstateman.h"

static const int kStructureOverhead = 3930;
static const int kMaxCheapStructures = 90;
static const int kExtraStructureOverhead = 11790;

static const float kBaseRamKB = 400.0f;
static const float kBaseObjects = 40.0f;
static const float kBaseNodes = 200.0f;

static const float kFullRamKB = 1100.0f;
static const float kFullObjects = 300.0f;
static const float kFullNodes = 600.0f;

static const float kSecondWeightShare = 0.3f;
static const float kThirdWeightShare = 0.1f;

EMemoryMeterWin::EMemoryMeterWin()
    : m_curPercent(0.0f)
    , m_totalRamWeight(0.0f)
    , m_totalRam(0)
    , m_totalWeight(0.0f)
    , m_totalObjects(0)
    , m_totalNodesWeight(0.0f)
    , m_totalNodes(0)
    , m_totalStructures(0)
    , m_skip(false)
{ Init(); }

EMemoryMeterWin::~EMemoryMeterWin() { Reset(); }

void EMemoryMeterWin::Init() {}

void EMemoryMeterWin::Reset() {}

void EMemoryMeterWin::SetState(Panelstateman::Panelstate) { PollMemoryLevels(); }

void EMemoryMeterWin::PollMemoryLevels()
{
    float uniqueObjects;
    float totalObjects;
    float totalStructureObjects;
    float totalNodes;
    float totalRam;

    if (m_skip)
    {
        return;
    }
    if (!_globals._pCurHouse)
    {
        return;
    }
    if (!_globals._pCurHouse->m_pObjectMan)
    {
        return;
    }

    _globals._pCurHouse->m_pObjectMan->CountObjects(uniqueObjects, totalObjects, totalNodes, totalStructureObjects,
                                                    totalRam);
    if (_globals._pCurHouse && _globals._pCurHouse->GetERModel())
    {
        totalRam += _globals._pCurHouse->GetERModel()->GetResSize();
    }

    int totalStructureOverhead = (int)totalStructureObjects * kStructureOverhead;
    if (totalStructureObjects > (float)kMaxCheapStructures)
    {
        totalStructureOverhead += ((int)totalStructureObjects - kMaxCheapStructures) * kExtraStructureOverhead;
    }
    totalRam = (totalRam + totalStructureOverhead) / 1024.0f - kBaseRamKB;
    if (totalRam < 0.0f)
    {
        totalRam = 0.0f;
    }
    m_totalRamWeight = totalRam / kFullRamKB;
    m_totalRam = (int)(0.5f + totalRam);

    totalObjects -= kBaseObjects;
    if (totalObjects < 0.0f)
    {
        totalObjects = 0.0f;
    }
    m_totalWeight = totalObjects / kFullObjects;
    m_totalObjects = (int)(0.5f + totalObjects);

    totalNodes -= kBaseNodes;
    if (totalNodes < 0.0f)
    {
        totalNodes = 0.0f;
    }
    m_totalNodesWeight = totalNodes / kFullNodes;
    m_totalNodes = 0.5f + totalNodes;
    m_totalStructures = totalStructureObjects;

    float largest = m_totalRamWeight;
    float nextLargest = m_totalWeight;
    float smallest = m_totalNodesWeight;
    if (smallest > nextLargest)
    {
        float t = smallest;
        smallest = nextLargest;
        nextLargest = t;
    }
    if (nextLargest > largest)
    {
        float t = largest;
        largest = nextLargest;
        nextLargest = t;
    }
    if (smallest > nextLargest)
    {
        float t = smallest;
        smallest = nextLargest;
        nextLargest = t;
    }

    m_curPercent = largest + kSecondWeightShare * nextLargest;
    m_curPercent += kThirdWeightShare * smallest;
    m_calcPercent = m_curPercent;

    if (m_curPercent < 0.0f)
    {
        m_curPercent = 0.0f;
    }
    if (m_curPercent > 1.0f)
    {
        m_curPercent = 1.0f;
    }
}

bool EMemoryMeterWin::TestPlacementCostOK(int a, int b, int c)
{
    if (!_globals._pCurHouse)
    {
        return false;
    }
    if (!_globals._pCurHouse->m_pObjectMan)
    {
        return false;
    }

    float totalRam = (float)m_totalRam + (float)c;
    float totalObjects = (float)m_totalObjects + (float)a;
    float totalNodes = (float)m_totalNodes + b;
    int totalStructures = m_totalStructures + a;

    int totalStructureOverhead = 0;
    if (totalStructures > kMaxCheapStructures)
    {
        int overlimit = totalStructures - kMaxCheapStructures;
        if (overlimit > a)
        {
            overlimit = a;
        }
        totalStructureOverhead = overlimit * kExtraStructureOverhead;
    }
    totalRam += totalStructureOverhead / 1024;

    float totalRamWeight = totalRam / kFullRamKB;
    float totalWeight = totalObjects / kFullObjects;
    float totalNodesWeight = totalNodes / kFullNodes;

    float largest = totalRamWeight;
    float nextLargest = totalWeight;
    float smallest = totalNodesWeight;
    if (smallest > nextLargest)
    {
        float t = smallest;
        smallest = nextLargest;
        nextLargest = t;
    }
    if (nextLargest > largest)
    {
        float t = largest;
        largest = nextLargest;
        nextLargest = t;
    }
    if (smallest > nextLargest)
    {
        float t = smallest;
        smallest = nextLargest;
        nextLargest = t;
    }

    float curPercent = largest + kSecondWeightShare * nextLargest;
    return curPercent + kThirdWeightShare * smallest < 1.0f;
}
