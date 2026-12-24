#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/bomb.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/objectdata/behaviornode.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include "target/game/ibasesiminstance.h"
#include "target/game/simulator/core/behaviorfinder.h"
#include "target/game/simulator/objectdata/resourceids.h"

enum NodeTransition
{
    kFirstReservedTransition = 251,
    kTransitionError = 253,
    kTransitionTrue = 254,
    kTransitionFalse = 255
};

static const unsigned int kMinTreeStackSize = 512;
static const int kTreeTypeParamIsFirstNode = 4;

bool TreeSim::sInMainSim = true;
short TreeSim::sMaxIterations = 25000;
bool TreeSim::sTestingTooLongInPrim = false;
float TreeSim::sTooLongInPrimTime = 20.0f;
float TreeSim::sTooLongInTickTime = 50.0f;
bool TreeSim::sTraceOnlyOnPrimBreak = true;
bool TreeSim::sBreakOnCallTreeStringFailure = true;

TreeStack::TreeStack(TreeSim& treeSim) : fFrames(), fTreeSim(treeSim)
{
    fStart = NULL;
    fFinish = NULL;
}

TreeStack::~TreeStack()
{
    MainHeap()->Free(fStart);
    fStart = NULL;
}

TreeSim::~TreeSim() {}

void TreeStack::Initialize(int n) { fFrames.reserve(n); }

StackElem* TreeStack::MakeNewFrame(unsigned int newFrameSize)
{
    unsigned int currentMemSize = GetMemReserved();
    if (currentMemSize - GetMemUsed() >= newFrameSize)
    {
        return GetNewFrame();
    }

    unsigned int newMemSize = currentMemSize * 2;
    if (newMemSize == 0)
    {
        newMemSize = kMinTreeStackSize;
        if (newMemSize < newFrameSize * 2)
        {
            newMemSize = newFrameSize * 2;
        }
    }

    newMemSize = (newMemSize + 7) & ~7;
    char* newStart = (char*)MainHeap()->MallocWrapper(newMemSize, 0);
    memcpy(newStart, fStart, currentMemSize);
    if (fStart)
    {
        MainHeap()->Free(fStart);
    }

    fStart = newStart;
    fFinish = newStart + newMemSize;
    AssignFrames(fFrames.size());
    E_ASSERT(GetMemReserved() - GetMemUsed() >= newFrameSize);

    return GetNewFrame();
}

void StackElem::ReconStream(ReconBuffer* r, int version, BehaviorFinder* bLoader)
{
    if (version > 25)
    {
        r->Recon16(&fObjectID, 1);
    }

    signed short treeID = GetTreeID();
    r->Recon16(&treeID, 1);
    SetTreeID(treeID);

    r->Recon16(&fNodeNum, 1);
    r->Recon8((signed char*)&fNumLocalVars, 1);
    r->Recon8((signed char*)&fNumParams, 1);
    r->Recon16(GetParams(), fNumParams);
    r->Recon16(GetLocals(), fNumLocalVars);
    r->Recon32(&fPrimState, 1);
    bLoader->ReconBehavior(&fBehavior, r, version);
}

void StackElem::GetBehaviorFileName(StringBuffer& name) const
{
    if (!fBehavior)
    {
        name.append("No behavior", -1);
        return;
    }

    iResFile* file = GetObjectFolder()->GetFileByID(fBehavior->GetNamespaceID());
    file->GetFileName(name);
}

ISimInstance* TreeSim::GetISimInstance()
{
    if (m_pEoRInstance)
    {
        return m_pEoRInstance->GetSimInstance();
    }
    return NULL;
}

TreeSim::TreeSim()
    : m_pObject(NULL)
    , m_pPerson(NULL)
    , m_pMTObject(NULL)
    , m_pPortal(NULL)
    , m_pEoRInstance(NULL)
    , m_pEoRPerson(NULL)
    , fIterations(0)
    , fStack(*this)
{
    fLastTrans = kTransitionError;
    fLastResult = false;
    fAutoStackArea = NULL;
    fError = kTreeErrorNone;
    fNoMainTreeSim = false;
}

void TreeSim::Initialize(int n, short* autoStackArea)
{
    fStack.Initialize(n);
    fAutoStackArea = autoStackArea;
}

signed short TreeSim::GetCurrentPrimitive()
{
    StackElem* elem = GetCurElem();
    Behavior* b = elem->fBehavior;
    BehaviorNode bn;
    if (b->GetNode(elem->GetTreeID(), elem->fNodeNum, &bn))
    {
        return bn.GetPrimCode();
    }
    return -1;
}

void TreeSim::Reset(Behavior* startBehavior, short startTreeID)
{
    fStack.Reset();
    if (startTreeID)
    {
        signed short temStack[kNumNodeParams] = { 0 };
        Gosub(startBehavior, temStack, startTreeID);
        fError = kTreeErrorNone;
    }
}

bool TreeSim::Gosub(Behavior* pTransfer, const short* inStack, short treeID)
{
    StackElem* lastElem = fStack.GetNthFrame(fStack.GetStackSize() - 1);
    if (!pTransfer)
    {
        pTransfer = lastElem->fBehavior;
    }
    if (!pTransfer)
    {
        return false;
    }

    StackElem newElem;
    ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
    if (!pTransfer->GetTree(treeID, tree.AsPPTypeParam(), false))
    {
        return false;
    }

    newElem.fPrimState = kPrimStateStart;
    newElem.fBehavior = pTransfer;
    newElem.SetTreeID(treeID);
    newElem.fObjectID = lastElem ? lastElem->fObjectID : 0;
    if (!inStack)
    {
        inStack = fAutoStackArea;
    }

    if (tree->GetType() == kTreeTypeParamIsFirstNode)
    {
        newElem.fNodeNum = inStack[0];
        if (newElem.fNodeNum >= tree->GetNumNodes())
        {
            newElem.fNodeNum = tree->GetNumNodes() - 1;
        }
    }
    else
    {
        newElem.fNodeNum = 0;
    }
    if (newElem.fNodeNum < 0 || newElem.fNodeNum >= tree->GetNumNodes())
    {
        return false;
    }

    newElem.fNumLocalVars = tree->GetNumLocals();
    newElem.fNumParams = tree->GetNumParams();
    fStack.Push(&newElem, inStack);
    return true;
}

bool TreeSim::RunCheckTree(Behavior* beh, short stackObjectID, short treeID, short* locals)
{
    StackElem newElem;
    StackElem* elem;
    if (fError)
    {
        return false;
    }

    newElem.fNodeNum = 0;
    newElem.fPrimState = kPrimStateInProgress;
    newElem.fBehavior = NULL;
    newElem.SetTreeID(-1);
    newElem.fObjectID = 0;
    newElem.fNumLocalVars = 0;
    newElem.fNumParams = 0;
    fStack.Push(&newElem, NULL);

    if (Gosub(beh, locals, treeID))
    {
        GetCurElem()->fObjectID = stackObjectID;
        bool wasInMainSim = sInMainSim;
        sInMainSim = false;
        int iterations = fIterations;
        float tickDuration = fTickDuration;

        if (m_pObject->GetError())
        {
            m_pObject->ClearError();
        }

        fIterations = 0;
        fTickDuration = 0.0f;
        while (true)
        {
            elem = GetCurElem();
            if (elem->GetTreeID() == -1)
            {
                break;
            }

            switch (DoNodeAction(elem))
            {
                case kNA_Continue:
                    break;
                case kNA_TickFinished:
                case kNA_StopSim:
                    if (m_pObject->GetError() == kTreeErrorNone)
                    {
                        TREE_ERROR_RETURN(kTreeErrorUnknown1103, false);
                    }
                    m_pObject->HandleError();
                    return false;
            }
        }

        E_ASSERT(elem->GetTreeID());
        fStack.Pop();
        StackJustPopped();

        bool last = GetLastTransition();
        fIterations = iterations;
        fTickDuration = tickDuration;
        sInMainSim = wasInMainSim;
        return last;
    }

    if (GetCurElem())
    {
        E_ASSERT(GetCurElem()->GetTreeID());
    }

    fStack.Pop();
    StackJustPopped();
    return false;
}

void TreeSim::RunOneTickTree(Behavior* behavior, short stackObjectID, short treeID, short* locals)
{ RunCheckTree(behavior, stackObjectID, treeID, locals); }

NodeAction TreeSim::HandleBreakpoint(StackElem* elem, BehaviorNode*)
{
    if (elem)
    {
        elem->SetBreak(false);
    }
    return DoNodeAction(elem);
}

NodeAction TreeSim::DoNodeAction(StackElem* elem)
{
    if (!elem)
    {
        if (HasMainTreeSim())
        {
            TREE_ERROR_RETURN(kTreeErrorUnknown1102, kNA_StopSim);
        }
        return kNA_TickFinished;
    }

    if (elem->fBehavior == NULL)
    {
        if (fStack.GetStackSize() < 2)
        {
            TREE_ERROR_RETURN(kTreeErrorStackUnderflow, kNA_StopSim);
        }

        fStack.Pop();
        StackJustPopped();
        return kNA_Continue;
    }

    if (elem->fNodeNum >= 0 && elem->fNodeNum < kFirstReservedTransition)
    {
        BehaviorNode* node = NULL;
        bool nodeExists = elem->fBehavior->GetNodeRef(elem->GetTreeID(), elem->fNodeNum, &node);
        TREE_STOP_IF(!nodeExists, kTreeErrorUnknown1102);

        fIterations++;
        TREE_STOP_IF(fIterations >= sMaxIterations, kTreeErrorTooManyIterations);

        if (node->GetPrimCode() >= kGlobalBaseID)
        {
            return DoNodeActionNormal(elem, node);
        }

        return DoNodeActionPrimitive(elem, node);
    }

    return DoNodeActionTransition(elem);
}

NodeAction TreeSim::DoNodeActionNormal(StackElem* elem, BehaviorNode* node)
{
    const signed short* stackPass = NULL;
    if (!Behavior::IsDefaultParam(&node->param))
    {
        stackPass = (const signed short*)&node->param;
    }

    if (!Gosub(NULL, stackPass, node->GetTreeID()))
    {
        ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
        if (elem->fBehavior->GetTree(node->GetTreeID(), tree.AsPPTypeParam(), true))
        {
            TREE_ERROR_RETURN(kTreeErrorUnknown1000, kNA_StopSim);
        }
        TREE_ERROR_RETURN(kTreeErrorUnknown1102, kNA_StopSim);
    }

    return kNA_Continue;
}

NodeAction TreeSim::DoNodeActionPrimitive(StackElem* elem, BehaviorNode* node)
{
    TreeReturnCode result = TryElement(elem, node->GetPrimCode(), (XPrimParam*)&node->param);
    switch (result)
    {
        case kTrueComplete:
            TREE_STOP_IF(node->trueTrans == kTransitionError, kTreeErrorBadTransition);
            elem->fNodeNum = node->trueTrans;
            fLastTrans = node->trueTrans;
            fLastResult = true;
            elem->fPrimState = kPrimStateStart;
            return kNA_Continue;

        case kFalseComplete:
            TREE_STOP_IF(node->falseTrans == kTransitionError, kTreeErrorBadTransition);
            elem->fNodeNum = node->falseTrans;
            fLastTrans = node->falseTrans;
            fLastResult = false;
            elem->fPrimState = kPrimStateStart;
            return kNA_Continue;

        case kEngaged:
            return kNA_TickFinished;
        case kError:
            return kNA_StopSim;
        case kStackLoaded:
            return kNA_Continue;
        case kGlobalEngaged:
            return kNA_StopSim;
        default:
            return kNA_StopSim;
    }
}

NodeAction TreeSim::DoNodeActionTransition(StackElem* elem)
{
    int transition = elem->fNodeNum;
    BehaviorNode bn;
    switch (transition)
    {
        case kTransitionError:
            TREE_ERROR_RETURN(kTreeErrorBadTransition, kNA_StopSim);

        case kTransitionTrue:
        case kTransitionFalse:
        {
            if (fStack.GetStackSize() < 2)
            {
                TREE_ERROR_RETURN(kTreeErrorStackUnderflow, kNA_StopSim);
            }

            fStack.Pop();
            StackJustPopped();
            elem = GetCurElem();
            if (transition == kTransitionTrue)
            {
                fLastResult = true;
            }
            else
            {
                fLastResult = false;
            }

            if (elem->fPrimState != kPrimStateStart)
            {
                return kNA_Continue;
            }

            bool nodeExists = elem->fBehavior->GetNode(elem->GetTreeID(), elem->fNodeNum, &bn);
            const BehaviorNode* node = NULL;
            TREE_STOP_IF(!nodeExists, kTreeErrorUnknown1102);
            if (nodeExists)
            {
                node = &bn;
            }

            if (transition == kTransitionTrue)
            {
                TREE_STOP_IF(node->trueTrans == kTransitionError, kTreeErrorBadTransition);
                elem->fNodeNum = node->trueTrans;
                fLastTrans = node->trueTrans;
            }
            else
            {
                TREE_STOP_IF(node->falseTrans == kTransitionError, kTreeErrorBadTransition);
                elem->fNodeNum = node->falseTrans;
                fLastTrans = node->falseTrans;
            }

            return kNA_Continue;
        }

        default:
            TREE_ERROR_RETURN(kTreeErrorBadTransition, kNA_StopSim);
    }
}

bool TreeSim::GetLastTransition()
{
    if (fLastTrans == kTransitionTrue)
    {
        return true;
    }
    if (fLastTrans == kTransitionFalse)
    {
        return false;
    }

    return false;
}

bool TreeSim::Simulate(int)
{
    fIterations = 0;
    fTickDuration = 0.0f;
    while (true)
    {
        switch (DoNodeAction(GetCurElem()))
        {
            case kNA_Continue:
                break;
            case kNA_TickFinished:
                return true;
            case kNA_StopSim:
                return false;
        }
    }
}

StackElem* TreeSim::GetHighLevelAction()
{
    signed short stackSize = GetStackSize() - 2;
    Behavior* curBeh = GetCurElem()->fBehavior;
    while (stackSize >= 0)
    {
        if (GetNthElem(stackSize)->fBehavior != curBeh)
        {
            return GetNthElem(stackSize + 1);
        }

        stackSize--;
    }

    return GetNthElem(0);
}

StackElem* TreeSim::GetCurElem() { return fStack.GetNthFrame(fStack.GetStackSize() - 1); }

StackElem* TreeSim::GetMainSimElem()
{
    int level = fStack.GetStackSize() - 1;
    for (int i = 0; i <= level; i++)
    {
        if (GetNthElem(i)->GetTreeID() == -1)
        {
            level = i - 1;
            break;
        }
    }

    if (level == -1)
    {
        E_ASSERT(!HasMainTreeSim());
        return NULL;
    }

    return GetNthElem(level);
}

StackElem* TreeSim::GetNthElem(short n) { return fStack.GetNthFrame(n); }

signed short TreeSim::GetStackSize() { return fStack.GetStackSize(); }

void TreeStack::ReconStream(ReconBuffer* r, int version, BehaviorFinder* bLoader)
{
    if (version <= 10)
    {
        return;
    }

    if (version < 25)
    {
        E_ASSERT(r->IsReading());

        signed short stackSize;
        r->Recon16(&stackSize, 1);
        for (int cnt = 0; cnt < stackSize; cnt++)
        {
            StackElem frame;
            signed short numLocals;
            signed short locals[kNumNodeParams];
            signed short treeID;

            r->Recon16(&treeID, 1);
            frame.SetTreeID(treeID);
            r->Recon16(&frame.fNodeNum, 1);
            r->Recon16(&frame.fObjectID, 1);
            r->Recon32(&frame.fPrimState, 1);
            r->Recon16(&numLocals, 1);
            r->Recon16(locals, kNumNodeParams);
            bLoader->ReconBehavior(&frame.fBehavior, r, version);

            frame.fNumLocalVars = 0;
            frame.fNumParams = kNumNodeParams;
            if (r->IsReading())
            {
                Push(&frame, locals);
            }
        }

        return;
    }

    int stackSize;
    int memSize;
    stackSize = GetStackSize();
    r->Recon32(&stackSize, 1);

    if (!r->IsReading())
    {
        memSize = GetMemReserved();
    }
    r->Recon32(&memSize, 1);

    if (r->IsReading())
    {
        fStart = (char*)MainHeap()->MallocWrapper(memSize, 0);
        fFinish = fStart + memSize;
        fFrames.erase(fFrames.begin(), fFrames.end());
    }

    for (int i = 0; i < stackSize; i++)
    {
        if (r->IsReading())
        {
            fFrames.push_back(GetNewFrame());
        }
        GetNthFrame(i)->ReconStream(r, version, bLoader);
    }

    if (GetStackSize() != 0)
    {
        E_ASSERT(!GetNthFrame(GetStackSize() - 1)->NextFrame());
    }
}

signed short* StackElem::GetParams() { return (signed short*)&_vars; }

signed short* StackElem::GetLocals() { return (signed short*)&_vars + fNumParams; }

unsigned int StackElem::GetSize() const
{
    unsigned int numVars = fNumLocalVars + fNumParams;
    numVars = (numVars + 3) & ~3u;
    return offsetof(StackElem, _vars) + numVars * sizeof(signed short);
}

StackElem* StackElem::NextFrame() const { return (StackElem*)((char*)this + GetSize()); }

void StackElem::Setup(const StackElem* other, const short* params)
{
    fTreeID = other->GetTreeID();
    fNodeNum = other->fNodeNum;
    fObjectID = other->fObjectID;
    fNumLocalVars = other->fNumLocalVars;
    fNumParams = other->fNumParams;
    fPrimState = other->fPrimState;

    fBehavior = other->fBehavior;
    if (params)
    {
        signed short* myParams = GetParams();
        for (int i = fNumParams - 1; i >= 0; i--)
        {
            myParams[i] = params[i];
        }
    }
}

StackElem* TreeStack::GetNewFrame()
{
    if (fFrames.size() != 0)
    {
        return fFrames[fFrames.size() - 1]->NextFrame();
    }
    return (StackElem*)fStart;
}

int TreeStack::GetMemUsed()
{
    if (fFrames.size() != 0)
    {
        return (char*)fFrames[fFrames.size() - 1]->NextFrame() - fStart;
    }
    return 0;
}

int TreeStack::GetMemReserved() { return fFinish - fStart; }

void TreeStack::AssignFrames(int numFrames)
{
    fFrames.erase(fFrames.begin(), fFrames.end());
    StackElem* top = (StackElem*)fStart;
    for (int i = 0; i < numFrames; i++)
    {
        fFrames.push_back(top);
        top = top->NextFrame();
    }
}

void TreeStack::Push(const StackElem* newFrame, const short* params)
{
    StackElem* destFrame = MakeNewFrame(newFrame->GetSize());
    destFrame->Setup(newFrame, params);
    fFrames.push_back(destFrame);
}

void TreeStack::Pop()
{
    TREE_SIM_ERROR_IF(fTreeSim, fFrames.size() < 1, kTreeErrorStackUnderflow);
    fFrames.erase(fFrames.end() - 1);
}

void TreeStack::Reset() { fFrames.erase(fFrames.begin(), fFrames.end()); }

StackElem* TreeStack::GetNthFrame(int n)
{
    if (n < 0 || n >= fFrames.size())
    {
        return NULL;
    }
    return fFrames[n];
}

int TreeStack::GetStackSize() { return fFrames.size(); }

signed short StackElem::GetTreeID() const
{
    if (fTreeID == -1)
    {
        return -1;
    }
    return fTreeID & ~kTreeIDBreak;
}

void StackElem::SetTreeID(short id)
{
    if (id == -1)
    {
        fTreeID = -1;
        return;
    }
    fTreeID = id | (fTreeID & kTreeIDBreak);
}

void StackElem::SetBreak(bool b)
{
    if (fTreeID == -1)
    {
        return;
    }

    if (b)
    {
        fTreeID |= kTreeIDBreak;
    }
    else
    {
        fTreeID &= ~kTreeIDBreak;
    }
}

char* PrimNames[kPrimitiveCount] = { "kIdle",
                                     "kGenericSimCall",
                                     "kExpression",
                                     "kFindBestAction",
                                     "kGrab",
                                     "kDrop",
                                     "kChangeSuit",
                                     "kUpdate",
                                     "kRandom",
                                     "kBurn",
                                     "kTutorial",
                                     "kDistanceTo",
                                     "kDirectionTo",
                                     "kPushAction",
                                     "kFindFunctionalObject",
                                     "kTreeBreak",
                                     "kFindGoodLocation",
                                     "kIdleForInput",
                                     "kKillObject",
                                     "kMakeNewCharacter",
                                     "kCallFunctionalTree",
                                     "kSyncAudio",
                                     "kLookTowards",
                                     "kPlaySound",
                                     "kRelationship",
                                     "kBudget",
                                     "kRelationship2",
                                     "kGotoRelative",
                                     "kCallNamedTree",
                                     "kSetMotiveDelta",
                                     "kGosubFoundAction",
                                     "kSetToNext",
                                     "kTestObjectType",
                                     "kFind5WorstMotives",
                                     "kUIEffect",
                                     "kUserEvent",
                                     "kDialog",
                                     "kTestInteractingWith",
                                     "kTwitchOMaticCommand",
                                     "kInventoryCommand",
                                     "kCameraControl",
                                     "kSetBalloon",
                                     "kCreateObject",
                                     "kDropOnto",
                                     "kAnimateNew",
                                     "kGotoRoutingSlot",
                                     "kSnap",
                                     "kNotifyPlans",
                                     "kKillSounds",
                                     "kNotifyStackObject",
                                     "kMakeActionString",
                                     "kPreloadObject",
                                     "kRoomEffect",
                                     "kCheckObject",
                                     "kManageClothing",
                                     "kAnimateObject",
                                     "kCompleteGoal",
                                     "kHUDCreate",
                                     "kHUDAddItem",
                                     "kHUDManage",
                                     "kHUDData",
                                     "kStartParticleEffect",
                                     "kSocialMode",
                                     "kMemory",
                                     "kIdleAnimate",
                                     "kPassiveInfluence",
                                     "kWantsAndFearsNotify",
                                     "kChangeWantFearTree" };

const char* GetPrimName(short primCode)
{
    if (primCode < 0 || primCode >= kPrimitiveCount)
    {
        return NULL;
    }
    return PrimNames[primCode];
}
