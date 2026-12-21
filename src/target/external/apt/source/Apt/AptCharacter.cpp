#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptTextMembers.h"
#include "target/external/apt/source/Apt/AptObject/AptGlobalObject.inl"
#include "target/external/apt/source/Apt/AptObject/AptGlobalObject.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/source/Apt/_AptLoad.h"
#include "target/external/apt/source/Apt/_AptSet.h"

#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState_enums.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/aptimport.h"
#include "target/external/apt/source/Apt/aptexport.h"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptSpriteMembers.h"
#include "target/external/apt/source/Apt/Display/AptRenderingContext.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"


static const int aSpriteGperfToActionFlag[19] = { AptEventFlag_Data,
                                                  AptEventFlag_DragOut,
                                                  AptEventFlag_DragOver,
                                                  AptEventFlag_EnterFrame,
                                                  AptEventFlag_KeyDown,
                                                  AptEventFlag_KeyUp,
                                                  -1,
                                                  AptEventFlag_Load,
                                                  AptEventFlag_MouseDown,
                                                  AptEventFlag_MouseMove,
                                                  AptEventFlag_MouseUp,
                                                  AptEventFlag_Press,
                                                  AptEventFlag_Release,
                                                  AptEventFlag_ReleaseOutside,
                                                  AptEventFlag_RollOut,
                                                  AptEventFlag_RollOver,
                                                  -1,
                                                  AptEventFlag_Unload,
                                                  AptEventFlag_MouseWheel };
AptNativeFunction* AptCharacterInst::psMethod_gotoAndStop;
AptNativeFunction* AptCharacterInst::psMethod_gotoAndPlay;
AptNativeFunction* AptCharacterInst::psMethod_attachMovie;
AptNativeFunction* AptCharacterInst::psMethod_loadMovie;
AptNativeFunction* AptCharacterInst::psMethod_unloadMovie;
AptNativeFunction* AptCharacterInst::psMethod_duplicateMovieClip;
AptNativeFunction* AptCharacterInst::psMethod_removeMovieClip;
AptNativeFunction* AptCharacterInst::psMethod_removeTextField;
AptNativeFunction* AptCharacterInst::psMethod_createTextField;
AptNativeFunction* AptCharacterInst::psMethod_getDepth;
AptNativeFunction* AptCharacterInst::psMethod_swapDepths;
AptNativeFunction* AptCharacterInst::psMethod_setMask;
AptNativeFunction* AptCharacterInst::psMethod_getBounds;
AptNativeFunction* AptCharacterInst::psMethod_startDrag;
AptNativeFunction* AptCharacterInst::psMethod_hitTest;
AptNativeFunction* AptCharacterInst::psMethod_createEmptyMovieClip;
AptNativeFunction* AptCharacterInst::psMethod_loadVariables;
AptNativeFunction* AptCharacterInst::psMethod_stop;
AptNativeFunction* AptCharacterInst::psMethod_play;
AptNativeFunction* AptCharacterInst::psMethod_nextFrame;
AptNativeFunction* AptCharacterInst::psMethod_prevFrame;
AptNativeFunction* AptCharacterInst::psMethod_getBytesTotal;
AptNativeFunction* AptCharacterInst::psMethod_getBytesLoaded;
AptNativeFunction* AptCharacterInst::psMethod_setTextFormat;
AptNativeFunction* AptCharacterInst::psMethod_getNewTextFormat;
AptNativeFunction* AptCharacterInst::psMethod_getTextFormat;
AptNativeFunction* AptCharacterInst::psMethod_localToGlobal;

void AptCharacter::render(AptRenderingContext* pRenderingContext,
                          AptMaskRenderOperation eMaskOperation,
                          AptMatrix* pMatrix)
{
    if (pMatrix)
    {
        pRenderingContext->pushVertexMatrix();
        pRenderingContext->appendVertexMatrix(pMatrix);
    }
    switch (eType)
    {
        case AptCharacterType_Shape:
            gAptFuncs.pfnDrawRenderingUnit(shape.zID, eMaskOperation);
            break;
        case AptCharacterType_None:
            break;
    }
    if (pMatrix)
    {
        pRenderingContext->popVertexMatrix();
    }
}

void AptCharacter::_getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect, AptMatrix* pMatrix)
{
    if (pMatrix)
    {
        pRenderingContext->pushVertexMatrix();
        pRenderingContext->appendVertexMatrix(pMatrix);
    }
    switch (eType)
    {
        case AptCharacterType_None:
            break;
        case AptCharacterType_Shape:
            pRenderingContext->expandBoundingRect(pRect, &shape.rBounds);
            break;
        case AptCharacterType_StaticText:
            pRenderingContext->expandBoundingRect(pRect, &statictext.rBounds);
            break;
    }
    if (pMatrix)
    {
        pRenderingContext->popVertexMatrix();
    }
}

AptCharacterSpriteInstBase::AptCharacterSpriteInstBase()
{
    pClipActions = NULL;
    bJustLoaded = 0;
    bIsPlaying = 1;
    nGotoAnded = 0;
    nIsCustomControl = 0;
    nObjectClipActions = 0;
    SetNativeHash(new AptNativeHash(8));
    nFrame = -1;
    bCreatedDynamic = 0;
    AptValue* pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptValue* pPrototypeMovieClip = pMovieClip->GetNativeHashVirtual()->GetPrototype();
    GetNativeHash()->Set__Proto__(pPrototypeMovieClip);
}

AptCharacterSpriteInstBase::~AptCharacterSpriteInstBase()
{
    if (bCreatedDynamic == 1)
    {
        gpNonGCPoolManager->Deallocate(pCharacter, sizeof(AptCharacter));
    }
}

void AptCharacterSpriteInstBase::PreDestroy() { displayList.PreDestroy(); }

void AptCharacterTextInst::SetText(AptCIH* const pParent)
{
    if (!mVarValue.IsEmpty())
    {
        if (*mVarValue.c_str() == '$')
        {
            mTextValue = mVarValue;
            return;
        }
        AptCIH* pLocalParent = pParent;
        while (pLocalParent && !pLocalParent->isSpriteInstBase(false))
        {
            if (!pLocalParent->pParent)
            {
                break;
            }
            pLocalParent = pLocalParent->pParent;
        }
        AptValue* pValue = gAptActionInterpreter.getVariable(pLocalParent, NULL, &mVarValue, 1, 1, 0);
        if (pValue->isUndefined())
        {
            AptString* pString = AptString::Create();
            if (pCharacter->text.szInitialText)
            {
                pString->str = EAStringC(pCharacter->text.szInitialText);
            }
            else
            {
                pString->str = EAStringC("");
            }
            mTextValue = pString->str;
            gAptActionInterpreter.setVariable(pLocalParent, NULL, &mVarValue, pString, 1, 1, 0);
            return;
        }
        pValue->toString(mTextValue);
    }
}

void AptCharacterTextInst::UpdateText(AptCIH* const pParent)
{
    if (!mVarValue.IsEmpty())
    {
        if (*mVarValue.c_str() == '$')
        {
            return;
        }
        EAStringC strNewText;
        AptCIH* pLocalParent = pParent;
        while (pLocalParent && !pLocalParent->isSpriteInstBase(false))
        {
            if (!pLocalParent->pParent)
            {
                break;
            }
            pLocalParent = pLocalParent->pParent;
        }
        AptValue* pValue = gAptActionInterpreter.getVariable(pLocalParent, NULL, &mVarValue, 1, 1, 0);
        if (pValue->isUndefined())
        {
            if (pCharacter->text.szInitialText)
            {
                strNewText = EAStringC(pCharacter->text.szInitialText);
            }
            else
            {
                strNewText = EAStringC("");
            }
        }
        else
        {
            pValue->toString(strNewText);
        }
        if (mTextValue != strNewText)
        {
            mTextValue = strNewText;
            eFlags &= ~AptTextFlag_Allocated;
            eFlags |= AptTextFlag_Text;
        }
    }
}


AptCharacterTextInst::AptCharacterTextInst()
{
    zID = NULL;
    nMaxScroll = 1;
    nScroll = 1;
    nBackColor = 0xFFFFFFFF;
    nBorderColor = 0xFF000000;
    eBoxAlignment = AptStringAlignment_None;
    nMaxChars = 0;
    fTextWidth = 0.0f;
    fTextHeight = 0.0f;
    nFontStyle = 0;
    bCreatedDynamic = 0;
    bBorder = 0;
    bBackground = 0;
    bMouseWheelEnabled = bDefaultMouseWheel;
    pMyTextFormat = NULL;
}

AptCharacterTextInst::~AptCharacterTextInst()
{
    nColour = 0;
    nFontID = 0;
    fFontSize = 0.0f;
    if (pMyTextFormat)
    {
        SAFE_DELETE(pMyTextFormat);
    }
    if (zID && zID != &AptCIH::emptyAssetString)
    {
        gAptFuncs.pfnDeallocateString(zID, AptTextFlag_Text);
        zID = NULL;
    }
    if (bCreatedDynamic)
    {
        if (pCharacter)
        {
            gpNonGCPoolManager->Deallocate(pCharacter, sizeof(AptCharacter));
        }
    }
}

AptValue* AptCharacterInst::_gotoAndX(AptValue* pThis, int nParams, int bPlay)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pFrame = gAptActionInterpreter.stackAt(0);
    int nFrame;
    AptCIH* pCIH = pThis->c_cih(false);
    if (!pCIH || pCIH->isLevelInst())
    {
        return gpUndefinedValue;
    }
    if (pFrame->isString())
    {
        AptCharacterSpriteInstBase* pInstBase = pCIH->getSpriteInstBase();
        AptCharacter* pCharacter = pInstBase->pCharacter;
        AptString* pAptString = pFrame->c_string();
        EAStringC* pInternalString = pAptString->GetInternalString();
        nFrame = pCharacter->sprite.movie.labelToFrame(pInternalString) + 1;
    }
    else
    {
        nFrame = pFrame->toInteger();
    }
    if (nFrame - 1 >= 0)
    {
        pThis->c_cih(false)->jumpToFrame(nFrame - 1);
        pThis->c_cih(false)->getSpriteInstBase()->bIsPlaying = bPlay != 0;
    }
    return gpUndefinedValue;
}

void AptCharacterInst::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_gotoAndPlay, SOURCE_LINE(544));
    APT_RELEASE_NATIVE(psMethod_gotoAndStop, SOURCE_LINE(545));
    APT_RELEASE_NATIVE(psMethod_prevFrame, SOURCE_LINE(546));
    APT_RELEASE_NATIVE(psMethod_nextFrame, SOURCE_LINE(547));
    APT_RELEASE_NATIVE(psMethod_stop, SOURCE_LINE(548));
    APT_RELEASE_NATIVE(psMethod_play, SOURCE_LINE(549));
    APT_RELEASE_NATIVE(psMethod_loadVariables, SOURCE_LINE(550));
    APT_RELEASE_NATIVE(psMethod_attachMovie, SOURCE_LINE(551));
    APT_RELEASE_NATIVE(psMethod_loadMovie, SOURCE_LINE(552));
    APT_RELEASE_NATIVE(psMethod_unloadMovie, SOURCE_LINE(553));
    APT_RELEASE_NATIVE(psMethod_duplicateMovieClip, SOURCE_LINE(554));
    APT_RELEASE_NATIVE(psMethod_removeMovieClip, SOURCE_LINE(555));
    APT_RELEASE_NATIVE(psMethod_createTextField, SOURCE_LINE(556));
    APT_RELEASE_NATIVE(psMethod_removeTextField, SOURCE_LINE(557));
    APT_RELEASE_NATIVE(psMethod_getDepth, SOURCE_LINE(558));
    APT_RELEASE_NATIVE(psMethod_getBounds, SOURCE_LINE(559));
    APT_RELEASE_NATIVE(psMethod_hitTest, SOURCE_LINE(560));
    APT_RELEASE_NATIVE(psMethod_startDrag, SOURCE_LINE(561));
    APT_RELEASE_NATIVE(psMethod_createEmptyMovieClip, SOURCE_LINE(562));
    APT_RELEASE_NATIVE(psMethod_getNewTextFormat, SOURCE_LINE(563));
    APT_RELEASE_NATIVE(psMethod_getTextFormat, SOURCE_LINE(564));
    APT_RELEASE_NATIVE(psMethod_setTextFormat, SOURCE_LINE(565));
    APT_RELEASE_NATIVE(psMethod_getBytesTotal, SOURCE_LINE(566));
    APT_RELEASE_NATIVE(psMethod_getBytesLoaded, SOURCE_LINE(567));
    APT_RELEASE_NATIVE(psMethod_swapDepths, SOURCE_LINE(568));
    APT_RELEASE_NATIVE(psMethod_setMask, SOURCE_LINE(569));
    APT_RELEASE_NATIVE(psMethod_localToGlobal, SOURCE_LINE(570));
}

AptValue* AptCharacterInst::sMethod_gotoAndStop(AptValue* pThis, int nParams) { return _gotoAndX(pThis, nParams, 0); }

AptValue* AptCharacterInst::sMethod_gotoAndPlay(AptValue* pThis, int nParams) { return _gotoAndX(pThis, nParams, 1); }

inline AptCharacter* findCharacterInLibrary(AptCIH* pThis, EAStringC* sIDName, bool bSearchImports);

AptValue* AptCharacterInst::sMethod_attachMovie(AptValue* pThis, int nParams)
{
    AptValue* pIDName = gAptActionInterpreter.stackAt(0);
    AptValue* pTargetName = gAptActionInterpreter.stackAt(1);
    AptValue* pDepth = gAptActionInterpreter.stackAt(2);
    AptValue* pRef = nParams >= 4 ? gAptActionInterpreter.stackAt(3) : NULL;
    EAStringC sIDName;
    pIDName->toString(sIDName);
    AptCharacter* pNewCharacter = findCharacterInLibrary(pThis->c_cih(false), &sIDName, true);
    if (pNewCharacter)
    {
        EAStringC sBuf;
        pTargetName->toString(sBuf);
        AptCIH* pSourceCIH = pThis->c_cih(false);
        AptCIH* pNew = pSourceCIH->getSpriteInstBase()->displayList.placeObject(
            NULL, pDepth->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH, pNewCharacter, &sBuf, pSourceCIH, 1, -1, NULL,
            NULL, NULL, 0.0f, pRef);
        gpPool->_tickNewInsts();
        if (pNew)
        {
            return pNew;
        }
    }
    return gpUndefinedValue;
}

inline AptCharacter* findCharacterInLibrary(AptCIH* pThis, EAStringC* sIDName, bool bSearchImports)
{
    AptCharacterAnimation* pAnim = &pThis->getCharacterInst()->pCharacter->pParentAnim->animation;
    for (int i = 0; i < pAnim->nExports; i++)
    {
        if (sIDName->EqualNoCase(pAnim->aExports[i].szName))
        {
            return pAnim->apCharacters[pAnim->aExports[i].nID];
        }
    }
    if (bSearchImports)
    {
        for (int i = 0; i < pAnim->nImports; i++)
        {
            if (sIDName->EqualNoCase(pAnim->aImports[i].szName))
            {
                return pAnim->apCharacters[pAnim->aImports[i].nID];
            }
        }
    }
    AptCIH* pThispParent = pThis->c_cih(false)->pParent;
    if (pThispParent)
    {
        return findCharacterInLibrary(pThispParent, sIDName, false);
    }
    return NULL;
}

AptValue* AptCharacterInst::sMethod_loadMovie(AptValue* pThis, int)
{
    AptValue* pNewMovie = gAptActionInterpreter.stackAt(0);
    EAStringC sMovieName;
    pNewMovie->toString(sMovieName);
    int nLength = sMovieName.Size();
    if (nLength == 0 ||
        ((sMovieName[nLength - 1] == 'f' || sMovieName[nLength - 1] == 'F') &&
         (sMovieName[nLength - 2] == 'w' || sMovieName[nLength - 2] == 'W') &&
         (sMovieName[nLength - 3] == 's' || sMovieName[nLength - 3] == 'S') && sMovieName[nLength - 4] == '.'))
    {
        EAStringC sBuf;
        sBuf = sMovieName;
        if (nLength >= 4)
        {
            sBuf.Delete(nLength - 4, 4);
        }
        AptActionInterpreter::getName(pThis->c_cih(false), sMovieName);
        gpLinker->Load(sBuf, sMovieName);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_unloadMovie(AptValue* pThis, int)
{
    AptCIH* pCIH = pThis->c_cih(false);
    EAStringC sBuf;
    AptActionInterpreter::getName(pCIH, sBuf);
    gpLinker->Load("", sBuf);
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_duplicateMovieClip(AptValue* pThis, int nParams)
{
    AptValue* pTarget = gAptActionInterpreter.stackAt(0);
    AptValue* pDepth = gAptActionInterpreter.stackAt(1);
    AptValue* pRef;
    if (nParams >= 3)
    {
        pRef = gAptActionInterpreter.stackAt(2);
    }
    else
    {
        pRef = NULL;
    }
    int nDepthInt = pDepth->toInteger();
    return gAptActionInterpreter._doCloneSprite(pThis->c_cih(false), NULL, pThis->c_cih(false), pTarget,
                                                nDepthInt + AptDisplayList::BASE_MOVIE_DEPTH, pRef);
}

AptValue* AptCharacterInst::sMethod_removeMovieClip(AptValue* pThis, int)
{
    AptValue* pObject = NULL;
    AptCIH* pCIH = pThis->c_cih(false);
    AptActionInterpreter::valueToObject(pThis->c_cih(false), NULL, pCIH, &pObject);
    if (pObject && pObject->isCIH(false))
    {
        pCIH = pObject->c_cih(false);
        AptCharacterSpriteInstBase* pParentInst = pCIH->pParent->getSpriteInstBase();
        pParentInst->displayList.removeClonedObject(pCIH);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_removeTextField(AptValue* pThis, int)
{
    AptValue* pObject = NULL;
    AptCIH* pCIH = pThis->c_cih(false);
    AptActionInterpreter::valueToObject(pThis->c_cih(false), NULL, pCIH, &pObject);
    if (pObject && pObject->isCIH(false))
    {
        pCIH = pObject->c_cih(false);
        AptCharacterSpriteInstBase* pParentInst = pCIH->pParent->getSpriteInstBase();
        pParentInst->displayList.removeClonedObject(pCIH);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_createTextField(AptValue* pThis, int nParams)
{
    if (nParams != 6)
    {
        return gpUndefinedValue;
    }
    AptValue* pInstName = gAptActionInterpreter.stackAt(0);
    AptValue* pDepth = gAptActionInterpreter.stackAt(1);
    AptValue* pX = gAptActionInterpreter.stackAt(2);
    AptValue* pY = gAptActionInterpreter.stackAt(3);
    AptValue* pWidth = gAptActionInterpreter.stackAt(4);
    AptValue* pHeight = gAptActionInterpreter.stackAt(5);
    int nDepth = pDepth->toInteger();
    float fX = pX->toFloat();
    float fY = pY->toFloat();
    float fWidth = pWidth->toFloat();
    float fHeight = pHeight->toFloat();
    EAStringC sInstName;
    pInstName->toString(sInstName);
    AptCIH* pSourceCIH = pThis->c_cih(false);
    AptCharacter* pCharacter = (AptCharacter*)gpNonGCPoolManager->Allocate(sizeof(*pCharacter));
    pCharacter->eType = AptCharacterType_Text;
    pCharacter->text.rBounds.fLeft = 0.0f;
    pCharacter->text.rBounds.fTop = 0.0f;
    pCharacter->text.rBounds.fRight = fWidth;
    pCharacter->text.rBounds.fBottom = fHeight;
    pCharacter->text.eAlignment = AptStringAlignment_Left;
    pCharacter->text.nColour = 0;
    pCharacter->text.fFontHeight = 12.0f;
    pCharacter->text.bReadOnly = 0;
    pCharacter->text.bMultiLine = 0;
    pCharacter->text.bWordWrap = 0;
    pCharacter->text.szInitialText = NULL;
    pCharacter->text.szVariable = NULL;
    pCharacter->text.nFontID = -1;
    pCharacter->pParentAnim = pThis->c_cih(false)->getCharacterInst()->pCharacter->pParentAnim;
    AptCharacterAnimation* pAnim = &pThis->c_cih(false)->getCharacterInst()->pCharacter->pParentAnim->animation;
    for (int i = 0; i < pAnim->nCharacters; i++)
    {
        if (pAnim->apCharacters[i]->eType == AptCharacterType_Font)
        {
            pCharacter->text.nFontID = i;
            break;
        }
    }
    AptCIH* pNewText = pSourceCIH->getSpriteInstBase()->displayList.placeObject(
        NULL, nDepth + AptDisplayList::BASE_MOVIE_DEPTH, pCharacter, &sInstName, pSourceCIH, 1, -1, NULL, NULL, NULL,
        0.0f, NULL);
    if (pNewText->isTextInst())
    {
        AptCharacterTextInst* pTextInst = pNewText->getTextInst();
        pTextInst->bCreatedDynamic = 1;
        pTextInst->bBorder = 0;
        pTextInst->bBackground = 0;
        pTextInst->nBorderColor = 0xFF000000;
        pTextInst->nBackColor = 0xFFFFFFFF;
        pTextInst->rBounds.fBottom = pCharacter->text.rBounds.fBottom;
        pTextInst->rBounds.fLeft = pCharacter->text.rBounds.fLeft;
        pTextInst->rBounds.fRight = pCharacter->text.rBounds.fRight;
        pTextInst->rBounds.fTop = pCharacter->text.rBounds.fTop;
        pTextInst->fTextWidth = 0.0f;
        pTextInst->fTextHeight = 0.0f;
        pTextInst->nColour = 0;
        pTextInst->fFontSize = 12.0f;
        pTextInst->eAlignment = pCharacter->text.eAlignment;
        pTextInst->nFontID = pCharacter->text.nFontID;
        pTextInst->eFlags = AptTextFlag_Text | AptTextFlag_Layout;
        pNewText->setProceduralProperty(AptProceduralProperty_X, fX, false);
        pNewText->setProceduralProperty(AptProceduralProperty_Y, fY, false);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_getDepth(AptValue* pThis, int)
{
    if (pThis->isCIH(false))
    {
        return AptInteger::Create(pThis->c_cih(false)->nDepth - AptDisplayList::BASE_MOVIE_DEPTH);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_swapDepths(AptValue* pThis, int nParams)
{
    if (nParams != 1 && pThis->isCIH(false))
    {
        return gpUndefinedValue;
    }
    AptCIH* pThisInst = pThis->c_cih(false);
    AptValue* pTarget = gAptActionInterpreter.stackAt(0);
    AptCIH* pTargetCIH = NULL;
    AptCIH* pPrevCIH = NULL;
    if (pTarget->isCIH(false))
    {
        pTargetCIH = pTarget->c_cih(false);
    }
    else if (pTarget->isString())
    {
        EAStringC sInstName;
        pTarget->toString(sInstName);
        pThisInst->pParent->getSpriteInstBase()->displayList.pState->findInst(0, &sInstName, &pPrevCIH, &pTargetCIH);
    }
    else if (pTarget->isInteger() || pTarget->isFloat())
    {
        int targetDepth = pTarget->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH;
        if (targetDepth == pThisInst->nDepth)
        {
            return gpUndefinedValue;
        }
        pThisInst->pParent->getSpriteInstBase()->displayList.pState->findInst(targetDepth, NULL, &pPrevCIH,
                                                                              &pTargetCIH);
    }
    if (pTargetCIH && pTargetCIH->getIsDefined() && pTargetCIH != pThisInst)
    {
        int nTargetDepth = pTargetCIH->c_cih(false)->nDepth;
        pTargetCIH->c_cih(false)->nDepth = pThisInst->nDepth;
        pThisInst->nDepth = nTargetDepth;
        AptDisplayListState::remove(pTargetCIH);
        AptDisplayListState::remove(pThisInst);
        pThisInst->pParent->getSpriteInstBase()->displayList.pState->insert(pThisInst->nDepth, pThisInst);
        pThisInst->pParent->getSpriteInstBase()->displayList.pState->insert(pTargetCIH->nDepth, pTargetCIH);
        pThisInst->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1186));
        pTargetCIH->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1187));
    }
    else if (pTarget->isInteger() || pTarget->isFloat())
    {
        AptDisplayListState::remove(pThisInst);
        pThisInst->pParent->getSpriteInstBase()->displayList.pState->insert(
            pTarget->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH, pThisInst);
        pThisInst->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1194));
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_setMask(AptValue* pThis, int nParams)
{
    if (nParams != 1 && pThis->isCIH(false))
    {
        return gpUndefinedValue;
    }
    AptCIH* pThisInst = pThis->c_cih(false);
    AptValue* pTarget = gAptActionInterpreter.stackAt(0);
    AptCIH* pTargetCIH;
    if (pTarget->isCIH(false))
    {
        pTargetCIH = pTarget->c_cih(false);
    }
    else
    {
        if (pTarget == gpUndefinedValue)
        {
            pThisInst->getCharacterInst()->nClipDepth = -1;
            return gpUndefinedValue;
        }
        return gpUndefinedValue;
    }
    if (pTargetCIH && pTargetCIH->getIsDefined())
    {
        int nTargetDepth = pTargetCIH->c_cih(false)->nDepth;
        pTargetCIH->c_cih(false)->nDepth = pThisInst->nDepth;
        pThisInst->getCharacterInst()->nClipDepth = nTargetDepth + 1;
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_getBounds(AptValue* pThis, int nParams)
{
    if (nParams > 1)
    {
        return gpUndefinedValue;
    }
    AptCIH* pTargetSpace = pThis->c_cih(false);
    if (nParams == 1)
    {
        AptValue* pNewSpace = gAptActionInterpreter.stackAt(0);
        if (pNewSpace->isUndefined())
        {
            return gpUndefinedValue;
        }
        pTargetSpace = pNewSpace->c_cih(false);
    }
    AptObject* pObject = new AptObject(AptVFT_Object, 8);
    AptRect rect;
    pThis->c_cih(false)->getBoundingRect(&rect);
    rect.fRight -= pTargetSpace->matrix.tx;
    rect.fLeft -= pTargetSpace->matrix.tx;
    rect.fTop -= pTargetSpace->matrix.ty;
    rect.fBottom -= pTargetSpace->matrix.ty;
    AptFloat* pXMax = AptFloat::Create(rect.fRight);
    pObject->Set(StringPool::GetString(SC_xMax), pXMax);
    AptFloat* pXMin = AptFloat::Create(rect.fLeft);
    pObject->Set(StringPool::GetString(SC_xMin), pXMin);
    AptFloat* pYMax = AptFloat::Create(rect.fBottom);
    pObject->Set(StringPool::GetString(SC_yMax), pYMax);
    AptFloat* pYMin = AptFloat::Create(rect.fTop);
    pObject->Set(StringPool::GetString(SC_yMin), pYMin);
    return pObject;
}

AptValue* AptCharacterInst::sMethod_startDrag(AptValue* pThis, int nParams)
{
    pThis->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1344));
    gpPool->pDragMC = pThis;
    gpPool->mDragPos.tx = 0.0f;
    gpPool->mDragPos.ty = 0.0f;
    gpPool->mDragPos.a = -9999.0f;
    gpPool->mDragPos.b = -9999.0f;
    gpPool->mDragPos.c = -9999.0f;
    gpPool->mDragPos.d = -9999.0f;
    if (nParams == 0 || !gAptActionInterpreter.stackAt(0)->c_boolean()->toInteger())
    {
        gpPool->mDragPos.tx = gpPool->nXMousePos - pThis->c_cih(false)->matrix.tx;
        gpPool->mDragPos.ty = gpPool->nYMousePos - pThis->c_cih(false)->matrix.ty;
    }
    if (nParams > 0)
    {
        gpPool->mDragPos.a = gAptActionInterpreter.stackAt(1)->toFloat();
        gpPool->mDragPos.b = 0.0f;
        gpPool->mDragPos.c = 0.0f;
        gpPool->mDragPos.d = 0.0f;
    }
    if (nParams > 1)
    {
        gpPool->mDragPos.b = gAptActionInterpreter.stackAt(2)->toFloat();
    }
    if (nParams > 2)
    {
        gpPool->mDragPos.c = gAptActionInterpreter.stackAt(3)->toFloat();
    }
    if (nParams > 3)
    {
        gpPool->mDragPos.d = gAptActionInterpreter.stackAt(4)->toFloat();
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_hitTest(AptValue* pThis, int nParams)
{
    if (nParams == 1)
    {
        AptValue* pValue = gAptActionInterpreter.stackAt(0);
        if (pValue->isCIH(true))
        {
            AptCIH* pTarget = pValue->c_cih(false);
            AptRect thisRect;
            AptRect targetRect;
            pThis->c_cih(false)->getBoundingRect(&thisRect);
            pTarget->getBoundingRect(&targetRect);
            if (targetRect.fLeft <= thisRect.fRight && targetRect.fRight >= thisRect.fLeft &&
                targetRect.fBottom >= thisRect.fTop && targetRect.fTop <= thisRect.fBottom)
            {
                return AptInteger::Create(1);
            }
        }
    }
    else if (nParams > 1)
    {
        int bShapeHitTest = 0;
        float fX = gAptActionInterpreter.stackAt(0)->toFloat();
        float fY = gAptActionInterpreter.stackAt(1)->toFloat();
        if (nParams > 2)
        {
            bShapeHitTest = gAptActionInterpreter.stackAt(2)->toInteger();
        }
        if (bShapeHitTest)
        {
            return AptInteger::Create(gAptFuncs.pfnPointHitTest(fX, fY, pThis));
        }
        AptRect rect;
        pThis->c_cih(false)->getBoundingRect(&rect);
        if (fX >= rect.fLeft && fX <= rect.fRight && fY >= rect.fTop && fY <= rect.fBottom)
        {
            return AptInteger::Create(1);
        }
    }
    return AptInteger::Create(0);
}

AptValue* AptCharacterInst::sMethod_createEmptyMovieClip(AptValue* pThis, int nParams)
{
    if (nParams != 2)
    {
        return gpUndefinedValue;
    }
    AptValue* pInstName = gAptActionInterpreter.stackAt(0);
    AptValue* pDepth = gAptActionInterpreter.stackAt(1);
    int nDepth = pDepth->toInteger();
    AptCharacter* pCharacter = (AptCharacter*)gpNonGCPoolManager->Allocate(sizeof(*pCharacter));
    pCharacter->eType = AptCharacterType_Sprite;
    pCharacter->sprite.movie.nFrames = 0;
    pCharacter->sprite.movie.aFrames = NULL;
    pCharacter->sprite.movie.phLabels = NULL;
    AptCharacterAnimation* pAnim = &pThis->c_cih(false)->getCharacterInst()->pCharacter->pParentAnim->animation;
    pCharacter->pParentAnim = pAnim->apCharacters[0];
    EAStringC sInstName;
    pInstName->toString(sInstName);
    AptCIH* pSourceCIH = pThis->c_cih(false);
    AptCIH* pNewInst = pSourceCIH->getSpriteInstBase()->displayList.placeObject(
        NULL, nDepth + AptDisplayList::BASE_MOVIE_DEPTH, pCharacter, &sInstName, pSourceCIH, 1, -1, NULL, NULL, NULL,
        0.0f, NULL);
    if (pNewInst->isCIH(false))
    {
        pNewInst->getSpriteInst()->bCreatedDynamic = 1;
    }
    if (pNewInst)
    {
        return pNewInst;
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_loadVariables(AptValue* pThis, int nParams)
{
    if (nParams > 0)
    {
        AptValue* pFrame = gAptActionInterpreter.stackAt(0);
        EAStringC sBuf;
        pFrame->toString(sBuf);
        gAptActionInterpreter.loadVariables(pThis, NULL, &sBuf);
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_stop(AptValue* pThis, int)
{
    if (pThis->c_cih(false)->isSpriteInstBase(false))
    {
        pThis->c_cih(false)->getSpriteInstBase()->bIsPlaying = 0;
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_play(AptValue* pThis, int)
{
    if (pThis->c_cih(false)->isSpriteInstBase(false))
    {
        pThis->c_cih(false)->getSpriteInstBase()->bIsPlaying = 1;
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_nextFrame(AptValue* pThis, int)
{
    pThis->c_cih(false)->jumpToFrame(pThis->c_cih(false)->getSpriteInstBase()->nFrame + 1);
    pThis->c_cih(false)->getSpriteInstBase()->bIsPlaying = 0;
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_prevFrame(AptValue* pThis, int)
{
    pThis->c_cih(false)->jumpToFrame(pThis->c_cih(false)->getSpriteInstBase()->nFrame - 1);
    pThis->c_cih(false)->getSpriteInstBase()->bIsPlaying = 0;
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_getBytesTotal(AptValue* pThis, int)
{
    EAStringC sBuf;
    if (!pThis->c_cih(false)->pData)
    {
        return AptFloat::Create(0.0f);
    }
    if (pThis->isCIH(false))
    {
        if (pThis->c_cih(false)->isAnimationInst(false))
        {
            sBuf += pThis->c_cih(false)->getAnimationInst()->pFile->GetName();
        }
    }
    float fFloat = 0.0f;
    if (pThis->c_cih(false)->isAnimationInst(false))
    {
        fFloat = gAptFuncs.pfnGetBytesTotal(sBuf.ConstRawPtr(), AptGetBytesEnum_MovieClip);
    }
    return AptFloat::Create(fFloat);
}

AptValue* AptCharacterInst::sMethod_getBytesLoaded(AptValue* pThis, int)
{
    EAStringC sBuf;
    if (pThis->isCIH(false))
    {
        if (pThis->c_cih(false)->isAnimationInst(false))
        {
            sBuf += pThis->c_cih(false)->getAnimationInst()->pFile->GetName();
        }
    }
    float fFloat = 0.0f;
    if (pThis->c_cih(false)->isAnimationInst(false))
    {
        fFloat = gAptFuncs.pfnGetBytesLoaded(sBuf.ConstRawPtr(), AptGetBytesEnum_MovieClip);
    }
    return AptFloat::Create(fFloat);
}

bool AptCharacterInst::objectMemberSet(AptValue* const pContext, const EAStringC* const pName, AptValue* const pValue)
{
    if (pContext->c_cih(false)->isTextInst())
    {
        TextMembers* pProp = TextMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCharacterTextInst* pTextInst = pContext->c_cih(false)->getTextInst();
            switch (pProp->nIndex)
            {
                case TextMember_autoSize:
                {
                    EAStringC szBuf;
                    pValue->toString(szBuf);
                    szBuf.MakeLower();
                    if (pTextInst->eBoxAlignment == AptStringAlignment_None &&
                        (szBuf != *StringPool::GetString(SC_false) || szBuf != *StringPool::GetString(SC_none)))
                    {
                        pTextInst->eFlags |= AptTextFlag_AutoSizeOn;
                    }
                    else
                    {
                        pTextInst->eFlags |= AptTextFlag_AutoSize;
                    }
                    if (szBuf == *StringPool::GetString(SC_left) || szBuf == *StringPool::GetString(SC_true))
                    {
                        pTextInst->eBoxAlignment = AptStringAlignment_Left;
                    }
                    else if (szBuf == *StringPool::GetString(SC_center))
                    {
                        pTextInst->eBoxAlignment = AptStringAlignment_Center;
                    }
                    else if (szBuf == *StringPool::GetString(SC_right))
                    {
                        pTextInst->eBoxAlignment = AptStringAlignment_Right;
                    }
                    else if (szBuf == *StringPool::GetString(SC_false) || szBuf == *StringPool::GetString(SC_none))
                    {
                        pTextInst->eBoxAlignment = AptStringAlignment_None;
                    }
                    pTextInst->eFlags = (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Layout;
                    return true;
                }
                case TextMember_background:
                {
                    int nVal = pValue->toInteger();
                    pTextInst->bBackground = nVal;
                    pTextInst->eFlags = (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Background;
                    return true;
                }
                case TextMember_backgroundColor:
                    pTextInst->nBackColor = pValue->toInteger() | 0xFF000000;
                    pTextInst->eFlags = (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_BackgroundColor;
                    return true;
                case TextMember_border:
                {
                    int nVal = pValue->toInteger();
                    pTextInst->bBorder = nVal;
                    pTextInst->eFlags = (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Border;
                    return true;
                }
                case TextMember_borderColor:
                    pTextInst->nBorderColor = pValue->toInteger() | 0xFF000000;
                    pTextInst->eFlags = (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_BorderColor;
                    return true;
                case TextMember_hscroll:
                    return true;
                case TextMember_maxChars:
                    return true;
                case TextMember_multiline:
                {
                    int nVal = pValue->toInteger();
                    pTextInst->pCharacter->text.bMultiLine = nVal;
                    break;
                }
                case TextMember_scroll:
                {
                    int nNewScroll = pValue->toInteger();
                    int nOldScroll = pTextInst->nScroll;
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        pContext->c_cih(false)->ensureStringAllocated(pContext->c_cih(false)->pParent);
                    }
                    pTextInst->nScroll = nNewScroll;
                    if (pTextInst->nScroll > pTextInst->nMaxScroll)
                    {
                        pTextInst->nScroll = pTextInst->nMaxScroll;
                    }
                    if (pTextInst->nScroll < 1)
                    {
                        pTextInst->nScroll = 1;
                    }
                    if (nOldScroll != pTextInst->nScroll)
                    {
                        pTextInst->eFlags = AptTextFlag_Layout | AptTextFlag_Scroll;
                    }
                    break;
                }
                case TextMember_text:
                {
                    EAStringC sBuf;
                    pValue->toString(sBuf);
                    if (pTextInst->mTextValue != sBuf)
                    {
                        pTextInst->mTextValue = sBuf;
                        if (!pTextInst->mVarValue.IsEmpty())
                        {
                            AptString* pString;
                            AptCIH* pParent = pContext->c_cih(false);
                            while (pParent && !pParent->isSpriteInstBase(false))
                            {
                                if (!pParent->pParent)
                                {
                                    break;
                                }
                                pParent = pParent->pParent;
                            }
                            pString = AptString::Create();
                            pString->str = sBuf;
                            gAptActionInterpreter.setVariable(pParent, NULL, &pTextInst->mVarValue, pString, 1, 1, 0);
                        }
                        pTextInst->eFlags = AptTextFlag_Layout | AptTextFlag_Scroll;
                    }
                    return true;
                }
                case TextMember_textColor:
                    pTextInst->nColour = pValue->toInteger() | 0xFF000000;
                    pTextInst->eFlags &= ~AptTextFlag_Allocated;
                    pTextInst->eFlags |= AptTextFlag_TextColor;
                    if (pTextInst->pMyTextFormat)
                    {
                        pTextInst->pMyTextFormat->nColor = pTextInst->nColour & 0xFFFFFF;
                    }
                    return true;
                case TextMember_type:
                    return true;
                case TextMember_variable:
                {
                    EAStringC strBuf;
                    pValue->toString(strBuf);
                    if (pTextInst->mVarValue != strBuf)
                    {
                        pTextInst->mVarValue = strBuf;
                        pTextInst->SetText(pContext->c_cih(false));
                        pTextInst->eFlags &= ~AptTextFlag_Allocated;
                        pTextInst->eFlags |= AptTextFlag_Layout | AptTextFlag_Scroll;
                    }
                    return true;
                }
                case TextMember_wordWrap:
                {
                    int nVal = pValue->toInteger();
                    pTextInst->pCharacter->text.bWordWrap = nVal;
                    pTextInst->eFlags =
                        (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Layout | AptTextFlag_WordWrap;
                    return true;
                }
                case TextMember_height:
                    if (!pValue->isUndefined())
                    {
                        float fFloat = pValue->toFloat();
                        if (fFloat < 0.0f)
                        {
                            return true;
                        }
                        pTextInst->rBounds.fBottom = pTextInst->rBounds.fTop + fFloat;
                        pTextInst->eFlags =
                            (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Layout | AptTextFlag_Height;
                        return true;
                    }
                    return false;
                case TextMember_width:
                    if (!pValue->isUndefined())
                    {
                        float fFloat = pValue->toFloat();
                        if (fFloat < 0.0f)
                        {
                            return true;
                        }
                        pTextInst->rBounds.fRight = pTextInst->rBounds.fLeft + fFloat;
                        pTextInst->eFlags =
                            (pTextInst->eFlags & ~AptTextFlag_Allocated) | AptTextFlag_Layout | AptTextFlag_Width;
                        return true;
                    }
                    return false;
                case TextMember_mouseWheelEnabled:
                    break;
            }
        }
    }
    if (pContext->c_cih(false)->isSpriteInstBase(false) || pContext->c_cih(false)->isButtonInst(false) ||
        pContext->c_cih(false)->isTextInst() || pContext->c_cih(false)->isLevelInst())
    {
        SpriteMembers* pProp = SpriteMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCIH* pCIH = pContext->c_cih(false);
            float fFloat;
            switch (pProp->nIndex)
            {
                case SpriteMember_x:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_X, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_y:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Y, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_rotation:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Rotation, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_alpha:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Alpha, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_xscale:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_XScale, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_yscale:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_YScale, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_visible:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Visible, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_name:
                    pCIH->pParent->getCharacterInst()->GetNativeHash()->Unset(&pCIH->mMyName);
                    pValue->toString(pCIH->mMyName);
                    pCIH->pParent->getCharacterInst()->GetNativeHash()->Set(&pCIH->mMyName, pCIH);
                    return true;
                case SpriteMember_width:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Width, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_height:
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->setProceduralProperty(AptProceduralProperty_Height, fFloat, true);
                        return true;
                    }
                    return false;
                case SpriteMember_onData:
                case SpriteMember_onEnterFrame:
                case SpriteMember_onLoad:
                case SpriteMember_onUnload:
                {
                    if (pContext->c_cih(false)->isTextInst())
                    {
                        return false;
                    }
                    int nFlag = aSpriteGperfToActionFlag[pProp->nIndex - 200];
                    AptNativeHash* pNativeHash = pCIH->GetNativeHashVirtual();
                    pNativeHash->Set(pName, pValue);
                    if (!pValue || pValue->isUndefined())
                    {
                        pCIH->RemoveEventHandler(nFlag);
                    }
                    else
                    {
                        pCIH->SetEventHandler(nFlag);
                    }
                    return true;
                }
                case SpriteMember_onDragOut:
                case SpriteMember_onDragOver:
                case SpriteMember_onKeyDown:
                case SpriteMember_onKeyUp:
                case SpriteMember_onMouseDown:
                case SpriteMember_onMouseMove:
                case SpriteMember_onMouseUp:
                case SpriteMember_onPress:
                case SpriteMember_onRelease:
                case SpriteMember_onReleaseOutside:
                case SpriteMember_onRollOut:
                case SpriteMember_onRollOver:
                {
                    if (pContext->c_cih(false)->isTextInst())
                    {
                        return false;
                    }
                    int nFlag = aSpriteGperfToActionFlag[pProp->nIndex - 200];
                    AptNativeHash* pNativeHash = pCIH->GetNativeHashVirtual();
                    pNativeHash->Set(pName, pValue);
                    if (!pValue || pValue->isUndefined())
                    {
                        pCIH->RemoveEventHandler(nFlag);
                        if (pContext->c_cih(false)->isSpriteInst(false) && !pCIH->HasEvent(AptEventFlag_KeyMask) &&
                            gpPool->inputSet.has(pCIH))
                        {
                            gpPool->inputSet.remove(pCIH);
                        }
                    }
                    else
                    {
                        pCIH->SetEventHandler(nFlag);
                        if ((pContext->c_cih(false)->isSpriteInst(false) ||
                             pContext->c_cih(false)->isAnimationInst(false)) &&
                            !gpPool->inputSet.has(pCIH))
                        {
                            gpPool->inputSet.add(pCIH);
                        }
                    }
                    return true;
                }
                case SpriteMember_onKillFocus:
                case SpriteMember_onSetFocus:
                    break;
            }
            return false;
        }
        if (pName->EqualNoCase("this"))
        {
            return false;
        }
        return false;
    }
    return false;
}


AptValue* AptCharacterInst::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName)
{
    if (pContext->c_cih(false)->isTextInst())
    {
        TextMembers* pProp = TextMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCharacterTextInst* pTextInst = ((AptCIH*)pContext)->getTextInst();
            switch (pProp->nIndex)
            {
                case TextMember_autoSize:
                {
                    AptString* pTemp = AptString::Create();
                    switch (pTextInst->eBoxAlignment)
                    {
                        case AptStringAlignment_Left:
                            pTemp->cpy(StringPool::GetString(SC_left));
                            break;
                        case AptStringAlignment_Right:
                            pTemp->cpy(StringPool::GetString(SC_right));
                            break;
                        case AptStringAlignment_Center:
                            pTemp->cpy(StringPool::GetString(SC_center));
                            break;
                        case AptStringAlignment_None:
                            pTemp->cpy(StringPool::GetString(SC_none));
                            break;
                        default:
                            pTemp->cpy(StringPool::GetString(SC_none));
                            break;
                    }
                    return pTemp;
                }
                case TextMember_background:
                    return AptBoolean::Create(pTextInst->bBackground);
                case TextMember_backgroundColor:
                    return AptInteger::Create(pTextInst->nBackColor & 0xFFFFFF);
                case TextMember_border:
                    return AptBoolean::Create(pTextInst->bBorder);
                case TextMember_borderColor:
                    return AptInteger::Create(pTextInst->nBorderColor & 0xFFFFFF);
                case TextMember_length:
                    pTextInst->UpdateText(pContext->c_cih(false));
                    return AptInteger::Create(pTextInst->mTextValue.Size());
                case TextMember_maxChars:
                    return (AptValue*)gpUndefinedValue;
                case TextMember_maxscroll:
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        AptCIH* pParent = pContext->c_cih(false);
                        pContext->c_cih(false)->ensureStringAllocated(pParent->pParent);
                    }
                    return AptInteger::Create(pTextInst->nMaxScroll);
                case TextMember_multiline:
                    return AptBoolean::Create((pTextInst->pCharacter->text.bMultiLine & 0xFFFFFF) != 0);
                case TextMember_scroll:
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        AptCIH* pParent = pContext->c_cih(false);
                        pContext->c_cih(false)->ensureStringAllocated(pParent->pParent);
                    }
                    return AptInteger::Create(pTextInst->nScroll);
                case TextMember_text:
                {
                    pTextInst->UpdateText(pContext->c_cih(false));
                    AptString* pString = AptString::Create();
                    pString->str = pTextInst->mTextValue;
                    return pString;
                }
                case TextMember_textColor:
                    return AptInteger::Create(pTextInst->nColour & 0xFFFFFF);
                case TextMember_textHeight:
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        pContext->c_cih(false)->ensureStringAllocated(pContext->c_cih(false)->pParent);
                    }
                    return AptFloat::Create(pTextInst->fTextHeight);
                case TextMember_textWidth:
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        pContext->c_cih(false)->ensureStringAllocated(pContext->c_cih(false)->pParent);
                    }
                    return AptFloat::Create(pTextInst->fTextWidth);
                case TextMember_type:
                {
                    AptString* pTemp = AptString::Create();
                    pTemp->cpy("dynamic");
                    return pTemp;
                }
                case TextMember_variable:
                    if (!pTextInst->mVarValue.IsEmpty())
                    {
                        AptString* pString = AptString::Create();
                        pString->str = pTextInst->mVarValue;
                        return pString;
                    }
                    return (AptValue*)gpUndefinedValue;
                case TextMember_wordWrap:
                    return AptBoolean::Create((pTextInst->pCharacter->text.bWordWrap & 0xFFFFFF) != 0);
                case TextMember_height:
                {
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        pContext->c_cih(false)->ensureStringAllocated(pContext->c_cih(false)->pParent);
                    }
                    AptRect rect;
                    pContext->c_cih(false)->getBoundingRect(&rect);
                    float fFloat = rect.fBottom - rect.fTop;
                    return AptFloat::Create(fFloat < 0.0f ? 0.0f : fFloat);
                }
                case TextMember_width:
                {
                    if (pTextInst->eFlags & AptTextFlag_Layout)
                    {
                        pContext->c_cih(false)->ensureStringAllocated(pContext->c_cih(false)->pParent);
                    }
                    AptRect rect;
                    pContext->c_cih(false)->getBoundingRect(&rect);
                    float fFloat = rect.fRight - rect.fLeft;
                    return AptFloat::Create(fFloat < 0.0f ? 0.0f : fFloat);
                }
                case TextMember_mouseWheelEnabled:
                    return AptBoolean::Create(pTextInst->bMouseWheelEnabled);
            }
        }
    }
    bool bIsCIH = false;
    if (pContext && pContext->isCIH(false))
    {
        bIsCIH = true;
    }
    SpriteMembers* pProp = bIsCIH ? SpriteMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        AptCIH* pCIH = pContext->c_cih(false);
        AptCharacterInst* pCharInst = pCIH->getCharacterInst();
        float fFloat;
        switch (pProp->nIndex)
        {
            case SpriteMember_x:
                if (pCIH->isTextInst())
                {
                    AptCharacterTextInst* pTextInst = pCIH->getTextInst();
                    if (pTextInst->eBoxAlignment != AptStringAlignment_None &&
                        pTextInst->eBoxAlignment != AptStringAlignment_Left && (pTextInst->eFlags & AptTextFlag_Layout))
                    {
                        pCIH->ensureStringAllocated(pCIH->pParent);
                    }
                }
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_X);
                break;
            case SpriteMember_y:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Y);
                break;
            case SpriteMember_alpha:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Alpha);
                break;
            case SpriteMember_visible:
                if (pCIH->GetProceduralProperty(AptProceduralProperty_Visible) == 1.0f)
                {
                    return AptBoolean::Create(true);
                }
                return AptBoolean::Create(false);
            case SpriteMember_currentframe:
            {
                AptCharacterSpriteInstBase* pSprInst = pCIH->getSpriteInstBase();
                fFloat = pSprInst->nFrame + 1;
                break;
            }
            case SpriteMember_setInterval:
                return gpCBsetInterval;
            case SpriteMember_clearInterval:
                return gpCBclearInterval;
            case SpriteMember_isNaN:
                return gpCBisNaN;
            case SpriteMember_unescape:
                return gpCBunescape;
            case SpriteMember_escape:
                return gpCBescape;
            case SpriteMember_Boolean:
                return gpCBboolean;
            case SpriteMember_target:
            {
                EAStringC sBuf;
                AptActionInterpreter::getName2(pCIH, sBuf);
                AptString* pRet = AptString::Create();
                pRet->str = sBuf;
                return pRet;
            }
            case SpriteMember_width:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Width);
                break;
            case SpriteMember_height:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Height);
                break;
            case SpriteMember_xscale:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_XScale);
                break;
            case SpriteMember_yscale:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_YScale);
                break;
            case SpriteMember_rotation:
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Rotation);
                break;
            case SpriteMember_totalframes:
                fFloat = pCharInst->pCharacter->sprite.movie.nFrames;
                break;
            case SpriteMember_framesloaded:
                fFloat = pCharInst->pCharacter->sprite.movie.nFrames;
                break;
            case SpriteMember_xmouse:
            {
                AptCIH* pCur = pCIH;
                AptMatrix cur = gIdentityMatrix;
                for (; pCur; pCur = pCur->pParent)
                {
                    AptRenderingContext::multMatrix(&cur, &pCur->matrix, &cur);
                }
                float nx = gpPool->nXMousePos - cur.tx;
                float ny = gpPool->nYMousePos - cur.ty;
                fFloat = nx * cur.a - ny * cur.b;
                break;
            }
            case SpriteMember_ymouse:
            {
                AptCIH* pCur = pCIH;
                AptMatrix cur = gIdentityMatrix;
                for (; pCur; pCur = pCur->pParent)
                {
                    AptRenderingContext::multMatrix(&cur, &pCur->matrix, &cur);
                }
                float nx = gpPool->nXMousePos - cur.tx;
                float ny = gpPool->nYMousePos - cur.ty;
                fFloat = nx * cur.c + ny * cur.d;
                break;
            }
            case SpriteMember_hitTest:
                APT_NATIVE_METHOD(psMethod_hitTest, sMethod_hitTest, SOURCE_LINE(2483));
            case SpriteMember_startDrag:
                APT_NATIVE_METHOD(psMethod_startDrag, sMethod_startDrag, SOURCE_LINE(2487));
            case SpriteMember_loadVariables:
                APT_NATIVE_METHOD(psMethod_loadVariables, sMethod_loadVariables, SOURCE_LINE(2491));
            case SpriteMember_gotoAndPlay:
                APT_NATIVE_METHOD(psMethod_gotoAndPlay, sMethod_gotoAndPlay, SOURCE_LINE(2496));
            case SpriteMember_gotoAndStop:
                APT_NATIVE_METHOD(psMethod_gotoAndStop, sMethod_gotoAndStop, SOURCE_LINE(2501));
            case SpriteMember_attachMovie:
                APT_NATIVE_METHOD(psMethod_attachMovie, sMethod_attachMovie, SOURCE_LINE(2506));
            case SpriteMember_play:
                APT_NATIVE_METHOD(psMethod_play, sMethod_play, SOURCE_LINE(2511));
            case SpriteMember_stop:
                APT_NATIVE_METHOD(psMethod_stop, sMethod_stop, SOURCE_LINE(2516));
            case SpriteMember_prevFrame:
                APT_NATIVE_METHOD(psMethod_prevFrame, sMethod_prevFrame, SOURCE_LINE(2521));
            case SpriteMember_nextFrame:
                APT_NATIVE_METHOD(psMethod_nextFrame, sMethod_nextFrame, SOURCE_LINE(2526));
            case SpriteMember_getBytesTotal:
                APT_NATIVE_METHOD(psMethod_getBytesTotal, sMethod_getBytesTotal, SOURCE_LINE(2531));
            case SpriteMember_getBytesLoaded:
                APT_NATIVE_METHOD(psMethod_getBytesLoaded, sMethod_getBytesLoaded, SOURCE_LINE(2537));
            case SpriteMember_duplicateMovieClip:
                APT_NATIVE_METHOD(psMethod_duplicateMovieClip, sMethod_duplicateMovieClip, SOURCE_LINE(2542));
            case SpriteMember_removeMovieClip:
                APT_NATIVE_METHOD(psMethod_removeMovieClip, sMethod_removeMovieClip, SOURCE_LINE(2547));
            case SpriteMember_loadMovie:
                APT_NATIVE_METHOD(psMethod_loadMovie, sMethod_loadMovie, SOURCE_LINE(2551));
            case SpriteMember_unloadMovie:
                APT_NATIVE_METHOD(psMethod_unloadMovie, sMethod_unloadMovie, SOURCE_LINE(2555));
            case SpriteMember_createTextField:
                APT_NATIVE_METHOD(psMethod_createTextField, sMethod_createTextField, SOURCE_LINE(2560));
            case SpriteMember_removeTextField:
                APT_NATIVE_METHOD(psMethod_removeTextField, sMethod_removeTextField, SOURCE_LINE(2564));
            case SpriteMember_getDepth:
                APT_NATIVE_METHOD(psMethod_getDepth, sMethod_getDepth, SOURCE_LINE(2568));
            case SpriteMember_getBounds:
                APT_NATIVE_METHOD(psMethod_getBounds, sMethod_getBounds, SOURCE_LINE(2572));
            case SpriteMember_createEmptyMovieClip:
                APT_NATIVE_METHOD(psMethod_createEmptyMovieClip, sMethod_createEmptyMovieClip, SOURCE_LINE(2576));
            case SpriteMember_swapDepths:
                APT_NATIVE_METHOD(psMethod_swapDepths, sMethod_swapDepths, SOURCE_LINE(2580));
            case SpriteMember_setMask:
                APT_NATIVE_METHOD(psMethod_setMask, sMethod_setMask, SOURCE_LINE(2584));
            case SpriteMember_localToGlobal:
                APT_NATIVE_METHOD(psMethod_localToGlobal, sMethod_localToGlobal, SOURCE_LINE(2588));
            case SpriteMember_name:
            {
                AptString* pString = AptString::Create();
                pString->str = pCIH->mMyName;
                return pString;
            }
            case SpriteMember_url:
            {
                AptString* pTemp = AptString::Create();
                EAStringC sBuf;
                AptActionInterpreter::getName(pContext->c_cih(false), sBuf);
                pTemp->cpy((const char*)sBuf);
                return pTemp;
            }
            case SpriteMember_getTextFormat:
                APT_NATIVE_METHOD(psMethod_getTextFormat, sMethod_getTextFormat, SOURCE_LINE(2607));
            case SpriteMember_getNewTextFormat:
                APT_NATIVE_METHOD(psMethod_getNewTextFormat, sMethod_getNewTextFormat, SOURCE_LINE(2611));
            case SpriteMember_setTextFormat:
                APT_NATIVE_METHOD(psMethod_setTextFormat, sMethod_setTextFormat, SOURCE_LINE(2615));
            default:
                return NULL;
        }
        return AptFloat::Create(fFloat);
    }
    return NULL;
}

AptValue* AptCharacterInst::sMethod_setTextFormat(AptValue* pThis, int nParams)
{
    if (nParams > 3)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    if (pParam->getIsDefined() && pParam->isTextFormat())
    {
        AptCharacterTextInst* pTextInst = pThis->c_cih(false)->getTextInst();
        AptTextFormat* pTextFormat = pParam->c_textformat();
        unsigned int nTempFontStyle;
        if (!pTextInst->pMyTextFormat)
        {
            pTextInst->pMyTextFormat = new TextFormat(pTextFormat);
            nTempFontStyle = pTextInst->pMyTextFormat->nFontStyle | pTextFormat->nFontStyle;
        }
        else
        {
            nTempFontStyle = pTextInst->pMyTextFormat->nFontStyle | pTextFormat->nFontStyle;
            pTextInst->pMyTextFormat->copyTextFormatObj(pTextFormat);
        }
        pTextInst->pMyTextFormat->nFontStyle = nTempFontStyle;
        if (!pTextFormat->pFontName.IsEmpty())
        {
            pTextInst->pMyTextFormat->pFontName = pTextFormat->pFontName;
        }
        if (pTextFormat->nColor != -1)
        {
            pTextInst->eFlags &= ~AptTextFlag_Allocated;
            pTextInst->eFlags |= AptTextFlag_TextFormat | AptTextFlag_TextColor;
        }
        if (-1.0f != pTextFormat->fSize)
        {
            pTextInst->fFontSize = pTextFormat->fSize;
            if ((int)pTextInst->fFontSize <= 0)
            {
                pTextInst->fFontSize = 1.0f;
            }
            pTextInst->eFlags &= ~AptTextFlag_Allocated;
            pTextInst->eFlags |= AptTextFlag_TextFormat | AptTextFlag_Layout;
        }
        if (pTextFormat->eAlignment != AptStringAlignment_None)
        {
            pTextInst->eAlignment = pTextFormat->eAlignment;
            pTextInst->eFlags &= ~AptTextFlag_Allocated;
            pTextInst->eFlags |= AptTextFlag_Alignment | AptTextFlag_Layout;
        }
        if (pTextFormat->nColor != -1)
        {
            pTextInst->eFlags |= AptTextFlag_TextColor;
        }
    }
    return gpUndefinedValue;
}

AptValue* AptCharacterInst::sMethod_getNewTextFormat(AptValue* pThis, int nParams)
{
    if (nParams > 0)
    {
        return gpUndefinedValue;
    }
    if (!pThis->c_cih(false)->getTextInst()->pMyTextFormat)
    {
        pThis->c_cih(false)->getTextInst()->pMyTextFormat =
            new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFF, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, -1);
    }
    AptTextFormat* pTextFormat = new AptTextFormat(pThis->c_cih(false)->getTextInst()->pMyTextFormat);
    if (pTextFormat->nColor == -1)
    {
        pTextFormat->nColor = pThis->c_cih(false)->getTextInst()->nColour;
    }
    AptCharacterAnimation* pAnim = &pThis->c_cih(false)->getCharacterInst()->pCharacter->pParentAnim->animation;
    if (pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID < pAnim->nCharacters &&
        pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID != -1 &&
        pAnim->apCharacters[pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID]->eType ==
            AptCharacterType_Font)
    {
        pTextFormat->pFontName =
            EAStringC(pAnim->apCharacters[pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID]->font.szName);
    }
    else
    {
        pTextFormat->pFontName = EAStringC("");
    }
    pTextFormat->eAlignment = pThis->c_cih(false)->getTextInst()->eAlignment;
    pTextFormat->fSize = pThis->c_cih(false)->getTextInst()->fFontSize;
    return pTextFormat;
}

AptValue* AptCharacterInst::sMethod_getTextFormat(AptValue* pThis, int nParams)
{
    if (nParams > 2)
    {
        return gpUndefinedValue;
    }
    AptTextFormat* pTextFormat =
        new AptTextFormat(gpUndefinedValue, 0.0f, 0xFFFFFFFF, 0, 0, 0, 0, 0, AptBoolean::Create(true), 0, 0, 0, 0);
    if (!pThis->c_cih(false)->getTextInst()->pMyTextFormat)
    {
        pThis->c_cih(false)->getTextInst()->pMyTextFormat =
            new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFF, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, -1);
    }
    pTextFormat->copyTextFormatObj(pThis->c_cih(false)->getTextInst()->pMyTextFormat);
    if ((pTextFormat->nFontStyle & AptFontStyle_ItalicSet) != AptFontStyle_ItalicSet)
    {
        pTextFormat->nFontStyle |= AptFontStyle_ItalicSet;
    }
    if ((pTextFormat->nFontStyle & AptFontStyle_UnderlineSet) != AptFontStyle_UnderlineSet)
    {
        pTextFormat->nFontStyle |= AptFontStyle_UnderlineSet;
    }
    if ((pTextFormat->nFontStyle & AptFontStyle_BoldSet) != AptFontStyle_BoldSet)
    {
        pTextFormat->nFontStyle |= AptFontStyle_BoldSet;
    }
    if (pTextFormat->nColor == -1)
    {
        pTextFormat->nColor = pThis->c_cih(false)->getTextInst()->nColour & 0xFFFFFF;
    }
    AptCharacterAnimation* pAnim = &pThis->c_cih(false)->getCharacterInst()->pCharacter->pParentAnim->animation;
    if (pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID < pAnim->nCharacters &&
        pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID != -1 &&
        pAnim->apCharacters[pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID]->eType ==
            AptCharacterType_Font)
    {
        pTextFormat->pFontName =
            EAStringC(pAnim->apCharacters[pThis->c_cih(false)->getTextInst()->pCharacter->text.nFontID]->font.szName);
    }
    else
    {
        pTextFormat->pFontName = EAStringC("");
    }
    pTextFormat->eAlignment = pThis->c_cih(false)->getTextInst()->eAlignment;
    pTextFormat->fSize = pThis->c_cih(false)->getTextInst()->fFontSize;
    return pTextFormat;
}

AptValue* AptCharacterInst::sMethod_localToGlobal(AptValue* pThis, int nParams)
{
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    AptObject* pObject = pParam->c_object();
    EAStringC xCoordinate("x");
    EAStringC yCoordinate("y");
    AptValue* pX = pObject->Lookup(&xCoordinate);
    AptValue* pY = pObject->Lookup(&yCoordinate);
    AptFloat* xLocal = pX->c_float();
    AptFloat* yLocal = pY->c_float();
    AptMatrix local;
    local.tx = xLocal->GetFloat();
    local.ty = yLocal->GetFloat();
    for (AptCIH* pCur = pThis->c_cih(false); pCur; pCur = pCur->pParent)
    {
        AptRenderingContext::multMatrix(&pCur->matrix, &local, &local);
    }
    pObject->Set(&xCoordinate, AptFloat::Create(local.tx));
    pObject->Set(&yCoordinate, AptFloat::Create(local.ty));
    return gpUndefinedValue;
}
