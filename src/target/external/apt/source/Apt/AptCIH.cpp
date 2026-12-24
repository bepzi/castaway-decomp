#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include <cmath>
#include "target/external/apt/source/Apt/apteventactionset.h"
#include "target/external/apt/source/Apt/apteventactionblock.h"
#include "target/external/apt/source/Apt/aptmovieclipinformation.h"
#include "target/external/apt/source/Apt/Display/AptRenderingContext.h"
#include "target/external/apt/source/Apt/aptallocatestringparameters.h"
#include "target/external/apt/source/Apt/_Apt.inl"

int AptCIH::emptyAssetString = -1;

static const float kEmptyTextBoxSize = 4.0f;
static const float kTwipsPerPixel = 20.0f;
static const float kNoOffset = -1.0e8f;
static const float kRectLimit = 1e9f;
static const float kMinSize = 0.0001f;
static const float kMinScale = 1.1322573f;

struct ClipEventType
{
    int nFlag;
    StringCode eName;
};

static const int _nClipEvents = 6;
ClipEventType _aClipEvents[_nClipEvents] = {
    { AptEventFlag_EnterFrame, SC_onEnterFrame }, { AptEventFlag_KeyUp, SC_onKeyUp },
    { AptEventFlag_KeyDown, SC_onKeyDown },       { AptEventFlag_Load, SC_onLoad },
    { AptEventFlag_Unload, SC_onUnload },         { AptEventFlag_Data, SC_onData },
};

AptCIH::~AptCIH()
{
    ClearCIH(false);
    if (getZombieState() != AptZombieState_Zombie)
    {
        AptDisplayListState::remove(this);
    }
    if (fRot)
    {
        gpNonGCPoolManager->Deallocate(fRot, sizeof(float));
    }
}

void AptCIH::Remove()
{
    gpLinker->CancelLoad(this);
    if (gpPool->pFocusButton == this)
    {
        gpPool->pFocusButton->Release(APT_SOURCE_LOCATION(122));
        gpPool->pFocusButton = NULL;
    }

    if (gAptActionInterpreter.bShutDown)
    {
        ClearCIH(false);
    }
    else
    {
        ClearCIH(true);
    }

    gpPool->GetActionPool()->RemoveActionFor(this);
    gpPool->removeFromBIL(this);

    if (getRefCount() > 1)
    {
        AptDisplayListState::remove(this);
        if (getZombieState() == AptZombieState_None)
        {
            setIsDefined(false);
        }
    }

    Release(APT_SOURCE_LOCATION(151));
}

void AptCIH::PreDestroy()
{
    if (pData && (unsigned int)pData != kAptListHeadData)
    {
        pData->PreDestroy();
    }
    AptValue::PreDestroy();
}

void AptCIH::DestroyGCPointers()
{
    if (pData && (unsigned int)pData != kAptListHeadData)
    {
        pData->DestroyGCPointers();
    }
    if (pParent)
    {
        pParent->Release(APT_SOURCE_LOCATION(208));
    }
    pParent = NULL;

    AptValue::DestroyGCPointers();
}

void AptCIH::ClearCIH(const bool bDestroyGC)
{
    if (getZombieState() == AptZombieState_Zombie)
    {
        return;
    }
    if (isUndefined())
    {
        return;
    }

    gpPool->buttonSet.remove(this);
    gpPool->inputSet.remove(this);
    if (gpPool->pOnPress == this)
    {
        gpPool->pOnPress = gpUndefinedValue;
    }
    if (gpPool->pOnRollOver == this)
    {
        gpPool->pOnRollOver = gpUndefinedValue;
    }

    gpPool->listenerSet.remove(this);
    gpPool->removeFromBIL(this);

    for (int i = 0; i < gpPool->nNewInsts; i++)
    {
        if (gpPool->apNewInsts[i] != this)
        {
            continue;
        }

        gpPool->apNewInsts[i]->Release(APT_SOURCE_LOCATION(278));
        gpPool->apNewInsts[i] = gpPool->apNewInsts[gpPool->nNewInsts - 1];
        gpPool->nNewInsts--;
    }

    if (isAnimationInst(false))
    {
        gpPool->removeTimerFunctions(this);
    }

    if (pData)
    {
        if (bDestroyGC == true && isSpriteInst(false))
        {
            queueClipEvents(AptEventFlag_Unload, 0, false);
            AptValue* pOnUnloadFnc = findChild(StringPool::GetString(SC_onUnload), NULL);
            if (pOnUnloadFnc && pOnUnloadFnc->getIsDefined() && pOnUnloadFnc->isScriptFunction())
            {
                AptScriptFunctionBase* pFunc = pOnUnloadFnc->c_scriptfunction();
                gAptActionInterpreter.callFunction(this, pFunc, 0);
                gAptActionInterpreter.stackPop();
            }
        }

        setGCRoot(0);
        pData->PreDestroy();
        pData->DestroyGCPointers();
        SAFE_DELETE(pData);
    }

    setASChanged(false);
    setHasClass(false);
}

void AptCIH::RegisterReferences() const
{
    AptNativeHash* pNativeHash = getNativeHash();
    if (pParent)
    {
        AptValue::sReferenceRegistrationCb(this, pParent, "Parent");
    }
    if (pNativeHash)
    {
        pNativeHash->RegisterReferences(this);
    }

    if (!isSpriteInstBase(false))
    {
        return;
    }

    AptCharacterSpriteInstBase* pChar = getSpriteInstBase();
    if (!pChar)
    {
        return;
    }

    AptDisplayListState* pDisp = pChar->displayList.getState();
    pDisp->RegisterReferences(this);
}

AptNativeHash* AptCIH::getNativeHash() const
{
    if (isLevelInst())
    {
        return NULL;
    }
    if (pData)
    {
        if ((unsigned int)pData != kAptListHeadData)
        {
            return pData->GetNativeHash();
        }
        return NULL;
    }
    return NULL;
}

AptNativeHash* AptCIH::GetNativeHashVirtual() { return getNativeHash(); }

bool AptCIH::ContainsNativeHashVirtual() const { return getNativeHash() != NULL; }

AptValue* AptCIH::objectMemberLookup(AptValue* pContext, const EAStringC* pName) const
{ return AptCharacterInst::objectMemberLookup(pContext, pName); }

bool AptCIH::objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue)
{ return AptCharacterInst::objectMemberSet(pContext, pName, pValue); }

void AptCIH::Release(const char* szFuncName, const char* szFileName, int nLineNumber)
{
    int nRefCount = getRefCount();
    if (getZombieState() != AptZombieState_Zombie || nRefCount != 1)
    {
        AptValue::Release(szFuncName, szFileName, nLineNumber);
    }
}

void AptCIH::ensureStringAllocated(AptCIH* pParent)
{
    AptCharacterTextInst* pTextInst = getTextInst();
    AptCharacter* pChar = pTextInst->pCharacter;
    pTextInst->UpdateText(pParent);
    if (pTextInst->eFlags & AptTextFlag_Allocated)
    {
        return;
    }

    if (pTextInst->zID && pTextInst->zID != &emptyAssetString)
    {
        gAptFuncs.pfnDeallocateString(pTextInst->zID, pTextInst->eFlags);
    }

    AptCharacterAnimation* pParentAnim = &pParent->c_cih(false)->pData->pCharacter->pParentAnim->animation;
    if (pTextInst->mTextValue.IsEmpty())
    {
        pTextInst->zID = &emptyAssetString;
        if (pTextInst->eBoxAlignment != AptStringAlignment_None)
        {
            pTextInst->rBounds.fRight = kEmptyTextBoxSize + pTextInst->rBounds.fLeft;
            pTextInst->rBounds.fBottom = kEmptyTextBoxSize + pTextInst->rBounds.fTop;
        }

        pTextInst->fTextWidth = 0.0f;
        pTextInst->fTextHeight = 0.0f;
    }
    else
    {
        AptAllocateStringParameters asp;
        asp.bMultiline = pChar->text.bMultiLine;
        asp.bWordWrap = pChar->text.bWordWrap;
        asp.eAlignment = pTextInst->eAlignment;
        asp.eBoxAlignment = pTextInst->eBoxAlignment;
        asp.fFontHeight = pTextInst->fFontSize;

        if (pTextInst->pMyTextFormat && pTextInst->pMyTextFormat->nColor != -1)
        {
            asp.nColour = pTextInst->pMyTextFormat->nColor | kAptColourAlphaMask;
        }
        else
        {
            asp.nColour = pTextInst->nColour;
        }

        asp.nLineOffset = pTextInst->nScroll;

        if (pTextInst->pMyTextFormat && !pTextInst->pMyTextFormat->pFontName.IsEmpty())
        {
            asp.szFontName = pTextInst->pMyTextFormat->pFontName.c_str();
        }
        else if (pChar->text.nFontID >= 0)
        {
            asp.szFontName = pParentAnim->apCharacters[pTextInst->nFontID]->font.szName;
        }
        else
        {
            asp.szFontName = NULL;
        }

        asp.szString = pTextInst->mTextValue.c_str();
        asp.x0 = pTextInst->rBounds.fLeft;
        asp.x1 = pTextInst->rBounds.fRight;
        asp.y0 = pTextInst->rBounds.fTop;
        asp.y1 = pTextInst->rBounds.fBottom;

        asp.nBackColor = pTextInst->nBackColor;
        asp.nBorderColor = pTextInst->nBorderColor;
        asp.bBackground = pTextInst->bBackground;
        asp.bBorder = pTextInst->bBorder;
        asp.eFlags = pTextInst->eFlags;
        asp.pCurrString = pTextInst->zID;

        if (!pTextInst->pMyTextFormat)
        {
            asp.nFontStyle = 0;
            asp.nIndent = -1;
            asp.nLeftMargin = -1;
            asp.nRightMargin = -1;
        }
        else
        {
            if (pTextInst->pMyTextFormat->nFontStyle == AptFontStyle_Default)
            {
                asp.nFontStyle = 0;
            }
            else
            {
                asp.nFontStyle = pTextInst->pMyTextFormat->nFontStyle;
            }

            asp.nIndent = pTextInst->pMyTextFormat->nIndent;
            asp.nLeftMargin = pTextInst->pMyTextFormat->nLeftMargin;
            asp.nRightMargin = pTextInst->pMyTextFormat->nRightMargin;
        }

        pTextInst->zID = gAptFuncs.pfnAllocateString(&asp);
        if (pTextInst->eBoxAlignment != AptStringAlignment_None)
        {
            float fW = pTextInst->rBounds.fRight - pTextInst->rBounds.fLeft;
            float fW2 = asp.x1 - asp.x0;
            if (pTextInst->eBoxAlignment == AptStringAlignment_Center)
            {
                setProceduralProperty(AptProceduralProperty_X, matrix.tx - (fW2 - fW) / 2.0f, true);
            }
            else if (pTextInst->eBoxAlignment == AptStringAlignment_Right)
            {
                setProceduralProperty(AptProceduralProperty_X, (matrix.tx + fW) - fW2, true);
            }
        }

        pTextInst->rBounds.fLeft = asp.x0;
        pTextInst->rBounds.fRight = asp.x1;
        pTextInst->rBounds.fTop = asp.y0;
        pTextInst->rBounds.fBottom = asp.y1;

        pTextInst->nMaxScroll = asp.nMaxScroll;
        if (pTextInst->nScroll > pTextInst->nMaxScroll)
        {
            pTextInst->nScroll = pTextInst->nMaxScroll;
        }

        pTextInst->fTextWidth = asp.fTextWidth;
        pTextInst->fTextHeight = asp.fTextHeight;
        pTextInst->fLength = asp.fStrLen;
    }

    pTextInst->eFlags = AptTextFlag_Allocated;
}

void AptCIH::getTextExtent(float* pWidth, float* pHeight)
{
    ensureStringAllocated(pParent);
    AptCharacterTextInst* pTextInst = getTextInst();
    *pWidth = pTextInst->fTextWidth;
    *pHeight = pTextInst->fTextHeight;
}

void AptCIH::render(AptRenderingContext* pRenderingContext,
                    AptMath::ClipTransform_t*,
                    AptMaskRenderOperation eMaskOperation)
{
    if (GetProceduralProperty(AptProceduralProperty_Visible) == 0.0f)
    {
        return;
    }

    if (isSpriteInstBase(false))
    {
        AptCharacterSpriteInstBase* pSpriteInst = getSpriteInstBase();
        if (pSpriteInst->nIsCustomControl == AptCustomControl_Unknown)
        {
            AptValue* pType = pSpriteInst->GetNativeHash() ?
                                  pSpriteInst->GetNativeHash()->Lookup(StringPool::GetString(SC__type)) :
                                  NULL;
            if (pType)
            {
                pSpriteInst->nIsCustomControl = AptCustomControl_Yes;
            }
            else
            {
                pSpriteInst->nIsCustomControl = AptCustomControl_No;
            }
        }

        if (pSpriteInst->nIsCustomControl == AptCustomControl_Yes)
        {
            AptValue* pType = pSpriteInst->GetNativeHash() ?
                                  pSpriteInst->GetNativeHash()->Lookup(StringPool::GetString(SC__type)) :
                                  NULL;
            AptCIH* pRectObject = pSpriteInst->displayList.pState->pHead->pNext;
            AptValue* pTarget =
                gAptActionInterpreter.getVariable(this, NULL, StringPool::GetString(SC__target), true, true, false);
            pTarget->AddRef(APT_SOURCE_LOCATION(871));

            EAStringC sCustomProp1;
            if (!gAptFuncs.pfnCustomControlUpdate ||
                gAptFuncs.pfnCustomControlUpdate(pRectObject->getShapeInst()->pCharacter->shape.zID) == true)
            {
                sCustomProp1 = urlEncodeCustomRender();
            }

            gAptFuncs.pfnCustomControlRender(pType->c_string()->GetInternalString()->c_str(),
                                             pTarget->c_string()->GetInternalString()->c_str(),
                                             pRectObject->getShapeInst()->pCharacter->shape.zID, sCustomProp1);

            pTarget->Release(APT_SOURCE_LOCATION(881));
        }
        else
        {
            pSpriteInst->displayList.render(pRenderingContext, eMaskOperation);
        }
    }
    else if (isButtonInst(false))
    {
        AptMatrix matrix;
        pRenderingContext->getVertexMatrix(&matrix);
        gpPool->appendButtonToBIL(this, &matrix);

        AptCharacterButtonInst* pButtonInst = getButtonInst();
        pButtonInst->displayList.render(pRenderingContext, eMaskOperation);
    }
    else if (isTextInst())
    {
        AptCharacterTextInst* pTextInst = getTextInst();
        if (pTextInst->zID && pTextInst->zID != &emptyAssetString)
        {
            gAptFuncs.pfnDrawString(pTextInst->zID, eMaskOperation);
        }
    }
    else if (isStaticTextInst())
    {
        AptCharacterStaticTextInst* pStaticTextInst = getStaticTextInst();
        int i;
        pRenderingContext->pushVertexMatrix();
        pRenderingContext->appendVertexMatrix(&pStaticTextInst->pCharacter->statictext.matrix);

        AptMatrix translate = gIdentityMatrix;
        float fXOffset = kNoOffset;
        float fYOffset = kNoOffset;
        float fAdvance = 0.0f;
        float fScale = 1.0f;

        for (i = 0; i < pStaticTextInst->pCharacter->statictext.nFontRecords; i++)
        {
            int j;

            pRenderingContext->pushColourTransform();
            pRenderingContext->appendColourTransform(&pStaticTextInst->pCharacter->statictext.aRecords[i].cxform);

            AptCharacter* pFont = pStaticTextInst->pCharacter->pParentAnim->animation
                                      .apCharacters[pStaticTextInst->pCharacter->statictext.aRecords[i].nFontID];
            if (fXOffset != pStaticTextInst->pCharacter->statictext.aRecords[i].fXOffset ||
                fYOffset != pStaticTextInst->pCharacter->statictext.aRecords[i].fYOffset)
            {
                fAdvance = 0.0f;
            }

            fXOffset = pStaticTextInst->pCharacter->statictext.aRecords[i].fXOffset;
            fYOffset = pStaticTextInst->pCharacter->statictext.aRecords[i].fYOffset;
            fScale = pStaticTextInst->pCharacter->statictext.aRecords[i].fScale;

            for (j = 0; j < pStaticTextInst->pCharacter->statictext.aRecords[i].nGlyphs; j++)
            {
                translate.tx = fXOffset + fAdvance;
                translate.ty = fYOffset;
                translate.a = fScale;
                translate.d = fScale;

                AptCharacterGlyphEntry* pGlyphEntry = &pStaticTextInst->pCharacter->statictext.aRecords[i].aGlyphs[j];
                pFont->font.apGlyphs[pGlyphEntry->nIndex]->render(pRenderingContext, eMaskOperation, &translate);
                fAdvance += pGlyphEntry->nAdvance / kTwipsPerPixel;
            }

            pRenderingContext->popColourTransform();
        }

        pRenderingContext->popVertexMatrix();
    }
    else if (isMorphInst())
    {
        AptCharacterMorphInst* pMorphInst = getMorphInst();
        pRenderingContext->pushColourTransform();
        pRenderingContext->curCXForm.scale[AptColourChannel_Alpha] = 1.0f - pMorphInst->fRatio;
        gAptFuncs.pfnSetColourTransform(&pRenderingContext->curCXForm);
        pMorphInst->pCharacter->morph.pStartCharacter->render(pRenderingContext, eMaskOperation, NULL);

        pRenderingContext->curCXForm.scale[AptColourChannel_Alpha] = pMorphInst->fRatio;
        gAptFuncs.pfnSetColourTransform(&pRenderingContext->curCXForm);
        pMorphInst->pCharacter->morph.pEndCharacter->render(pRenderingContext, eMaskOperation, NULL);
        pRenderingContext->popColourTransform();
    }
    else if (isShapeInst())
    {
        AptCharacterShapeInst* pShapeInst = getShapeInst();
        pShapeInst->pCharacter->render(pRenderingContext, eMaskOperation, NULL);
    }
}

void AptCIH::_getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect)
{
    if (isLevelInst())
    {
        return;
    }

    AptCharacterInst* pInst = getCharacterInst();
    pRenderingContext->pushVertexMatrix();
    pRenderingContext->appendVertexMatrix(&matrix);

    if (isSpriteInstBase(false))
    {
        AptCharacterSpriteInstBase* pSpriteInst = getSpriteInstBase();
        pSpriteInst->displayList._getBoundingRect(pRenderingContext, pRect);
    }
    else if (isButtonInst(false))
    {
        AptCharacterButtonInst* pButtonInst = getButtonInst();
        pButtonInst->displayList._getBoundingRect(pRenderingContext, pRect);
    }
    else if (isTextInst())
    {
        AptCharacterTextInst* pTextInst = getTextInst();
        pRenderingContext->expandBoundingRect(pRect, &pTextInst->rBounds);
    }
    else if (!isMorphInst())
    {
        pInst->pCharacter->_getBoundingRect(pRenderingContext, pRect, NULL);
    }

    pRenderingContext->popVertexMatrix();
}

void AptCIH::getBoundingRect(AptRect* pRect)
{
    pRect->fLeft = kRectLimit;
    pRect->fRight = -kRectLimit;
    pRect->fBottom = -kRectLimit;
    pRect->fTop = kRectLimit;
    _getBoundingRect(gpRenderingContext, pRect);

    if (pRect->fLeft == kRectLimit && pRect->fRight == -kRectLimit && pRect->fBottom == -kRectLimit &&
        pRect->fTop == kRectLimit)
    {
        pRect->fLeft = 0.0f;
        pRect->fRight = 0.0f;
        pRect->fBottom = 0.0f;
        pRect->fTop = 0.0f;
    }
}

void AptCIH::getGlobalBoundingRect(AptRect* pRect)
{
    AptMatrix parentMatrix = gIdentityMatrix;
    for (AptCIH* pCur = pParent; pCur; pCur = pCur->pParent)
    {
        AptRenderingContext::multMatrix(&pCur->matrix, &parentMatrix, &parentMatrix);
    }

    gpRenderingContext->pushVertexMatrix();
    gpRenderingContext->appendVertexMatrix(&parentMatrix);
    getBoundingRect(pRect);
    gpRenderingContext->popVertexMatrix();
}

float AptCIH::GetProceduralProperty(AptProceduralProperty eProperty)
{
    switch (eProperty)
    {
        case AptProceduralProperty_Width:
        {
            AptRect rect;
            getBoundingRect(&rect);
            float fFloat = rect.fRight - rect.fLeft;
            return fFloat < 0.0f ? 0.0f : fFloat;
        }
        case AptProceduralProperty_Height:
        {
            AptRect rect;
            getBoundingRect(&rect);
            float fFloat = rect.fBottom - rect.fTop;
            return fFloat < 0.0f ? 0.0f : fFloat;
        }

        case AptProceduralProperty_Rotation:
        {
            if (fRot)
            {
                return *fRot;
            }
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                return 0.0f;
            }

            float t2 = APT_RAD2DEG * acosf(GetCosAngle(&matrix));
            if (matrix.b < 0.0f)
            {
                t2 = -t2;
            }

            return t2;
        }

        case AptProceduralProperty_XScale:
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                return 100.0f * matrix.a;
            }
            if (fRot)
            {
                float fTT = acosf(GetCosAngle(&matrix));
                // POTENTIAL RETAIL BUG: divides by the angle
                return 100.0f * (matrix.a / fTT);
            }
            return 100.0f * (matrix.a / GetCosAngle(&matrix));

        case AptProceduralProperty_YScale:
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                return 100.0f * matrix.d;
            }
            if (fRot)
            {
                float fTT = acosf(GetCosAngle(&matrix));
                // POTENTIAL RETAIL BUG: divides by the angle
                return 100.0f * (matrix.d / fTT);
            }
            return 100.0f * (matrix.d / GetCosAngle(&matrix));

        case AptProceduralProperty_X:
            return matrix.tx;
        case AptProceduralProperty_Y:
            return matrix.ty;
        case AptProceduralProperty_Alpha:
            return 100.0f * cxform.scale[AptColourChannel_Alpha];
        case AptProceduralProperty_Red:
            return 255.0f * cxform.translate[AptColourChannel_Red];
        case AptProceduralProperty_Green:
            return 255.0f * cxform.translate[AptColourChannel_Green];
        case AptProceduralProperty_Blue:
            return 255.0f * cxform.translate[AptColourChannel_Blue];
        case AptProceduralProperty_Visible:
            return mbIsVisible;
    }

    return -1.0f;
}

void AptCIH::setProceduralProperty(AptProceduralProperty eProperty, float fValue, bool bASChanged)
{
    switch (eProperty)
    {
        case AptProceduralProperty_Width:
        {
            setASChanged(bASChanged);
            if (fValue < 0.0f)
            {
                break;
            }
            if (fValue == 0.0f)
            {
                fValue = kMinSize;
            }

            AptRect rect;
            getBoundingRect(&rect);
            float fWidthVal = rect.fRight - rect.fLeft;
            if (fWidthVal == 0.0f)
            {
                break;
            }

            float newValue = 0.0f;
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                float fScaleScale = fValue / fWidthVal;
                if (fScaleScale < kMinSize)
                {
                    fScaleScale = kMinSize;
                }

                newValue = 100.0f * (matrix.a * fScaleScale);
                if (newValue < kMinScale)
                {
                    newValue = kMinScale;
                }

                setProceduralProperty(AptProceduralProperty_XScale, newValue, true);
            }
            else
            {
                float newValue = GetVectorLength(&matrix);
                float c = matrix.a / newValue;
                float s = matrix.b / newValue;

                newValue = matrix.a / c;
                newValue += (fValue - fWidthVal) / fWidthVal;
                if (newValue < kMinScale)
                {
                    newValue = kMinScale;
                }

                matrix.a = newValue * c;
                matrix.b = newValue * s;
            }
            break;
        }

        case AptProceduralProperty_Height:
        {
            setASChanged(bASChanged);
            if (fValue < 0.0f)
            {
                break;
            }
            if (fValue == 0.0f)
            {
                fValue = kMinSize;
            }

            AptRect rect;
            getBoundingRect(&rect);
            float fHeightVal = rect.fBottom - rect.fTop;
            if (fHeightVal == 0.0f)
            {
                break;
            }

            float newValue = 0.0f;
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                float fScaleScale = fValue / fHeightVal;
                if (fScaleScale < kMinSize)
                {
                    fScaleScale = kMinSize;
                }

                newValue = 100.0f * (matrix.d * fScaleScale);
                if (newValue < kMinScale)
                {
                    newValue = kMinScale;
                }

                setProceduralProperty(AptProceduralProperty_YScale, newValue, true);
            }
            else
            {
                float newValue = GetVectorLength(&matrix);
                float c = matrix.a / newValue;
                float s = matrix.b / newValue;

                newValue = matrix.d / c;
                newValue += (fValue - fHeightVal) / fHeightVal;
                if (newValue < kMinScale)
                {
                    newValue = kMinScale;
                }

                matrix.d = newValue * c;
                matrix.c = newValue * -s;
            }
            break;
        }

        case AptProceduralProperty_Rotation:
        {
            setASChanged(bASChanged);
            if (fValue > 180.0f || fValue < -180.0f)
            {
                // POTENTIAL RETAIL BUG: the result is not used
                std::fmod(fValue, 360.0f);
            }
            if (fValue > 180.0f)
            {
                fValue -= 360.0f;
            }

            if (!fRot)
            {
                fRot = (float*)gpNonGCPoolManager->Allocate(sizeof(*fRot));
            }
            *fRot = fValue;

            fValue *= APT_DEG2RAD;
            float c = GetCosAngle(&matrix);
            float fXS = matrix.a / c;
            float fYS = matrix.d / c;

            c = cosf(fValue);
            float s = sinf(fValue);
            matrix.a = fXS * c;
            matrix.b = fXS * s;
            matrix.c = fYS * -s;
            matrix.d = fYS * c;
            break;
        }

        case AptProceduralProperty_XScale:
        {
            setASChanged(bASChanged);
            fValue /= 100.0f;
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                matrix.a = fValue;
            }
            else
            {
                float tmp = GetVectorLength(&matrix);
                float c = matrix.a / tmp;
                float s = matrix.b / tmp;
                matrix.a = fValue * c;
                matrix.b = fValue * s;
            }
            break;
        }

        case AptProceduralProperty_YScale:
        {
            setASChanged(bASChanged);
            fValue /= 100.0f;
            if (matrix.b == 0.0f && matrix.c == 0.0f)
            {
                matrix.d = fValue;
            }
            else
            {
                float tmp = GetVectorLength(&matrix);
                float c = matrix.a / tmp;
                float s = matrix.b / tmp;
                matrix.d = fValue * c;
                matrix.c = fValue * -s;
            }
            break;
        }

        case AptProceduralProperty_X:
            setASChanged(bASChanged);
            matrix.tx = fValue;
            break;
        case AptProceduralProperty_Y:
            setASChanged(bASChanged);
            matrix.ty = fValue;
            break;
        case AptProceduralProperty_Alpha:
            setASChanged(bASChanged);
            if (fValue < 0.0f)
            {
                cxform.scale[AptColourChannel_Alpha] = 0.0f;
            }
            else
            {
                cxform.scale[AptColourChannel_Alpha] = fValue / 100.0f;
            }
            break;
        case AptProceduralProperty_Red:
            cxform.translate[AptColourChannel_Red] = fValue / 255.0f;
            break;
        case AptProceduralProperty_Green:
            cxform.translate[AptColourChannel_Green] = fValue / 255.0f;
            break;
        case AptProceduralProperty_Blue:
            cxform.translate[AptColourChannel_Blue] = fValue / 255.0f;
            break;
        case AptProceduralProperty_Visible:
            mbIsVisible = fValue > 0.5;
            break;
    }
}

int AptCIH::FindAndSetEvents()
{
    int iFound = 0;
    AptNativeHash* pNativeHash = GetNativeHashVirtual();
    for (int i = 0; i < _nClipEvents; i++)
    {
        if (pNativeHash->HasEventHandler(_aClipEvents[i].nFlag) || !(_aClipEvents[i].nFlag & AptEventFlag_ClipMask))
        {
            continue;
        }

        AptValue* pRet = findChild(StringPool::GetString(_aClipEvents[i].eName), NULL);
        if (!pRet)
        {
            continue;
        }

        pNativeHash->SetEventHandler(_aClipEvents[i].nFlag);
        if (_aClipEvents[i].nFlag & AptEventFlag_KeyMask)
        {
            iFound = 1;
        }
    }

    return iFound;
}

void AptCIH::associateInstToClass()
{
    AptCharacterInst* pCharInst = getCharacterInst();
    if (!isSpriteInst(false) && !isAnimationInst(false))
    {
        return;
    }
    if (getSpriteInstBase()->bCreatedDynamic)
    {
        return;
    }

    AptCharacterAnimation* pAnim = &pCharInst->pCharacter->pParentAnim->animation;
    AptCharacter* pCharacter = pCharInst->pCharacter;

    AptPrototype* pPrototype = new AptPrototype();
    pCharInst->GetNativeHash()->SetPrototype(pPrototype);

    AptValue* pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptValue* pPrototypeMovieClip = pMovieClip->GetNativeHashVirtual()->GetPrototype();
    pCharInst->GetNativeHash()->Set__Proto__(pPrototypeMovieClip);

    int iFound = 0;
    if (pAnim->nExports > 0)
    {
        for (int i = 0; i < pAnim->nExports; i++)
        {
            if (pCharacter != pAnim->apCharacters[pAnim->aExports[i].nID])
            {
                continue;
            }

            AptValue* pValue1 = NULL;
            if (gpObjRegistrationHash)
            {
                EAStringC strName(pAnim->aExports[i].szName);
                pValue1 = gpObjRegistrationHash->Lookup(&strName);
            }

            if (!pValue1 || !pValue1->getIsDefined())
            {
                break;
            }

            AptValue* pClassPrototype = pValue1->GetNativeHashVirtual()->GetPrototype();
            if (pClassPrototype && pClassPrototype->getIsDefined())
            {
                pCharInst->GetNativeHash()->Set__Proto__(pClassPrototype);
            }

            AptScriptFunctionBase* pFuncDef = pValue1->c_scriptfunction();
            tick();
            setHasClass(true);

            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

            gAptActionInterpreter.withStack.push(this);
            SetInCtor(true);
            gAptActionInterpreter.callFunction(this, pFuncDef, 0);
            SetInCtor(false);
            gAptActionInterpreter.withStack.pop();
            gAptActionInterpreter.stackPop();

            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

            iFound = FindAndSetEvents();
            break;
        }
    }

    if (iFound && !gpPool->inputSet.has(this))
    {
        gpPool->inputSet.add(this);
    }
}

void AptCIH::gotoState(AptCharacterButtonRecordState nNewState)
{
    AptCharacterButtonInst* pButtonInst = getButtonInst();
    if (nNewState == pButtonInst->nState)
    {
        return;
    }

    pButtonInst->nState = nNewState;
    pButtonInst->displayList.clear();

    for (int i = 0; i < pButtonInst->pCharacter->button.nButtonRecords; i++)
    {
        if (!(pButtonInst->pCharacter->button.aButtonRecords[i].eStates & pButtonInst->nState))
        {
            continue;
        }

        AptCharacterButtonRecord* pRecord = &pButtonInst->pCharacter->button.aButtonRecords[i];
        pButtonInst->displayList.placeObject(NULL, i, pRecord->pCharacter, NULL, this, 0, -1, &pRecord->cxform,
                                             &pRecord->matrix, NULL, 0.0f, NULL);
    }
}

void AptCIH::jumpToFrame(int nTargetFrame)
{
    AptCharacterSpriteInstBase* pSprInstBase = getSpriteInstBase();
    if (nTargetFrame < 0 || nTargetFrame >= pSprInstBase->pCharacter->sprite.movie.nFrames)
    {
        return;
    }
    if (nTargetFrame == pSprInstBase->nFrame)
    {
        return;
    }

    if (nTargetFrame == pSprInstBase->nFrame + 1)
    {
        pSprInstBase->nFrame = nTargetFrame;
        pSprInstBase->pCharacter->sprite.movie.doFrameControls(&pSprInstBase->displayList, this, nTargetFrame);
    }
    else
    {
        AptNativeHash* pOldObject = pSprInstBase->GetNativeHash();
        AptPseudoDisplayList* pDisplayTest = new AptPseudoDisplayList(this);
        bool bJumpAhead = nTargetFrame > pSprInstBase->nFrame;

        pSprInstBase->nFrame = nTargetFrame > pSprInstBase->nFrame ? pSprInstBase->nFrame : 0;
        while (pSprInstBase->nFrame <= nTargetFrame &&
               pSprInstBase->nFrame < pSprInstBase->pCharacter->sprite.movie.nFrames)
        {
            pSprInstBase->pCharacter->sprite.movie.DoTemporaryFrameControls(pDisplayTest, pSprInstBase->nFrame);
            pSprInstBase->nFrame++;
        }

        pSprInstBase->nFrame = nTargetFrame;
        pSprInstBase->displayList.mergeState(pDisplayTest, pOldObject, bJumpAhead);
        delete pDisplayTest;
    }

    pSprInstBase->nGotoAnded = pSprInstBase->nFrame;
    pSprInstBase->pCharacter->sprite.movie.queueFrameActions(this, pSprInstBase->nFrame);
}

void AptCIH::SetEventHandler(int nEvent) { GetNativeHashVirtual()->SetEventHandler(nEvent); }

void AptCIH::RemoveEventHandler(int nEvent) { GetNativeHashVirtual()->RemoveEventHandler(nEvent); }

int AptCIH::HasEvent(int nEvent)
{
    AptNativeHash* pHash = GetNativeHashVirtual();
    return getSpriteInstBase()->HasClipAction(nEvent) ||
           (pHash->mp__proto__ && pHash->mp__proto__->GetNativeHashVirtual()->HasEventHandler(nEvent)) ||
           pHash->HasEventHandler(nEvent);
}

bool AptCIH::queueClipEvents(int nEventFlags, unsigned int input, int bFromListenerSet)
{
    if (isTextInst())
    {
        return false;
    }

    AptCharacterSpriteInstBase* pSprInstBase = getSpriteInstBase();
    if (!HasEvent(nEventFlags))
    {
        return false;
    }

    bool bQueuedClipEvent = false;
    if (pSprInstBase->pClipActions)
    {
        for (int i = 0; i < pSprInstBase->pClipActions->nEventActions; i++)
        {
            if (!(pSprInstBase->pClipActions->aEventActions[i].nTriggers & nEventFlags))
            {
                continue;
            }

            switch (nEventFlags)
            {
                case AptEventFlag_EnterFrame:
                    gpPool->addActionFront(&pSprInstBase->pClipActions->aEventActions[i].actions, this, gNullInput);
                    bQueuedClipEvent = true;
                    break;

                case AptEventFlag_KeyPress:
                {
                    AptInputType eType = (AptInputType)(input >> kAptInputTypeShift);
                    if (pSprInstBase->pClipActions->aEventActions[i].nKeyCode == eType)
                    {
                        gpPool->addActionFront(&pSprInstBase->pClipActions->aEventActions[i].actions, this, input);
                        bQueuedClipEvent = true;
                    }
                    break;
                }

                case AptEventFlag_Initialize:
                case AptEventFlag_Construct:
                case AptEventFlag_Unload:
                {
                    const EAStringC* sEvent =
                        StringPool::GetString(nEventFlags == AptEventFlag_Initialize ? SC_onLoad : SC_onUnload);
                    AptScriptFunctionByteCodeBlock* pFunc = new AptScriptFunctionByteCodeBlock(
                        pSprInstBase->pClipActions->aEventActions[i].actions.aActionStream, -1,
                        gAptActionInterpreter.constantPool, sEvent->GetBuffer(), this, NULL);

                    AptActionSetup oActionSetup;
                    void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

                    gAptActionInterpreter.thisStack.push(this);
                    pFunc->AddRef(APT_SOURCE_LOCATION(2001));
                    gAptActionInterpreter.callFunction(this, pFunc, 0);
                    pFunc->Release(APT_SOURCE_LOCATION(2004));
                    gAptActionInterpreter.thisStack.pop();

                    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
                    bQueuedClipEvent = true;
                    break;
                }

                default:
                    gpPool->addActionBack(&pSprInstBase->pClipActions->aEventActions[i].actions, this, input);
                    bQueuedClipEvent = true;
                    break;
            }
        }
    }

    if (!bFromListenerSet)
    {
        return bQueuedClipEvent;
    }

    int nEventIndex = 0;
    for (int i = 0; i < _nClipEvents; i++)
    {
        if (_aClipEvents[i].nFlag & nEventFlags)
        {
            nEventIndex = i;
            break;
        }
    }

    AptNativeHash* pThisNativeHash = GetNativeHashVirtual();
    AptValue* pValue = pThisNativeHash->Lookup(StringPool::GetString(_aClipEvents[nEventIndex].eName));
    if (pValue)
    {
        if (_aClipEvents[nEventIndex].nFlag == AptEventFlag_RollOut ||
            _aClipEvents[nEventIndex].nFlag == AptEventFlag_RollOver)
        {
            gpPool->addFunctionBack(this, pValue, 0, input);
        }
        else
        {
            gpPool->addFunctionFront(this, pValue, 0, input);
        }

        bQueuedClipEvent = true;
    }
    else
    {
        AptValue* pValue = findChild(StringPool::GetString(_aClipEvents[nEventIndex].eName), NULL);
        if (pValue && pValue->getIsDefined())
        {
            AptScriptFunctionBase* pFuncBase = pValue->c_scriptfunction();
            if (pFuncBase->mpCIH != this)
            {
                pValue = pFuncBase->Duplicate(this);
                pValue->setGCRoot(1);
            }

            if (_aClipEvents[nEventIndex].nFlag == AptEventFlag_RollOut ||
                _aClipEvents[nEventIndex].nFlag == AptEventFlag_RollOver ||
                _aClipEvents[nEventIndex].nFlag == AptEventFlag_Load)
            {
                gpPool->addFunctionBack(this, pValue, 0, input);
            }
            else
            {
                gpPool->addFunctionFront(this, pValue, 0, input);
            }

            bQueuedClipEvent = true;
        }
    }

    return bQueuedClipEvent;
}

void AptCIH::tick()
{
    if (isSpriteInstBase(false))
    {
        AptCharacterSpriteInstBase* pSpriteInst = getSpriteInstBase();
        pSpriteInst->nGotoAnded = 0;
        if (pSpriteInst->bIsPlaying)
        {
            if (pSpriteInst->bCreatedDynamic == 1)
            {
                pSpriteInst->nFrame = 0;
            }
            else
            {
                pSpriteInst->nFrame++;
            }

            if (pSpriteInst->nFrame == 1 && pSpriteInst->pCharacter->sprite.movie.nFrames == 1)
            {
                pSpriteInst->nFrame = 0;
                goto events;
            }
            if (pSpriteInst->nFrame == pSpriteInst->pCharacter->sprite.movie.nFrames)
            {
                jumpToFrame(0);
                goto events;
            }
        }

        if (pSpriteInst->bIsPlaying)
        {
            pSpriteInst->pCharacter->sprite.movie.doFrameControls(&pSpriteInst->displayList, this, pSpriteInst->nFrame);
        }

        if (pSpriteInst->bIsPlaying)
        {
            pSpriteInst->nGotoAnded = -pSpriteInst->nFrame;
            pSpriteInst->pCharacter->sprite.movie.queueFrameActions(this, pSpriteInst->nFrame);
            pSpriteInst->nGotoAnded = pSpriteInst->nFrame;
        }

    events:
        if ((!pSpriteInst->bJustLoaded || isAnimationInst(false)) && HasEvent(AptEventFlag_EnterFrame))
        {
            queueClipEvents(AptEventFlag_EnterFrame);
        }

        if (pSpriteInst->bJustLoaded)
        {
            queueClipEvents(AptEventFlag_Load);
            pSpriteInst->bJustLoaded = false;
        }

        pSpriteInst->displayList.tick();
    }
    else if (isButtonInst(false))
    {
        AptCharacterButtonInst* pButtonInst = getButtonInst();
        pButtonInst->displayList.tick();
    }
}

void AptCIH::resetChildrenASChanged()
{
    for (AptCIH* pCur = getSpriteInstBase()->displayList.pState->pHead->pNext; pCur; pCur = pCur->pNext)
    {
        pCur->setASChanged(false);
    }
}

void AptCIH::gotoFrame(int nTargetFrame, bool bPlay)
{
    jumpToFrame(nTargetFrame);
    getSpriteInstBase()->bIsPlaying = bPlay;
}

void AptCIH::localToGlobal(AptMatrix* pPoint)
{
    for (AptCIH* pCur = this; pCur; pCur = pCur->pParent)
    {
        AptRenderingContext::multMatrix(&pCur->matrix, pPoint, pPoint);
    }
}

AptCIH* AptCIH::getRootAnimation()
{
    AptCIH* pSprtTmp = this;
    while (!pSprtTmp->isAnimationInst(false) && !pSprtTmp->isLevelInst())
    {
        pSprtTmp = pSprtTmp->pParent;
    }

    return pSprtTmp;
}

void AptCIH::decZombieCount()
{
    if (!--nZombieCounter)
    {
        AptUpdateZombieVector(false);
    }
}

void AptCIH::GetMovieclipInfo(AptMovieclipInformation* pMCInfo)
{
    AptVirtualFunctionTable_Indices eType = getVtblIndex();
    switch (eType)
    {
        case AptVFT_CharacterShapeInst:
            pMCInfo->nShapes++;
            break;
        case AptVFT_CharacterSpriteInst:
            pMCInfo->nMovieClips++;
            break;
        case AptVFT_CharacterButtonInst:
            pMCInfo->nButtons++;
            getButtonInst()->displayList.getState()->GetMovieclipInfo(pMCInfo);
            break;
        case AptVFT_CharacterTextInst:
            pMCInfo->nDynamicText++;
            break;
        case AptVFT_CharacterStaticTextInst:
            pMCInfo->nStaticText++;
            break;
        case AptVFT_CharacterMorphInst:
            pMCInfo->nMorph++;
            break;
        case AptVFT_CharacterAnimationInst:
            pMCInfo->nAnimations++;
            break;
    }

    if (isSpriteInstBase(false))
    {
        getSpriteInstBase()->displayList.getState()->GetMovieclipInfo(pMCInfo);
    }
}
