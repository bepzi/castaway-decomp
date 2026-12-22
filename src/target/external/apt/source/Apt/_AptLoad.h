#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTLOAD_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTLOAD_H

#include <stddef.h>
#include "target/external/apt/source/Apt/CommonSense/SingleList/SingleList.h"
#include "target/external/apt/source/Apt/ea/string/basic_string.h"
#include "target/external/apt/source/Apt/_AptVector.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/string/EAString.h"

class AptCIH;
struct AptCharacter;
struct AptFile;
class EAStringC;

struct AptSharedPtrRefCount
{
    int IncRef() { return ++mRefCount; }
    int DecRef() { return --mRefCount; }

    AptSharedPtrRefCount() : mRefCount(0) {}

    int mRefCount;
};

struct AptFile : public AptSharedPtrRefCount
{
    enum State
    {
        Invalid = 0,
        Queued = 1,
        WaitingForData = 2,
        WaitingForImports = 3,
        Resolved = 4,
        Zombie = 5
    };

    AptFile(const EAStringC& name) : mName(name)
    {
        mState = Queued;
        mAptData = NULL;
        mCharacter = NULL;
        mUserData = NULL;
    }
    const EAStringC& GetName() const { return mName; }
    State GetState() const { return mState; }
    AptCharacter* GetMainCharacter() const { return mCharacter; }
    inline AptCharacter* FindExport(const char* szName);
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void* GetUserData() const { return mUserData; }
    void* GetAptData() const { return mAptData; }
    void setState(State state) { mState = state; }
    void setDataPointers(void* aptData, AptCharacter* character, void* userData)
    {
        mAptData = aptData;
        mCharacter = character;
        mUserData = userData;
    }
    inline int isFileImported(AptSharedPtr<AptFile> pFile);
    inline ~AptFile();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

private:
    EAStringC mName;
    State mState;
    void* mAptData;
    AptCharacter* mCharacter;
    void* mUserData;
};

struct AptFileSavedInputState
{
    enum State
    {
        Invalid = 0,
        ExpectedBySavedInputButUnavailable = 1,
        LoadedButNotAtCheckpoint = 2,
        ReadyToBeLinked = 3,
        Linked = 4
    };

    AptFileSavedInputState::State GetState() const { return mState; }
    void SetState(AptFileSavedInputState::State state) { mState = state; }
    const EAStringC& GetName() const { return mName; }

    AptFileSavedInputState(const EAStringC& name, AptFileSavedInputState::State state) : mName(name), mState(state) {}

    AptFileSavedInputState() { mState = AptFileSavedInputState::Invalid; }

private:
    EAStringC mName;
    AptFileSavedInputState::State mState;
};

struct AptSingleListPolicy
{
    struct Allocator
    {
        static void* Alloc(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
        static void Free(void* ptr, size_t nSize) { gpNonGCPoolManager->Deallocate(ptr, nSize); }
    };
};

struct AptLinkerThingy;

struct SavedInputPlayback
{
    unsigned char* pSavedInputs;
    unsigned char* pCurSavedInput;
    int nInputFileSize;
    int nLoadedAnims;
    unsigned int nCurTick;
};

struct AptLinker
{
    AptLinker() {}
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void Update();
    void Notify(AptSharedPtr<AptFile> f);
    void Load(const AptNativeString& sFilename, EAStringC sTarget);
    void CancelLoad(AptCIH* pTarget);
    int isFileImported(AptSharedPtr<AptFile> pFile);
    CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator findThingy(
        AptCIH* pCIH);

    CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy> mThingys;
    EA::String::BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy>
        mLoadedFilesWaitingForLink;
};

struct AptLinkerThingy : public AptSharedPtrRefCount
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    AptSharedPtr<AptFile> GetFile() const { return mFile; }
    AptCIH* GetTarget() const { return pTarget; }
    bool IsAttachedToMovie() const { return mAttachedToMovie; }
    void SetAttachedToMovie(bool b) { mAttachedToMovie = b; }
    AptLinkerThingy(AptSharedPtr<AptFile> file, AptCIH* target) : mFile(file), pTarget(target), mAttachedToMovie(false)
    {
    }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    AptSharedPtr<AptFile> mFile;
    AptCIH* pTarget;
    bool mAttachedToMovie;
};

inline CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator
AptLinker::findThingy(AptCIH* pCIH)
{
    for (CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator i =
             mThingys.Begin();
         i != mThingys.End(); ++i)
    {
        if ((*i)->pTarget == pCIH)
        {
            return i;
        }
    }
    return mThingys.End();
}

inline int AptLinker::isFileImported(AptSharedPtr<AptFile> pFile)
{
    for (CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>::Iterator i =
             mThingys.Begin();
         i != mThingys.End(); ++i)
    {
        if ((*i)->mFile->isFileImported(pFile))
        {
            return 1;
        }
    }
    return 0;
}

struct AptLoader
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void GetFileVector(AptSharedPtr<AptFile>* aFilePtrs, int)
    {
        int j = 0;
        for (CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy>::Iterator i = mFiles.Begin();
             i != mFiles.End(); ++i)
        {
            aFilePtrs[j++] = *i;
        }
    }
    AptSharedPtr<AptFile> findFile(const EAStringC& sFilename);
    ~AptLoader();
    void Invalidate(AptFile* pFile);
    void notify(AptSharedPtr<AptFile> f);
    AptSharedPtr<AptFile> IsLoaded(const EAStringC& sFilename);
    AptSharedPtr<AptFile> Load(const EAStringC& sFilename);
    bool AllImportsAvailable(AptSharedPtr<AptFile> f);
    void Update();
    void CompleteLoad(AptSharedPtr<AptFile> f, void* pData, void* pConstTable, void* pUserData);
    void CancelPreloadedAnimation(const EAStringC& name);
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

private:
    CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy> mFiles;
};

extern AptLoader* gpLoader;

struct AptSavedInputCheckpoints
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void updateState(const EAStringC& name,
                     AptFileSavedInputState::State lookFor,
                     AptFileSavedInputState::State setTo,
                     AptFileSavedInputState::State ifNotFound)
    {
        EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy>::DbgIterator i =
            mPending.Begin();
        for (; i != mPending.End(); ++i)
        {
            if (i->GetName() == name)
            {
                if (lookFor == i->GetState())
                {
                    i->SetState(setTo);
                }
                return;
            }
        }

        mPending.PushBack(AptFileSavedInputState(name, ifNotFound));
    }
    bool allStatesAre2(AptFileSavedInputState::State state0, AptFileSavedInputState::State state1)
    {
        EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy>::DbgIterator i =
            mPending.Begin();
        for (; i != mPending.End(); ++i)
        {
            if (state0 != i->GetState() && state1 != i->GetState())
            {
                return false;
            }
        }
        return true;
    }
    void Checkpoint(const EAStringC& s)
    {
        EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy>::DbgIterator i =
            mPending.Begin();
        for (; i != mPending.End(); ++i)
        {
            if (i->GetName() == s)
            {
                if (i->GetState() == AptFileSavedInputState::LoadedButNotAtCheckpoint)
                {
                    i->SetState(AptFileSavedInputState::ReadyToBeLinked);
                }
                return;
            }
        }

        if (gpLoader->IsLoaded(s))
        {
            mPending.PushBack(AptFileSavedInputState(s, AptFileSavedInputState::ReadyToBeLinked));
        }
        else
        {
            mPending.PushBack(AptFileSavedInputState(s, AptFileSavedInputState::ExpectedBySavedInputButUnavailable));
        }
    }
    void FileLoaded(const EAStringC& name)
    {
        updateState(name, AptFileSavedInputState::ExpectedBySavedInputButUnavailable,
                    AptFileSavedInputState::ReadyToBeLinked, AptFileSavedInputState::LoadedButNotAtCheckpoint);
    }
    void AllLinked()
    {
        EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy> x;
        mPending.Swap(x);
    }
    bool CanLinkPendingFiles()
    { return allStatesAre2(AptFileSavedInputState::ReadyToBeLinked, AptFileSavedInputState::LoadedButNotAtCheckpoint); }
    bool CanContinueSavedInputs()
    { return allStatesAre2(AptFileSavedInputState::Linked, AptFileSavedInputState::LoadedButNotAtCheckpoint); }

private:
    EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy> mPending;
};

extern AptLinker* gpLinker;
extern AptSavedInputCheckpoints* gpSavedInputCheckpoints;
extern SavedInputPlayback gSIPlayback;

#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include <string.h>

inline AptFile::~AptFile()
{
    gpLoader->Invalidate(this);
    if ((unsigned int)(mState - WaitingForImports) <= 2)
    {
        mCharacter->animation.Unresolve(mAptData);
        gAptFuncs.pfnFreeAnimation(mUserData);
    }
}

inline AptCharacter* AptFile::FindExport(const char* szName)
{
    AptCharacter* pMain = mCharacter;
    for (int i = 0; i < pMain->animation.nExports; i++)
    {
        if (!strcmp(szName, pMain->animation.aExports[i].szName))
        {
            return pMain->animation.apCharacters[pMain->animation.aExports[i].nID];
        }
    }
    return NULL;
}

inline int AptFile::isFileImported(AptSharedPtr<AptFile> pFile)
{
    for (int j = 0; j < GetMainCharacter()->animation.nImports; j++)
    {
        if (EAStringC(GetMainCharacter()->animation.aImports[j].szFile) == pFile->mName)
        {
            return 1;
        }
    }
    return 0;
}

#endif
