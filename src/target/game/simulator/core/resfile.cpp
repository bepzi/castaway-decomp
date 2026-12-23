#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/utility/stringbuffer.h"

iResFile* iResFile::sFileList = NULL;

void iResFile::Link()
{
    fNextFile = iResFile::sFileList;
    iResFile::sFileList = this;
}

void iResFile::Unlink()
{
    iResFile** srch = &iResFile::sFileList;
    while (*srch)
    {
        if (*srch == this)
        {
            *srch = (*srch)->fNextFile;
            return;
        }

        srch = &(*srch)->fNextFile;
    }
}

iResFile::iResFile()
{
    mpResFileData = NULL;
    Link();
    SetError(0);
}

iResFile::~iResFile() { Unlink(); }

int iResFile::GetError() { return fLastError; }

void iResFile::SetError(int lastError) { fLastError = lastError; }

void iResFile::Release(Memory::HandleNode* res)
{
    Detach(res);
    if (GetError() == 0)
    {
        Memory::HFree(res);
        if (Memory::Error() != 0)
        {
            SetError(Memory::Error());
        }
    }
}

int iResFile::Open(const StringBuffer& path, iResFile::OpenFlags openFlags)
{
    int err;
    if (openFlags & kOverwrite)
    {
        err = Delete(path);
        if (err != kResErrFileNotFound)
        {
            return err;
        }

        err = Create(path);
        if (err != 0)
        {
            return err;
        }
    }

    err = Open(path);
    if (err != 0 && (openFlags & kCreate))
    {
        err = Create(path);
        if (err == 0)
        {
            err = Open(path);
        }
    }

    return err;
}

char iResFile::GetLanguage(Memory::HandleNode* theHandle)
{
    short id;
    GetID(theHandle, &id);
    return 0;
}

void iResFile::AddWithLanguage(Memory::HandleNode* theHandle,
                               int rType,
                               short rID,
                               const StringBuffer&,
                               char,
                               bool littleEndian)
{
    StackString<64> empty;
    Add(theHandle, rType, rID, empty, littleEndian);
}

Memory::HandleNode* iResFile::GetByIDAndLanguage(int rType, short rID, char lang, void (*loader)(void*, int))
{
    if (lang != 0)
    {
        SetError(kResErrLanguageNotSupported);
        return NULL;
    }
    return GetByID(rType, rID, loader);
}
