#ifndef TARGET_GAME_SIMULATOR_CORE_TREESIM_H
#define TARGET_GAME_SIMULATOR_CORE_TREESIM_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/object_enums.h"
#include "target/game/simulator/core/treesim_enums.h"

class Behavior;
class BehaviorFinder;
struct BehaviorNode;
class ESim;
class IBaseSimInstance;
class ISimInstance;
class ReconBuffer;
class StackElem;
class StringBuffer;
class TreeSim;
class XPrimParam;
class cXMTObject;
class cXObject;
class cXPerson;
class cXPortal;

class StackElem
{
public:
    enum TreeIDFlag
    {
        kTreeIDBreak = 1 << 15,
    };

public:
    void ReconStream(ReconBuffer* r, int version, BehaviorFinder* bLoader);
    signed short* GetParams();
    signed short* GetLocals();
    unsigned int GetSize() const;
    StackElem* NextFrame() const;
    void Setup(const StackElem* other, const short* params);
    signed short GetTreeID() const;
    void SetTreeID(short id);
    void SetBreak(bool b);
    void GetBehaviorFileName(StringBuffer& name) const;

    signed short fTreeID;
    signed short fNodeNum;
    signed short fObjectID;
    unsigned char fNumLocalVars;
    unsigned char fNumParams;
    int fPrimState;
    unsigned char mIgnoreDataBreakPoint;
    Behavior* fBehavior;
    unsigned int _vars;
};

class TreeStack
{
public:
    TreeStack(TreeSim& treeSim);
    ~TreeStack();
    void Initialize(int n);
    StackElem* MakeNewFrame(unsigned int newFrameSize);
    void ReconStream(ReconBuffer* r, int version, BehaviorFinder* bLoader);
    StackElem* GetNewFrame();
    int GetMemUsed();
    int GetMemReserved();
    void AssignFrames(int numFrames);
    void Push(const StackElem* newFrame, const short* params);
    void Pop();
    void Reset();
    StackElem* GetNthFrame(int n);
    int GetStackSize();

private:
    char* fStart;
    char* fFinish;
    eastl::vector<StackElem*, eastl::allocator> fFrames;
    TreeSim& fTreeSim;
};

class TreeSim
{
protected:
    cXObject* m_pObject;
    cXPerson* m_pPerson;
    cXMTObject* m_pMTObject;
    cXPortal* m_pPortal;
    IBaseSimInstance* m_pEoRInstance;
    ESim* m_pEoRPerson;

    void setObject(cXObject* object) { m_pObject = object; }
    void setPerson(cXPerson* person) { m_pPerson = person; }
    void setMTObject(cXMTObject* mTObject) { m_pMTObject = mTObject; }
    void setPortal(cXPortal* portal) { m_pPortal = portal; }

public:
    virtual cXPortal* GetPortal() const { return m_pPortal; }
    virtual cXPerson* GetPerson() const { return m_pPerson; }
    virtual cXMTObject* GetMTObject() const { return m_pMTObject; }
    virtual cXObject* GetObject() const { return m_pObject; }
    IBaseSimInstance* GetBaseISimInstance() { return m_pEoRInstance; }
    void SetISimInstance(IBaseSimInstance* inst) { m_pEoRInstance = inst; }
    ESim* GetESimPerson() { return m_pEoRPerson; }
    void SetESimPerson(ESim* person) { m_pEoRPerson = person; }
    static signed short GetMaxIterations() { return sMaxIterations; }
    static void SetMaxIterations(short maxIterations) { sMaxIterations = maxIterations; }
    static bool IsTestingTooLongInPrim() { return sTestingTooLongInPrim; }
    static float GetTooLongInPrimTime() { return sTooLongInPrimTime; }
    static void SetTooLongInPrimTime(bool bTest, float time)
    {
        sTestingTooLongInPrim = bTest;
        sTooLongInPrimTime = time;
    }
    static float GetTooLongInTickTime() { return sTooLongInTickTime; }
    static void SetTooLongInTickTime(bool bTest, float time)
    {
        sTestingTooLongInPrim = bTest;
        sTooLongInTickTime = time;
    }
    static bool TraceOnlyOnPrimBreak() { return sTraceOnlyOnPrimBreak; }
    static void SetTraceOnlyOnPrimBreak(bool b) { sTraceOnlyOnPrimBreak = b; }
    static bool BreakOnCallTreeStringFailure() { return sBreakOnCallTreeStringFailure; }
    static void SetBreakOnCallTreeStringFailure(bool b) { sBreakOnCallTreeStringFailure = b; }
    static bool IsExecutingInMainSim() { return sInMainSim; }
    virtual ~TreeSim();
    virtual TreeReturnCode TryElement(StackElem*, short, XPrimParam*) = 0;
    virtual void Error(short) = 0;
    virtual void StackJustPopped() {}
    void SetError(short error) { fError = error; }
    signed short GetError() { return fError; }
    void ClearError() { fError = kTreeErrorNone; }
    virtual NodeAction HandleBreakpoint(StackElem* elem, BehaviorNode*);
    virtual bool RunCheckTree(Behavior* beh, short stackObjectID, short treeID, short* locals);
    virtual void Initialize(int n, short* autoStackArea);
    virtual bool Simulate(int);
    virtual StackElem* GetHighLevelAction();
    virtual StackElem* GetCurElem();
    virtual StackElem* GetMainSimElem();
    virtual StackElem* GetNthElem(short n);
    virtual signed short GetStackSize();
    virtual signed short GetCurrentPrimitive();
    virtual int GetIterations() { return fIterations; }
    virtual bool GetLastTransition();
    virtual bool GetLastResult() { return fLastResult; }
    virtual ISimInstance* GetISimInstance();
    virtual bool HasMainTreeSim() { return fNoMainTreeSim == false; }
    virtual void SetNoMainTreeSim(bool noMainTreeSim) { fNoMainTreeSim = noMainTreeSim; }
    TreeSim();
    void Reset(Behavior* startBehavior, short startTreeID);
    bool Gosub(Behavior* pTransfer, const short* inStack, short treeID);
    void RunOneTickTree(Behavior* behavior, short stackObjectID, short treeID, short* locals);
    NodeAction DoNodeAction(StackElem* elem);
    NodeAction DoNodeActionNormal(StackElem* elem, BehaviorNode* node);
    NodeAction DoNodeActionPrimitive(StackElem* elem, BehaviorNode* node);
    NodeAction DoNodeActionTransition(StackElem* elem);

    int fIterations;
    float fTickDuration;
    TreeStack fStack;
    int fLastTrans;
    bool fLastResult;
    signed short* fAutoStackArea;
    signed short fError;
    bool fNoMainTreeSim;

    static bool sInMainSim;
    static signed short sMaxIterations;
    static bool sTestingTooLongInPrim;
    static float sTooLongInPrimTime;
    static float sTooLongInTickTime;
    static bool sTraceOnlyOnPrimBreak;
    static bool sBreakOnCallTreeStringFailure;
};

const char* GetPrimName(short primCode);

#endif
