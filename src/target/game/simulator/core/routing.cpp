#include "target/game/simulator/core/routing.h"
#include "common/base/core/e_debug.h"
#include <limits.h>

enum TerminalNode
{
    kStartNode = 0,
    kGoalNode = 1
};

enum RectEdge
{
    kRectEdgeTop = 0,
    kRectEdgeRight = 1,
    kRectEdgeBottom = 2,
    kRectEdgeLeft = 3
};

static const int kNumRectSides = 4;
static const int kMaxExpandIterations = 200;
static const int kDefaultFlateSize = 32;
static const int kMaxBumpValue = 100;

SpacePartition Path::fSpacePartition;

PenaltyRect::PenaltyRect(IRect* r, int penalty)
{
    bounds = *r;
    this->penalty = penalty;
}

PenaltyRect::PenaltyRect(int l, int t, int r, int b, int penalty)
{
    bounds.left = l;
    bounds.right = r;
    bounds.top = t;
    bounds.bottom = b;
    this->penalty = penalty;
}

int FindIntersectingRect(const IRect* r, const eastl::vector<PenaltyRect, eastl::allocator>* partition)
{
    for (const PenaltyRect* i = partition->begin(); i != partition->end(); i++)
    {
        if (r->top < i->bounds.bottom && r->bottom > i->bounds.top && r->left < i->bounds.right &&
            r->right > i->bounds.left)
        {
            return i - partition->begin();
        }
    }
    return -1;
}

void SpacePartition::FindInterfaceRect(int n1, int n2, IRect* outRect)
{
    ASTNode* node1 = GetNode(n1);
    ASTNode* node2 = GetNode(n2);
    if (node1 == NULL || node2 == NULL)
    {
        outRect->Set(0, 0, 0, 0);
    }
    else
    {
        FindInterfaceRect(node1, node2, outRect);
    }
}

void SpacePartition::FindInterfaceRect(const ASTNode* n1, const ASTNode* n2, IRect* outRect)
{
    *outRect = fFree[n1->rectNumber].bounds;
    IRect tem(fFree[n2->rectNumber].bounds);
    tem.Inflate(1, 1);
    outRect->Inflate(1, 1);
    outRect->Intersect(&tem, outRect);
}

IPoint SpacePartition::FindInterfacePoint(const ASTNode* n1, const ASTNode* n2)
{
    IPoint i;
    IRect tem;
    FindInterfaceRect(n1, n2, &tem);
    i.x = (tem.right + tem.left) / 2;
    i.y = (tem.bottom + tem.top) / 2;
    return i;
}

SpacePartition::SpacePartition() {}

int SpacePartition::GetIntersectingFreeRect(const IRect* r)
{
    for (const PenaltyRect* i = fFree.begin(); i != fFree.end(); ++i)
    {
        if (r->top < i->bounds.bottom && r->bottom > i->bounds.top && r->left < i->bounds.right &&
            r->right > i->bounds.left)
        {
            return i - fFree.begin();
        }
    }
    return -1;
}

const PenaltyRect* SpacePartition::GetIntersectingPartitionRect(const IRect* r)
{
    static bool use_grid = true;
    PenaltyRect* final_rect;
    if (use_grid)
    {
        return fParams->m_CollisionGrid->GetIntersectingRect(r);
    }

    const PenaltyRect* found = NULL;
    for (const PenaltyRect* i = fPartition1->begin(); i != fPartition1->end(); ++i)
    {
        if (r->top < i->bounds.bottom && r->bottom > i->bounds.top && r->left < i->bounds.right &&
            r->right > i->bounds.left)
        {
            found = i;
            if (i->penalty == INT_MAX)
            {
                final_rect = (PenaltyRect*)i;
                return final_rect;
            }
        }
    }

    if (fPartition2 == NULL)
    {
        return found;
    }

    for (const PenaltyRect* i = fPartition2->begin(); i != fPartition2->end(); ++i)
    {
        if (r->top < i->bounds.bottom && r->bottom > i->bounds.top && r->left < i->bounds.right &&
            r->right > i->bounds.left)
        {
            found = i;
            if (i->penalty == INT_MAX)
            {
                final_rect = (PenaltyRect*)i;
                return final_rect;
            }
        }
    }

    return found;
}

ASTNode* SpacePartition::GetNode(int n)
{
    if (n < 0 || n >= fNodeList.size())
    {
        return NULL;
    }
    return &fNodeList[n];
}

float SpacePartition::EstimateDistanceToGoal(int n)
{
    const IRect* goalRect;
    if (n == kStartNode || n == kGoalNode)
    {
        return 0.0f;
    }

    ASTNode* node = GetNode(n);
    if (node == NULL)
    {
        return 0.0f;
    }

    if (node->goalNumber < 0 || node->goalNumber >= fParams->goalList->size())
    {
        return 0.0f;
    }
    if (node->rectNumber < 0 || node->rectNumber >= fFree.size())
    {
        return 0.0f;
    }

    goalRect = &(*fParams->goalList)[node->goalNumber].bounds;
    float delx = (goalRect->left + goalRect->right) / 2 - node->entry.x;
    float dely = (goalRect->top + goalRect->bottom) / 2 - node->entry.y;
    return fastsqrtf(delx * delx + dely * dely);
}

float SpacePartition::MeasureDistance(int parent, int child, IPoint* foundEntryPoint)
{
    ASTNode* n = GetNode(parent);
    ASTNode* s = GetNode(child);
    const PenaltyRect* goal;
    if (n == NULL || s == NULL)
    {
        return 0.0f;
    }

    if (parent == kStartNode)
    {
        if (s->goalNumber < 0 || s->goalNumber >= fParams->goalList->size())
        {
            return 0.0f;
        }

        goal = &(*fParams->goalList)[s->goalNumber];
        *foundEntryPoint = n->entry;
        return goal->penalty;
    }

    if (child == kGoalNode)
    {
        return 0.0f;
    }

    if (n->rectNumber == s->rectNumber)
    {
        *foundEntryPoint = n->entry;
    }
    else
    {
        *foundEntryPoint = FindInterfacePoint(n, s);
    }

    float xdel = foundEntryPoint->x - n->entry.x;
    float ydel = foundEntryPoint->y - n->entry.y;
    float dist = fastsqrtf(xdel * xdel + ydel * ydel);
    return (1.0f + dist) * ((n->penalty + s->penalty + 2) >> 1);
}

void SpacePartition::GetTerminals(int* start, int* goal)
{
    *start = kStartNode;
    *goal = kGoalNode;
}

int SpacePartition::CountSuccessors(int n)
{
    ASTNode* node = GetNode(n);
    if (node == NULL)
    {
        return 0;
    }

    if (node->succCount == -1)
    {
        node->succCount = 0;
        node->succTableIndex = fSuccessorTable.size();

        if (n == kStartNode)
        {
            for (const int* i = fPostStartNodes.begin(); i != fPostStartNodes.end(); ++i)
            {
                if (*i != -1)
                {
                    fSuccessorTable.push_back(*i);
                    node->succCount++;
                }
            }
        }
        else if (n != kGoalNode)
        {
            BuildSpatialSuccessorList(n);
            node = GetNode(n);

            if (fPreGoalNodes.ContainsValue(n))
            {
                node->succCount++;
                fSuccessorTable.push_back(kGoalNode);
            }

            if (fPostStartNodes.ContainsValue(n))
            {
                for (const int* i = fPreGoalNodes.begin(); i != fPreGoalNodes.end(); ++i)
                {
                    if (*i == -1)
                    {
                        continue;
                    }

                    ASTNode* preGoalNode = GetNode(*i);
                    if (preGoalNode != NULL && preGoalNode->rectNumber == node->rectNumber &&
                        preGoalNode->goalNumber == node->goalNumber)
                    {
                        node->succCount++;
                        fSuccessorTable.push_back(*i);
                    }
                }
            }
        }
    }

    return node->succCount;
}

int SpacePartition::GetNthSuccessor(int n, int succIndex)
{
    int numSucc = CountSuccessors(n);
    if (succIndex < 0 || succIndex >= numSucc)
    {
        return -1;
    }

    ASTNode* node = GetNode(n);
    if (node == NULL)
    {
        return -1;
    }

    int tableIndex = node->succTableIndex + succIndex;
    if (tableIndex >= 0)
    {
        fSuccessorTable.size();
    }
    return fSuccessorTable[tableIndex];
}

void SpacePartition::Clear()
{
    fFree.clear();
    fNodeList.clear();
    fPreGoalNodes.clear();
    fPostStartNodes.clear();
    fSuccessorTable.clear();
}

void SpacePartition::Deallocate()
{
    {
        eastl::vector<PenaltyRect, eastl::allocator> temp;
        temp.swap(fFree);
    }
    {
        eastl::vector<ASTNode, eastl::allocator> temp;
        temp.swap(fNodeList);
    }
    {
        eastl::vector<int, eastl::allocator> temp;
        temp.swap(fPreGoalNodes);
    }
    {
        eastl::vector<int, eastl::allocator> temp;
        temp.swap(fPostStartNodes);
    }
    {
        eastl::vector<int, eastl::allocator> temp;
        temp.swap(fSuccessorTable);
    }
}

static bool IsRectInside(const IRect* a, const IRect* b)
{
    if (b == NULL)
        return true;
    if (a->left >= b->left && a->right <= b->right && a->top >= b->top && a->bottom <= b->bottom)
        return true;
    return false;
}

bool SpacePartition::ExpandRect(PenaltyRect* prect)
{
    int expCnt;
    int empCnt;
    IRect origExp(prect->bounds);
    int flates[kNumRectSides];
    int maxSize = fParams->maxFreeRectSize;
    int iterations = kMaxExpandIterations;

    if (fParams->limitFreeRectSize)
    {
        if (prect->bounds.right - prect->bounds.left > maxSize || prect->bounds.bottom - prect->bounds.top > maxSize)
        {
            return false;
        }
    }

    const PenaltyRect* startPart = GetIntersectingPartitionRect(&prect->bounds);
    if ((startPart && startPart->penalty == INT_MAX) || GetIntersectingFreeRect(&prect->bounds) != -1)
    {
        return false;
    }

    const IRect* maxBounds = NULL;
    if (startPart)
        maxBounds = &startPart->bounds;

    int flateSize;
    if (fParams->limitFreeRectSize)
    {
        flateSize = maxSize / 4;
        if (flateSize < 1)
            flateSize = 1;
    }
    else
    {
        flateSize = kDefaultFlateSize;
    }

    flates[3] = flateSize;
    flates[2] = flateSize;
    flates[1] = -flateSize;
    flates[0] = -flateSize;

    expCnt = 0;
    empCnt = 0;
    int* iexp = &prect->bounds.top;
    while (empCnt < kNumRectSides)
    {
        if (flates[expCnt] != 0)
        {
            empCnt = 0;
            iexp[expCnt] += flates[expCnt];
            if (fParams->limitFreeRectSize)
            {
                if (prect->bounds.right - prect->bounds.left > maxSize ||
                    prect->bounds.bottom - prect->bounds.top > maxSize)
                {
                    iexp[expCnt] -= flates[expCnt];
                    flates[expCnt] /= 2;
                    continue;
                }
            }

            const PenaltyRect* part = GetIntersectingPartitionRect(&prect->bounds);
            if (part != startPart || (part && part->penalty == INT_MAX) ||
                GetIntersectingFreeRect(&prect->bounds) != -1 || !IsRectInside(&prect->bounds, maxBounds))
            {
                iexp[expCnt] -= flates[expCnt];
                flates[expCnt] /= 2;
                continue;
            }
        }
        else
        {
            empCnt++;
        }

        iterations--;
        expCnt = (expCnt + 1) & (kNumRectSides - 1);
        if (iterations == 0)
            break;
    }

    if (fParams->limitFreeRectRatio)
    {
        int w = prect->bounds.right - prect->bounds.left;
        int h = prect->bounds.bottom - prect->bounds.top;
        IRect newExp(prect->bounds);

        if (w > h)
        {
            float ratio = (float)w / h;
            if (ratio > fParams->maxFreeRectRatio)
            {
                int nw = h * fParams->maxFreeRectRatio;
                newExp.right = newExp.left + nw;
                newExp.Offset((origExp.right + origExp.left) / 2 - (newExp.left + nw / 2), 0);
                if (newExp.left < prect->bounds.left)
                {
                    newExp.Offset(-newExp.left + prect->bounds.left, 0);
                }
                else if (newExp.right > prect->bounds.right)
                {
                    newExp.Offset(-newExp.right + prect->bounds.right, 0);
                }
            }
        }
        else
        {
            float ratio = (float)h / w;
            if (ratio > fParams->maxFreeRectRatio)
            {
                int nh = w * fParams->maxFreeRectRatio;
                newExp.bottom = newExp.top + nh;
                newExp.Offset(0, (origExp.bottom + origExp.top) / 2 - (newExp.top + nh / 2));
                if (newExp.top < prect->bounds.top)
                {
                    newExp.Offset(0, -newExp.top + prect->bounds.top);
                }
                else if (newExp.bottom > prect->bounds.bottom)
                {
                    newExp.Offset(0, -newExp.bottom + prect->bounds.bottom);
                }
            }
        }

        prect->bounds = newExp;
    }

    if (prect->bounds.left >= prect->bounds.right || prect->bounds.top >= prect->bounds.bottom)
    {
        return false;
    }
    return true;
}

void SpacePartition::BuildSpatialSuccessorList(int parent)
{
    ASTNodeRefList& succTab = fSuccessorTable;
    int curEdge = 0;
    ASTNode* p = GetNode(parent);
    if (p == NULL)
    {
        return;
    }

    E_ASSERT(p->rectNumber >= 0 && p->rectNumber < fFree.size());
    PenaltyRect baseNode(fFree[p->rectNumber]);

    PenaltyRect seed(&baseNode.bounds, 0);
    seed.bounds.right = seed.bounds.left + 1;
    seed.bounds.top--;
    seed.bounds.bottom = seed.bounds.top + 1;

    while (curEdge < kNumRectSides)
    {
        int successorNode = -1;
        IRect obstacle;
        const PenaltyRect* part = GetIntersectingPartitionRect(&seed.bounds);
        if (part && part->penalty == INT_MAX)
        {
            obstacle = part->bounds;
        }
        else
        {
            int freeRectNum = GetIntersectingFreeRect(&seed.bounds);
            if (freeRectNum == -1)
            {
                PenaltyRect prect(seed);
                E_ASSERT(prect.bounds.IsEmpty());
                if (ExpandRect(&prect))
                {
                    prect.penalty = part ? part->penalty : fParams->defaultPenalty;
                    fFree.push_back(prect);
                    freeRectNum = fFree.size() - 1;
                }
                else
                {
                    ExpandRect(&prect);
                }
            }

            ASTNode newNode(p->goalNumber, freeRectNum, fFree[freeRectNum].penalty);
            ASTNode* i = fNodeList.begin();
            for (; i != fNodeList.end(); ++i)
            {
                if (*i == newNode)
                {
                    successorNode = i - fNodeList.begin();
                    break;
                }
            }

            if (successorNode == -1)
            {
                fNodeList.push_back(newNode);
                successorNode = fNodeList.size() - 1;
                p = GetNode(parent);
            }

            obstacle = fFree[fNodeList[successorNode].rectNumber].bounds;
        }

        if (successorNode != -1)
        {
            succTab.push_back(successorNode);
            p->succCount++;
        }

        switch (curEdge % kNumRectSides)
        {
            case kRectEdgeTop:
                if (seed.bounds.right <= baseNode.bounds.right && obstacle.right < baseNode.bounds.right)
                {
                    seed.bounds.Offset(obstacle.right - seed.bounds.left, 0);
                }
                else
                {
                    seed.bounds.Offset(baseNode.bounds.right - seed.bounds.left, 1);
                    curEdge++;
                }
                break;

            case kRectEdgeRight:
                if (seed.bounds.bottom <= baseNode.bounds.bottom && obstacle.bottom < baseNode.bounds.bottom)
                {
                    seed.bounds.Offset(0, obstacle.bottom - seed.bounds.top);
                }
                else
                {
                    seed.bounds.Offset(-1, baseNode.bounds.bottom - seed.bounds.top);
                    curEdge++;
                }
                break;

            case kRectEdgeBottom:
                if (seed.bounds.left >= baseNode.bounds.left && obstacle.left > baseNode.bounds.left)
                {
                    seed.bounds.Offset(obstacle.left - seed.bounds.left - 1, 0);
                }
                else
                {
                    seed.bounds.Offset(baseNode.bounds.left - seed.bounds.left - 1, -1);
                    curEdge++;
                }
                break;

            case kRectEdgeLeft:
                if (seed.bounds.top >= baseNode.bounds.top && obstacle.top > baseNode.bounds.top)
                {
                    seed.bounds.Offset(0, obstacle.top - seed.bounds.top - 1);
                }
                else
                {
                    seed.bounds.Offset(1, baseNode.bounds.top - seed.bounds.top - 1);
                    curEdge++;
                }
                break;
        }
    }
}

bool Path::InitAST()
{
    fOpenNodes.erase(fOpenNodes.begin(), fOpenNodes.end());
    fClosedNodes.erase(fClosedNodes.begin(), fClosedNodes.end());
    fSpacePartition.GetTerminals(&fStartNode, &fGoalNode);

    ASTNode* start = fSpacePartition.GetNode(fStartNode);
    start->entry = fParams->begin;
    start->h = fSpacePartition.EstimateDistanceToGoal(fStartNode);
    start->g = 0.0f;
    start->f = start->h;
    start->parent = -1;

    fCurNode = fStartNode;
    fOpenNodes.push_back(fStartNode);
    return true;
}

bool Path::OpenANode()
{
    if (fCurNode == fGoalNode)
    {
        for (;;)
        {
            if (fCurNode == -1)
                break;
            fReverseNodePath.push_back(fCurNode);
            ASTNode* cur = fSpacePartition.GetNode(fCurNode);
            fCurNode = cur->parent;
            if (fChosenGoal == -1 && cur->goalNumber != -1)
            {
                fChosenGoal = cur->goalNumber;
            }
        }

        int ct;
        int lastRect = -1;
        for (ct = fReverseNodePath.size() - 1; ct >= 0; ct--)
        {
            int nr = fReverseNodePath[ct];
            const ASTNode* node = fSpacePartition.GetNode(nr);
            if (node->rectNumber != -1 && node->rectNumber != lastRect)
            {
                fSpatialNodePath.push_back(nr);
                lastRect = node->rectNumber;
            }
        }

        for (ct = 0; ct < fSpatialNodePath.size(); ct++)
        {
            const ASTNode* n1 = fSpacePartition.GetNode(fSpatialNodePath[ct]);
            fFinalPath.push_back(n1->entry);
        }

        if (fSpatialNodePath.size() != 0 && !fParams->routeNearDest)
        {
            int finalNodeRef = fReverseNodePath[1];
            ASTNode* finalNode = fSpacePartition.GetNode(finalNodeRef);
            int goalNumber = finalNode->goalNumber;
            E_ASSERT(goalNumber >= 0 && goalNumber < fParams->goalList->size());
            IRect goalRect((*fParams->goalList)[goalNumber].bounds);

            IPoint center;
            center.x = (goalRect.left + goalRect.right) / 2;
            center.y = (goalRect.top + goalRect.bottom) / 2;
            fFinalPath.push_back(center);
        }

        return true;
    }

    int numSuccessors = fSpacePartition.CountSuccessors(fCurNode);
    for (int i = 0; i < numSuccessors; i++)
    {
        int succ = fSpacePartition.GetNthSuccessor(fCurNode, i);
        ASTNode* s = fSpacePartition.GetNode(succ);
        IPoint newEntry;
        float dist = fSpacePartition.MeasureDistance(fCurNode, succ, &newEntry);
        const ASTNode* n = fSpacePartition.GetNode(fCurNode);
        float newg = n->g + dist;

        if (fClosedNodes.ContainsValue(succ))
        {
            if (newg >= s->g)
                continue;
            fClosedNodes.RemoveValue(succ);
        }

        if (fOpenNodes.ContainsValue(succ))
        {
            if (newg >= s->g)
                continue;
        }
        else
        {
            fOpenNodes.push_back(succ);
        }

        s->g = newg;
        s->entry = newEntry;
        s->h = fSpacePartition.EstimateDistanceToGoal(succ);
        s->f = s->g + s->h;
        s->parent = fCurNode;
    }

    fOpenNodes.RemoveValue(fCurNode);
    fClosedNodes.push_back(fCurNode);
    if (fOpenNodes.size() == 0)
        return true;

    fCurNode = FindSmallestOpenNode();
    return false;
}

static inline float Distance2(const IPoint& a, const IPoint& b)
{
    float xdel = a.x - b.x;
    float ydel = a.y - b.y;
    return fastsqrtf(xdel * xdel + ydel * ydel);
}

static inline float Distance3(const IPoint& a, const IPoint& b, const IPoint& c)
{ return Distance2(a, b) + Distance2(b, c); }

static bool EvalPoint(const IPoint& a, const IPoint& b, const IPoint& c, IPoint* bestPt, float* bestDist)
{
    float tem = Distance3(a, b, c);
    if (tem < *bestDist)
    {
        *bestDist = tem;
        *bestPt = b;
        return true;
    }
    return false;
}

bool Path::DoOneSmooth()
{
    int numNodes = fSpatialNodePath.size();
    int somethingMoved = 0;
    int bumpValue;
    if (numNodes < 2)
        return true;

    int numPoints = fFinalPath.size();
    do
    {
        bumpValue = kMaxBumpValue / ((fSmoothCount + 1) * (fSmoothCount + 1));
        if (bumpValue < 1)
            bumpValue = 1;

        for (int ct = 1; ct < numNodes; ct++)
        {
            IRect irect;
            IPoint a;
            IPoint b;
            IPoint c;
            IPoint bestPt;
            fSpacePartition.FindInterfaceRect(fSpatialNodePath[ct - 1], fSpatialNodePath[ct], &irect);

            a = fFinalPath[ct - 1];
            b = fFinalPath[ct];
            if (ct + 1 < numPoints)
            {
                c = fFinalPath[ct + 1];
            }
            else
            {
                c = b;
            }

            float bestDist = Distance3(a, b, c);
            bestPt = b;

            if (irect.right - irect.left > 2)
            {
                b = fFinalPath[ct];
                if (b.x < irect.right - bumpValue)
                {
                    b.x += bumpValue;
                    somethingMoved += EvalPoint(a, b, c, &bestPt, &bestDist);
                }

                b = fFinalPath[ct];
                if (b.x > irect.left + bumpValue)
                {
                    b.x -= bumpValue;
                    somethingMoved += EvalPoint(a, b, c, &bestPt, &bestDist);
                }
            }

            if (irect.bottom - irect.top > 2)
            {
                b = fFinalPath[ct];
                if (b.y < irect.bottom - bumpValue)
                {
                    b.y += bumpValue;
                    somethingMoved += EvalPoint(a, b, c, &bestPt, &bestDist);
                }

                b = fFinalPath[ct];
                if (b.y > irect.top + bumpValue)
                {
                    b.y -= bumpValue;
                    somethingMoved += EvalPoint(a, b, c, &bestPt, &bestDist);
                }
            }

            fFinalPath[ct] = bestPt;
        }

        if (somethingMoved == 0)
            fSmoothCount++;
    } while (somethingMoved == 0 && bumpValue > 1);

    if (somethingMoved != 0)
        return false;
    return true;
}

void SpacePartition::Init(const RoutingParams* params)
{
    fParams = params;
    fPartition1 = params->partition1;
    fPartition2 = params->partition2;
    Clear();

    {
        int startRectNumber;
        IPoint s(fParams->begin);
        PenaltyRect prect(s.x, s.y, s.x + 1, s.y + 1, 0);
        ExpandRect(&prect);
        fFree.push_back(prect);
        startRectNumber = fFree.size() - 1;

        ASTNode startNode(-1, startRectNumber, 0);
        fNodeList.push_back(startNode);
        ASTNode goalNode(-1, -1, 0);
        fNodeList.push_back(goalNode);
    }

    for (const PenaltyRect* j = fParams->goalList->begin(); j != fParams->goalList->end(); ++j)
    {
        fPreGoalNodes.push_back(-1);
        int* thisPreGoal = fPreGoalNodes.end();
        fPostStartNodes.push_back(-1);
        int* thisPostStart = fPostStartNodes.end();

        const PenaltyRect* part = GetIntersectingPartitionRect(&j->bounds);
        if (part != NULL && part->penalty == INT_MAX)
        {
            continue;
        }

        int newNodeRect = GetIntersectingFreeRect(&j->bounds);
        if (newNodeRect == -1)
        {
            PenaltyRect dest(*j);
            dest.penalty = part ? part->penalty : 0;
            if (!ExpandRect(&dest))
                continue;
            fFree.push_back(dest);
            newNodeRect = fFree.size() - 1;
        }

        ASTNode newPreGoalNode(j - fParams->goalList->begin(), newNodeRect, fFree[newNodeRect].penalty);
        fNodeList.push_back(newPreGoalNode);
        thisPreGoal[-1] = fNodeList.size() - 1;

        ASTNode newPostStartNode(j - fParams->goalList->begin(), fNodeList[kStartNode].rectNumber, j->penalty);
        fNodeList.push_back(newPostStartNode);
        thisPostStart[-1] = fNodeList.size() - 1;
    }
}

void Path::InitPath(const RoutingParams* params)
{
    fParams = params;
    fSpacePartition.Init(params);
    fReverseNodePath.erase(fReverseNodePath.begin(), fReverseNodePath.end());
    fSpatialNodePath.erase(fSpatialNodePath.begin(), fSpatialNodePath.end());
    fFinalPath.erase(fFinalPath.begin(), fFinalPath.end());
    fPathStage = kPathStageComplete;
    fSmoothCount = 0;
    fIterations = 0;
    fChosenGoal = -1;

    if (InitAST())
    {
        fPathStage = kPathStageSearch;
    }
}

int Path::FindSmallestOpenNode()
{
    fOpenNodes.size();
    int nodeRef = fOpenNodes[0];
    ASTNode* node = fSpacePartition.GetNode(nodeRef);
    float smallestf = node->f;
    int smallest = 0;

    for (const int* i = fOpenNodes.begin() + 1; i != fOpenNodes.end(); ++i)
    {
        node = fSpacePartition.GetNode(*i);
        if (node->f < smallestf)
        {
            smallest = i - fOpenNodes.begin();
            smallestf = node->f;
        }
    }
    return fOpenNodes[smallest];
}

void Path::DeallocateAllPathData() { fSpacePartition.Deallocate(); }
