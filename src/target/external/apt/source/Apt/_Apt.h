#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APT_H

#include <stddef.h>
#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/source/Apt/_AptSet.h"
#include "target/external/apt/source/Apt/AptDisplayList.h"
#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/string/EAString.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/_AptValuePtrStack.h"

struct AptActionBlock;
class AptActionQueueC;
class AptCIH;
struct AptCharacter;
struct AptEventActionSet;
struct AptFile;
struct AptInitParmsT;
struct AptIntervalTimer;
struct AptMatrix;
class AptNativeFunction;
class AptNativeHash;
class AptNone;
class AptPrototype;
struct AptRenderingContext;
class AptString;
struct AptSysClock;
class AptValue;
struct ButtonHitTestRecord;
class EAStringC;
class IAptXmlImpl;
struct TextFormat;

extern unsigned int gNullInput;
extern int gbSavedInputsEnabled;
extern unsigned int gnCurTick;
extern EAStringC gstrTempString;
extern bool gbBackgroundColorSet;
extern unsigned long gAptOptFlags;
extern bool bDefaultMouseWheel;
extern IAptXmlImpl* gpAptXmlImpl;
extern const unsigned char AptValueSizesByVType[AptVFT_NumVFTs];

extern AptMatrix gIdentityMatrix;
extern AptNativeFunction* gpCBsetInterval;
extern AptNativeFunction* gpCBclearInterval;
extern AptNativeFunction* gpCBisNaN;
extern AptNativeFunction* gpCBunescape;
extern AptNativeFunction* gpCBescape;
extern AptNativeFunction* gpCBboolean;
extern AptNone* gpUndefinedValue;
extern AptValue* gpGlobalObjectPrototype;
extern AptValue* gpGlobalMovieclipPrototype;
extern AptNativeFunction* gpObjRegistrationFunc;
extern AptPrototype* gpObjectPrototype;
extern AptNativeHash* gpObjRegistrationHash;
extern AptRenderingContext* gpRenderingContext;

void AptValueInitialize();
void AptValueShutdown(int = 0);
void AptValueShutdownRemaining();
unsigned int AptRand();
int AptGetSwfVersion();
void AptSetSwfVersion(int nVersion);
void AptUpdateZombieVector(bool bClean);
void AptRegisterGlobalReferences();
AptCIH* _AptGetAnimationAtLevel(int nLevel);
float Apt_atoff(const char* sz);
unsigned int AptGetSizeOfAptValue(const AptValue* pValue);

enum APT_ACTION_TYPE
{
    AAT_NONE = 0,
    AAT_ACTION = 1,
    AAT_FUNCTION = 2
};

struct AptAction
{
    int nFrame;
    AptActionBlock* pBlock;
    AptCIH* pCIH;
};

struct AptFunction
{
    AptCIH* pContext;
    AptValue* pFuncDef;
    int nParams;
};

class AptActionQueueC
{
public:
    struct AptActionPool;
    struct AptActionPool
    {
        void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
        void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }

        APT_ACTION_TYPE eActionType;
        unsigned int input;

        union
        {
            AptAction action;
            AptFunction function;
        };
    };

    void ClearActions();
    void AddActionBack(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input = gNullInput);
    void AddActionFront(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input = gNullInput);
    void AddFunctionBack(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input);
    void AddFunctionFront(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input);
    void RemoveActionFor(AptCIH* pCIH);
    int GetDequeSize() const;
    AptActionQueueC::AptActionPool* GetDequeLocation(int nIndex) const;
    void RegisterReferences();
    AptActionQueueC(unsigned int nSize)
    {
        m_iActionPoolSize = nSize;
        m_aActionPool = new AptActionPool[nSize];
        m_pEndDeque = m_aActionPool;
        m_pStartDeque = m_aActionPool;
        ClearActions();
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    ~AptActionQueueC() { delete[] m_aActionPool; }
    AptActionQueueC::AptActionPool* GetFirstItem() { return m_pStartDeque; }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    AptActionQueueC::AptActionPool* GetNextItem(AptActionQueueC::AptActionPool* pItem)
    { return IncrementDequeLocation(pItem); }
    bool IsLastItem(AptActionQueueC::AptActionPool* pItem) { return pItem == m_pEndDeque; }
    bool IsLastItemOrBeyond(AptActionQueueC::AptActionPool* pItem)
    {
        if (m_pStartDeque <= m_pEndDeque)
            return pItem >= m_pEndDeque;
        return pItem >= m_pEndDeque && pItem < m_pStartDeque;
    }
    AptActionQueueC::AptActionPool* GetCurItem() { return m_pCurDeque; }
    void SetCurItem(AptActionQueueC::AptActionPool* pItem) { m_pCurDeque = pItem; }
    AptActionQueueC::AptActionPool* IncrementDequeLocation(AptActionQueueC::AptActionPool* pItem)
    {
        AptActionQueueC::AptActionPool* ret = pItem + 1;
        if (ret == m_aActionPool + m_iActionPoolSize)
        {
            ret = m_aActionPool;
        }
        return ret;
    }
    AptActionQueueC::AptActionPool* DecrementDequeLocation(AptActionQueueC::AptActionPool* pItem)
    {
        AptActionQueueC::AptActionPool* ret = pItem - 1;
        if (ret < m_aActionPool)
        {
            ret = m_aActionPool + (m_iActionPoolSize - 1);
        }
        return ret;
    }

private:
    AptActionQueueC::AptActionPool* m_aActionPool;
    AptActionQueueC::AptActionPool* m_pStartDeque;
    AptActionQueueC::AptActionPool* m_pEndDeque;
    AptActionQueueC::AptActionPool* m_pCurDeque;
    int m_iActionPoolSize;
};

struct AptAnalogStickInfo
{
    float fXAxisValue;
    float fYAxisValue;
    unsigned char nController;
    AptInputType nSide;
};

struct AptAnimationPoolData
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    int GetMaxIntervalTimers() { return m_iMaxIntervalTimers; }
    AptAnimationPoolData(const AptInitParmsT& aptInitParms);
    ~AptAnimationPoolData();
    void PreDestroy();
    void tickIntervalTimers(int nMilliseconds);
    void _tickNewInsts();
    void runActions();
    void addInput(unsigned int input);
    void addInput(AptInputType eType, AptInputState eState, AptInputController eController);
    void removeTimerFunctions(AptCIH* pAnimCIH);
    void clearBIL();
    void appendButtonToBIL(AptCIH* pCIH, AptMatrix* pMatrix);
    void removeFromBIL(AptCIH* pBI);
    bool isInputMasked(AptCIH* pCIH);
    void RegisterReferences();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void addActionBack(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
    { GetActionPool()->AddActionBack(pActionBlock, pCIH, input); }
    void addActionFront(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
    { GetActionPool()->AddActionFront(pActionBlock, pCIH, input); }
    void addFunctionBack(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
    { GetActionPool()->AddFunctionBack(pContext, pFuncDef, nParams, input); }
    void addFunctionFront(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
    { GetActionPool()->AddFunctionFront(pContext, pFuncDef, nParams, input); }
    AptActionQueueC* GetActionPool() { return m_pAptActionPool; }
    void _doButtonActions(AptCIH* pInst, int nTransition);
    void setValidFocusButton();
    void ProcessInputSet(AptInputType eType, AptInputState eState, unsigned int input, AptInputController, bool);
    void ProcessListenerEvents(AptInputType eType,
                               AptInputState eState,
                               unsigned int input,
                               AptInputController eController);
    void AddListenerToQueue(AptValue* pValue, int nEventFlags, unsigned int input);
    bool HandleFocusButton(AptInputType eType, AptInputState eState, AptCIH** ppNewButton);
    void HandleAutoNav(AptCIH* pNewButton, AptInputType eType, AptInputState eState);
    void ProcessAptInput(unsigned int input, bool bFirst);
    void ProcessInputs();

    AptCIH** apNewInsts;
    int nNewInsts;
    AptValueSet<AptCIH*> buttonSet;
    int mBILCount;
    ButtonHitTestRecord* aButtonInstanceList;
    AptValueSet<AptValue*> listenerSet;
    AptValueSet<AptCIH*> inputSet;
    AptDisplayList displayList;
    AptIntervalTimer* aIntervalTimers;
    int nIntervalTimers;
    int nQueuedInputs;
    unsigned int* aQueuedInputs;
    AptValue* pDragMC;
    AptMatrix mDragPos;
    AptValue* pOnPress;
    AptValue* pOnRollOver;
    AptValue* pTopMostSprite;
    AptCIH* pFocusButton;
    bool bButtonDown;
    int nXMousePos;
    int nYMousePos;
    AptAnalogStickInfo gAStickLeft;
    AptAnalogStickInfo gAStickRight;

private:
    AptCIH* pInputMask;
    AptActionQueueC* m_pAptActionPool;
    int m_iMaxNewMovieClips;
    int m_iMaxIntervalTimers;
    int m_iMaxQueuedInputs;
    int m_iButtonInstanceListSize;
};

extern AptAnimationPoolData* gpPool;

struct AptIntervalTimer
{
    AptIntervalTimer() : bValid(0), pCBFunction(NULL), fInterval(0.0f), fCurTime(0.0f), pParams(6) {}
    ~AptIntervalTimer() { cleanParams(); }
    void cleanParams()
    {
        int i;
        int nP = pParams.size();
        for (i = 0; i < nP; i++)
        {
            pParams.pop();
        }
    }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }

    int bValid;
    AptValue* pCBFunction;
    float fInterval;
    float fCurTime;
    AptValue* pContext;
    AptValuePtrStack<AptValue> pParams;
};

class AptArray : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptArray();
    int length() { return mnLength; }
    AptValue* GetAt(int nIndex) const { return mpValues[nIndex]; }
    AptArray();
    static void CleanNativeFunctions();
    void _reserve(int nSize);
    void set(int nIndex, AptValue* pValue);
    AptValue* get(int nIndex);
    void toString(EAStringC& sBuf, const char* szSeparator);
    static AptValue* sMethod_concat(AptValue* pThis, int nParams);
    static AptValue* sMethod_join(AptValue* pThis, int nParams);
    static AptValue* sMethod_pop(AptValue* pThis, int);
    static AptValue* sMethod_push(AptValue* pThis, int nParams);
    static AptValue* sMethod_shift(AptValue* pThis, int);
    static AptValue* sMethod_unshift(AptValue* pThis, int nParams);
    static int defaultSortCompareFunc(const void* a, const void* b);
    static int scriptFunctionSortFunc(const void* a, const void* b);
    static AptValue* sMethod_sort(AptValue* pThis, int nParams);
    static int defaultSortOnCompareFunc(const void* a, const void* b);
    static AptValue* sMethod_sortOn(AptValue* pThis, int nParams);
    static AptValue* sMethod_reverse(AptValue* pThis, int);
    static AptValue* sMethod_splice(AptValue* pThis, int nParams);
    static AptValue* sMethod_slice(AptValue* pThis, int nParams);
    void SetAt(const int nIndex, AptValue* const pNewValue)
    {
        AptValue* pOldValue = mpValues[nIndex];
        pNewValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(284));
        if (pOldValue)
        {
            pOldValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(285));
        }
        mpValues[nIndex] = pNewValue;
    }
    static AptValue* ConvertAptValue(AptValue* pValue) { return pValue; }

    static AptNativeFunction* psMethod_concat;
    static AptNativeFunction* psMethod_join;
    static AptNativeFunction* psMethod_pop;
    static AptNativeFunction* psMethod_push;
    static AptNativeFunction* psMethod_shift;
    static AptNativeFunction* psMethod_unshift;
    static AptNativeFunction* psMethod_reverse;
    static AptNativeFunction* psMethod_sort;
    static AptNativeFunction* psMethod_splice;
    static AptNativeFunction* psMethod_slice;
    static AptNativeFunction* psMethod_sortOn;

private:
    AptValue** mpValues;
    int mnCapacity;
    int mnLength;
};

struct AptCharacterInst
{
    int nClipDepth;
    int nCreatedOnFrame;
    AptCharacter* pCharacter;

    virtual void PreDestroy() {}
    virtual ~AptCharacterInst();
    virtual void DestroyGCPointers();
    AptCharacterInst() : mbGCPointersDestroyed(false)
    {
        nClipDepth = -1;
        pCharacter = NULL;
        mpNativeHash = NULL;
    }
    AptNativeHash* GetNativeHash() const { return mpNativeHash; }
    static AptValue* _gotoAndX(AptValue* pThis, int nParams, int bPlay);
    static void CleanNativeFunctions();
    static AptValue* sMethod_gotoAndStop(AptValue* pThis, int nParams);
    static AptValue* sMethod_gotoAndPlay(AptValue* pThis, int nParams);
    static AptValue* sMethod_attachMovie(AptValue* pThis, int nParams);
    static AptValue* sMethod_loadMovie(AptValue* pThis, int);
    static AptValue* sMethod_unloadMovie(AptValue* pThis, int);
    static AptValue* sMethod_duplicateMovieClip(AptValue* pThis, int nParams);
    static AptValue* sMethod_removeMovieClip(AptValue* pThis, int);
    static AptValue* sMethod_removeTextField(AptValue* pThis, int);
    static AptValue* sMethod_createTextField(AptValue* pThis, int nParams);
    static AptValue* sMethod_getDepth(AptValue* pThis, int);
    static AptValue* sMethod_swapDepths(AptValue* pThis, int nParams);
    static AptValue* sMethod_setMask(AptValue* pThis, int nParams);
    static AptValue* sMethod_getBounds(AptValue* pThis, int nParams);
    static AptValue* sMethod_startDrag(AptValue* pThis, int nParams);
    static AptValue* sMethod_hitTest(AptValue* pThis, int nParams);
    static AptValue* sMethod_createEmptyMovieClip(AptValue* pThis, int nParams);
    static AptValue* sMethod_loadVariables(AptValue* pThis, int nParams);
    static AptValue* sMethod_stop(AptValue* pThis, int);
    static AptValue* sMethod_play(AptValue* pThis, int);
    static AptValue* sMethod_nextFrame(AptValue* pThis, int);
    static AptValue* sMethod_prevFrame(AptValue* pThis, int);
    static AptValue* sMethod_getBytesTotal(AptValue* pThis, int);
    static AptValue* sMethod_getBytesLoaded(AptValue* pThis, int);
    static bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    static AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName);
    static AptValue* sMethod_setTextFormat(AptValue* pThis, int nParams);
    static AptValue* sMethod_getNewTextFormat(AptValue* pThis, int nParams);
    static AptValue* sMethod_getTextFormat(AptValue* pThis, int nParams);
    static AptValue* sMethod_localToGlobal(AptValue* pThis, int nParams);
    void SetNativeHash(AptNativeHash* pNativeHash) { mpNativeHash = pNativeHash; }

    static AptNativeFunction* psMethod_gotoAndStop;
    static AptNativeFunction* psMethod_gotoAndPlay;
    static AptNativeFunction* psMethod_prevFrame;
    static AptNativeFunction* psMethod_nextFrame;
    static AptNativeFunction* psMethod_stop;
    static AptNativeFunction* psMethod_play;
    static AptNativeFunction* psMethod_loadVariables;
    static AptNativeFunction* psMethod_attachMovie;
    static AptNativeFunction* psMethod_loadMovie;
    static AptNativeFunction* psMethod_unloadMovie;
    static AptNativeFunction* psMethod_duplicateMovieClip;
    static AptNativeFunction* psMethod_removeMovieClip;
    static AptNativeFunction* psMethod_createTextField;
    static AptNativeFunction* psMethod_removeTextField;
    static AptNativeFunction* psMethod_getDepth;
    static AptNativeFunction* psMethod_getBounds;
    static AptNativeFunction* psMethod_hitTest;
    static AptNativeFunction* psMethod_createEmptyMovieClip;
    static AptNativeFunction* psMethod_getNewTextFormat;
    static AptNativeFunction* psMethod_getTextFormat;
    static AptNativeFunction* psMethod_setTextFormat;
    static AptNativeFunction* psMethod_getBytesTotal;
    static AptNativeFunction* psMethod_getBytesLoaded;
    static AptNativeFunction* psMethod_swapDepths;
    static AptNativeFunction* psMethod_setMask;
    static AptNativeFunction* psMethod_startDrag;
    static AptNativeFunction* psMethod_localToGlobal;

private:
    AptNativeHash* mpNativeHash;
    bool mbGCPointersDestroyed;
};

struct AptCharacterButtonInst : public AptCharacterInst
{
    virtual void PreDestroy();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    AptCharacterButtonInst() { SetNativeHash(new AptNativeHash(4)); }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }

    AptCharacterButtonRecordState nState;
    AptDisplayList displayList;
};

struct AptCharacterSpriteInstBase : public AptCharacterInst
{
    virtual void PreDestroy();
    virtual ~AptCharacterSpriteInstBase();
    AptCharacterSpriteInstBase();
    void SetClipAction(int nMask) { nObjectClipActions |= nMask; }

    void RemoveClipAction(int nMask) { nObjectClipActions &= ~nMask; }

    int HasClipAction(int nMask) { return nObjectClipActions & nMask; }

    int nFrame;
    int nObjectClipActions : 24;
    unsigned int bJustLoaded : 1;
    unsigned int bIsPlaying : 1;
    unsigned int nIsCustomControl : 2;
    AptEventActionSet* pClipActions;
    AptDisplayList displayList;
    int nGotoAnded;
    int bCreatedDynamic;
};

struct AptCharacterAnimationInst : public AptCharacterSpriteInstBase
{
    virtual void PreDestroy();
    virtual ~AptCharacterAnimationInst();
    AptCharacterAnimationInst(AptSharedPtr<AptFile> file);
    int getSwfVersion();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }

    unsigned int nLeftoverTime;
    AptSharedPtr<AptFile> pFile;
};

struct AptCharacterShapeInst : public AptCharacterInst
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
};

struct AptCharacterStaticTextInst : public AptCharacterInst
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
};

struct AptCharacterMorphInst : public AptCharacterInst
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    float fRatio;
};

struct AptCharacterSpriteInst : public AptCharacterSpriteInstBase
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
};

struct AptRect
{
    float fLeft;
    float fTop;
    float fRight;
    float fBottom;
};

struct AptCharacterTextInst : public AptCharacterInst
{
    virtual ~AptCharacterTextInst();
    void SetText(AptCIH* const pParent);
    void UpdateText(AptCIH* pParent);
    AptCharacterTextInst();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }

    EAStringC mTextValue;
    EAStringC mVarValue;
    void* zID;
    unsigned int nColour;
    int nMaxScroll;
    int nScroll;
    unsigned int nBackColor;
    unsigned int nBorderColor;
    AptStringAlignment eBoxAlignment;
    AptStringAlignment eAlignment;
    int nMaxChars;
    float fTextWidth;
    float fTextHeight;
    float fLength;
    AptRect rBounds;
    float fFontSize;
    int nFontID;
    TextFormat* pMyTextFormat;
    unsigned int eFlags;
    unsigned int nFontStyle;
    unsigned int bCreatedDynamic : 1;
    unsigned int bBorder : 1;
    unsigned int bBackground : 1;
    unsigned int bMouseWheelEnabled : 1;
};

struct AptSysClock
{
    int Second;
    int Minute;
    int Hour;
    int Day;
    int Date;
    int Month;
    int Year;
    int Hundredths;
};

class AptDate : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual ~AptDate() {}
    AptDate(int year, int month, int date, int hour, int minute, int second, int millisecond)
        : AptObject(AptVFT_Date, 8)
    {
        hourDiff = 0;
        gAptFuncs.pfnGetRealTimeClock(&mTM, 1);
        gAptFuncs.pfnGetRealTimeClock(&mTMU, 0);

        if (mTM.Date > mTMU.Date || (mTM.Date == mTMU.Date && mTM.Hour > mTMU.Hour))
        {
            if (mTM.Date > mTMU.Date)
                hourDiff = (24 - mTMU.Hour) + mTM.Hour;
            else
                hourDiff = mTM.Hour - mTMU.Hour;
        }
        else if (mTM.Date < mTMU.Date || (mTM.Date == mTMU.Date && mTM.Hour < mTMU.Hour))
        {
            if (mTM.Date < mTMU.Date)
                hourDiff = mTM.Hour - (mTMU.Hour + 24);
            else
                hourDiff = mTM.Hour - mTMU.Hour;
        }

        if (year == -1)
            year = mTM.Year;
        mTM.Year = year;

        if (month == -1)
            month = mTM.Month;
        mTM.Month = month;

        if (date == -1)
            date = mTM.Date;
        mTM.Date = date;

        if (hour == -1)
            hour = mTM.Hour;
        mTM.Hour = hour;

        if (minute == -1)
            minute = mTM.Minute;
        mTM.Minute = minute;

        if (second == -1)
            second = mTM.Second;
        mTM.Second = second;

        if (millisecond == -1)
            millisecond = mTM.Hundredths;
        mTM.Hundredths = millisecond;

        setDates(&mTM, &mTMU, hourDiff);
    }
    bool dateIsYearLeap(int nYear);
    int dateGetNumDaysInMonth(int nMonth, int nYear);
    void setDates(AptSysClock* mTM1, AptSysClock* mTM2, int hd);
    int getDayOfWeek(int year, int month, int day);
    void toString(EAStringC& sDate);
    static AptValue* sMethod_getDate(AptValue* pThis, int);
    static AptValue* sMethod_getDay(AptValue* pThis, int);
    static AptValue* sMethod_getFullYear(AptValue* pThis, int);
    static AptValue* sMethod_getHours(AptValue* pThis, int);
    static AptValue* sMethod_getMilliseconds(AptValue* pThis, int);
    static AptValue* sMethod_getMinutes(AptValue* pThis, int);
    static AptValue* sMethod_getMonth(AptValue* pThis, int);
    static AptValue* sMethod_getSeconds(AptValue* pThis, int);
    static AptValue* sMethod_getTime(AptValue* pThis, int);
    static AptValue* sMethod_getTimezoneOffset(AptValue* pThis, int);
    static AptValue* sMethod_getUTCDate(AptValue* pThis, int);
    static AptValue* sMethod_getUTCDay(AptValue* pThis, int);
    static AptValue* sMethod_getUTCFullYear(AptValue* pThis, int);
    static AptValue* sMethod_getUTCHours(AptValue* pThis, int);
    static AptValue* sMethod_getUTCMilliseconds(AptValue* pThis, int);
    static AptValue* sMethod_getUTCMinutes(AptValue* pThis, int);
    static AptValue* sMethod_getUTCMonth(AptValue* pThis, int);
    static AptValue* sMethod_getUTCSeconds(AptValue* pThis, int);
    static AptValue* sMethod_getYear(AptValue* pThis, int);
    static AptValue* sMethod_setDate(AptValue* pThis, int nParams);
    static AptValue* sMethod_setFullYear(AptValue* pThis, int nParams);
    static AptValue* sMethod_setHours(AptValue* pThis, int nParams);
    static AptValue* sMethod_setMilliseconds(AptValue* pThis, int nParams);
    static AptValue* sMethod_setMinutes(AptValue* pThis, int nParams);
    static AptValue* sMethod_setMonth(AptValue* pThis, int nParams);
    static AptValue* sMethod_setSeconds(AptValue* pThis, int nParams);
    static AptValue* sMethod_setTime(AptValue*, int);
    static AptValue* sMethod_setUTCDate(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCFullYear(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCHours(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCMilliseconds(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCMinutes(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCMonth(AptValue* pThis, int nParams);
    static AptValue* sMethod_setUTCSeconds(AptValue* pThis, int nParams);
    static AptValue* sMethod_setYear(AptValue* pThis, int nParams);
    static AptValue* sMethod_toString(AptValue* pThis, int);
    static AptValue* sMethod_UTC(AptValue*, int);
    static void CleanNativeFunctions();

    AptSysClock mTM;
    AptSysClock mTMU;
    int hourDiff;

    static AptNativeFunction* psMethod_getDate;
    static AptNativeFunction* psMethod_getDay;
    static AptNativeFunction* psMethod_getFullYear;
    static AptNativeFunction* psMethod_getHours;
    static AptNativeFunction* psMethod_getMilliseconds;
    static AptNativeFunction* psMethod_getMinutes;
    static AptNativeFunction* psMethod_getMonth;
    static AptNativeFunction* psMethod_getSeconds;
    static AptNativeFunction* psMethod_getTime;
    static AptNativeFunction* psMethod_getTimezoneOffset;
    static AptNativeFunction* psMethod_getUTCDate;
    static AptNativeFunction* psMethod_getUTCDay;
    static AptNativeFunction* psMethod_getUTCFullYear;
    static AptNativeFunction* psMethod_getUTCHours;
    static AptNativeFunction* psMethod_getUTCMilliseconds;
    static AptNativeFunction* psMethod_getUTCMinutes;
    static AptNativeFunction* psMethod_getUTCMonth;
    static AptNativeFunction* psMethod_getUTCSeconds;
    static AptNativeFunction* psMethod_getYear;
    static AptNativeFunction* psMethod_setDate;
    static AptNativeFunction* psMethod_setFullYear;
    static AptNativeFunction* psMethod_setHours;
    static AptNativeFunction* psMethod_setMilliseconds;
    static AptNativeFunction* psMethod_setMinutes;
    static AptNativeFunction* psMethod_setMonth;
    static AptNativeFunction* psMethod_setSeconds;
    static AptNativeFunction* psMethod_setTime;
    static AptNativeFunction* psMethod_setUTCDate;
    static AptNativeFunction* psMethod_setUTCFullYear;
    static AptNativeFunction* psMethod_setUTCHours;
    static AptNativeFunction* psMethod_setUTCMilliseconds;
    static AptNativeFunction* psMethod_setUTCMinutes;
    static AptNativeFunction* psMethod_setUTCMonth;
    static AptNativeFunction* psMethod_setUTCSeconds;
    static AptNativeFunction* psMethod_setYear;
    static AptNativeFunction* psMethod_toString;
    static AptNativeFunction* psMethod_UTC;
};

class AptNone : public AptValueNoGC
{
public:
    virtual void AddRef(const char*, const char*, int) {}
    virtual void Release(const char*, const char*, int) {}
    virtual ~AptNone() {}
    AptNone() : AptValueNoGC(AptVFT_None)
    {
        setIsDefined(false);
        setRefCount(MAX_REFCOUNT);
    }
};

class AptExtern : public AptValueNoGC
{
public:
    virtual bool objectMemberSet(AptValue*, const EAStringC* const pName, AptValue* const pValue)
    {
        EAStringC sBuf;
        pValue->toString(sBuf);
        gAptFuncs.pfnSetExternVariable(pName->c_str(), (char*)(const char*)sBuf);
        return true;
    }
    virtual void AddRef(const char*, const char*, int) {}
    virtual void Release(const char*, const char*, int) {}
    virtual ~AptExtern() {}
    AptExtern() : AptValueNoGC(AptVFT_Extern)
    {
        setGCRoot(1);
        setRefCount(MAX_REFCOUNT);
    }
};

class AptMathObj : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual ~AptMathObj() {}
    static void CleanNativeFunctions();
    static AptValue* sMethod_sin(AptValue*, int nParams);
    static AptValue* sMethod_cos(AptValue*, int nParams);
    static AptValue* sMethod_atan2(AptValue*, int nParams);
    static AptValue* sMethod_round(AptValue*, int nParams);
    static AptValue* sMethod_min(AptValue*, int nParams);
    static AptValue* sMethod_max(AptValue*, int nParams);
    static AptValue* sMethod_abs(AptValue*, int nParams);
    static AptValue* sMethod_acos(AptValue*, int nParams);
    static AptValue* sMethod_asin(AptValue*, int nParams);
    static AptValue* sMethod_atan(AptValue*, int nParams);
    static AptValue* sMethod_ceil(AptValue*, int nParams);
    static AptValue* sMethod_exp(AptValue*, int nParams);
    static AptValue* sMethod_floor(AptValue*, int nParams);
    static AptValue* sMethod_log(AptValue*, int nParams);
    static AptValue* sMethod_pow(AptValue*, int nParams);
    static AptValue* sMethod_random(AptValue*, int);
    static AptValue* sMethod_sqrt(AptValue*, int nParams);
    static AptValue* sMethod_tan(AptValue*, int nParams);
    AptMathObj() : AptObject(AptVFT_Math, 8) { setGCRoot(1); }

    static AptNativeFunction* psMethod_sin;
    static AptNativeFunction* psMethod_cos;
    static AptNativeFunction* psMethod_atan2;
    static AptNativeFunction* psMethod_round;
    static AptNativeFunction* psMethod_min;
    static AptNativeFunction* psMethod_max;
    static AptNativeFunction* psMethod_abs;
    static AptNativeFunction* psMethod_acos;
    static AptNativeFunction* psMethod_asin;
    static AptNativeFunction* psMethod_atan;
    static AptNativeFunction* psMethod_ceil;
    static AptNativeFunction* psMethod_exp;
    static AptNativeFunction* psMethod_floor;
    static AptNativeFunction* psMethod_log;
    static AptNativeFunction* psMethod_pow;
    static AptNativeFunction* psMethod_random;
    static AptNativeFunction* psMethod_sqrt;
    static AptNativeFunction* psMethod_tan;
};

class AptKey : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual ~AptKey() {}
    static void CleanNativeFunctions();
    static AptValue* sMethod_isDown(AptValue*, int);
    static AptValue* sMethod_isToggled(AptValue*, int);
    static AptValue* sMethod_getCode(AptValue*, int);
    static AptValue* sMethod_getAscii(AptValue*, int);
    static AptValue* sMethod_getController(AptValue*, int);
    static AptValue* sMethod_addListener(AptValue*, int nParams);
    static AptValue* sMethod_removeListener(AptValue*, int nParams);
    static AptValue* sMethod_getAnalogStickInfo(AptValue*, int);
    AptKey() : AptObject(AptVFT_Key, 8) { setGCRoot(1); }

    static AptNativeFunction* psMethod_isDown;
    static AptNativeFunction* psMethod_isToggled;
    static AptNativeFunction* psMethod_getCode;
    static AptNativeFunction* psMethod_getController;
    static AptNativeFunction* psMethod_addListener;
    static AptNativeFunction* psMethod_removeListener;
    static AptNativeFunction* psMethod_getAnalogStickInfo;
    static AptNativeFunction* psMethod_getAscii;
};

class AptLoadVars : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual ~AptLoadVars();
    AptLoadVars() : AptObject(AptVFT_LoadVars, 8), iIsLoaded(0) {}
    static void CleanNativeFunctions();
    static AptValue* sMethod_load(AptValue* pThis, int nParams);
    static AptValue* sMethod_send(AptValue* pThis, int nParams);
    static AptValue* sMethod_sendAndLoad(AptValue* pThis, int nParams);
    static AptValue* sMethod_getBytesTotal(AptValue*, int);
    static AptValue* sMethod_getBytesLoaded(AptValue*, int);
    static AptValue* sMethod_toString(AptValue* pThis, int);

    int iIsLoaded;

    static AptNativeFunction* psMethod_load;
    static AptNativeFunction* psMethod_send;
    static AptNativeFunction* psMethod_sendAndLoad;
    static AptNativeFunction* psMethod_getBytesTotal;
    static AptNativeFunction* psMethod_getBytesLoaded;
    static AptNativeFunction* psMethod_toString;
};

class AptStringObject : public AptObject
{
public:
    virtual ~AptStringObject()
    {
        if (mpStringObject)
        {
            ((AptValue*)mpStringObject)->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(329));
        }
        mpStringObject = NULL;
    }
    virtual AptValue* objectMemberLookup(AptValue* const pContext, const EAStringC* const pName) const
    {
        AptValue* pValue = ((AptValue*)mpStringObject)->objectMemberLookup(pContext, pName);
        if (pValue == NULL)
        {
            pValue = AptObject::objectMemberLookup(pContext, pName);
        }
        return pValue;
    }
    AptStringObject(AptString* pString) : AptObject(AptVFT_StringObject, 8) { setString(pString); }
    void setString(AptString* pString)
    {
        ((AptValue*)pString)->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(335));
        mpStringObject = pString;
    }

    AptString* mpStringObject;
};

#include "target/external/apt/source/Apt/AptNativeHash.h"

inline int isascii(int c) { return (unsigned int)c < 0x80; }

inline AptCharacterInst::~AptCharacterInst()
{
    if (mpNativeHash)
    {
        delete mpNativeHash;
    }
}

inline void AptCharacterInst::DestroyGCPointers()
{
    if (mpNativeHash)
    {
        mpNativeHash->DestroyGCPointers();
    }
    mbGCPointersDestroyed = true;
}

struct TextFormat
{
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    TextFormat(AptValue* pFName,
               float fFonstSize,
               unsigned int nFontColor,
               int isBold,
               int isItalic,
               int isUnderline,
               int nUrl,
               int nTarget,
               AptValue* pStringAlignment,
               int nLMargin,
               int nRMargin,
               int nIndentation,
               int nLeading)
    {
        fSize = fFonstSize;
        nColor = nFontColor;

        nFontStyle = AptFontStyle_Default;
        if (isBold == 0)
        {
            nFontStyle |= AptFontStyle_BoldSet;
        }
        if (isBold == 1)
        {
            nFontStyle |= AptFontStyle_BoldSet | AptFontStyle_Bold;
        }
        if (isItalic == 0)
        {
            nFontStyle |= AptFontStyle_ItalicSet;
        }
        if (isItalic == 1)
        {
            nFontStyle |= AptFontStyle_ItalicSet | AptFontStyle_Italic;
        }
        if (isUnderline == 0)
        {
            nFontStyle |= AptFontStyle_UnderlineSet;
        }
        if (isUnderline == 1)
        {
            nFontStyle |= AptFontStyle_UnderlineSet | AptFontStyle_Underline;
        }

        nIndent = nIndentation;
        nLeftMargin = nLMargin;
        nRightMargin = nRMargin;

        if (!pFName->isUndefined())
        {
            pFName->toString(pFontName);
        }

        if (!pStringAlignment->isUndefined())
        {
            EAStringC szBuf;
            pStringAlignment->toString(szBuf);
            if (szBuf == "left" || szBuf == "true")
            {
                eAlignment = AptStringAlignment_Left;
            }
            else if (szBuf == "center")
            {
                eAlignment = AptStringAlignment_Center;
            }
            else if (szBuf == "right")
            {
                eAlignment = AptStringAlignment_Right;
            }
            else
            {
                eAlignment = AptStringAlignment_None;
            }
        }
        else
        {
            eAlignment = AptStringAlignment_None;
        }
    }
    TextFormat(const TextFormat* pNewTextObj) : pFontName("")
    {
        fSize = -1.0f;
        nColor = -1;
        eAlignment = AptStringAlignment_None;
        nFontStyle = AptFontStyle_Default;
        nIndent = -1;
        nLeftMargin = -1;
        nRightMargin = -1;
        copyTextFormatObj(pNewTextObj);
    }
    void copyTextFormatObj(const TextFormat* pNewTextObj)
    {
        if (pNewTextObj->eAlignment != AptStringAlignment_None)
        {
            eAlignment = pNewTextObj->eAlignment;
        }
        if (pNewTextObj->nColor != -1)
        {
            nColor = pNewTextObj->nColor;
        }
        if (pNewTextObj->pFontName != "")
        {
            pFontName = pNewTextObj->pFontName;
        }
        if (pNewTextObj->fSize != -1.0f)
        {
            fSize = pNewTextObj->fSize;
        }
        if (pNewTextObj->nFontStyle != AptFontStyle_Default)
        {
            nFontStyle = pNewTextObj->nFontStyle;
        }
        if (pNewTextObj->nIndent != -1)
        {
            nIndent = pNewTextObj->nIndent;
        }
        if (pNewTextObj->nLeftMargin != -1)
        {
            nLeftMargin = pNewTextObj->nLeftMargin;
        }
        if (pNewTextObj->nRightMargin != -1)
        {
            nRightMargin = pNewTextObj->nRightMargin;
        }
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }

    EAStringC pFontName;
    float fSize;
    int nColor;
    AptStringAlignment eAlignment;
    unsigned int nFontStyle;
    int nIndent;
    int nLeftMargin;
    int nRightMargin;
};

class AptError : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue*, const AptNativeString* pName) const;
    virtual bool objectMemberSet(AptValue*, const EAStringC* pName, AptValue* pValue);
    virtual ~AptError();
    AptError() : AptObject(AptVFT_Error, 8), msMessage("Error"), msName("Error") {}
    AptError(EAStringC sMessage) : AptObject(AptVFT_Error, 8), msMessage(sMessage), msName("Error") {}
    static AptValue* sMethod_toString(AptValue* pThis, int);
    static void CleanNativeFunctions();

    EAStringC msMessage;
    EAStringC msName;

    static AptNativeFunction* psMethod_toString;
};

class AptSound : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual ~AptSound() {}
    AptSound(AptCIH* pParent);
    static void CleanNativeFunctions();
    static AptValue* sMethod_attachSound(AptValue* pThis, int);
    static AptValue* sMethod_start(AptValue* pThis, int);
    static AptValue* sMethod_stop(AptValue* pThis, int);

    AptCharacter* pParentAnim;
    void* zID;
    const char* szName;

    static AptNativeFunction* psMethod_attachSound;
    static AptNativeFunction* psMethod_stop;
    static AptNativeFunction* psMethod_start;
};

class AptStage : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const EAStringC* pName) const;
    virtual ~AptStage() {}
    AptStage() : AptObject(AptVFT_Stage, 8) { setGCRoot(1); }
    static void CleanNativeFunctions();

    static AptNativeFunction* psMethod_addListener;
    static AptNativeFunction* psMethod_removeListener;
};

class AptTextFormat : public AptObject, public TextFormat
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const EAStringC* pName) const;
    virtual bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    virtual ~AptTextFormat() {}
    AptTextFormat(AptValue* pFName,
                  float fFonstSize,
                  unsigned int nFontColor,
                  int isBold,
                  int isItalic,
                  int isUnderline,
                  int nUrl,
                  int nTarget,
                  AptValue* pStringAlignment,
                  int nLMargin,
                  int nRMargin,
                  int nIndentation,
                  int nLeading)
        : AptObject(AptVFT_TextFormat, 8)
        , TextFormat(pFName,
                     fFonstSize,
                     nFontColor,
                     isBold,
                     isItalic,
                     isUnderline,
                     nUrl,
                     nTarget,
                     pStringAlignment,
                     nLMargin,
                     nRMargin,
                     nIndentation,
                     nLeading)
    {
    }
    void* operator new(size_t nSize) { return gpGCPoolManager->AllocateAptValueGC(nSize); }
    AptTextFormat(const TextFormat* pNewTextObj) : AptObject(AptVFT_TextFormat, 8), TextFormat(pNewTextObj)
    { copyTextFormatObj(pNewTextObj); }
    void operator delete(void* p, size_t nSize) { gpGCPoolManager->DeallocateAptValueGC((AptValueGC*)p, nSize); }
};

struct ButtonHitTestRecord
{
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }

    AptCIH* pCIH;
    AptMatrix matrix;
};

#include "target/external/apt/source/Apt/AptValue/AptValue.inl"

#endif
