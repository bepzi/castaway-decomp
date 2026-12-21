#include "target/external/apt/source/Apt/CommonSense/SingleList/SingleList.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/_AptLoad.h"
#include "target/external/apt/source/Apt/aptconstfile.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/aptimport.h"
#include <string.h>
#include "target/external/apt/source/Apt/ea/string/basic_string.h"
#include "target/external/apt/source/Apt/_AptVector.h"
#include "target/external/apt/source/Apt/ea/string/default_policy.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

bool AptFileNameCompare(const char* str1, const char* str2)
{
    if (!str1 || !str2)
    {
        return false;
    }
    int nlen1 = strlen(str1);
    if (nlen1 != (int)strlen(str2))
    {
        return false;
    }
    for (int i = 0; i < nlen1; i++)
    {
        char cChar2 = *str2;
        char cChar1 = *str1;
        if (cChar1 != cChar2)
        {
            int nChar1 = cChar1;
            if (nChar1 >= 'a' && nChar1 <= 'z')
            {
                nChar1 = (char)(nChar1 - ('a' - 'A'));
            }
            else if (nChar1 == '\\')
            {
                nChar1 = '/';
            }
            if ((char)nChar1 != cChar2)
            {
                int nChar2 = cChar2;
                if (nChar2 >= 'a' && nChar2 <= 'z')
                {
                    nChar2 = (char)(nChar2 - ('a' - 'A'));
                }
                else if (nChar2 == '\\')
                {
                    nChar2 = '/';
                }
                if ((char)nChar1 != (char)nChar2)
                {
                    return false;
                }
            }
        }
        str1++;
        str2++;
    }
    return true;
}

AptSharedPtr<AptFile> AptLoader::findFile(const EAStringC& sFilename)
{
    typedef CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy>::Iterator Iterator;
    for (Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
    {
        if (AptFileNameCompare((*i)->GetName(), sFilename.c_str()) == true)
        {
            return AptSharedPtr<AptFile>(*i);
        }
    }
    return AptSharedPtr<AptFile>(NULL);
}

AptLoader::~AptLoader()
{
    typedef CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy>::Iterator Iterator;
    while (!mFiles.Empty())
    {
        Iterator i = mFiles.Begin();
        CancelPreloadedAnimation((*i)->GetName());
    }
}

void AptLoader::Invalidate(AptFile* pFile)
{
    typedef CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy>::Iterator Iterator;
    if (*mFiles.Begin() == pFile)
    {
        mFiles.PopFront();
        return;
    }
    for (Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
    {
        Iterator next(i);
        ++next;
        if (next != mFiles.End() && *next == pFile)
        {
            mFiles.EraseAfter(i);
            return;
        }
    }
}

void GlobalNotificationFunction(AptSharedPtr<AptFile> f);
void AptLoader::notify(AptSharedPtr<AptFile> f) { GlobalNotificationFunction(f); }

AptSharedPtr<AptFile> AptLoader::IsLoaded(const EAStringC& sFilename)
{
    AptSharedPtr<AptFile> f = findFile(sFilename);
    if (f && (f->GetState() == AptFile::Resolved || f->GetState() == AptFile::Zombie))
    {
        return f;
    }
    return AptSharedPtr<AptFile>(NULL);
}

AptSharedPtr<AptFile> AptLoader::Load(const EAStringC& sFilename)
{
    AptSharedPtr<AptFile> f = findFile(sFilename);
    if (f != 0)
    {
        return f;
    }
    AptFile* pFile = new AptFile(sFilename);
    AptSharedPtr<AptFile> ret(pFile);
    mFiles.PushFront(pFile);
    return ret;
}

bool AptLoader::AllImportsAvailable(AptSharedPtr<AptFile> f)
{
    bool bReady = true;
    for (int j = 0; j < f->GetMainCharacter()->animation.nImports; j++)
    {
        if (!IsLoaded(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile)))
        {
            bReady = false;
            break;
        }
    }
    return bReady;
}

void AptLoader::Update()
{
    bool bMovedToResolved;
    do
    {
        bMovedToResolved = false;
        for (CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy>::Iterator i = mFiles.Begin();
             i != mFiles.End(); ++i)
        {
            AptSharedPtr<AptFile> f(*i);
        restart:
            AptFile::State state = f->GetState();
            if (state == AptFile::Queued)
            {
                f->setState(AptFile::WaitingForData);
                gAptFuncs.pfnLoadAnimation(f->GetName().ConstRawPtr(), f);
            }
            else if (state == AptFile::WaitingForData)
            {
                goto next;
            }
            else if (state == AptFile::WaitingForImports)
            {
                if (AllImportsAvailable(f))
                {
                    f->setState(AptFile::Resolved);
                    bMovedToResolved = true;
                    f->GetMainCharacter()->animation.Link(f->GetMainCharacter(), f->GetUserData());
                    notify(f);
                }
                else
                {
                    goto next;
                }
            }
            else if (state == AptFile::Resolved || state == AptFile::Zombie)
            {
                goto next;
            }
            i = mFiles.Begin();
            goto restart;
        next:;
        }
    } while (bMovedToResolved);
}

void AptLoader::CompleteLoad(AptSharedPtr<AptFile> f, void* pData, void* pConstTable, void* pUserData)
{
    if (pData)
    {
        unsigned char* pBase = (unsigned char*)pData;
        AptConstFile* pConstFile = (AptConstFile*)pConstTable;
        if (pConstFile->pMainCharacter)
        {
            pConstFile->pMainCharacter = (AptCharacter*)((char*)pBase + (int)pConstFile->pMainCharacter);
        }
        pConstFile->pMainCharacter->animation.Resolve(pData, pConstFile, pUserData);
        f->setDataPointers(pData, pConstFile->pMainCharacter, pUserData);
        f->setState(AptFile::WaitingForImports);
        if (pConstFile->pMainCharacter)
        {
            pConstFile->pMainCharacter = (AptCharacter*)((unsigned char*)pConstFile->pMainCharacter - pBase);
        }
        gAptFuncs.pfnFreeConstantTable(pConstTable);
    }
}

void AptLoader::CancelPreloadedAnimation(const EAStringC& name)
{
    AptSharedPtr<AptFile> f = findFile(name);
    if (!f)
    {
        return;
    }
    AptFile::State state = f->GetState();
    if (state == AptFile::Queued) {}
    else if (state == AptFile::WaitingForData)
    {
        if (f->GetUserData())
        {
            gAptFuncs.pfnFreeAnimation(f->GetUserData());
        }
    }
    else if ((unsigned)(state - AptFile::WaitingForImports) <= 2)
    {
        for (int j = 0; j < f->GetMainCharacter()->animation.nImports; j++)
        {
            AptSharedPtr<AptFile> fTemp = findFile(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile));
            if (fTemp)
            {
                if (!gpLinker->isFileImported(fTemp))
                {
                    CancelPreloadedAnimation(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile));
                }
            }
        }
    }
    f.Dispose();
}

AptSharedPtr<AptLinkerThingy> AptRetargetLinkerThingy(AptLinker* pLinker,
                                                      AptLinkerThingy* pThingy,
                                                      AptSharedPtr<AptFile> f)
{
    typedef CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator Iterator;
    AptCIH* pTarget = pThingy->GetTarget();
    Iterator i = pLinker->findThingy(pTarget);
    Iterator j(i);
    if (!(j == pLinker->mThingys.End()))
    {
        pLinker->mThingys.PushFront(*j);
        pLinker->mThingys.Erase(j);
    }
    return AptSharedPtr<AptLinkerThingy>(new AptLinkerThingy(f, pTarget));
}

struct AptSavedInputRecordCheckpoint : public AptSavedInputRecord
{ char szBuf[256]; };

void AptLinker::Update()
{
    gpLoader->Update();
    if (gSIPlayback.pSavedInputs && !gpSavedInputCheckpoints->CanLinkPendingFiles())
    {
        return;
    }
    int nOrigLength = mLoadedFilesWaitingForLink.Size();
    EA::String::BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy>::DbgIterator i =
        mLoadedFilesWaitingForLink.Begin();
    while (i != mLoadedFilesWaitingForLink.End())
    {
        bool flag = false;
        AptSharedPtr<AptFile> f(*i);
        for (CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator j =
                 mThingys.Begin();
             j != mThingys.End(); j++)
        {
            AptSharedPtr<AptLinkerThingy> thingy(*j);
            if (thingy->GetFile() == f && !thingy->IsAttachedToMovie())
            {
                AptCharacterAnimationInst* pAnim = new AptCharacterAnimationInst(f);
                AptCIH* pTarget = thingy->GetTarget();
                if (AptGetSwfVersion() == 0)
                {
                    int SwfID = pAnim->getSwfVersion();
                    AptSetSwfVersion(SwfID);
                }
                pTarget->ClearCIH(true);
                pTarget->setVtblIndex(AptVFT_CharacterAnimationInst);
                pTarget->pData = (AptCharacterInst*)pAnim;
                pTarget->setIsDefined(true);
                pTarget->getSpriteInstBase()->nFrame = -1;
                pTarget->getSpriteInstBase()->bJustLoaded = 1;
                pTarget->tick();
                thingy->SetAttachedToMovie(true);
                if (gAptFuncs.pfnLoadAnimationCompleted)
                {
                    gAptFuncs.pfnLoadAnimationCompleted(f->GetName().ConstRawPtr(), pTarget->mMyName.ConstRawPtr());
                }
                if (gbSavedInputsEnabled)
                {
                    const EAStringC& sName = f->GetName();
                    int nLength = sName.Size();
                    AptSavedInputRecordCheckpoint inputRecord;
                    inputRecord.nTick = gnCurTick;
                    inputRecord.szBuf[0] = 6;
                    strcpy(&inputRecord.szBuf[1], sName.ConstRawPtr());
                    gAptFuncs.pfnDebugAddSavedInput(&inputRecord, nLength + 6);
                }
                if (nOrigLength != mLoadedFilesWaitingForLink.Size())
                {
                    i = mLoadedFilesWaitingForLink.Begin();
                    nOrigLength = mLoadedFilesWaitingForLink.Size();
                    flag = true;
                    break;
                }
            }
        }
        if (!flag)
        {
            ++i;
        }
    }
    if (gSIPlayback.pSavedInputs)
    {
        gpSavedInputCheckpoints->AllLinked();
    }
    if (nOrigLength > 0)
    {
        EA::String::BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy> tmp;
        mLoadedFilesWaitingForLink.Swap(tmp);
        gpPool->runActions();
    }
}

void AptLinker::Notify(AptSharedPtr<AptFile> f)
{
    EA::String::BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy>::DbgIterator i =
        mLoadedFilesWaitingForLink.Begin();
    for (; i != mLoadedFilesWaitingForLink.End(); ++i)
    {
        if (*i == f)
        {
            return;
        }
    }
    mLoadedFilesWaitingForLink.PushBack(f);
}

void AptLinker::Load(const AptNativeString& sFilename, EAStringC sTarget)
{
    typedef CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator Iterator;
    AptValue* pTarget = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &sTarget, 1, 1, 0);
    if (!pTarget || !pTarget->isCIH(false))
    {
        return;
    }
    AptSharedPtr<AptFile> f(NULL);
    if (sFilename == EAStringC("")) {}
    else
    {
        f = gpLoader->IsLoaded(sFilename);
        if (f == 0)
        {
            f = gpLoader->Load(sFilename);
        }
        else
        {
            Notify(f);
        }
    }
    AptCIH* pCIH = pTarget->c_cih(false);
    pCIH->ClearCIH(true);
    if (pCIH->getZombieState() == 1)
    {
        Iterator j = findThingy(pCIH);
        AptSharedPtr<AptLinkerThingy> thingy(*j);
        AptFile* pFileTemp = thingy->GetFile().Get();
        if (pFileTemp->GetState() != AptFile::Zombie)
        {
            mThingys.Erase(j);
            pFileTemp->setState(AptFile::Zombie);
        }
        AptCIH* pNew = new AptCIH(AptVFT_CharacterLevelInst, NULL, pCIH->pParent);
        pNew->nDepth = pCIH->nDepth;
        pNew->mMyName = pCIH->mMyName;
        if (pCIH->pParent)
        {
            pNew->pPrev = pCIH->pPrev;
            pNew->pNext = pCIH->pNext;
            pCIH->pParent->GetNativeHashVirtual()->Set(&pCIH->mMyName, pNew);
            pCIH->pParent->getSpriteInstBase()->displayList.removeObject(pCIH);
            if (pNew->pPrev)
            {
                pNew->pPrev->pNext = pNew;
            }
            if (pNew->pNext)
            {
                pNew->pNext->pPrev = pNew;
            }
            pCIH->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(729));
            pNew->pParent->getSpriteInstBase()->displayList.placeObject(pNew, pNew->nDepth, NULL, &pNew->mMyName,
                                                                        pNew->pParent, 1, -1, &pNew->cxform,
                                                                        &pNew->matrix, NULL, 0.0f, NULL);
            pCIH->setIsDefined(true);
            pNew->pParent->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(742));
            pCIH->pParent = NULL;
        }
        else
        {
            pNew->pPrev = pCIH->pPrev;
            pNew->pNext = pCIH->pNext;
            AptDisplayListState::remove(pCIH);
            if (pNew->pPrev)
            {
                pNew->pPrev->pNext = pNew;
            }
            if (pNew->pNext)
            {
                pNew->pNext->pPrev = pNew;
            }
        }
        pNew->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(759));
        pCIH->setGCRoot(1);
        pCIH = pNew;
    }
    pCIH->setVtblIndex(AptVFT_CharacterLevelInst);
    pCIH->pData = NULL;
    pCIH->setIsDefined(true);
    Iterator thingy = findThingy(pCIH);
    if (thingy == mThingys.End())
    {
        if (f != 0)
        {
            mThingys.PushFront(AptSharedPtr<AptLinkerThingy>(new AptLinkerThingy(f, pCIH)));
        }
    }
    else
    {
        mThingys.Erase(thingy);
        if (f != 0)
        {
            mThingys.PushFront(AptSharedPtr<AptLinkerThingy>(new AptLinkerThingy(f, pCIH)));
        }
    }
}

void AptLinker::CancelLoad(AptCIH* pTarget)
{
    CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator i =
        findThingy(pTarget);
    if (i != mThingys.End())
    {
        mThingys.Erase(i);
    }
}

int AptSharedPtrIncRef(AptFile* p) { return p->IncRef(); }

int AptSharedPtrDecRef(AptFile* p) { return p->DecRef(); }

void AptSharedPtrDelete(AptFile* p) { delete p; }

int AptSharedPtrIncRef(AptLinkerThingy* p) { return p->IncRef(); }

int AptSharedPtrDecRef(AptLinkerThingy* p) { return p->DecRef(); }

void AptSharedPtrDelete(AptLinkerThingy* p) { delete p; }

void GlobalNotificationFunction(AptSharedPtr<AptFile> f)
{
    gpLinker->Notify(f);
    if (gSIPlayback.pSavedInputs)
    {
        gpSavedInputCheckpoints->FileLoaded(f->GetName());
    }
}
