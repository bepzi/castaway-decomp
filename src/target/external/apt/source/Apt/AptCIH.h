#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTCIH_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTCIH_H

#include <math.h>

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/source/Apt/Display/aptcxform.h"
#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/string/EAString.h"
#include "target/external/apt/include/apt/AptStd/AptMath.h"

enum AptProceduralProperty
{
    AptProceduralProperty_X = 0,
    AptProceduralProperty_Y = 1,
    AptProceduralProperty_XScale = 2,
    AptProceduralProperty_YScale = 3,
    AptProceduralProperty_Width = 4,
    AptProceduralProperty_Height = 5,
    AptProceduralProperty_Rotation = 6,
    AptProceduralProperty_Alpha = 7,
    AptProceduralProperty_Red = 8,
    AptProceduralProperty_Green = 9,
    AptProceduralProperty_Blue = 10,
    AptProceduralProperty_Visible = 11
};

struct AptCharacterAnimationInst;
struct AptCharacterButtonInst;
struct AptCharacterInst;
struct AptCharacterMorphInst;
struct AptCharacterShapeInst;
struct AptCharacterSpriteInst;
struct AptCharacterSpriteInstBase;
struct AptCharacterStaticTextInst;
struct AptCharacterTextInst;
struct AptMatrix;
struct AptMovieclipInformation;
class AptNativeHash;
struct AptRect;
struct AptRenderingContext;
class AptValue;
class EAStringC;

extern unsigned int gNullInput;

static const unsigned int kAptListHeadData = 0xBAADF00D;

enum AptZombieState
{
    AptZombieState_None = 0,
    AptZombieState_Zombie = 1,
    AptZombieState_Unknown2 = 2
};

class AptCIH : public AptValueGC
{
public:
    virtual void Release(const char* szFuncName, const char* szFileName, int nLineNumber);
    virtual AptNativeHash* GetNativeHashVirtual();
    virtual bool ContainsNativeHashVirtual() const;
    virtual void setHasClass(int bHasClass) { mbHasClass = bHasClass != 0; }
    virtual int getHasClass() const { return mbHasClass; }
    virtual AptValue* objectMemberLookup(AptValue* pContext, const EAStringC* pName) const;
    virtual bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptCIH();
    void setASChanged(int bChanged) { mbASChange = bChanged != 0; }
    int getASChanged() const { return mbASChange; }
    void setZombieSate(int nState) { mbIsZombie = nState; }
    int getZombieState() const { return mbIsZombie; }
    void incZombieCount() { nZombieCounter++; }
    int getZombieCount() { return nZombieCounter; }
    AptCIH(AptVirtualFunctionTable_Indices eType, AptCharacterInst* pInstData, AptCIH* _pParent = 0)
        : AptValueGC(eType, CIH_ONLY_TAG)
    {
        pData = pInstData;
        matrix.a = 1.0f;
        matrix.b = 0.0f;
        matrix.c = 0.0f;
        matrix.d = 1.0f;
        matrix.tx = 0.0f;
        matrix.ty = 0.0f;

        cxform.scale[0] = 1.0f;
        cxform.scale[1] = 1.0f;
        cxform.scale[2] = 1.0f;
        cxform.scale[3] = 1.0f;
        cxform.translate[0] = 0.0f;
        cxform.translate[1] = 0.0f;
        cxform.translate[2] = 0.0f;
        cxform.translate[3] = 0.0f;

        pParent = _pParent;
        if (_pParent)
        {
            _pParent->AddRef(APT_SOURCE_LOCATION(99));
        }

        mbASChange = 0;
        mbHasClass = 0;
        mbIsZombie = AptZombieState_None;
        nZombieCounter = 0;
        setGCRoot(1);
        nCreatedOnFrame = -1;
        SetAllowDelayedDeletion(false);
        mbIsVisible = 1;
        mbInCtor = 0;
        fRot = NULL;
    }
    AptCharacterSpriteInst* getSpriteInst() const { return (AptCharacterSpriteInst*)pData; }
    AptCharacterSpriteInstBase* getSpriteInstBase() const { return (AptCharacterSpriteInstBase*)pData; }
    AptCharacterTextInst* getTextInst() const { return (AptCharacterTextInst*)pData; }
    void Remove();
    void ClearCIH(bool bDestroyGC);
    AptNativeHash* getNativeHash() const;
    void ensureStringAllocated(AptCIH* pParent);
    void getTextExtent(float* pWidth, float* pHeight);
    void render(AptRenderingContext* pRenderingContext,
                AptMath::ClipTransform_t*,
                AptMaskRenderOperation eMaskOperation);
    void _getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect);
    void getBoundingRect(AptRect* pRect);
    void getGlobalBoundingRect(AptRect* pRect);
    float GetProceduralProperty(AptProceduralProperty eProperty);
    void setProceduralProperty(AptProceduralProperty eProperty, float fValue, bool bASChanged);
    int FindAndSetEvents();
    void associateInstToClass();
    void gotoState(AptCharacterButtonRecordState nNewState);
    void jumpToFrame(int nTargetFrame);
    void SetEventHandler(int nEvent);
    void RemoveEventHandler(int nEvent);
    int HasEvent(int nEvent);
    bool queueClipEvents(int nEventFlags, unsigned int input = gNullInput, int bFromListenerSet = true);
    void tick();
    void resetChildrenASChanged();
    void gotoFrame(int nTargetFrame, bool bPlay);
    void localToGlobal(AptMatrix* pPoint);
    AptCIH* getRootAnimation();
    void decZombieCount();
    void GetMovieclipInfo(AptMovieclipInformation* pMCInfo);
    AptCharacterStaticTextInst* getStaticTextInst() const { return (AptCharacterStaticTextInst*)pData; }
    AptCharacterMorphInst* getMorphInst() const { return (AptCharacterMorphInst*)pData; }
    AptCharacterButtonInst* getButtonInst() const { return (AptCharacterButtonInst*)pData; }
    AptCharacterAnimationInst* getAnimationInst() const { return (AptCharacterAnimationInst*)pData; }
    AptCharacterShapeInst* getShapeInst() const { return (AptCharacterShapeInst*)pData; }
    AptCharacterInst* getCharacterInst() const { return pData; }
    bool isSpriteInst(bool bUndefOK) const
    { return getVtblIndex() == AptVFT_CharacterSpriteInst && (bUndefOK || !isUndefined()); }
    bool isCharacterInst() const
    {
        return getVtblIndex() >= AptVFT_CharacterShapeInst && getVtblIndex() <= AptVFT_CharacterLevelInst &&
               !isUndefined();
    }
    bool isButtonInst(bool bUndefOK) const
    { return getVtblIndex() == AptVFT_CharacterButtonInst && (bUndefOK || !isUndefined()); }
    bool isShapeInst() const { return getVtblIndex() == AptVFT_CharacterShapeInst && !isUndefined(); }
    bool isTextInst() const { return getVtblIndex() == AptVFT_CharacterTextInst && !isUndefined(); }
    bool isStaticTextInst() const { return getVtblIndex() == AptVFT_CharacterStaticTextInst && !isUndefined(); }
    bool isMorphInst() const { return getVtblIndex() == AptVFT_CharacterMorphInst && !isUndefined(); }
    bool isAnimationInst(bool bUndefOK) const
    { return getVtblIndex() == AptVFT_CharacterAnimationInst && (bUndefOK || !isUndefined()); }
    bool isLevelInst() const { return getVtblIndex() == AptVFT_CharacterLevelInst && !isUndefined(); }
    bool isSpriteInstBase(bool bUndefOK) const { return isSpriteInst(bUndefOK) || isAnimationInst(bUndefOK); }
    static float GetCosAngle(const AptMatrix* const matrix)
    {
        if (matrix->b == 0.0f && matrix->c == 0.0f)
        {
            return 1.0f;
        }
        return matrix->a / GetVectorLength(matrix);
    }
    static float GetVectorLength(const AptMatrix* matrix)
    {
        if (matrix->b == 0.0f && matrix->c == 0.0f)
        {
            return matrix->a;
        }
        return sqrtf(matrix->a * matrix->a + matrix->b * matrix->b);
    }
    bool IsInCtor() const { return mbInCtor; }

    void SetInCtor(unsigned int bInCtor) { mbInCtor = bInCtor; }

    EAStringC mMyName;
    AptMatrix matrix;
    AptCXForm cxform;
    AptCIH* pParent;
    AptCharacterInst* pData;
    AptCIH* pPrev;
    AptCIH* pNext;
    int nDepth : 17;
    int nCreatedOnFrame : 14;

    static int emptyAssetString;

protected:
    unsigned int nZombieCounter : 16;
    unsigned int mbASChange : 1;
    unsigned int mbHasClass : 1;
    unsigned int mbIsZombie : 2;
    unsigned int mbIsVisible : 1;
    unsigned int mbInCtor : 1;
    float* fRot;
};

#endif
