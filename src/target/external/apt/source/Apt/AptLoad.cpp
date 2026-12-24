#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/aptconstfile.h"
#include <string.h>
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/_Apt.inl"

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
        if (str1[i] != str2[i])
        {
            char cChar1 = str1[i];
            char cChar2 = str2[i];
            if (cChar1 >= 'a' && cChar1 <= 'z')
            {
                cChar1 = cChar1 - ('a' - 'A');
            }
            else if (cChar1 == '\\')
            {
                cChar1 = '/';
            }

            if (cChar1 != cChar2)
            {
                if (cChar2 >= 'a' && cChar2 <= 'z')
                {
                    cChar2 = cChar2 - ('a' - 'A');
                }
                else if (cChar2 == '\\')
                {
                    cChar2 = '/';
                }

                if (cChar1 != cChar2)
                {
                    return false;
                }
            }
        }
    }

    return true;
}

AptSharedPtr<AptFile> AptLoader::findFile(const EAStringC& sFilename)
{
    for (FileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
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
    while (!mFiles.Empty())
    {
        FileList::Iterator i = mFiles.Begin();
        CancelPreloadedAnimation((*i)->GetName());
    }
}

void AptLoader::Invalidate(AptFile* pFile)
{
    if (*mFiles.Begin() == pFile)
    {
        mFiles.PopFront();
        return;
    }

    for (FileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
    {
        FileList::Iterator next(i);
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
        if (!IsLoaded(f->GetMainCharacter()->animation.aImports[j].szFile))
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
        for (FileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
        {
            AptSharedPtr<AptFile> f(*i);
            for (;;)
            {
                AptFile::State state = f->GetState();
                if (state == AptFile::Queued)
                {
                    f->setState(AptFile::WaitingForData);
                    gAptFuncs.pfnLoadAnimation(f->GetName().ConstRawPtr(), f);
                }
                else if (state == AptFile::WaitingForData)
                {
                    break;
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
                        break;
                    }
                }
                else if (state == AptFile::Resolved || state == AptFile::Zombie)
                {
                    break;
                }

                i = mFiles.Begin();
            }
        }
    } while (bMovedToResolved);
}

void AptLoader::CompleteLoad(AptSharedPtr<AptFile> f, void* pData, void* pConstTable, void* pUserData)
{
    if (!pData)
    {
        return;
    }

    unsigned char* pBase = (unsigned char*)pData;
    AptConstFile* pConstFile = (AptConstFile*)pConstTable;
    if (pConstFile->pMainCharacter)
    {
        pConstFile->pMainCharacter = (AptCharacter*)(pBase + (intptr_t)pConstFile->pMainCharacter);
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
    else if (state == AptFile::WaitingForImports || state == AptFile::Resolved || state == AptFile::Zombie)
    {
        for (int j = 0; j < f->GetMainCharacter()->animation.nImports; j++)
        {
            AptSharedPtr<AptFile> fTemp = findFile(f->GetMainCharacter()->animation.aImports[j].szFile);
            if (fTemp)
            {
                if (!gpLinker->isFileImported(fTemp))
                {
                    CancelPreloadedAnimation(f->GetMainCharacter()->animation.aImports[j].szFile);
                }
            }
        }
    }

    f.Dispose();
}

void AptLinker::ReloadFiles()
{
    for (ThingyList::Iterator i = mThingys.Begin(); i != mThingys.End(); ++i)
    {
        AptSharedPtr<AptLinkerThingy> thingy(*i);
        AptSharedPtr<AptFile> f = gpLoader->Load(thingy->mFile->GetName());
        AptCIH* pTarget = thingy->GetTarget();
        ThingyList::Iterator j = findThingy(pTarget);
        if (j == mThingys.End())
        {
            if (f)
            {
                mThingys.PushFront(AptSharedPtr<AptLinkerThingy>(new AptLinkerThingy(f, pTarget)));
            }
        }
        else
        {
            mThingys.Erase(j);
            if (f)
            {
                mThingys.PushFront(AptSharedPtr<AptLinkerThingy>(new AptLinkerThingy(f, pTarget)));
            }
        }
    }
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
    FileVector::DbgIterator i = mLoadedFilesWaitingForLink.Begin();
    while (i != mLoadedFilesWaitingForLink.End())
    {
        bool flag = false;
        AptSharedPtr<AptFile> f(*i);
        for (ThingyList::Iterator j = mThingys.Begin(); j != mThingys.End(); j++)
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
                pTarget->pData = pAnim;
                pTarget->setIsDefined(true);
                pTarget->getSpriteInstBase()->nFrame = -1;
                pTarget->getSpriteInstBase()->bJustLoaded = true;
                pTarget->tick();
                thingy->SetAttachedToMovie(true);

                if (gAptFuncs.pfnLoadAnimationCompleted)
                {
                    gAptFuncs.pfnLoadAnimationCompleted(f->GetName().ConstRawPtr(), pTarget->mMyName.ConstRawPtr());
                }

                if (gbSavedInputsEnabled)
                {
                    AptSavedInputRecordCheckpoint inputRecord;
                    const EAStringC& sName = f->GetName();
                    int nLength = sName.Size();
                    inputRecord.nTick = gnCurTick;
                    inputRecord.szBuf[0] = AptSavedInputMarker_Checkpoint;
                    strcpy(&inputRecord.szBuf[1], sName.ConstRawPtr());
                    gAptFuncs.pfnDebugAddSavedInput(&inputRecord, sizeof(AptSavedInputRecord) + nLength + 2);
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
        FileVector tmp;
        mLoadedFilesWaitingForLink.Swap(tmp);
        gpPool->runActions();
    }
}

void AptLinker::Notify(AptSharedPtr<AptFile> f)
{
    for (FileVector::DbgIterator i = mLoadedFilesWaitingForLink.Begin(); i != mLoadedFilesWaitingForLink.End(); ++i)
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
    AptValue* pTarget =
        gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &sTarget, true, true, false);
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
    if (pCIH->getZombieState() == AptZombieState_Zombie)
    {
        ThingyList::Iterator j = findThingy(pCIH);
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

            pCIH->AddRef(APT_SOURCE_LOCATION(729));
            pNew->pParent->getSpriteInstBase()->displayList.placeObject(pNew, pNew->nDepth, NULL, &pNew->mMyName,
                                                                        pNew->pParent, true, -1, &pNew->cxform,
                                                                        &pNew->matrix, NULL, 0.0f, NULL);
            pCIH->setIsDefined(true);
            pNew->pParent->Release(APT_SOURCE_LOCATION(742));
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

        pNew->AddRef(APT_SOURCE_LOCATION(759));
        pCIH->setGCRoot(1);
        pCIH = pNew;
    }

    pCIH->setVtblIndex(AptVFT_CharacterLevelInst);
    pCIH->pData = NULL;
    pCIH->setIsDefined(true);

    ThingyList::Iterator thingy = findThingy(pCIH);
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
    ThingyList::Iterator i = findThingy(pTarget);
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
