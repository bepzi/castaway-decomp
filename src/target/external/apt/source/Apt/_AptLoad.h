#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTLOAD_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTLOAD_H

#include <stddef.h>
#include <string.h>
#include "target/external/apt/source/Apt/CommonSense/SingleList/SingleList.h"
#include "target/external/apt/source/Apt/ea/string/basic_string.h"
#include "target/external/apt/source/Apt/_AptVector.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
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

struct AptSingleListPolicy
{
    struct Allocator
    {
        static void* Alloc(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
        static void Free(void* ptr, size_t nSize) { gpNonGCPoolManager->Deallocate(ptr, nSize); }
    };
};

struct AptLoader
{
    typedef CommonSense::SingleList::SingleList<AptFile*, AptSingleListPolicy> FileList;

    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void GetFileVector(AptSharedPtr<AptFile>* aFilePtrs, int)
    {
        int j = 0;
        for (FileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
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
    FileList mFiles;
};

extern AptLoader* gpLoader;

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
    ~AptFile()
    {
        gpLoader->Invalidate(this);
        if (mState == WaitingForImports || mState == Resolved || mState == Zombie)
        {
            mCharacter->animation.Unresolve(mAptData);
            gAptFuncs.pfnFreeAnimation(mUserData);
        }
    }
    AptCharacter* FindExport(const char* szName)
    {
        for (int i = 0; i < mCharacter->animation.nExports; i++)
        {
            if (!strcmp(szName, mCharacter->animation.aExports[i].szName))
            {
                return mCharacter->animation.apCharacters[mCharacter->animation.aExports[i].nID];
            }
        }
        return NULL;
    }
    int isFileImported(AptSharedPtr<AptFile> pFile)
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
    const EAStringC& GetName() const { return mName; }
    State GetState() const { return mState; }
    AptCharacter* GetMainCharacter() const { return mCharacter; }
    void* GetUserData() const { return mUserData; }
    void* GetAptData() const { return mAptData; }
    void setState(State state) { mState = state; }
    void setDataPointers(void* aptData, AptCharacter* character, void* userData)
    {
        mAptData = aptData;
        mCharacter = character;
        mUserData = userData;
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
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

    AptFileSavedInputState() : mState(AptFileSavedInputState::Invalid) {}

private:
    EAStringC mName;
    AptFileSavedInputState::State mState;
};

struct AptLinkerThingy;

struct AptLinker
{
    typedef CommonSense::SingleList::SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy> ThingyList;
    typedef EA::String::BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy> FileVector;

    AptLinker() {}
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void ReloadFiles();
    void Update();
    void Notify(AptSharedPtr<AptFile> f);
    void Load(const AptNativeString& sFilename, EAStringC sTarget);
    void CancelLoad(AptCIH* pTarget);
    int isFileImported(AptSharedPtr<AptFile> pFile);
    ThingyList::Iterator findThingy(AptCIH* pCIH);

private:
    ThingyList mThingys;
    FileVector mLoadedFilesWaitingForLink;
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

inline AptLinker::ThingyList::Iterator AptLinker::findThingy(AptCIH* pCIH)
{
    for (ThingyList::Iterator i = mThingys.Begin(); i != mThingys.End(); ++i)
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
    for (ThingyList::Iterator i = mThingys.Begin(); i != mThingys.End(); ++i)
    {
        if ((*i)->mFile->isFileImported(pFile))
        {
            return 1;
        }
    }
    return 0;
}

struct AptSavedInputCheckpoints
{
    typedef EA::String::BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy> StateVector;

    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void updateState(const EAStringC& name,
                     AptFileSavedInputState::State lookFor,
                     AptFileSavedInputState::State setTo,
                     AptFileSavedInputState::State ifNotFound)
    {
        for (StateVector::DbgIterator i = mPending.Begin(); i != mPending.End(); ++i)
        {
            if (i->GetName() == name)
            {
                if (i->GetState() == lookFor)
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
        for (StateVector::DbgIterator i = mPending.Begin(); i != mPending.End(); ++i)
        {
            if (i->GetState() != state0 && i->GetState() != state1)
            {
                return false;
            }
        }
        return true;
    }
    void Checkpoint(const EAStringC& s)
    {
        for (StateVector::DbgIterator i = mPending.Begin(); i != mPending.End(); ++i)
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
        StateVector x;
        mPending.Swap(x);
    }
    bool CanLinkPendingFiles()
    { return allStatesAre2(AptFileSavedInputState::ReadyToBeLinked, AptFileSavedInputState::LoadedButNotAtCheckpoint); }
    bool CanContinueSavedInputs()
    { return allStatesAre2(AptFileSavedInputState::Linked, AptFileSavedInputState::LoadedButNotAtCheckpoint); }

private:
    StateVector mPending;
};

extern AptLinker* gpLinker;
extern AptSavedInputCheckpoints* gpSavedInputCheckpoints;

#endif
