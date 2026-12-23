#ifndef TARGET_GAME_SIMULATOR_CORE_ROUTING_H
#define TARGET_GAME_SIMULATOR_CORE_ROUTING_H

#include "target/game/simulator/utility/irect.h"
#include "target/game/simulator/core/penaltyrect.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class ASTNode;
class CCollisionGrid;
class IPoint;
class IRect;
class PenaltyRect;
struct RoutingParams;
class SpacePartition;

class ASTNode
{
public:
    int operator==(const ASTNode& o) const { return goalNumber == o.goalNumber && rectNumber == o.rectNumber; }

    ASTNode(int a, int b, int c) : goalNumber(a), rectNumber(b), succCount(-1), succTableIndex(-1), penalty(c) {}

    int goalNumber;
    int rectNumber;
    int succCount;
    int succTableIndex;
    int penalty;
    IPoint entry;
    int parent;
    float f;
    float g;
    float h;
};

class ASTNodeRefList : public eastl::vector<int, eastl::allocator>
{
public:
    void RemoveValue(int val)
    {
        for (int* i = begin(); i != end(); ++i)
        {
            if (val == *i)
            {
                erase(i);
                return;
            }
        }
    }
    bool ContainsValue(int val) const
    {
        for (const int* i = begin(); i != end(); ++i)
        {
            if (val == *i)
            {
                return true;
            }
        }
        return false;
    }
};

struct RoutingParams
{
    RoutingParams();

    eastl::vector<PenaltyRect, eastl::allocator>* goalList;
    eastl::vector<PenaltyRect, eastl::allocator>* partition1;
    eastl::vector<PenaltyRect, eastl::allocator>* partition2;
    IPoint begin;
    bool routeNearDest;
    int nearDestDistance;
    bool useRealDistance;
    bool limitFreeRectRatio;
    int maxFreeRectRatio;
    bool limitFreeRectSize;
    int maxFreeRectSize;
    int defaultPenalty;
    bool smooth;
    CCollisionGrid* m_CollisionGrid;
};

class SpacePartition
{
public:
    void FindInterfaceRect(int n1, int n2, IRect* outRect);
    void FindInterfaceRect(const ASTNode* n1, const ASTNode* n2, IRect* outRect);
    IPoint FindInterfacePoint(const ASTNode* n1, const ASTNode* n2);
    SpacePartition();
    int GetIntersectingFreeRect(const IRect* r);
    const PenaltyRect* GetIntersectingPartitionRect(const IRect* r);
    ASTNode* GetNode(int n);
    float EstimateDistanceToGoal(int n);
    float MeasureDistance(int parent, int child, IPoint* foundEntryPoint);
    void GetTerminals(int* start, int* goal);
    int CountSuccessors(int n);
    int GetNthSuccessor(int n, int succIndex);
    void Clear();
    void Deallocate();
    bool ExpandRect(PenaltyRect* prect);
    void BuildSpatialSuccessorList(int parent);
    void Init(const RoutingParams* params);

private:
    const RoutingParams* fParams;
    eastl::vector<PenaltyRect, eastl::allocator>* fPartition1;
    eastl::vector<PenaltyRect, eastl::allocator>* fPartition2;
    eastl::vector<PenaltyRect, eastl::allocator> fFree;
    CCollisionGrid* m_CollisionGrid;
    ASTNodeRefList fPreGoalNodes;
    ASTNodeRefList fPostStartNodes;
    ASTNodeRefList fSuccessorTable;
    eastl::vector<ASTNode, eastl::allocator> fNodeList;
};

class Path
{
public:
    enum PathStage
    {
        kPathStageNone = -1,
        kPathStageComplete = 0,
        kPathStageSearch = 1,
        kPathStageSmooth = 2
    };

    bool InitAST();
    bool OpenANode();
    bool DoOneSmooth();
    void InitPath(const RoutingParams* params);
    int FindSmallestOpenNode();
    static void DeallocateAllPathData();
    void ClearPath();
    const eastl::vector<IPoint, eastl::allocator>& GetFinalPath() const { return fFinalPath; }
    void AdvancePath();
    int GetIterations() const { return fIterations; }
    int GetChosenGoal() const { return fChosenGoal; }
    Path() : fParams(NULL), fPathStage(kPathStageNone) {}

    bool PathComplete() const { return fPathStage == kPathStageComplete; }

    static SpacePartition fSpacePartition;

private:
    const RoutingParams* fParams;
    ASTNodeRefList fReverseNodePath;
    ASTNodeRefList fSpatialNodePath;
    eastl::vector<IPoint, eastl::allocator> fFinalPath;
    int fPathStage;
    int fIterations;
    ASTNodeRefList fOpenNodes;
    ASTNodeRefList fClosedNodes;
    int fStartNode;
    int fGoalNode;
    int fCurNode;
    int fChosenGoal;
    int fSmoothCount;
};

inline RoutingParams::RoutingParams() : goalList(NULL), partition1(NULL), partition2(NULL), m_CollisionGrid(NULL) {}

inline void Path::AdvancePath()
{
    if (fPathStage == kPathStageSearch)
    {
        fIterations++;
        if (OpenANode())
        {
            if (fParams->smooth)
            {
                fPathStage = kPathStageSmooth;
            }
            else
            {
                fPathStage = kPathStageComplete;
            }
        }
    }
    else if (fPathStage == kPathStageSmooth)
    {
        fIterations++;
        if (DoOneSmooth())
        {
            fPathStage = kPathStageComplete;
        }
    }
}

inline void Path::ClearPath()
{
    fSpacePartition.Clear();
    fReverseNodePath.erase(fReverseNodePath.begin(), fReverseNodePath.end());
    fSpatialNodePath.erase(fSpatialNodePath.begin(), fSpatialNodePath.end());
    fFinalPath.erase(fFinalPath.begin(), fFinalPath.end());
    fPathStage = kPathStageNone;
}

#endif
